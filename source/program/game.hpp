#pragma once
// Reference 20.1
#include <cstdint>
#include <cstddef>
#include "nvn/nvn.h"

namespace game {

    // Reference 20.2
    constexpr uintptr_t TMAA_Render         = 0x7F611C;
    // Reference 20.3
    constexpr uintptr_t TMAA_RenderTMAA     = 0x7F6214;
    constexpr uintptr_t TMAA_RenderSharpness= 0x7F6C20;
    // Reference 20.4
    constexpr uintptr_t Grlib_DrawIndexed = 0x7047D4;
    // Reference 20.5
    constexpr uintptr_t Grlib_GetUniformBlockValOfs = 0x6FE148, Grlib_SetF32SetVec4 = 0x6FDA14, Grlib_SetF32SetVec4Array = 0x6FDA6C;
    // Reference 20.6
    constexpr uintptr_t TMAA_RenderTMAA_AfterDraw = 0x7F6B7C;
    // Reference 20.7
    constexpr size_t TmaaParm_ColorCopyOut = 365;
    // Reference 20.8
    constexpr uintptr_t PixlMan_GetPixlObj          = 0x7869F8;  // Reference 20.9
    constexpr uintptr_t PixlMan_GetDepthObj         = 0x786A38;  // Reference 20.10
    constexpr uintptr_t PixlMan_GetResponsiveAAMask = 0x78C280;  // Reference 20.11
    constexpr uintptr_t PixlMan_GetDeactivePixlObj  = 0x79147C;  // Reference 20.12
    constexpr uintptr_t PixlMan_ChangeHDRBuff       = 0x790374;  // Reference 20.13

    // Reference 20.14
    constexpr uintptr_t ViewWork_Begin_TmaaOnCheck = 0x7E4580;
    // Reference 20.15
    constexpr uintptr_t PostParm_GetTMAASharpness = 0x7A1A08;

    // Reference 20.16
    constexpr uintptr_t GrlibContextPtr = 0x15E9290;
    constexpr size_t    GrlibCtx_CommandBuffer = 0x1070;
    // Reference 20.17
    constexpr uintptr_t TmaaParity = 0x15E95A4;

    // Reference 20.18
    constexpr int PIXL_VELOCITY   = 3;   // Reference 20.19
    constexpr int PIXL_ETC        = 1;   // Reference 20.20
    constexpr int PIXL_HDR        = 5;   // Reference 20.21
    constexpr int PIXL_BLOOM      = 6;   // Reference 20.22
    constexpr int PIXL_DEPTH_OUT  = 13;  // Reference 20.23
    constexpr int PIXL_COLOR_COPY = 15;  // Reference 20.24
    constexpr int PIXL_VEL_LEN    = 17;  // Reference 20.25

    // Reference 20.26
    struct DrPixlRenderTarget;
    struct TMAA {
        void* drMan;                      // Reference 20.27
        void* pixlMan;                    // Reference 20.28
        uint8_t _10[0x8];
        uint32_t flags;                   // Reference 20.29
        uint32_t _1c;
        DrPixlRenderTarget* hdr[2];       // Reference 20.30
        DrPixlRenderTarget* bloom[2];     // Reference 20.31
    };
    static_assert(offsetof(TMAA, hdr) == 0x20 && offsetof(TMAA, bloom) == 0x30);

    // Reference 20.32
    constexpr size_t DrMan_PixlMan  = 0x78;   // Reference 20.33
    constexpr size_t DrMan_ViewObj  = 0x580;  // Reference 20.34
    constexpr size_t View_Jitter    = 0xAC0;  // Reference 20.35
    constexpr size_t View_Near      = 0x4C8;
    constexpr size_t View_Far       = 0x4CC;
    constexpr size_t View_Projection = 384;   // Reference 20.36
    // Reference 20.37
    constexpr size_t PixlRT_TexBuff = 0x70;
    constexpr size_t TexBuff_Texture = 0x18;
    // Reference 20.38
    constexpr size_t PixlRT_Width = 0xBC, PixlRT_Height = 0xC0;
    // Reference 20.39
    constexpr size_t DepthObj_TexBuff = 0x128;

