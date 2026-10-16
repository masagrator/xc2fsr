#include "nvnhook.hpp"
#include <span>
#include <iterator>
#include <algorithm>
#include "debug.hpp"
#include <cstring>
#include <atomic>
#include "lib.hpp"
#include "log.hpp"
#include "menu.hpp"
#include "fsr.hpp"
#include "drawhook.hpp"
#include "fg.hpp"
#include "fps.hpp"
#include "game.hpp"
#include "boot.hpp"
#ifdef XC2FSR_DEBUG
#include "gputrace.hpp"
#include "census.hpp"
#include "shaderdump.hpp"
#endif

namespace nvnhook {
    Procs nvn{};

    namespace {
        PFNNVNDEVICEGETPROCADDRESSPROC realGetProcAddress = nullptr;
        PFNNVNDEVICEINITIALIZEPROC realDeviceInitialize = nullptr;
        PFNNVNCOMMANDBUFFERSETTEXTUREPOOLPROC realSetTexturePool = nullptr;
        PFNNVNCOMMANDBUFFERSETSAMPLERPOOLPROC realSetSamplerPool = nullptr;
        PFNNVNQUEUEPRESENTTEXTUREPROC realPresentTexture = nullptr;
        PFNNVNWINDOWBUILDERSETTEXTURESPROC realWindowSetTextures = nullptr;
        PFNNVNCOMMANDBUFFERSETRENDERTARGETSPROC realSetRenderTargets = nullptr;
        PFNNVNCOMMANDBUFFERCOPYTEXTURETOTEXTUREPROC realCopyTexture = nullptr;
        // Reference 32.1
        typedef void (*PFNWINDOWBUILDERSETNUMACTIVE)(NVNwindowBuilder*, int);
        typedef void (*PFNWINDOWSETNUMACTIVE)(NVNwindow*, int);
        PFNNVNWINDOWINITIALIZEPROC realWindowInitialize = nullptr;
        PFNNVNWINDOWFINALIZEPROC realWindowFinalize = nullptr;
        PFNNVNWINDOWACQUIRETEXTUREPROC realWindowAcquire = nullptr;
        PFNNVNQUEUEACQUIRETEXTUREPROC realQueueAcquire = nullptr;
        PFNWINDOWBUILDERSETNUMACTIVE realBuilderSetNumActive = nullptr;
        PFNWINDOWSETNUMACTIVE realWindowSetNumActive = nullptr;

        NVNdevice* device = nullptr;
        bool procsReady = false;
        bool procsFailed = false;
        volatile uint32_t presents = 0;

        // Reference 32.2
        struct CmdPools { NVNcommandBuffer* cmd; const NVNtexturePool* textures; const NVNsamplerPool* samplers; };
        constexpr int MAX_CMDS = 16;
        CmdPools cmdPools[MAX_CMDS]{};
        const NVNtexturePool* lastTextures = nullptr;   // Reference 32.3
        const NVNsamplerPool* lastSamplers = nullptr;

