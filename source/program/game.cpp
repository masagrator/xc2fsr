#include "game.hpp"
#include "lib.hpp"
#include "build_check.hpp"

namespace game {
    uintptr_t Main() { return exl::util::modules::GetTargetStart(); }

    namespace {
        template<typename R, typename... A> R Call(uintptr_t offset, A... args) {
            return reinterpret_cast<R (*)(A...)>(Main() + offset)(args...);
        }
    }

    void* DrManInstance() { return Call<void*>(DrMan_Get); }
    uint32_t CurrentEventId() { const void* e = At<void*>(GameEvent_Instance); return e ? Field<uint32_t>(e, GameEvent_CurrentId) : 0; }
    int EventCategory(uint32_t id) { return id ? (int)(Call<uint32_t>(DataEvent_GetEventType, id) & 0xFF) : 0; }

    NVNcommandBuffer* CurrentCommandBuffer() {
        void* ctx = At<void*>(GrlibContextPtr);
        if (!ctx) return nullptr;
        return Field<NVNcommandBuffer*>(ctx, GrlibCtx_CommandBuffer);
    }

    const NVNtexture* TextureOf(const void* pixlRenderTarget) {
        if (!pixlRenderTarget) return nullptr;
        const void* buffer = Field<const void*>(pixlRenderTarget, PixlRT_TexBuff);
        if (!buffer) return nullptr;
        return Field<const NVNtexture*>(buffer, TexBuff_Texture);
    }

    void* PixlMan(const TMAA* t) { return Field<void*>(t->drMan, DrMan_PixlMan); }
    void* GetPixlObj(void* pixlMan, int index) { return Call<void*>(PixlMan_GetPixlObj, pixlMan, index); }
    void* GetDeactivePixlObj(void* pixlMan, int index) { return Call<void*>(PixlMan_GetDeactivePixlObj, pixlMan, index); }
    void* GetDepthObj(void* pixlMan) { return Call<void*>(PixlMan_GetDepthObj, pixlMan); }
    void* GetResponsiveAAMask(void* pixlMan) { return Call<void*>(PixlMan_GetResponsiveAAMask, pixlMan); }

    const NVNtexture* DepthTexture(void* pixlMan) {
        void* depth = GetDepthObj(pixlMan);
        if (!depth) return nullptr;
        const void* buffer = Field<const void*>(depth, DepthObj_TexBuff);
        if (!buffer) return nullptr;
        return Field<const NVNtexture*>(buffer, TexBuff_Texture);
    }

    namespace {
        Mode mode = Mode::Off;
        uint32_t CodeAt(uintptr_t offset) { return *reinterpret_cast<const volatile uint32_t*>(Main() + offset); }
        template<size_t N> bool Matches(const CodeWords (&list)[N]) {
            for (const CodeWords& c : list)
                for (int i = 0; i < (int)(sizeof(c.w) / sizeof(c.w[0])); i++) if (CodeAt(c.at + 4 * i) != c.w[i]) return false;
            return true;
        }
        bool FpsLockerPatched() {   // Reference 19.1
            for (const CodeRun& r : kFpsLockerSites)
                for (int i = 0; i < r.count; i++) if (CodeAt(r.at + 4 * i) != r.w[i]) return true;
            return false;
        }
    }

    Mode DetectMode() {   // Reference 19.2
        mode = Matches(kCheckAll) ? Mode::Full : FpsLockerPatched() && Matches(kCheckLogo) ? Mode::LogoOnly : Mode::Off;
        return mode;
    }
    Mode CurrentMode() { return mode; }

    const void* View(const TMAA* t) {
        const void* holder = Field<const void*>(t->drMan, DrMan_ViewObj);
        if (!holder) return nullptr;
        return Field<const void*>(holder, 0x10);
    }
}