    // Reference 20.40
    constexpr uintptr_t DrMan_BeginSetup = 0x71B7E4;
    // Reference 20.41
    constexpr uintptr_t DrMan_SizesInit = 0x71A55C;
    constexpr size_t DrMan_Sizes = 0x5B8;
    struct ViewSizes { uint8_t _0[0x18]; int32_t mainW, mainH, finalW, finalH, baseW, baseH, mainPixels; };
    static_assert(offsetof(ViewSizes, mainW) == 0x18 && offsetof(ViewSizes, mainPixels) == 0x30);
    constexpr size_t DrMan_MainSizes = 0x440;   // Reference 20.110
    inline ViewSizes* MainSizes(void* drMan) { return drMan ? reinterpret_cast<ViewSizes*>((uint8_t*)drMan + DrMan_MainSizes) : nullptr; }
    inline ViewSizes* Sizes(void* drMan) { return drMan ? *reinterpret_cast<ViewSizes**>((uint8_t*)drMan + DrMan_Sizes) : nullptr; }

    // Reference 20.42
    constexpr uintptr_t DrCalcGpuCost_Update = 0x7E3404;
    constexpr size_t GpuCost_Enabled = 0x0, GpuCost_MaxX = 16, GpuCost_MaxY = 20, GpuCost_MinX = 24, GpuCost_MinY = 28,
                     GpuCost_ScaleX = 32, GpuCost_ScaleY = 36, GpuCost_Level = 52;
    constexpr size_t GpuCost_Bytes = 0x40;
    constexpr uintptr_t PostParm_IsReductionBuffer = 0x7A13EC;   // Reference 20.111
    // Reference 20.43
    constexpr uintptr_t DrMan_Get = 0x71A1B0;
    constexpr size_t DrMan_Docked = 7264;
    constexpr uintptr_t DrMan_SpeedStoreA = 0x71B840, DrMan_SpeedStoreB = 0x71CE80;   // Reference 20.104
    void* DrManInstance();

    // Reference 20.44
    constexpr uintptr_t Display_Width = 0x700640, Display_Height = 0x700644;
    // Reference 20.45
    constexpr uintptr_t Viewport_Width = 0x6FFE28, Viewport_Height = 0x6FFE30;
    // Reference 20.46
    constexpr uintptr_t Screen_Width = 0x6E3FC8, Screen_Height = 0x6E3FD0;
    // Reference 20.47
    constexpr uintptr_t Screen_WidthSlot = 0xB76588, Screen_HeightSlot = 0xB76590;
    // Reference 20.48
    constexpr uintptr_t PixlMem_RootWidthCall = 0x791A34, PixlMem_RootHeightCall = 0x791A3C;
    // Reference 20.49
    constexpr uintptr_t Ptl_SetDrInfo = 0x85AF70;
    constexpr size_t PtlDrInfo_ScreenSize = 0x550;
    // Reference 20.50
    constexpr uintptr_t Effect_MainLoop = 0x84073C;
    // Reference 20.51
    constexpr uintptr_t MotionBlur2_Render = 0x7F1F08;
    // Reference 20.52
    constexpr uintptr_t LayerShd_LoadW = 0x8391F4, LayerShd_CvtW = 0x8391F8, LayerShd_LoadH = 0x839200, LayerShd_CvtH = 0x83920C;
    constexpr uintptr_t PtlOrtho_LoadW = 0x862AC0, PtlOrtho_CvtW = 0x862AC4, PtlOrtho_LoadH = 0x862AD8, PtlOrtho_CvtH = 0x862AE0;
    // Reference 20.53
    constexpr uintptr_t PtlBlur_Step = 0x85C6B4, PtlBlur_AdrpW = 0x85C6BC, PtlBlur_LoadW = 0x85C6C4, PtlBlur_AdrpH = 0x85C6C8,
                        PtlBlur_LoadH = 0x85C6D8, PtlBlur_Center = 0x85C6B8;
    // Reference 20.54
    constexpr uintptr_t PtlBlur_CopyRectA = 0x85C5EC, PtlBlur_CopyRectB = 0x85C664;
    // Reference 20.101
    constexpr uintptr_t PtlQuad_LoadW0 = 0x85A66C, PtlQuad_LoadH0 = 0x85A67C, PtlQuad_LoadW1 = 0x85A68C, PtlQuad_LoadH1 = 0x85A6AC;
    // Reference 20.106
    constexpr uintptr_t LayerRect_LoadX = 0x832DFC, LayerRect_LoadY = 0x832E10, LayerRect_LoadR = 0x832E24, LayerRect_LoadB = 0x832E38;
    // Reference 20.112
    constexpr uintptr_t AdjustScreen_Width = 0x697A94, AdjustScreen_Height = 0x697AB4;
    constexpr uintptr_t UiUtil_ScreenWidth = 0x697CA8, UiUtil_ScreenHeight = 0x697CD4;
    // Reference 20.113
    constexpr uintptr_t LayerMesh_WinGaX = 0x82F194, LayerMesh_WinGaY = 0x82F388;
    constexpr size_t LayerMesh_DispBox = 0x170, LayerMesh_Resource = 0x298, LayerRes_WinData = 0x30, LayerWin_BlockBytes = 0x120, LayerWin_CapUv = 0x90,
                     Layer_ShdManager = 0x58, LayerShd_ScreenW = 0x530, LayerShd_ScreenH = 0x534;
    // Reference 20.55
    constexpr uintptr_t GlibPxl_Size = 0x6F4F74;
    // Reference 20.56
    constexpr uintptr_t Heap_Allocate = 0x6E927C;
    // Reference 20.57
    constexpr uintptr_t MemManager_GetMemoryInfo = 0x6EA540;
    // Reference 20.58
    constexpr uintptr_t NnMain = 0x64179C;