        CmdPools* Entry(NVNcommandBuffer* cmd, bool create) {
            if (const auto e = std::ranges::find(cmdPools, cmd, &CmdPools::cmd); e != std::end(cmdPools)) return e;
            if (!create) return nullptr;
            if (const auto e = std::ranges::find(cmdPools, nullptr, &CmdPools::cmd); e != std::end(cmdPools)) { e->cmd = cmd; return e; }
            return &cmdPools[(uintptr_t)cmd / 8 % MAX_CMDS];   // Reference 32.4
        }

#ifdef XC2FSR_DEBUG
#include "debug/nvnhook_debug.inc"
#endif
        void LoadProcs() {
            if (procsReady || procsFailed || !device || !realGetProcAddress) return;
            #define XC2FSR_NVN_LOAD(name, type) \
                nvn.name = reinterpret_cast<type>(realGetProcAddress(device, "nvn" #name)); \
                if (!nvn.name) { XLOG("nvn%s missing\n", #name); procsFailed = true; return; }
            XC2FSR_NVN_PROCS(XC2FSR_NVN_LOAD)
            #undef XC2FSR_NVN_LOAD
            XDBG(if (!game::LogoOnly()) OwnPoolWrap();)   // Reference 32.5
            procsReady = true;
            XLOG("NVN functions resolved\n");
        }

        NVNboolean HookDeviceInitialize(NVNdevice* dev, const NVNdeviceBuilder* builder) {
            NVNdeviceBuilder copy = *builder;
            XDBG(if (!device && !game::LogoOnly()) DebugDeviceFlags(builder, &copy);)   // Reference 32.6
            NVNboolean ok = realDeviceInitialize(dev, &copy);
            if (ok && !device) {
                device = dev;
                XLOG("NVN device %p\n", dev);
                XDBG(if (!game::LogoOnly()) DebugDeviceReady(dev);)
            }
            return ok;
        }

        void HookSetTexturePool(NVNcommandBuffer* cmd, const NVNtexturePool* pool) {
            if (CmdPools* e = Entry(cmd, true)) e->textures = pool;
            lastTextures = pool;
            realSetTexturePool(cmd, pool);
        }

        void HookSetSamplerPool(NVNcommandBuffer* cmd, const NVNsamplerPool* pool) {
            if (CmdPools* e = Entry(cmd, true)) e->samplers = pool;
            lastSamplers = pool;
            realSetSamplerPool(cmd, pool);
        }


        void HookSetRenderTargets(NVNcommandBuffer* cmd, int count, const NVNtexture* const* colors, const NVNtextureView* const* views,
                                  const NVNtexture* depth, const NVNtextureView* depthView) {
            fg::OnSetRenderTargets(cmd, count, colors, reinterpret_cast<uintptr_t>(__builtin_return_address(0)));
            XDBG(gputrace::OnTargets(cmd, count, colors, depth); fsr::ProbeTargets(cmd, count, colors);)
            realSetRenderTargets(cmd, count, colors, views, depth, depthView);
        }

        void HookCopyTexture(NVNcommandBuffer* cmd, const NVNtexture* src, const NVNtextureView* srcView, const NVNcopyRegion* srcRegion,
                             const NVNtexture* dst, const NVNtextureView* dstView, const NVNcopyRegion* dstRegion, int flags) {
            fg::OnCopyTexture(cmd, src, dst, reinterpret_cast<uintptr_t>(__builtin_return_address(0)));
            realCopyTexture(cmd, src, srcView, srcRegion, dst, dstView, dstRegion, flags);
        }

        // Reference 32.7
        PFNNVNGENERICFUNCPTRPROC MainProc(const char* name) {
            using Loader = PFNNVNGENERICFUNCPTRPROC (*)(const char*);
            const Loader loader = *reinterpret_cast<Loader*>(game::Main() + game::NvnBootstrapLoaderSlot);
            if (!loader || !device) return nullptr;
            const auto getProc = reinterpret_cast<PFNNVNDEVICEGETPROCADDRESSPROC>(loader("nvnDeviceGetProcAddress"));
            return getProc ? getProc(device, name) : nullptr;
        }
        bool fromMain = false;   // Reference 32.8
        NVNtexture* const* fromMainTextures = nullptr;   // Reference 32.9

        void HookWindowSetTextures(NVNwindowBuilder* builder, int count, NVNtexture* const* textures) {
            if (game::LogoOnly()) { menu::OnWindowTextures(count, textures); realWindowSetTextures(builder, count, textures); return; }   // Reference 32.30
            if (fromMain) { realWindowSetTextures(builder, count, fromMainTextures ? fromMainTextures : textures); return; }
            menu::OnWindowTextures(count, textures);   // Reference 32.10
            fg::OnWindowTextures(count, textures);
            int ownCount = 0;
            if (NVNtexture* const* own = fg::OwnWindowTextures(builder, count, textures, &ownCount)) {
                // Reference 32.11
                static NVNtexture* shown[8];
                for (int i = 0; i < ownCount && i < 8; i++) shown[i] = i < count ? textures[i] : own[i];
                if (const auto set = reinterpret_cast<PFNNVNWINDOWBUILDERSETTEXTURESPROC>(MainProc("nvnWindowBuilderSetTextures"))) {
                    fromMain = true; fromMainTextures = own; set(builder, ownCount, shown); fromMain = false; fromMainTextures = nullptr;
                } else realWindowSetTextures(builder, ownCount, own);
                return;
            }
            realWindowSetTextures(builder, count, textures);
        }

        NVNboolean HookWindowInitialize(NVNwindow* window, const NVNwindowBuilder* builder) {
            const NVNboolean ok = realWindowInitialize(window, builder);
            if (ok) fg::OnWindowInitialized(window, builder);
            return ok;
        }
        void HookWindowFinalize(NVNwindow* window) {
            fg::OnWindowFinalize(window);
            realWindowFinalize(window);
        }
        // Reference 32.12
        NVNwindowAcquireTextureResult HookWindowAcquire(NVNwindow* window, NVNsync* sync, int* index) {
            if (fg::OwnsWindow(window) && sync && index) return fg::AcquireOwn(sync, index);
            return realWindowAcquire(window, sync, index);
        }
        NVNqueueAcquireTextureResult HookQueueAcquire(NVNqueue* queue, NVNwindow* window, int* index) {
            if (fg::OwnsWindow(window) && queue && index) return fg::QueueAcquireOwn(queue, index);
            return realQueueAcquire(queue, window, index);
        }
        typedef void (*PFNSETINTERVAL)(NVNwindow*, int);
        typedef int (*PFNGETINTERVAL)(const NVNwindow*);
        PFNSETINTERVAL realSetInterval = nullptr;
        PFNGETINTERVAL realGetInterval = nullptr;
        void HookSetInterval(NVNwindow* window, int interval) { if (!fg::SetPresentInterval(window, interval)) realSetInterval(window, interval); }
        int HookGetInterval(const NVNwindow* window) { return fg::PresentInterval(window, realGetInterval(window)); }
        void HookBuilderSetNumActive(NVNwindowBuilder* builder, int count) {
            const int n = fg::ActiveTextures(builder, nullptr, count);
            if (n != count && !fromMain)
                if (const auto set = reinterpret_cast<PFNWINDOWBUILDERSETNUMACTIVE>(MainProc("nvnWindowBuilderSetNumActiveTextures"))) {
                    fromMain = true; set(builder, n); fromMain = false; return;
                }
            realBuilderSetNumActive(builder, n);
        }
        void HookWindowSetNumActive(NVNwindow* window, int count) {
            const int n = fg::ActiveTextures(nullptr, window, count);
            if (n != count && !fromMain)
                if (const auto set = reinterpret_cast<PFNWINDOWSETNUMACTIVE>(MainProc("nvnWindowSetNumActiveTextures"))) {
                    fromMain = true; set(window, n); fromMain = false; return;
                }
            realWindowSetNumActive(window, n);
        }

        // Reference 32.13
        PFNNVNGENERICFUNCPTRPROC WindowHook(const char* name, PFNNVNGENERICFUNCPTRPROC real) {
            #define XC2FSR_WINDOW_HOOK(str, var, type, hook) \
                if (!strcmp(name, str)) { var = reinterpret_cast<type>(real); return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(hook); }
            XC2FSR_WINDOW_HOOK("nvnWindowInitialize", realWindowInitialize, PFNNVNWINDOWINITIALIZEPROC, HookWindowInitialize)
            XC2FSR_WINDOW_HOOK("nvnWindowFinalize", realWindowFinalize, PFNNVNWINDOWFINALIZEPROC, HookWindowFinalize)
            XC2FSR_WINDOW_HOOK("nvnWindowAcquireTexture", realWindowAcquire, PFNNVNWINDOWACQUIRETEXTUREPROC, HookWindowAcquire)
            XC2FSR_WINDOW_HOOK("nvnQueueAcquireTexture", realQueueAcquire, PFNNVNQUEUEACQUIRETEXTUREPROC, HookQueueAcquire)
            XC2FSR_WINDOW_HOOK("nvnWindowBuilderSetNumActiveTextures", realBuilderSetNumActive, PFNWINDOWBUILDERSETNUMACTIVE, HookBuilderSetNumActive)
            XC2FSR_WINDOW_HOOK("nvnWindowSetNumActiveTextures", realWindowSetNumActive, PFNWINDOWSETNUMACTIVE, HookWindowSetNumActive)
            XC2FSR_WINDOW_HOOK("nvnWindowSetPresentInterval", realSetInterval, PFNSETINTERVAL, HookSetInterval)
            XC2FSR_WINDOW_HOOK("nvnWindowGetPresentInterval", realGetInterval, PFNGETINTERVAL, HookGetInterval)
            #undef XC2FSR_WINDOW_HOOK
            return nullptr;
        }

        // Reference 32.14
        constexpr int PRESENT_SYNCS = 4;
        NVNsync presentSync[PRESENT_SYNCS];
        bool presentSyncReady = false;
        std::atomic<uint32_t> fencedPresent{0};   // Reference 32.15

        // Reference 32.16
        PFNNVNQUEUEPRESENTTEXTUREPROC saltyPresent = nullptr;
        bool saltyChecked = false;
        void FindWrapper(uintptr_t lr) {
            saltyChecked = true;
            const uintptr_t main = game::Main();
            if (lr >= main && lr < main + 0x8B4180) { XLOG("present: called by the game directly (no wrapper above ours)\n"); return; }
            for (uintptr_t p = (lr & ~(uintptr_t)3) - 4, end = lr - 0x800; p > end; p -= 4) {
                const uint32_t insn = *reinterpret_cast<const uint32_t*>(p);
                if ((insn & 0xFFC07FFFu) == 0xA9807BFDu) {   // Reference 32.17
                    saltyPresent = reinterpret_cast<PFNNVNQUEUEPRESENTTEXTUREPROC>(p);
                    XLOG("present: wrapper above ours at %p (called from %p): generated images reported to it\n", (void*)p, (void*)lr);
                    return;
                }
            }
            XLOG("present: caller %p, no function start found: generated images not reported\n", (void*)lr);
        }
        void HookPresentTexture(NVNqueue* queue, NVNwindow* window, int index) {
            if (game::LogoOnly()) { menu::OnPresent(queue, window, index); realPresentTexture(queue, window, index); return; }   // Reference 32.31
            if (index < 0 && fg::IsPaceQueue(queue)) return;   // Reference 32.18
            if (!saltyChecked) FindWrapper(reinterpret_cast<uintptr_t>(__builtin_return_address(0)));
            const uint32_t n = presents + 1;
            presents = n;
            XDBG(DebugPresentGap(n); CheckQueueError(queue, n);)   // Reference 32.19
            menu::OnPresent(queue, window, index);
            fsr::OnPresentWindow(window);
            fps::OnPresent(window);   // Reference 32.20
            // Reference 32.21
            XDBG(if (OrderLogging()) XLOG("order: present %u (queue %p) begins: frame generation, then the real present\n", n, queue);)
            // Reference 32.22
            if (!fg::Present(queue, window, index, realPresentTexture)) { realPresentTexture(queue, window, index); fps::AfterPresent(window); }   // Reference 32.36
            if (!presentSyncReady && ProcsReady() && device) {
                presentSyncReady = true;
                for (NVNsync& sy : presentSync) presentSyncReady = presentSyncReady && nvn.SyncInitialize(&sy, device);
            }
            if (presentSyncReady) {
                nvn.QueueFenceSync(queue, &presentSync[n % PRESENT_SYNCS], NVN_SYNC_CONDITION_ALL_GPU_COMMANDS_COMPLETE, 0);
                fencedPresent.store(n, std::memory_order_release);
            }
        }

        // Reference 32.34
        PFNNVNSAMPLERBUILDERSETMAXANISOTROPYPROC realSetMaxAnisotropy = nullptr;
        PFNNVNSAMPLERBUILDERGETMINMAGFILTERPROC realGetMinMagFilter = nullptr;
        int anisoForced = -1;
        uint32_t anisoGame[17] = {};
        uint32_t anisoApplied = 0;
        void HookSetMaxAnisotropy(NVNsamplerBuilder* builder, float value) {
            if (anisoForced < 0) anisoForced = fsr::Settings().anisotropy;   // Reference 32.35
            NVNminFilter minFilter = NVN_MIN_FILTER_NEAREST;
            NVNmagFilter magFilter = NVN_MAG_FILTER_NEAREST;
            if (realGetMinMagFilter) realGetMinMagFilter(builder, &minFilter, &magFilter);
            const bool mipLinear = magFilter == NVN_MAG_FILTER_LINEAR && (minFilter == NVN_MIN_FILTER_LINEAR_MIPMAP_LINEAR || minFilter == NVN_MIN_FILTER_LINEAR_MIPMAP_NEAREST);
            XDBG(const float asked = value;)
            if (mipLinear) {
                const int g = value < 1.0f ? 1 : value > 16.0f ? 16 : (int)value;
                anisoGame[g]++;
                if (anisoForced > 0) { value = (float)(1 << anisoForced); anisoApplied++; }
            }
            XDBG(static int logged = 0; if (logged < 48) { logged++; XLOG("sampler: max anisotropy %.0f asked, min %d mag %d -> %.0f\n", (double)asked, (int)minFilter, (int)magFilter, (double)value); })
            realSetMaxAnisotropy(builder, value);
        }

        PFNNVNGENERICFUNCPTRPROC SamplerHook(const NVNdevice* dev, const char* name, PFNNVNGENERICFUNCPTRPROC real) {
            if (strcmp(name, "nvnSamplerBuilderSetMaxAnisotropy")) return nullptr;
            realSetMaxAnisotropy = reinterpret_cast<PFNNVNSAMPLERBUILDERSETMAXANISOTROPYPROC>(real);
            if (!realGetMinMagFilter && realGetProcAddress)
                realGetMinMagFilter = reinterpret_cast<PFNNVNSAMPLERBUILDERGETMINMAGFILTERPROC>(realGetProcAddress(dev, "nvnSamplerBuilderGetMinMagFilter"));
            return realGetMinMagFilter ? reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookSetMaxAnisotropy) : real;
        }

        PFNNVNGENERICFUNCPTRPROC LogoHook(const char* name, PFNNVNGENERICFUNCPTRPROC real) {   // Reference 32.33
            if (!strcmp(name, "nvnWindowBuilderSetTextures")) {
                realWindowSetTextures = reinterpret_cast<PFNNVNWINDOWBUILDERSETTEXTURESPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookWindowSetTextures);
            }
            if (!strcmp(name, "nvnQueuePresentTexture")) {
                realPresentTexture = reinterpret_cast<PFNNVNQUEUEPRESENTTEXTUREPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookPresentTexture);
            }
            return real;
        }

        PFNNVNGENERICFUNCPTRPROC HookGetProcAddress(const NVNdevice* dev, const char* name) {
            PFNNVNGENERICFUNCPTRPROC real = realGetProcAddress(dev, name);
            if (!real || !name) return real;
            if (!strcmp(name, "nvnDeviceInitialize")) {
                realDeviceInitialize = reinterpret_cast<PFNNVNDEVICEINITIALIZEPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookDeviceInitialize);
            }
            if (!strcmp(name, "nvnDeviceGetProcAddress")) {
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookGetProcAddress);
            }
            if (game::LogoOnly()) return LogoHook(name, real);   // Reference 32.32
            if (!strcmp(name, "nvnCommandBufferSetTexturePool")) {
                realSetTexturePool = reinterpret_cast<PFNNVNCOMMANDBUFFERSETTEXTUREPOOLPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookSetTexturePool);
            }
            if (!strcmp(name, "nvnCommandBufferSetSamplerPool")) {
                realSetSamplerPool = reinterpret_cast<PFNNVNCOMMANDBUFFERSETSAMPLERPOOLPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookSetSamplerPool);
            }
            if (!strcmp(name, "nvnWindowBuilderSetTextures")) {
                realWindowSetTextures = reinterpret_cast<PFNNVNWINDOWBUILDERSETTEXTURESPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookWindowSetTextures);
            }
            if (!strcmp(name, "nvnCommandBufferCopyTextureToTexture")) {
                realCopyTexture = reinterpret_cast<PFNNVNCOMMANDBUFFERCOPYTEXTURETOTEXTUREPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookCopyTexture);
            }
            if (!strcmp(name, "nvnCommandBufferSetRenderTargets")) {
                realSetRenderTargets = reinterpret_cast<PFNNVNCOMMANDBUFFERSETRENDERTARGETSPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookSetRenderTargets);
            }
            if (!strcmp(name, "nvnQueuePresentTexture")) {
                realPresentTexture = reinterpret_cast<PFNNVNQUEUEPRESENTTEXTUREPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookPresentTexture);
            }
            if (PFNNVNGENERICFUNCPTRPROC w = WindowHook(name, real)) return w;
            if (PFNNVNGENERICFUNCPTRPROC a = SamplerHook(dev, name, real)) return a;
            XDBG(if (PFNNVNGENERICFUNCPTRPROC d = DebugProcHook(name, real)) return d;)
            return drawhook::Wrap(name, real);   // Reference 32.23
        }
    }

    HOOK_DEFINE_TRAMPOLINE(BootstrapLoader) {
        static PFNNVNGENERICFUNCPTRPROC Callback(const char* name) {
            PFNNVNGENERICFUNCPTRPROC real = Orig(name);
            if (real && name && !strcmp(name, "nvnDeviceGetProcAddress")) {
                realGetProcAddress = reinterpret_cast<PFNNVNDEVICEGETPROCADDRESSPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookGetProcAddress);
            }
            if (real && name && !strcmp(name, "nvnDeviceInitialize")) {
                realDeviceInitialize = reinterpret_cast<PFNNVNDEVICEINITIALIZEPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookDeviceInitialize);
            }
            if (game::LogoOnly()) return real && name ? LogoHook(name, real) : real;
            // Reference 32.24
            if (real && name && !strcmp(name, "nvnWindowBuilderSetTextures")) {
                realWindowSetTextures = reinterpret_cast<PFNNVNWINDOWBUILDERSETTEXTURESPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookWindowSetTextures);
            }
            if (real && name && !strcmp(name, "nvnCommandBufferCopyTextureToTexture")) {
                realCopyTexture = reinterpret_cast<PFNNVNCOMMANDBUFFERCOPYTEXTURETOTEXTUREPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookCopyTexture);
            }
            if (real && name && !strcmp(name, "nvnCommandBufferSetRenderTargets")) {
                realSetRenderTargets = reinterpret_cast<PFNNVNCOMMANDBUFFERSETRENDERTARGETSPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookSetRenderTargets);
            }
            if (real && name && !strcmp(name, "nvnQueuePresentTexture")) {
                realPresentTexture = reinterpret_cast<PFNNVNQUEUEPRESENTTEXTUREPROC>(real);
                return reinterpret_cast<PFNNVNGENERICFUNCPTRPROC>(HookPresentTexture);
            }
            if (real && name) if (PFNNVNGENERICFUNCPTRPROC w = WindowHook(name, real)) return w;
            if (real && name) if (PFNNVNGENERICFUNCPTRPROC a = SamplerHook(device, name, real)) return a;
            return real && name ? drawhook::Wrap(name, real) : real;
        }
    };

