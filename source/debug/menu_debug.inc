// Reference 54.1
        int DebugPageItems(Item* items, fsr::Config& c) {
            int n = 0;
            items[n++] = {"Distance fog", IT_INT, &c.fogDistance, 0, 1, 1};
            items[n++] = {"Volume fog", IT_INT, &c.fogVolume, 0, 1, 1};
            items[n++] = {"Clouds", IT_INT, &c.clouds, 0, 1, 1};
            items[n++] = {"Particle effects", IT_INT, &c.effects, 0, 1, 1};
            items[n++] = {"Merged luma instability", IT_INT, &c.mergedLi, 0, 1, 1};
            items[n++] = {"Responsive mask -> reactive", IT_INT, &c.respReactive, 0, 1, 1};
            items[n++] = {"Show jittered input (mode 3)", IT_INT, &c.showInput, 0, 1, 1};
            items[n++] = {"Skip TMAA draw (mode 3)", IT_INT, &c.skipTmaaDraw, 0, 1, 1};
            items[n++] = {"FSR jitter Y flipped", IT_INT, &c.jitterYFlip, 0, 1, 1};
            static const char* const kJitX[] = {"x1", "x2", "x-1", "x-2", "none"};
            static const char* const kScale[] = {"1", "2", "4", "8", "16", "32", "64"};
            items[n++] = {"FSR jitter X", IT_CHOICE, &c.jitterXDouble, 0, 4, 1, kJitX};
            items[n++] = {"Shading change scale", IT_CHOICE, &c.shadingScale, 0, 6, 1, kScale};
            items[n++] = {"Back", IT_BACK, nullptr, 0, 0, 0};
            return n;
        }
        // Reference 54.2
        template <class Add> void DebugGpuLines(Add&& line_, char* line, size_t lineSize) {
            const fsr::ProfileSnapshot& p = fsr::LastProfile();
            if (fsr::Settings().mode != fsr::MODE_FSR) line_("GPU profile: FSR not running (mode 3 only)", FG_DIM);
            else if (!p.valid) line_("GPU profile: waiting", FG_DIM);
            else {
                nnlibc::Snprintf(line, lineSize, "FSR GPU time %.2f ms (clears %.2f, out %.2f)", p.totalUs / 1000.0f, p.clearsUs / 1000.0f, p.copyUs / 1000.0f);
                line_(line, FG_OK);
                for (int i = 0; i < p.count; i += 2) {
                    if (i + 1 < p.count) nnlibc::Snprintf(line, lineSize, " %-18.18s %5.2f  %-18.18s %5.2f", p.names[i], p.us[i] / 1000.0f, p.names[i + 1], p.us[i + 1] / 1000.0f);
                    else nnlibc::Snprintf(line, lineSize, " %-18.18s %5.2f", p.names[i], p.us[i] / 1000.0f);
                    line_(line, FG_DIM);
                }
            }
            {   // Reference 54.3
                const fsr::GameTiming& g = fsr::LastGameTiming();
                if (!g.valid) line_("Game TMAA GPU time: measuring", FG_DIM);
                else {
                    nnlibc::Snprintf(line, lineSize, "Game TMAA: draw %.2f, sharpen %.2f ms", g.drawUs / 1000.0f, g.sharpUs / 1000.0f);
                    line_(line, FG_OK);
                    nnlibc::Snprintf(line, lineSize, " render() %.2f ms%s", g.totalUs / 1000.0f, g.mode == fsr::MODE_FSR ? " (incl. FSR)" : "");
                    line_(line, FG_DIM);
                }
            }
        }
        // Reference 54.4
        template <class Add> void DebugLastLine(Add&& line_, char* line, size_t lineSize, uint32_t frame) {
            {   // Reference 54.5
                static uint32_t lastFrame = 0, tmaa = 0, sharp = 0;
                fsr::Diagnostics& d = fsr::Diag();
                if (frame - lastFrame >= 30) { tmaa = d.tmaaCalls; sharp = d.sharpCalls; d.tmaaCalls = d.sharpCalls = 0; lastFrame = frame; }
                (void)tmaa; (void)sharp;
                nnlibc::Snprintf(line, lineSize, "Last: %s", d.state ? d.state : "TMAA hook not reached yet");
                line_(line, FG_DIM);
            }
        }
