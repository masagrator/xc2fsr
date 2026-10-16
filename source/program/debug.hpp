#pragma once
// Reference 4.1
#ifdef XC2FSR_DEBUG
#define XC2FSR_DEBUG_BUILD 1
#define XDBG(...) __VA_ARGS__
#else
#define XC2FSR_DEBUG_BUILD 0
#define XDBG(...)
#endif