#ifdef XC2FSR_DEBUG
#include "debug/nvnhook_debug_api.inc"
#endif
    uintptr_t FindSymbol(const char* name) {
        using exl::util::ModuleIndex;
        for (int i = static_cast<int>(ModuleIndex::Start); i < static_cast<int>(ModuleIndex::End); i++) {
            const auto index = static_cast<ModuleIndex>(i);
            if (index == ModuleIndex::Main || index == exl::util::mem_layout::s_SelfModuleIdx) continue;
            if (!exl::util::HasModule(index)) continue;
            const Elf_Sym* sym = exl::reloc::GetSymbol(index, name);
            if (sym && sym->st_value) return exl::util::GetModuleInfo(index).m_Total.m_Start + sym->st_value;
        }
        return 0;
    }

    void ReportShown(NVNqueue* queue, NVNwindow* window) {
        if (saltyPresent) saltyPresent(queue, window, -1);   // Reference 32.25
    }

    void Install() {
        const uintptr_t loader = FindSymbol("nvnBootstrapLoader");
        if (!loader) { XLOG("nvnBootstrapLoader not found\n"); return; }
        BootstrapLoader::InstallAtPtr(loader);
        XLOG("nvnBootstrapLoader hooked at %lx\n", (unsigned long)loader);
    }

    NVNdevice* Device() { return device; }

    int GameAnisotropy() {
        int best = 0;
        for (int i = 1; i <= 16; i++) if (anisoGame[i] > anisoGame[best]) best = i;
        return best;
    }
    int AnisotropyApplied() { return (int)anisoApplied; }

    bool ProcsReady() {
        LoadProcs();
        return procsReady;
    }

    bool GamePools(NVNcommandBuffer* cmd, const NVNtexturePool** textures, const NVNsamplerPool** samplers) {
        CmdPools* e = Entry(cmd, false);
        *textures = e && e->textures ? e->textures : lastTextures;   // Reference 32.26
        *samplers = e && e->samplers ? e->samplers : lastSamplers;
        return *textures && *samplers;
    }


    uint32_t PresentCount() { return presents; }
    void MarkFsr([[maybe_unused]] NVNcommandBuffer* cmd) { XDBG(if (RecState* r = Rec(cmd)) r->fsr = true;) }   // Reference 32.27

    bool FramesDoneSince(uint32_t mark) {
        // Reference 32.28
        const uint32_t f = fencedPresent.load(std::memory_order_acquire);
        if (!presentSyncReady || f < mark + 3) return false;
        const uint32_t oldest = f - PRESENT_SYNCS + 1, need = mark + 2 > oldest ? mark + 2 : oldest;   // Reference 32.29
        return nvn.SyncWait(&presentSync[need % PRESENT_SYNCS], 0) != NVN_SYNC_WAIT_RESULT_TIMEOUT_EXPIRED;
    }
}
