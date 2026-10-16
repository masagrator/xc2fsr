#pragma once
#include "game.hpp"
#include "debug.hpp"

// Reference 17.1
#ifdef XC2FSR_DEBUG
#define XC2FSR_DEBUG_VALUE(type, name, value) type name = value;
#define XC2FSR_DEBUG_ARRAY(type, name, n) type name[n] = {};
#define XC2FSR_TUNABLE(type, name, value) type name = value;
#else
#define XC2FSR_DEBUG_VALUE(type, name, value) static constexpr type name = value;
#define XC2FSR_DEBUG_ARRAY(type, name, n) static constexpr type name[n] = {};
#define XC2FSR_TUNABLE(type, name, value) static constexpr type name = value;
#endif

namespace fsr {
    enum Mode : int {
        MODE_NO_AA = 0,     // Reference 17.2
        MODE_TMAA = 1,      // Reference 17.3
        MODE_TMAA_SHARP = 2,// Reference 17.4
        MODE_FSR = 3,       // Reference 17.5
#ifdef XC2FSR_DEBUG
        MODE_MV_RAW = 4,    // Reference 17.6
        MODE_MV_DECODED = 5,// Reference 17.7
#endif
        MODE_COUNT
    };

    struct Config {
        int mode = MODE_TMAA_SHARP;   // Reference 17.8
        // Reference 17.9
        XC2FSR_DEBUG_VALUE(float, mvDebugGain, 1.0f)        // Reference 17.10
        // Reference 17.11
        XC2FSR_DEBUG_VALUE(int, probe, 0) XC2FSR_DEBUG_VALUE(int, probeX, -1) XC2FSR_DEBUG_VALUE(int, probeY, -1)
        // Reference 17.12
        XC2FSR_DEBUG_VALUE(int, bloomProbe, 0)
        // Reference 17.13
        XC2FSR_DEBUG_VALUE(int, profile, 0)
        XC2FSR_DEBUG_VALUE(int, gpuTrace, 0)                // Reference 17.14
        XC2FSR_DEBUG_VALUE(int, dumpTmaaShader, 0)          // Reference 17.15
        // Reference 17.16
        XC2FSR_DEBUG_VALUE(int, fogDistance, 1) XC2FSR_DEBUG_VALUE(int, fogVolume, 1) XC2FSR_DEBUG_VALUE(int, clouds, 1) XC2FSR_DEBUG_VALUE(int, effects, 1)
        XC2FSR_DEBUG_VALUE(int, debug1080p, 0)              // Reference 17.17
        XC2FSR_DEBUG_ARRAY(uint32_t, skipSites, 8) XC2FSR_DEBUG_VALUE(int, skipSiteCount, 0)   // Reference 17.18
        XC2FSR_DEBUG_ARRAY(int, cutLogFrame, 8)             // Reference 17.19
        XC2FSR_DEBUG_ARRAY(int, probeFrame, 64)             // Reference 17.20
        XC2FSR_DEBUG_VALUE(int, hdrWatch, 0)                // Reference 17.21
        XC2FSR_DEBUG_VALUE(int, frameProbe, 0)              // Reference 17.22
        XC2FSR_DEBUG_VALUE(int, skipActive, 0)              // Reference 17.23
        XC2FSR_DEBUG_VALUE(uint32_t, dumpSite, 0u)          // Reference 17.24
        // Reference 17.25
        XC2FSR_DEBUG_VALUE(int, fgDebug, 0)
        XC2FSR_DEBUG_VALUE(int, nvnDebug, 0)                // Reference 17.26
        XC2FSR_DEBUG_VALUE(int, fgFinish, 0)                // Reference 17.27
        XC2FSR_DEBUG_VALUE(int, fgP2Test, 0)                // Reference 17.28
        XC2FSR_DEBUG_VALUE(int, fgSkipJob, 0) XC2FSR_DEBUG_VALUE(int, fgRampFrom, 1)   // Reference 17.29
        XC2FSR_DEBUG_VALUE(int, fgMaxJobs, 0)               // Reference 17.30
        XC2FSR_DEBUG_VALUE(int, fgStrips, 0)                // Reference 17.100
        XC2FSR_DEBUG_VALUE(int, fgAlt, 0)                   // Reference 17.101
        XC2FSR_DEBUG_VALUE(int, drToggle, 0)                // Reference 17.31
        XC2FSR_DEBUG_VALUE(int, mergedLi, 1)                // Reference 17.88
        XC2FSR_DEBUG_VALUE(int, respReactive, 0)            // Reference 17.89
        XC2FSR_DEBUG_VALUE(int, showInput, 0)               // Reference 17.90
        XC2FSR_DEBUG_VALUE(int, jitterYFlip, 0)             // Reference 17.91
        XC2FSR_DEBUG_VALUE(int, jitterXDouble, 0)           // Reference 17.92
        XC2FSR_DEBUG_VALUE(int, shadingScale, 0)            // Reference 17.93
        XC2FSR_DEBUG_VALUE(int, fsrSweep, 0)                // Reference 17.98
        XC2FSR_DEBUG_VALUE(int, altShaders, 0)              // Reference 17.99
        XC2FSR_DEBUG_VALUE(int, dumpFrames, 0) XC2FSR_DEBUG_VALUE(int, dumpX, -1) XC2FSR_DEBUG_VALUE(int, dumpY, -1) XC2FSR_DEBUG_VALUE(int, dumpW, 0) XC2FSR_DEBUG_VALUE(int, dumpH, 0) XC2FSR_DEBUG_VALUE(int, dumpDepth, 1)   // Reference 17.94
        XC2FSR_DEBUG_VALUE(int, drawCensus, 0) XC2FSR_DEBUG_VALUE(int, censusFrames, 120) XC2FSR_DEBUG_VALUE(int, censusWrite, 1)   // Reference 17.32
        XC2FSR_DEBUG_VALUE(int, log, 0)                     // Reference 17.33
        XC2FSR_DEBUG_VALUE(int, logFrames, 0)               // Reference 17.34
        XC2FSR_DEBUG_VALUE(int, logEvery, 0)                // Reference 17.35
        // Reference 17.36
        XC2FSR_TUNABLE(int, skipTmaaDraw, 1)   // Reference 17.37
        // Reference 17.38
        int bloomSource = 2;   // Reference 17.39
        XC2FSR_TUNABLE(float, skipBloomWeight, 0.07f) XC2FSR_TUNABLE(float, skipBloomFall, 0.10f) XC2FSR_TUNABLE(float, skipBloomGain, 1.0f)   // Reference 17.40
        int lumaInstability = 1;           // Reference 17.41
        int historyBilinear = 1;           // Reference 17.42
        int thinFeatureLocks = 1;          // Reference 17.43
        XC2FSR_TUNABLE(int, handheldCrop, 1)               // Reference 17.44
        // Reference 17.45
        int output1080p = 1, frameGeneration = 0;
        int fgOffNow = 0;                   // Reference 17.102
        int motionBlur = 1;                 // Reference 17.46
        int anisotropy = 0;                 // Reference 17.96
        int statsOverlay = 0;               // Reference 17.47
        // Reference 17.48
        XC2FSR_TUNABLE(int, fgHudlessDraw, 1)
        XC2FSR_TUNABLE(int, fgResolution, 1)               // Reference 17.49
        int fgMode = 1;                     // Reference 17.50
        // Reference 17.51
        int fgMultiplier = 2;
        // Reference 17.52
        XC2FSR_TUNABLE(int, fgPipeline, 2)
        // Reference 17.53
        XC2FSR_TUNABLE(int, fgReserveMemory, 1)
        // Reference 17.54
        XC2FSR_TUNABLE(int, fgCutsceneFps, 30)
        // Reference 17.55
        int vsyncInterval = 2;              // Reference 17.56
        XC2FSR_TUNABLE(int, cutsceneSerialRender, 2)       // Reference 17.57
        int shadingChange = 2;              // Reference 17.58
        // Reference 17.59
        int fsrSharpening = 2;              // Reference 17.97
        float fsrSharpness = -0.25f;       // Reference 17.60
        float gameSharpness = 1.0f;        // Reference 17.61
        // Reference 17.62
        int dynres = 1, dynresCutscenes = 1;
        int dynresDockedMin = 504, dynresDockedMax = 720, dynresHandheldMin = 378, dynresHandheldMax = 540;
        int dynresCutDockedMin = 504, dynresCutDockedMax = 720, dynresCutHandheldMin = 378, dynresCutHandheldMax = 540;
        int dynresMargin = 20, dynresCutMargin = 10;   // Reference 17.87
    };

