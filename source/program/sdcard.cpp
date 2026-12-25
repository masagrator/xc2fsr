#include "log.hpp"
#include "lib.hpp"
#include "nn/fs.hpp"
#include "nnlibc.hpp"

// Reference 35.1
namespace xlog {
    namespace { bool mounted = false, mountFailed = false; }

    const char* SdDir() {
        static char dir[64];
        if (!dir[0]) {
            u64 id = 0;
            if (R_FAILED(svcGetInfo(&id, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0)) || !id) id = EXL_PROGRAM_ID;
            nnlibc::Snprintf(dir, sizeof(dir), "sd:/atmosphere/contents/%016lX/xc2fsr", (unsigned long)id);
        }
        return dir;
    }
    const char* SdPath(char* out, size_t size, const char* rel) { nnlibc::Snprintf(out, size, "%s%s", SdDir(), rel); return out; }

    bool MountSd() {
        if (mounted) return true;
        if (mountFailed) return false;
        if (R_FAILED(nn::fs::MountSdCardForDebug("sd"))) { mountFailed = true; return false; }
        nn::fs::CreateDirectory(SdDir());
        mounted = true;
        return true;
    }

    bool SdReady() { return mounted; }
}