    // Reference 20.59
    constexpr uintptr_t PresentInterval = 0xB75C40, PresentIntervalApplied = 0xB75C44;
    constexpr uintptr_t TitleMenu_Update = 0x48A04C;   // Reference 20.100
    // Reference 20.108
    constexpr uintptr_t Movie_Open = 0x191E54, Movie_OpenSized = 0x192070, Movie_Close = 0x191F64, Movie_IsPlaying = 0x192434;
    // Reference 20.102
    constexpr uintptr_t DevGraph_GetFrameSyncSec = 0x6A36BC, FrameSec = 0xEA538C;
    // Reference 20.105
    constexpr uintptr_t GameEvent_Instance = 0xD6CB90, GameEvent_CurrentId = 6412, DataEvent_GetEventType = 0x24ED5C;
    uint32_t CurrentEventId();
    int EventCategory(uint32_t id);
    // Reference 20.103
    constexpr uintptr_t Framework_BeginFrameTail = 0x183194, Framework_UpdateInfo = 0x78;
    // Reference 20.60
    constexpr uintptr_t NvnBootstrapLoaderSlot = 0xB83030;
    // Reference 20.61
    constexpr uintptr_t FrameStep = 0x7009E4;
    constexpr uintptr_t SpeedObjA = 0xB900D0, SpeedObjA_Step = 0x78;
    constexpr uintptr_t SpeedObjB = 0xC232C8, SpeedObjB_Step = 0x80;
    // Reference 20.62
    constexpr uintptr_t EffectSpeedStore = 0x177950;
    // Reference 20.63
    constexpr uintptr_t QteFactor = 0x1D0C4;
    // Reference 20.64
    constexpr uintptr_t MenuWaitStoreA = 0x46E1D8, MenuWaitStoreB = 0x46E104;
    // ui::UICtrl::update(float dt) (1.0.0 0x6CB204, matched by code; layout unchanged): +0x08 object, +0x10 time, +0x18 length,
    // +0x1C loop (u8), +0x20 loop count, +0x80 speed factor
    constexpr uintptr_t UiCtrl_Update = 0x66C7AC;
    constexpr size_t UiCtrl_Object = 0x08, UiCtrl_Time = 0x10, UiCtrl_Length = 0x18, UiCtrl_Loop = 0x1C, UiCtrl_LoopCount = 0x20, UiCtrl_Speed = 0x80;
    // Reference 20.65
    constexpr uintptr_t WindStepMul = 0x748660;
    // Reference 20.66
    constexpr uintptr_t CameraStickRotate = 0x1D1328;
    // Reference 20.67
    constexpr uintptr_t DrBudgetUse = 0x6AAACC, DrObject = 0xECDEB8;
    // Reference 20.68
    constexpr uintptr_t DrMeasured = 0x6AAA80;
    // Reference 20.69
    constexpr uintptr_t EventManagerInstance = 0xB94CE0;
    // Reference 20.70
    constexpr uintptr_t EventFrameMan_Got = 0xB84690;
    constexpr size_t EventFrameMan_Frame = 344;
    constexpr uintptr_t EventManager_Flags = 24;   // Reference 20.71
    constexpr uintptr_t Main_AlignedAlloc = 0x8AD8F8;   // Reference 20.72
    constexpr uintptr_t Main_Malloc = 0x8AD7AC;          // Reference 20.73
    constexpr uintptr_t Main_Calloc = 0x8AD820;          // Reference 20.74
    constexpr uintptr_t Main_Realloc = 0x8AD898;         // Reference 20.75
    // Reference 20.76
    constexpr uintptr_t Main_CHeapAllocator = 0x15EC5F0;
    // Reference 20.77
    struct GlibPool { const char* name; uintptr_t got; };
    constexpr GlibPool kGlibPools[] = {{"GLIBTOP", 0xB8D970}, {"GLIBCNT", 0xB8D6A0}, {"GLIBDEF", 0xB8D6B8}, {"GLIBPXL", 0xB8D4F8},
                                       {"GLIBVTX", 0xB8D6A8}, {"GLIBUNI", 0xB8D6B0}, {"GLIBMEM", 0xB8D480}, {"GLIBFET", 0xB8D8F8},
                                       {"GLIBSHD", 0xB8D628}};
    // Reference 20.78
    constexpr uintptr_t ViLayer_Size = 0x708CF8, ViLayer_SizeLow = 0x708D00;