    // Reference 17.63
    Config& Settings();
    void ApplyMode(int mode);              // Reference 17.64
    bool SaveConfig();                     // Reference 17.65
    void ResetSettings();                  // Reference 17.66
    int RenderHeight();                    // Reference 17.67
    int RenderWidth();
    bool Docked();
    // Reference 17.68
    struct ProfileSnapshot { bool valid; float totalUs, clearsUs, copyUs; int count; XDBG(const char* names[16];) float us[16]; };
    const ProfileSnapshot& LastProfile();
    const char* Problem();                 // Reference 17.69
    extern const char* const kModeNames[MODE_COUNT];

    // Reference 17.70
    struct FgInputs { bool valid; const NVNtexture *dilatedDepth, *dilatedMv, *reconPrevDepth; int renderW, renderH;
                      float nearZ, farZ, fovY, dtMs; bool reset; };
    bool TakeFgInputs(FgInputs* out);
    // Reference 17.71
    bool LoadShader(uint32_t key, uint8_t* dst, uint32_t bytes, uint32_t crc XDBG(, const char* name, const char* suffix));
    // Reference 17.72
    void LoadBootConfig();
    void BootMemory();                     // Reference 17.73
    void Boot1080p();
    uint32_t CutsceneFrame();              // Reference 17.74
    bool Output1080p();                    // Reference 17.75
    void OnPresentWindow(NVNwindow* window);   // Reference 17.76
    int WindowCropY();                         // Reference 17.77
    bool WindowCropped();                      // Reference 17.78
    void Init();                           // Reference 17.79
    // Reference 17.80
    void OnTmaaDrawn(game::TMAA* self, bool colorCopyOut);

#ifdef XC2FSR_DEBUG
    // Reference 17.81
    struct Diagnostics { uint32_t tmaaCalls, sharpCalls; const char* state; const char* configNote; int targetW, targetH, targetFormat; bool colorCopyOut; float bloomScale; bool bloomScaleSet, bloomFiltered, bloomExact; };
    Diagnostics& Diag();
    // Reference 17.82
    struct GameTiming { bool valid; int mode; float drawUs, sharpUs, sharpFraction, totalUs; };
    const GameTiming& LastGameTiming();
    void LogMemoryNow(const char* when);   // Reference 17.83
    void RequestSharpLog();                // Reference 17.84
    bool UniAllOn();
    void ProbeTargets(NVNcommandBuffer* cmd, int count, const NVNtexture* const* colors);   // Reference 17.85
    void ProbeViewport(int x, int y, int w, int h);
    void ProbeAfterDraw(NVNcommandBuffer* cmd, uintptr_t site, int kind);
    void ProbeFrameEnd();
    void LogGlibPools(const char* why);    // Reference 17.86
#endif
}
