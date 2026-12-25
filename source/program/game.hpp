#pragma once
// Reference 20.1
#include <cstdint>
#include <cstddef>
#include "nvn/nvn.h"

namespace game {

    // Reference 20.2
    constexpr uintptr_t TMAA_Render         = 0x70A000;
    // Reference 20.3
    constexpr uintptr_t TMAA_RenderTMAA     = 0x70A100;
    constexpr uintptr_t TMAA_RenderSharpness= 0x70AB10;
    // Reference 20.4
    constexpr uintptr_t Grlib_DrawIndexed = 0x6168C0;
    // Reference 20.5
    constexpr uintptr_t Grlib_GetUniformBlockValOfs = 0x60FB10, Grlib_SetF32SetVec4 = 0x60F2F0, Grlib_SetF32SetVec4Array = 0x60F350;
    // Reference 20.6
    constexpr uintptr_t TMAA_RenderTMAA_AfterDraw = 0x70AA5C;
    // Reference 20.7
    constexpr size_t TmaaParm_ColorCopyOut = 369;
    constexpr int TmaaParm_Reg = 20;   // Reference 20.107
    // Reference 20.8
    constexpr uintptr_t PixlMan_GetPixlObj          = 0x6960D0;  // Reference 20.9
    constexpr uintptr_t PixlMan_GetDepthObj         = 0x696110;  // Reference 20.10
    constexpr uintptr_t PixlMan_GetResponsiveAAMask = 0x69B6E0;  // Reference 20.11
    constexpr uintptr_t PixlMan_GetDeactivePixlObj  = 0x6A17F0;  // Reference 20.12
    constexpr uintptr_t PixlMan_ChangeHDRBuff       = 0x6A0650;  // Reference 20.13

    // Reference 20.14
    constexpr uintptr_t ViewWork_Begin_TmaaOnCheck = 0x6F8590;
    // Reference 20.15
    constexpr uintptr_t PostParm_GetTMAASharpness = 0x6B2DB0;

    // Reference 20.16
    constexpr uintptr_t GrlibContextPtr = 0x12D2F08;
    constexpr size_t    GrlibCtx_CommandBuffer = 0x1070;
    // Reference 20.17
    constexpr uintptr_t TmaaParity = 0x12D321C;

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
    constexpr size_t DrMan_ViewObj  = 0x948;  // Reference 20.34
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
    constexpr uintptr_t DrMan_BeginSetup = 0x62FAC0;
    // Reference 20.41
    constexpr uintptr_t DrMan_SizesInit = 0x62E768;
    constexpr size_t DrMan_Sizes = 0x980;
    struct ViewSizes { uint8_t _0[0x18]; int32_t mainW, mainH, finalW, finalH, baseW, baseH, mainPixels; };
    static_assert(offsetof(ViewSizes, mainW) == 0x18 && offsetof(ViewSizes, mainPixels) == 0x30);
    inline ViewSizes* Sizes(void* drMan) { return drMan ? *reinterpret_cast<ViewSizes**>((uint8_t*)drMan + DrMan_Sizes) : nullptr; }

    // Reference 20.42
    constexpr uintptr_t DrCalcGpuCost_Update = 0x6F7970;
    constexpr size_t GpuCost_Enabled = 0x0, GpuCost_MaxX = 16, GpuCost_MaxY = 20, GpuCost_MinX = 24, GpuCost_MinY = 28,
                     GpuCost_ScaleX = 32, GpuCost_ScaleY = 36, GpuCost_Level = 52;
    // Reference 20.43
    constexpr uintptr_t DrMan_Get = 0x62E300;
    constexpr size_t DrMan_Docked = 14256;
    constexpr uintptr_t DrMan_SpeedStoreA = 0x62FBCC, DrMan_SpeedStoreB = 0x631A78;   // Reference 20.104
    void* DrManInstance();

