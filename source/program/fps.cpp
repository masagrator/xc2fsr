#include "fps.hpp"
#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstring>
#include <atomic>
#include "lib.hpp"
#include "log.hpp"
#include "game.hpp"
#include "fsr.hpp"
#include "fg.hpp"
#include "nvnhook.hpp"
#include "nnlibc.hpp"
#include "debug.hpp"

namespace fps {
    using nvnhook::nvn;

    namespace {
        // Reference 13.1
        constexpr float STEP_30 = 1.0f / 30.0f;
        constexpr float TICKS_PER_SECOND = 19200000.0f;   // Reference 13.2
        // Reference 13.3
        constexpr float DR_MARGIN = 0.85f;

        bool hooked = false;            // Reference 13.4
        volatile bool cutscene = false, locked = true, fgWanted = false, unlocked = false, eventActive = false;
        int setInterval = 0, shownInterval = 0;   // Reference 13.57
        int ForcedInterval() { return unlocked && setInterval > 0 && shownInterval > 0 && shownInterval != setInterval ? shownInterval : 0; }
        uint64_t lastTick = 0;
        float gameSpeed = STEP_30;      // Reference 13.5

        template<typename T> T* MainVar(uintptr_t offset) { return reinterpret_cast<T*>(game::Main() + offset); }
#ifdef XC2FSR_DEBUG
#include "debug/fps_debug.inc"
#endif

        constexpr float MAX_FPS = 120.0f;   // Reference 13.44
        constexpr float MIN_HZ = 40.0f;
        constexpr int CUTSCENE_LOCK_TYPE = 3;
        // Reference 13.6
        float MaxFps() {
            const float hz = std::clamp(fg::RefreshHz(), MIN_HZ, MAX_FPS);
            const int forced = locked ? 0 : ForcedInterval();
            return hz / (float)(forced ? forced : std::clamp(fsr::Settings().vsyncInterval, 1, 4));
        }

        float LimiterSeconds();

