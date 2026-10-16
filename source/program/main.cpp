#include "lib.hpp"
#include "fsr.hpp"
#include "menu.hpp"
#include "boot.hpp"
#include "game.hpp"
#include "nvnhook.hpp"
#include "nnlibc.hpp"
#include "nn/fs.hpp"

namespace nn::fs { void SetResultHandledByApplication(bool handled); }

extern "C" void exl_main(void* x0, void* x1) {
    exl::hook::Initialize();
    const game::Mode mode = game::DetectMode();   // Reference 25.5
    if (mode == game::Mode::Off) return;
    nnlibc::Init();   // Reference 25.1
    if (mode == game::Mode::LogoOnly) {   // Reference 25.6
        boot::Install();
        nvnhook::Install();
        menu::Init();
        return;
    }
    nn::fs::SetResultHandledByApplication(true);   // Reference 25.2
    boot::Install();   // Reference 25.3
    fsr::Init();
    menu::Init();
}

extern "C" NORETURN void exl_exception_entry() {
#ifdef XC2FSR_DEBUG
    EXL_ABORT("Default exception handler called!");
#else
    exl::diag::AbortSilent();   // Reference 25.4
#endif
}