    // Reference 20.44
    constexpr uintptr_t Display_Width = 0x612548, Display_Height = 0x61254C;
    // Reference 20.45
    constexpr uintptr_t Viewport_AfterStore = 0x611CF8;
    constexpr size_t Viewport_Ctx_Size = 9808;   // Reference 20.108
    // Reference 20.46
    constexpr uintptr_t Screen_Width = 0x5F0330, Screen_Height = 0x5F0340;
    // Reference 20.48
    constexpr uintptr_t PixlMem_RootWidthCalls[] = {0x6A1E34, 0x6A1EB0}, PixlMem_RootHeightCalls[] = {0x6A1E3C, 0x6A1EB8};   // Reference 20.110
    // Reference 20.51
    constexpr uintptr_t MotionBlur2_Render = 0x707470;
    // Reference 20.106
    constexpr uintptr_t LayerRect_LoadW = 0x7595A0, LayerRect_LoadH = 0x7595B4;
    constexpr uintptr_t LayerGrp_EndLinkInvScale = 0x75EC64;   // Reference 20.121
    constexpr uint32_t LayerGrp_EndLinkInvScale_One = 0x1E204121;
    constexpr uintptr_t GrlibState_SetViewport = 0x612FC0, GrlibState_GetMainRenderTarget = 0x6132C0, GrlibState_EndRegisterTarget = 0x6131E0;   // Reference 20.125
    constexpr uintptr_t GrlibState_Got = 0xB93760;   // Reference 20.126
    constexpr size_t GrlibState_Color0 = 9672, GrlibTarget_ColorRef = 0x88;
    constexpr uintptr_t LayerMesh_WinHeightNdc = 0x753F3C;   // Reference 20.124
    constexpr uint32_t LayerMesh_WinHeightNdc_One = 0x1E2E1000;
    constexpr uintptr_t LayerGsBlur_UvStored = 0x76B5E4;   // Reference 20.127
    constexpr uintptr_t DrPixl_CaptureMainUvSet = 0x6A0E54;   // Reference 20.136
    constexpr uintptr_t LayerGrp_EndLinkChildCall = 0x75EFA4;   // Reference 20.122
    constexpr uintptr_t LayerMesh_WinHeightEnd = 0x754264, LayerMesh_WinGaXEnd = 0x753CEC, LayerMesh_WinGaYEnd = 0x753E98;   // Reference 20.123
    constexpr uint32_t LayerRect_LoadW_Layout = 0xBD45D102, LayerRect_LoadH_Layout = 0xBD45D503;
    // Reference 20.143
    constexpr uintptr_t LayerManager_ScreenWidth = 0x749890, LayerManager_ScreenHeight = 0x7498A0;
    // Reference 20.56
    constexpr uintptr_t Heap_Allocate = 0;
    // Reference 20.57
    constexpr uintptr_t MemManager_GetMemoryInfo = 0x5F6850;
    // Reference 20.58
    constexpr uintptr_t NnMain = 0x5AAE90;
    constexpr uintptr_t WorkRoot_DebugMemSize = 0x9850;   // Reference 20.129
    constexpr uint32_t WorkRoot_DebugMemSize_Small = 0x52A02008;
    // Reference 20.137
    constexpr uintptr_t WorkRoot_GraphicMemSize = 0x9858, Glib_PxlPoolSize = 0x9D1F44;
    constexpr uint32_t WorkRoot_GraphicMemSize_Grown = 0x52A48008, Glib_PxlPoolSize_Grown = 0x19E00000;
    constexpr uintptr_t Grlib_PxlHandle_Got = 0xB93768;   // Reference 20.132
    constexpr uintptr_t Tmaa_SharpnessDrawRet = 0x70B0D4;   // Reference 20.133

