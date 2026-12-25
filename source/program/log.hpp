#pragma once
// Reference 23.1
#include <cstddef>
#include "debug.hpp"
namespace xlog {
    // The mod's SD folder: "sd:/atmosphere/contents/<program id of this process>/xc2fsr" (svcGetInfo ProgramId, so every
    // release of the game finds its own folder; the build's PROGRAM_ID only if the kernel call fails).
    const char* SdDir();
    // "<SdDir()><rel>" (rel starts with '/') into out; returns out
    const char* SdPath(char* out, size_t size, const char* rel);
    // temporary "<SdDir()><rel>" for one call: OpenFile(&h, xlog::SdFile("/x"), ...)
    struct SdFile { char p[96]; explicit SdFile(const char* rel) { SdPath(p, sizeof(p), rel); } operator const char*() const { return p; } };
    // Reference 23.2
    bool MountSd();
    bool SdReady();
#ifdef XC2FSR_DEBUG
    // Reference 23.3
    void Start(bool enabled);
    void Print(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
    // Reference 23.4
    void PrintBlock(const char* text, size_t length);
#endif
}
#ifdef XC2FSR_DEBUG
#define XLOG(...) xlog::Print(__VA_ARGS__)
#else
// Reference 23.5
#define XLOG(...) ((void)0)
#endif
