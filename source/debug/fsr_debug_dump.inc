// Reference 73.1
        namespace dump {
            struct Header {
                uint32_t magic, version, index, reset;
                int32_t renderW, renderH, upW, upH, cropX, cropY, cropW, cropH;
                uint32_t fmt[3], bpp[3], ofs[3], bytes[3];
                float jitter[2], prevJitter[2], gameJitter[4], mvScale[2], nearZ, farZ, fovY, tanHalfFov, dt, frameIndex, phases;
                uint32_t frame, mode, flags;
                float sharpness;
            };
            NVNmemoryPool pool;
            uint8_t* cpu = nullptr;
            NVNbufferAddress gpu = 0;
            size_t cap = 0, stampOfs = 0;
            int state = 0, left = 0, index = 0;
            bool failed = false;
            uint32_t checkAt = 0;
            Header head{};
            uint8_t chunk[0x10000];

            int Bpp(int f) {
                switch (f) {
                    case NVN_FORMAT_R11G11B10F: case NVN_FORMAT_RG16F: case NVN_FORMAT_RG16: case NVN_FORMAT_RG16SN: case NVN_FORMAT_R32F:
                    case NVN_FORMAT_RGBA8: case NVN_FORMAT_DEPTH24_STENCIL8: case NVN_FORMAT_DEPTH32F: case NVN_FORMAT_DEPTH24: case NVN_FORMAT_RGB10A2: return 4;
                    case NVN_FORMAT_RGBA16F: case NVN_FORMAT_RG32F: case NVN_FORMAT_DEPTH32F_STENCIL8: case NVN_FORMAT_RGBA16: return 8;
                    case NVN_FORMAT_R16F: case NVN_FORMAT_DEPTH16: case NVN_FORMAT_RG8: return 2;
                    default: return 0;
                }
            }

            bool Triggered() {
                nn::fs::FileHandle h;
                if (R_FAILED(nn::fs::OpenFile(&h, xlog::SdFile("/dump_now"), nn::fs::OpenMode_Read))) return false;
                nn::fs::CloseFile(h);
                nn::fs::DeleteFile(xlog::SdFile("/dump_now"));
                return true;
            }

            bool Ready(size_t need) {
                if (cpu) return need <= cap;
                if (failed) return false;
                cap = (need + 0xFFFF) & ~(size_t)0xFFFF;
                void* mem = GpuMemory(cap);
                if (!mem || !InitPool(&pool, NVN_MEMORY_POOL_FLAGS_CPU_UNCACHED | NVN_MEMORY_POOL_FLAGS_GPU_CACHED, mem, cap)) {
                    failed = true;
                    XLOG("fsr dump: no memory for 0x%lx bytes\n", (unsigned long)cap);
                    return false;
                }
                cpu = (uint8_t*)nvn.MemoryPoolMap(&pool);
                gpu = nvn.MemoryPoolGetBufferAddress(&pool);
                if (!cpu) { failed = true; return false; }
                return true;
            }

            void Write() {
                volatile NVNcounterData* st = reinterpret_cast<volatile NVNcounterData*>(cpu + stampOfs);
                uint64_t waited = 0;
                while (st->timestamp == 0 && waited < 3000) { svcSleepThread(1'000'000ll); waited++; }
                if (st->timestamp == 0) { XLOG("fsr dump: frame %d not finished by the GPU after 3 s, stopped\n", head.index); left = 0; return; }
                char path[96];
                nnlibc::Snprintf(path, sizeof(path), "%s/dump/fsrin_%03d.bin", xlog::SdDir(), head.index);
                nn::fs::CreateDirectory(xlog::SdFile("/dump"));
                nn::fs::DeleteFile(path);
                const size_t data = head.ofs[2] + head.bytes[2];
                nn::fs::FileHandle fh;
                if (R_FAILED(nn::fs::CreateFile(path, (s64)(sizeof(Header) + data))) || R_FAILED(nn::fs::OpenFile(&fh, path, nn::fs::OpenMode_Write))) {
                    XLOG("fsr dump: %s not written\n", path);
                    left = 0;
                    return;
                }
                nn::fs::WriteFile(fh, 0, &head, sizeof(Header), nn::fs::WriteOption::CreateOption(0));
                for (size_t at = 0; at < data; at += sizeof(chunk)) {
                    const size_t n = data - at < sizeof(chunk) ? data - at : sizeof(chunk);
                    memcpy(chunk, cpu + at, n);
                    nn::fs::WriteFile(fh, (s64)(sizeof(Header) + at), chunk, n, nn::fs::WriteOption::CreateOption(at + n >= data ? nn::fs::WriteOptionFlag_Flush : 0));
                }
                nn::fs::CloseFile(fh);
                XLOG("fsr dump: %s (GPU wait %lu ms)\n", path, (unsigned long)waited);
            }
        }

        void DumpInputs(NVNcommandBuffer* cmd, const NVNtexture* color, const NVNtexture* depth, const NVNtexture* mv, const FsrConstants& c,
                        bool reset, float nearZ, float farZ, float fovY, const void* view) {
            using namespace dump;
            if (cfg.dumpFrames <= 0) return;
            if (state == 0) {
                if (s->frames < checkAt) return;
                checkAt = s->frames + 30;
                if (!Triggered()) return;
                left = cfg.dumpFrames; index = 0; state = 1;
                XLOG("fsr dump: %d frames from frame %u\n", left, s->frames);
            }
            if (state == 2) { Write(); state = 1; }
            if (left <= 0) { state = 0; XLOG("fsr dump: done (%d frames)\n", index); return; }
            const int rw = c.iRenderSize[0], rh = c.iRenderSize[1];
            int cw = cfg.dumpW > 0 ? cfg.dumpW : rw, ch = cfg.dumpH > 0 ? cfg.dumpH : rh;
            if (cw > rw) cw = rw;
            if (ch > rh) ch = rh;
            int cx = cfg.dumpX >= 0 ? cfg.dumpX : (rw - cw) / 2, cy = cfg.dumpY >= 0 ? cfg.dumpY : (rh - ch) / 2;
            if (cx + cw > rw) cx = rw - cw;
            if (cy + ch > rh) cy = rh - ch;
            const NVNtexture* tex[3] = {color, depth, mv};
            Header& h = head;
            h = {};
            size_t at = 0;
            for (int i = 0; i < 3; i++) {
                h.fmt[i] = (uint32_t)nvn.TextureGetFormat(tex[i]);
                h.bpp[i] = (uint32_t)Bpp((int)h.fmt[i]);
                h.ofs[i] = (uint32_t)at;
                h.bytes[i] = (i == 1 && !cfg.dumpDepth) ? 0u : h.bpp[i] * (uint32_t)cw * (uint32_t)ch;
                at = (at + h.bytes[i] + 255) & ~(size_t)255;
            }
            stampOfs = at;
            if (!h.bpp[0] || !h.bpp[2] || (cfg.dumpDepth && !h.bpp[1])) {
                XLOG("fsr dump: unknown format %u %u %u, stopped\n", h.fmt[0], h.fmt[1], h.fmt[2]);
                state = 0; left = 0; return;
            }
            if (!Ready(at + 256)) { state = 0; left = 0; return; }
            h.magic = 0x44525346u; h.version = 1; h.index = (uint32_t)index; h.reset = reset ? 1u : 0u;
            h.renderW = rw; h.renderH = rh; h.upW = c.iUpscaleSize[0]; h.upH = c.iUpscaleSize[1];
            h.cropX = cx; h.cropY = cy; h.cropW = cw; h.cropH = ch;
            memcpy(h.jitter, c.fJitter, 8); memcpy(h.prevJitter, c.fPreviousFrameJitter, 8); memcpy(h.mvScale, c.fMotionVectorScale, 8);
            if (view) memcpy(h.gameJitter, (const uint8_t*)view + game::View_Jitter, 16);
            h.nearZ = nearZ; h.farZ = farZ; h.fovY = fovY; h.tanHalfFov = c.fTanHalfFOV; h.dt = c.fDeltaTime; h.frameIndex = c.fFrameIndex;
            h.phases = c.fJitterSequenceLength; h.frame = s->frames; h.mode = (uint32_t)cfg.mode;
            h.flags = (cfg.fsrSharpening ? 1u : 0u) | (cfg.historyBilinear ? 2u : 0u) | (cfg.lumaInstability ? 4u : 0u) | (cfg.thinFeatureLocks ? 8u : 0u) |
                      (cfg.shadingChange ? 16u : 0u) | (g_drawSkippedNow ? 32u : 0u);
            h.sharpness = cfg.fsrSharpness;
            NVNcounterData* st = reinterpret_cast<NVNcounterData*>(cpu + stampOfs);
            st->counter = 0; st->timestamp = 0;
            nvn.CommandBufferBarrier(cmd, NVN_BARRIER_ORDER_PRIMITIVES_BIT | NVN_BARRIER_ORDER_FRAGMENTS_BIT | NVN_BARRIER_INVALIDATE_TEXTURE_BIT);
            NVNcopyRegion region{cx, cy, 0, cw, ch, 1};
            for (int i = 0; i < 3; i++)
                if (h.bytes[i]) nvn.CommandBufferCopyTextureToBuffer(cmd, tex[i], nullptr, &region, gpu + h.ofs[i], 0);
            nvn.CommandBufferBarrier(cmd, NVN_BARRIER_ORDER_PRIMITIVES_BIT | NVN_BARRIER_ORDER_FRAGMENTS_BIT | NVN_BARRIER_INVALIDATE_TEXTURE_BIT);
            nvn.CommandBufferReportCounter(cmd, NVN_COUNTER_TYPE_TIMESTAMP, gpu + stampOfs);
            index++; left--; state = 2;
        }