        // Reference 13.7
        HOOK_DEFINE_INLINE(RenderSyncLimit) {
            static void Callback(exl::hook::InlineFloatCtx* ctx) {
                if (unlocked) ctx->S[0] = LimiterSeconds();   // Reference 13.46
                const float left = ctx->S[0] - ctx->S[8];
                if (left < 0.0f) return;   // Reference 13.8
                if (left > 0.0015f) svcSleepThread((int64_t)((left < 0.05f ? left - 0.001f : 0.049f) * 1e9f));
                else svcSleepThread(10'000);
            }
        };

        // Reference 13.9
        HOOK_DEFINE_INLINE(WorkCpuSyncPolled) {
            static void Callback(exl::hook::InlineCtx* ctx) {
                if ((uint32_t)ctx->X[28] == 0) svcSleepThread(50'000);
            }
        };

        bool EventPlaying() {
            const uint8_t* manager = *MainVar<uint8_t*>(game::EventManagerInstance);
            return manager && (*reinterpret_cast<const uint32_t*>(manager + game::EventManager_Flags) & 1u) != 0;
        }

        // Reference 13.53
        HOOK_DEFINE_INLINE(RenderSpeed) {
            static void Callback(exl::hook::InlineFloatCtx* ctx) {
                if (unlocked) ctx->S[0] *= gameSpeed * 30.0f;
            }
        };

        // Reference 13.10
        HOOK_DEFINE_INLINE(FrameStep) {
            static void Callback(exl::hook::InlineCtx*) {
                uint64_t now;
                asm volatile("mrs %0, cntpct_el0" : "=r"(now));
                const uint64_t last = lastTick;
                lastTick = now;
                if (!unlocked || !last) { gameSpeed = STEP_30; *MainVar<float>(game::FrameSec) = STEP_30; return; }   // Reference 13.11
                float step = (float)(now - last) / TICKS_PER_SECOND;
                // Reference 13.12
                const float lo = cutscene || locked ? STEP_30 : 1.0f / MAX_FPS;
                const float hi = cutscene ? STEP_30 : (locked || fgWanted) ? 2.0f * STEP_30 : std::max(2.0f / 60.0f, 2.0f / MaxFps());
                step = std::clamp(step, lo, hi);
                gameSpeed = step;
                *MainVar<float>(game::FrameSec) = step;   // Reference 13.47
                XDBG(DebugCutTicks(now, last, step);)   // Reference 13.13
                if (uint8_t* a = *MainVar<uint8_t*>(game::SpeedObjA)) {
                    float* f = reinterpret_cast<float*>(a + game::SpeedObjA_Step);
                    f[0] = step; f[1] = step;
                    if (uint8_t* b = *MainVar<uint8_t*>(game::SpeedObjB)) *reinterpret_cast<float*>(b + game::SpeedObjB_Step) = step;
                }
            }
        };

        // Reference 13.14
        HOOK_DEFINE_INLINE(EffectSpeed) {
            static void Callback(exl::hook::InlineCtx* ctx) {
                if (!unlocked) return;
                const float speed = *reinterpret_cast<const float*>(ctx->X[20] + 4) * 30.0f;
                ctx->W[8] = std::bit_cast<uint32_t>(speed);
            }
        };

        // Reference 13.15
        HOOK_DEFINE_INLINE(MenuWait) {
            static void Callback(exl::hook::InlineCtx* ctx) {
                if (!unlocked) return;
                ctx->W[8] = (uint32_t)((float)ctx->W[8] / (gameSpeed * 30.0f) + 0.5f);
            }
        };

        // Reference 13.16
        HOOK_DEFINE_INLINE(WindStep) {
            static void Callback(exl::hook::InlineFloatCtx* ctx) {
                if (unlocked) ctx->S[6] = gameSpeed;
            }
        };


        // Reference 13.17
        HOOK_DEFINE_INLINE(CameraStick) {
            static void Callback(exl::hook::InlineFloatCtx* ctx) {
                if (!unlocked) return;
                const float k = gameSpeed * 30.0f;
                ctx->S[8] *= k;
                ctx->S[9] *= k;
            }
        };

        // Reference 13.18
        HOOK_DEFINE_INLINE(DrBudget) {
            static void Callback(exl::hook::InlineFloatCtx* ctx) {
                if (!*MainVar<void*>(game::DrObject)) return;   // Reference 13.19
                if (fg::Active()) {
                    // Reference 13.20
                    const float realFrame = fg::RealFrameSeconds();
                    float budget = DR_MARGIN * realFrame - fg::LastGpuUs() * 1e-6f;
                    if (budget < 0.25f * realFrame) budget = 0.25f * realFrame;
                    ctx->S[0] = budget;   // Reference 13.21
                } else if (unlocked && !locked) {
                    ctx->S[0] = 1.0f / (float)TargetFps();   // Reference 13.22
                } else if (unlocked) {
                    ctx->S[0] = LimiterSeconds();   // Reference 13.48
                }
                XDBG(DebugDrLog(ctx->S[0]);)   // Reference 13.23
            }
        };

        // Reference 13.52
        HOOK_DEFINE_INLINE(FrameworkBeginFrame) {
            static void Callback(exl::hook::InlineCtx* ctx) {
                if (!unlocked) return;
                float* info = reinterpret_cast<float*>(ctx->X[0] + game::Framework_UpdateInfo);
                if (info[1] == 0.0f) return;
                info[0] = gameSpeed;
                info[1] = gameSpeed * info[2];
            }
        };

        // Reference 13.54
        struct EventInfo { uint32_t magic, id, category, count; };
        volatile EventInfo eventInfo = {0x56455843u, 0, 0, 0};

        // Reference 13.49
        HOOK_DEFINE_TRAMPOLINE(FrameSyncSec) {
            static float Callback() { return unlocked ? gameSpeed : Orig(); }
        };

        // Reference 13.24
        std::atomic<uint32_t> drawEnds{0};
        uint32_t kickSeq = 0, orderWaits = 0, orderTimeouts = 0;
        HOOK_DEFINE_INLINE(DrManEnd) {
            static void Callback(exl::hook::InlineCtx*) { drawEnds.fetch_add(1, std::memory_order_release); }
        };
        HOOK_DEFINE_INLINE(BeforeUpdate) {
            static void Callback(exl::hook::InlineCtx* ctx) {
                if (fsr::Settings().cutsceneSerialRender != 2 || !cutscene) return;
                if (!*reinterpret_cast<volatile uint8_t*>(ctx->X[23])) return;   // Reference 13.25
                uint64_t t0; asm volatile("mrs %0, cntpct_el0" : "=r"(t0));
                bool waited = false;
                while (drawEnds.load(std::memory_order_acquire) == kickSeq) {
                    uint64_t t; asm volatile("mrs %0, cntpct_el0" : "=r"(t));
                    if (t - t0 > 960000) { orderTimeouts++; break; }   // Reference 13.26
                    waited = true;
                    svcSleepThread(100'000);
                }
                if (waited) orderWaits++;
            }
        };
        // Reference 13.27
        volatile bool loadingIcon = false;
        HOOK_DEFINE_TRAMPOLINE(DispLoading) {
            static void Callback(bool on, uint16_t id) {
                XDBG(if (on != loadingIcon && fsr::Settings().log) XLOG("loading icon %s\n", on ? "on" : "off");)
                loadingIcon = on;
                Orig(on, id);
            }
        };
        // Reference 13.59
        void* movieManager = nullptr;
        volatile bool movieOpen = false;
        HOOK_DEFINE_TRAMPOLINE(MovieOpen) {
            static void Callback(void* mgr, void* alloc, uint32_t flags) {
                Orig(mgr, alloc, flags);
                movieManager = mgr; movieOpen = true;
                XDBG(if (fsr::Settings().log) XLOG("movie open\n");)
            }
        };
        HOOK_DEFINE_TRAMPOLINE(MovieOpenSized) {
            static void Callback(void* mgr, void* alloc, int w, int h, uint32_t flags) {
                Orig(mgr, alloc, w, h, flags);
                movieManager = mgr; movieOpen = true;
                XDBG(if (fsr::Settings().log) XLOG("movie open %dx%d\n", w, h);)
            }
        };
        HOOK_DEFINE_TRAMPOLINE(MovieClose) { static void Callback(void* mgr) { Orig(mgr); if (mgr == movieManager) movieOpen = false; } };
        bool MoviePlaying() {
            if (!movieOpen || !movieManager) return false;
            using IsPlaying = bool (*)(void*);
            return reinterpret_cast<IsPlaying>(game::Main() + game::Movie_IsPlaying)(movieManager);
        }
        bool serialActive = false;
        uint8_t savedThreadRender = 1;
        HOOK_DEFINE_INLINE(ThreadRenderRead) {
            static void Callback(exl::hook::InlineCtx* ctx) {
                kickSeq = drawEnds.load(std::memory_order_acquire);   // Reference 13.28
                {
                    static bool wasCut = false;
                    XDBG(if (wasCut && !cutscene && fsr::Settings().log && fsr::Settings().cutsceneSerialRender == 2)
                        XLOG("cutscene render order: update waited for the render thread %u times, %u timeouts\n", orderWaits, orderTimeouts);)
                    if (!wasCut && cutscene) orderWaits = orderTimeouts = 0;
                    wasCut = cutscene;
                }
                const bool want = fsr::Settings().cutsceneSerialRender == 1 && cutscene;
                if (want == serialActive) return;
                using SetThreadRender = void (*)(bool);
                const auto set = reinterpret_cast<SetThreadRender>(game::Main() + game::WorkRoot_SetThreadRender);
                volatile uint8_t* flag = reinterpret_cast<volatile uint8_t*>(ctx->X[23]);
                if (want) { savedThreadRender = *flag; set(false); }
                else set(savedThreadRender != 0);
                serialActive = want;
                XDBG(if (fsr::Settings().log) XLOG("cutscene render: %s (game's threaded render %d)\n", want ? "serial" : "threaded", (int)savedThreadRender);)
            }
        };

        // Looping UI motions (e.g. the arts palette's element range icon, mnu004_range_anim_elem): ui::UICtrlMethodMotion adds the
        // motion's change between the previous and the new time to the object, and resets the object to the motion's default only
        // when a loop starts at time exactly 0. UICtrl::update wraps time as t + step - length: at the fixed 1/30 step that is 0,
        // at other steps a remainder -> the reset never runs and the motion cut off at the end / skipped at the start accumulates
        // every loop (the icon grows). A step that crosses the loop end is split: up to the end, then from exactly 0.
        HOOK_DEFINE_TRAMPOLINE(UiCtrlUpdate) {
            static void Callback(uint8_t* ctrl, float dt) {
                auto f = [ctrl](size_t o) -> float& { return *reinterpret_cast<float*>(ctrl + o); };
                for (int guard = 0; guard < 8; guard++) {
                    const float t = f(game::UiCtrl_Time), len = f(game::UiCtrl_Length), speed = f(game::UiCtrl_Speed);
                    if (dt <= 0.0f || !*reinterpret_cast<void**>(ctrl + game::UiCtrl_Object) || !ctrl[game::UiCtrl_Loop] ||
                        len <= 0.0f || speed <= 0.0f || t + speed * dt < len) break;
                    const float first = (len - t) / speed;   // game seconds to the loop end
                    Orig(ctrl, first);
                    if (!*reinterpret_cast<void**>(ctrl + game::UiCtrl_Object)) return;   // stopped
                    if (f(game::UiCtrl_Time) >= 1e-6f && f(game::UiCtrl_Time) < len) (*reinterpret_cast<int*>(ctrl + game::UiCtrl_LoopCount))++;   // rounding: no wrap
                    f(game::UiCtrl_Time) = 0.0f;   // the next loop starts at exactly 0 (the motion's reset)
                    dt -= first;
                    if (dt <= 1e-7f) return;
                }
                Orig(ctrl, dt);
            }
        };

        void Code(uintptr_t offset, uint32_t inst) { exl::patch::CodePatcher p(offset); p.Write<uint32_t>(inst); }
    }

    void Boot() {
        const fsr::Config& cfg = fsr::Settings();
        FrameStep::InstallAtOffset(game::FrameStep);
        EffectSpeed::InstallAtOffset(game::EffectSpeedStore);
        MenuWait::InstallAtOffset(game::MenuWaitStoreA);
        MenuWait::InstallAtOffset(game::MenuWaitStoreB);
        UiCtrlUpdate::InstallAtOffset(game::UiCtrl_Update);
        WindStep::InstallAtOffset(game::WindStepMul);
        CameraStick::InstallAtOffset(game::CameraStickRotate);
        Code(game::QteFactor, 0x1E2E1008);   // Reference 13.29
        hooked = true;
        WorkCpuSyncPolled::InstallAtOffset(game::WorkCpuSyncPolled);   // Reference 13.30
        RenderSyncLimit::InstallAtOffset(game::RenderSyncLimit);   // Reference 13.31
        DrBudget::InstallAtOffset(game::DrBudgetUse);
        FrameSyncSec::InstallAtOffset(game::DevGraph_GetFrameSyncSec);
        FrameworkBeginFrame::InstallAtOffset(game::Framework_BeginFrameTail);
        RenderSpeed::InstallAtOffset(game::DrMan_SpeedStoreA);
        RenderSpeed::InstallAtOffset(game::DrMan_SpeedStoreB);
        ThreadRenderRead::InstallAtOffset(game::RunSingle_ThreadRenderRead);   // Reference 13.32
        BeforeUpdate::InstallAtOffset(game::RunSingle_BeginUpdateCall);
        if (cfg.frameGeneration) {
            DispLoading::InstallAtOffset(game::MenuFade_DispLoading);
            MovieOpen::InstallAtOffset(game::Movie_Open); MovieOpenSized::InstallAtOffset(game::Movie_OpenSized);   // Reference 13.60
            MovieClose::InstallAtOffset(game::Movie_Close);
        }
        DrManEnd::InstallAtOffset(game::DrMan_End);
        XDBG(DrMeasure::InstallAtOffset(game::DrMeasured);)   // Reference 13.33
        XLOG("frame rate: unlocked, fg_mode %d\n", cfg.fgMode);
    }

    bool Cutscene() { return cutscene; }
    bool FrameGenerationWanted() { return fgWanted; }
    XDBG(float LastDrLoad() { return lastLoad; })
    bool Locked() { return locked; }
    void AfterPresent(NVNwindow* window) {   // Reference 13.58
        if (!unlocked || !window || !setInterval || !nvnhook::ProcsReady()) return;
        const int shown = nvn.WindowGetPresentInterval(window);
        XDBG(if (shown != shownInterval && fsr::Settings().log) XLOG("present interval after present: %d (set %d)\n", shown, setInterval);)
        shownInterval = shown;
    }
    int Forced() { return locked ? 0 : ForcedInterval(); }
    float MinRealFrameSeconds() {
        if (!locked) return 1.0f / MaxFps();
        if (cutscene && fgWanted && fsr::Settings().fgCutsceneFps == 15) return 1.0f / 15.0f;   // Reference 13.34
        return cutscene && fgWanted && fg::CutsceneSlow() ? 1.0f / 20.0f : STEP_30;   // Reference 13.35
    }
    bool ManagesInterval() { return unlocked; }
    float FrameSeconds() { return gameSpeed; }
    float FrameRateCap() { return MaxFps(); }
    int EventCategory() { return (int)eventInfo.category; }
    bool EventActive() { return eventActive; }
    float TargetFps() { return MaxFps(); }   // Reference 13.56
    namespace { float LimiterSeconds() { return fgWanted && fg::Active() ? fg::RealFrameSeconds() : MinRealFrameSeconds(); } }

    void OnPresent(NVNwindow* window) {
        const fsr::Config& cfg = fsr::Settings();
        if (!fg::Enabled()) fg::StartRefreshMonitor();
        XDBG(const bool was = cutscene;)
        // Reference 13.36
        const uint8_t* fm = *MainVar<uint8_t*>(game::EventFrameMan_Got);
        eventActive = EventPlaying() && fm && *reinterpret_cast<const float*>(fm + game::EventFrameMan_Frame) > 1.0f;
        if (eventActive) {
            const uint32_t id = game::CurrentEventId();
            if (id != eventInfo.id) { eventInfo.id = id; eventInfo.category = (uint32_t)game::EventCategory(id); eventInfo.count = eventInfo.count + 1; }
        }
        cutscene = eventActive && (int)eventInfo.category >= CUTSCENE_LOCK_TYPE;   // Reference 13.55
        XDBG(if (was != cutscene && cfg.log) XLOG("cutscene %s\n", cutscene ? "starts" : "ends");)
        XDBG(const bool wasWanted = fgWanted;)
        // Reference 13.37
        const bool movie = cfg.frameGeneration && MoviePlaying();   // Reference 13.61
        XDBG(static bool wasMovie = false; if (movie != wasMovie && cfg.log) XLOG("movie %s\n", movie ? "playing: no frame generation" : "stopped"); wasMovie = movie;)
        fgWanted = fg::Enabled() && !cfg.fgOffNow && cfg.mode == fsr::MODE_FSR && !loadingIcon && !movie &&
                   (cfg.fgMode == 0 || (cfg.fgMode == 1 && cutscene));   // Reference 13.38
        XDBG(if (wasWanted != fgWanted && cfg.log) XLOG("fg: wanted %s (fg_mode %d)\n", fgWanted ? "on" : "off", cfg.fgMode);)
        unlocked = hooked;
        locked = !unlocked || cutscene;   // Reference 13.39
        if (!unlocked) return;   // Reference 13.40
        // Reference 13.41
        const float hz = fg::RefreshHz();
        uint32_t interval = 1;
        if (!fgWanted) {   // Reference 13.42
            const int n = locked ? (int)(hz / 30.0f + 0.1f) : std::clamp(cfg.vsyncInterval, 1, 4);   // Reference 13.51
            interval = n < 1 ? 1 : (uint32_t)n;
        }
        XDBG(static uint32_t lastInterval = 0; static uint32_t lastGameInterval = 0;
             if (interval != lastInterval && cfg.log) XLOG("present interval %u\n", interval);
             lastInterval = interval;)
        // Reference 13.43
        const uint32_t gameInterval = 1;
        XDBG(if (gameInterval != lastGameInterval && cfg.log) XLOG("game interval %u (window %u)\n", gameInterval, interval);
             lastGameInterval = gameInterval;)
        *MainVar<uint32_t>(game::PresentInterval) = gameInterval;
        *MainVar<uint32_t>(game::PresentIntervalApplied) = gameInterval;
        if (window && nvnhook::ProcsReady() && !fg::SetPresentInterval(window, (int)interval)) { nvn.WindowSetPresentInterval(window, (int)interval); setInterval = (int)interval; }
    }
}