    // Reference 20.59
    constexpr uintptr_t PresentInterval = 0xB67FF8, PresentIntervalApplied = 0xB67FFC;
    constexpr uintptr_t TitleMenu_Update = 0x3C3C50;   // Reference 20.100
    // Reference 20.102
    constexpr uintptr_t DevGraph_GetFrameSyncSec = 0, FrameSec = 0;
    // Reference 20.105
    constexpr uintptr_t GameEvent_Instance = 0, GameEvent_CurrentId = 0, DataEvent_GetEventType = 0;
    uint32_t CurrentEventId();
    int EventCategory(uint32_t id);
    // Reference 20.103
    constexpr uintptr_t Framework_BeginFrameTail = 0, Framework_UpdateInfo = 0x78;
    // Reference 20.60
    constexpr uintptr_t NvnBootstrapLoaderSlot = 0xB7FB98;
    // Reference 20.61
    constexpr uintptr_t FrameStep = 0;
    constexpr uintptr_t SpeedObjA = 0, SpeedObjA_Step = 0x78;
    constexpr uintptr_t SpeedObjB = 0xBA1240, SpeedObjB_Step = 0x70;
    constexpr bool NativeVariableStep = true;   // Reference 20.115
    // Reference 20.62
    constexpr uintptr_t EffectSpeedStore = 0;
    // Reference 20.63
    constexpr uintptr_t QteFactor = 0;
    // Reference 20.64
    constexpr uintptr_t MenuWaitStoreA = 0, MenuWaitStoreB = 0;
    // Reference 20.65
    constexpr uintptr_t WindStepMul = 0;
    // Reference 20.66
    constexpr uintptr_t CameraStickRotate = 0;
    // Reference 20.67
    constexpr uintptr_t DrBudgetUse = 0x5BCAE4, DrObject = 0xBB1E50;
    // Reference 20.68
    constexpr uintptr_t DrMeasured = 0x5BCA90;
    // Reference 20.69
    constexpr uintptr_t EventManagerInstance = 0;
    constexpr uintptr_t CsEvent_OnEnter = 0x532D80, CsEvent_OnLeave = 0x532ED0, ScriptEvent_OnEnter = 0x547540, ScriptEvent_OnLeave = 0x5478B0;   // Reference 20.116
    constexpr int CsEvent_Category = 4, ScriptEvent_Category = 2;
    constexpr uintptr_t LayerShd_BeginShader = 0x765B40;   // Reference 20.119
    constexpr uintptr_t RtmSeq_PlayFrameSec = 0x4E84C0;   // Reference 20.117
    constexpr uintptr_t Movie_Open = 0x2B360, Movie_Close = 0x2B460, Movie_IsPlaying = 0x2B530;   // Reference 20.130
    constexpr uintptr_t UiInput_UpdateEvents = 0x578B50;   // Reference 20.134
    // Reference 20.135
    constexpr uintptr_t Cc_StuckCountAdd = 0x429FB4;
    constexpr uintptr_t DrMan_SunTimeEaseMul = 0x62FDA0;   // Reference 20.138
    constexpr uintptr_t DrEnvTime_BlendRateStore = 0x645818;   // Reference 20.139
    constexpr size_t DrMan_FrameSpeed = 14400;
    constexpr uintptr_t EnvColi_ZoneBlendStore = 0x635DB0;   // Reference 20.140
    constexpr uintptr_t EnvColi_WeatherBlendStores[] = {0x635CF0, 0x635D18};   // Reference 20.141
    constexpr int Cc_Dt = 68;
    constexpr size_t RtmSeq_PlaySec = 0xA610;
    // Reference 20.118
    constexpr uintptr_t SeqTitle_OnEnter = 0x54A9B0, SeqTitle_OnLeave = 0x54B090, SeqTitle_PlayEvent = 0x54B180, SeqTitle_OpenTitle = 0x54B690,
                        SeqTitle_SetupEventTheater2 = 0x54C4D0;
    // Reference 20.70
    constexpr uintptr_t EventFrameMan_Got = 0;
    constexpr size_t EventFrameMan_Frame = 344;
    constexpr uintptr_t EventManager_Flags = 24;   // Reference 20.71
    constexpr uintptr_t Main_AlignedAlloc = 0x8B07E0;   // Reference 20.72
    constexpr uintptr_t Main_Malloc = 0x8B06A0;          // Reference 20.73
    constexpr uintptr_t Main_Calloc = 0x8B0710;          // Reference 20.74
    constexpr uintptr_t Main_Realloc = 0x8B0790;         // Reference 20.75
    // Reference 20.76
    constexpr uintptr_t Main_CHeapAllocator = 0x12F7298;
    constexpr uintptr_t MlMem_Handles = 0xBB4F40, MemManager_MaxAllocSize = 0x5F6750, MemManager_TotalSize = 0x5F6BA0;   // Reference 20.128
    // Reference 20.77
    struct GlibPool { const char* name; uintptr_t got; };
    constexpr GlibPool kGlibPools[] = {{"GLIBTOP", 0xB93C08}, {"GLIBCNT", 0xB93928}, {"GLIBDEF", 0xB93940}, {"GLIBPXL", 0xB93768},
                                       {"GLIBVTX", 0xB93930}, {"GLIBUNI", 0xB93938}, {"GLIBMEM", 0xB936E0}, {"GLIBFET", 0xB93B90},
                                       {"GLIBSHD", 0xB938B0}};
    // Reference 20.78
    constexpr uintptr_t ViLayer_Adrp = 0x61ADC4, ViLayer_Load = 0x61ADC8, ViLayer_Store = 0x61ADD0;
    constexpr uint32_t ViLayer_Inst[3] = {0xD2C08708, 0xF280F008, 0xF9280E68};   // Reference 20.109