    // Reference 20.79
    constexpr uintptr_t RenderSyncLimit = 0x6AB16C;
    // Reference 20.80
    constexpr uintptr_t WorkCpuSyncPolled = 0x6DF448;

    // Reference 20.81
    constexpr uintptr_t WorkRoot_SetThreadRender = 0x6F23F0;
    // Reference 20.82
    constexpr uintptr_t RunSingle_ThreadRenderRead = 0x6F2E84;
    // Reference 20.83
    constexpr uintptr_t RunSingle_BeginUpdateCall = 0x6F2E90;
    // Reference 20.84
    constexpr uintptr_t DrMan_End = 0x71CD6C;
    // Reference 20.85
    constexpr uintptr_t FogMan_CalcTbl_SkipTest = 0x7358FC, PostMan_Render_VolumeTest = 0x78FA54;
    // Reference 20.86
    constexpr uintptr_t CloudObjMan_AlphaRender = 0x70CEBC, ParticleManager_Draw = 0x858994;
    // Reference 20.87
    constexpr uintptr_t MenuFade_DispLoading = 0x407D54;

    // Reference 20.88
    constexpr uintptr_t WorkCpu_BeginUpdate = 0x6E1BA4;   // Reference 20.89
    constexpr uintptr_t WorkCpu_EndUpdate = 0x6E1C40;     // Reference 20.90
    constexpr uintptr_t WorkCpu_EndRender = 0x6E1CDC;     // Reference 20.91
    constexpr uintptr_t WorkCpu_BeginFrame = 0x6E1AC0;    // Reference 20.92
    constexpr uintptr_t WorkRoot_RenderWork = 0x6F2D10;   // Reference 20.93
    constexpr uintptr_t Scn_Draw = 0x6C2C40;              // Reference 20.94
    constexpr uintptr_t DrMan_Apply = 0x71CE58;           // Reference 20.95
    constexpr uintptr_t DrMan_Render = 0x71D38C;          // Reference 20.96
    constexpr uintptr_t LayerManager_Apply = 0x828184;    // Reference 20.97
    // Reference 20.98
    constexpr uintptr_t DrMan_FinalLoop = 0x71DAEC, DrMan_FinalLoopEnd = 0x71DB30;
    constexpr size_t DrMan_CallbackCount = 1624, DrMan_Callbacks = 0x5D8;
    // Reference 20.99
    constexpr size_t DrawCallback_Apply = 32, DrawCallback_FinalRender = 72;

    uintptr_t Main();
    template<typename T = void*> inline T& At(uintptr_t offset) { return *reinterpret_cast<T*>(Main() + offset); }
    template<typename T> inline T Field(const void* base, size_t offset) { return *reinterpret_cast<const T*>(reinterpret_cast<const uint8_t*>(base) + offset); }

    NVNcommandBuffer* CurrentCommandBuffer();
    const NVNtexture* TextureOf(const void* pixlRenderTarget);
    void* PixlMan(const TMAA* t);
    void* GetPixlObj(void* pixlMan, int index);
    void* GetDeactivePixlObj(void* pixlMan, int index);
    void* GetDepthObj(void* pixlMan);
    void* GetResponsiveAAMask(void* pixlMan);
    const NVNtexture* DepthTexture(void* pixlMan);
    const void* View(const TMAA* t);

    enum class Mode { Full, LogoOnly, Off };   // Reference 20.107
    Mode DetectMode();
    Mode CurrentMode();
    inline bool LogoOnly() { return CurrentMode() == Mode::LogoOnly; }
}
