#pragma once
// Reference 23.1
#define XC2FSR_SD_DIR "sd:/atmosphere/contents/0100E95004038000/xc2fsr"
#include <cstddef>
#include "debug.hpp"
namespace xlog {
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
namespace xlog { inline void Discard(const char*, ...) __attribute__((format(printf, 1, 2))); inline void Discard(const char*, ...) {} }
#define XLOG(...) do { if (false) xlog::Discard(__VA_ARGS__); } while (0)
#endif