    // Reference 20.79
    constexpr uintptr_t RenderSyncLimit = 0x5BD160;
    constexpr int RenderSyncLimit_Reg = 1;   // Reference 20.111
    // Reference 20.80
    constexpr uintptr_t WorkCpuSyncPolled = 0;
    constexpr uintptr_t WorkCpuSyncYielded[] = {0x5EB430, 0x5EB530, 0x5EB624};   // Reference 20.142

    // Reference 20.81
    constexpr uintptr_t WorkRoot_SetThreadRender = 0x600B80;
    // Reference 20.82
    constexpr uintptr_t RunSingle_ThreadRenderRead = 0;
    // Reference 20.83
    constexpr uintptr_t RunSingle_BeginUpdateCall = 0;
    // Reference 20.84
    constexpr uintptr_t DrMan_End = 0;
    // Reference 20.85
    constexpr uintptr_t FogMan_CalcTbl_SkipTest = 0, PostMan_Render_VolumeTest = 0;
    // Reference 20.86
    constexpr uintptr_t CloudObjMan_AlphaRender = 0x61EDC0, ParticleManager_Draw = 0;
    // Reference 20.87
    constexpr uintptr_t MenuFade_DispLoading = 0;

    // Reference 20.88
    constexpr uintptr_t WorkCpu_BeginUpdate = 0x5EDCA0;   // Reference 20.89
    constexpr uintptr_t WorkCpu_EndUpdate = 0x5EDD40;     // Reference 20.90
    constexpr uintptr_t WorkCpu_EndRender = 0x5EDDC0;     // Reference 20.91
    constexpr uintptr_t WorkCpu_BeginFrame = 0x5EDBC0;    // Reference 20.92
    constexpr uintptr_t WorkRoot_RenderWork = 0x6014B0;   // Reference 20.93
    constexpr uintptr_t Scn_Draw = 0x5D77F0;              // Reference 20.94
    constexpr uintptr_t DrMan_Apply = 0x631840;           // Reference 20.95
    constexpr uintptr_t DrMan_Render = 0x631F30;          // Reference 20.96
    constexpr uintptr_t LayerManager_Apply = 0x74C000;    // Reference 20.97
    // Reference 20.98
    constexpr uintptr_t DrMan_FinalLoop = 0, DrMan_FinalLoopEnd = 0;
    constexpr size_t DrMan_CallbackCount = 1624, DrMan_Callbacks = 0x5D8;
    // Reference 20.99
    constexpr size_t DrawCallback_Apply = 32, DrawCallback_FinalRender = 72;

    constexpr uintptr_t MainTextSize = 0x8B7F58;   // Reference 20.113
    // Reference 20.114
    struct CodeWord { uintptr_t offset; uint32_t word; };
    constexpr CodeWord kBuildCheck[] = {{0x70AA5C, 0x3945C688}, {0x62E768, 0xF944C268}, {0x6F8590, 0x36000820}, {0x612548, 0x5280A015},
                                        {0x611CF8, 0x6F00E400}, {0x61ADC8, 0xFD477900}, {0x7595A0, 0xBD45B102}, {0x5BD160, 0x1E282020},
                                        {0x75EC64, 0x1E231921}, {0x749894, 0xBD45B100}, {0x7498A4, 0xBD45B500}, {0x5EB430, 0x39400108}, {0x5EB530, 0x08DFFE88}, {0x5EB624, 0x08DFFE68}, {0x753F3C, 0x1E201820}, {0x76B5E0, 0x6D000121}, {0x9850, 0x52A20808}, {0x2B530, 0xF9400C00},
                                        {0x578B80, 0xAA0103F4},
                                        {0x429FB0, 0xB9420268}, {0x429FB4, 0x11000509},
                                        {0x6A0E50, 0x910003E2}, {0x6A0E54, 0x2A1703E1},
                                        {0x9858, 0x320303E8}, {0x9D1F44, 0x15E00000},
                                        {0x62FD9C, 0xBD49E102}, {0x62FDA0, 0x1E220821},
                                        {0x645758, 0xBD784280}, {0x645818, 0xBD001A60},
                                        {0x635D9C, 0x6B18033F}, {0x635DB0, 0xFD004A60},
                                        {0x635CEC, 0xB9518108}, {0x635CF0, 0xB9007E68}, {0x635D14, 0xB9518108}, {0x635D18, 0xB9007E68}};
    bool BuildMatches();
    // Reference 20.112
    constexpr bool Ported(uintptr_t offset) { return offset != 0; }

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
}
