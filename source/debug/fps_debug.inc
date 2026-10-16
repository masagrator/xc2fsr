// Reference 46.1
#ifndef XC2FSR_CUT_TICK_LOG
#define XC2FSR_CUT_TICK_LOG 0   // Reference 46.2
#endif
        // Reference 46.3
        void DebugCutTicks(uint64_t now, uint64_t last, float step) {
            if (XC2FSR_CUT_TICK_LOG && cutscene && fsr::Settings().log) {
                static float prevEv = -1; static uint32_t hist[4] = {}, ticks = 0; static float fracMax = 0;
                const uint8_t* fm = *MainVar<uint8_t*>(game::EventFrameMan_Got);
                const float ev = fm ? *reinterpret_cast<const float*>(fm + game::EventFrameMan_Frame) : 0.0f;
                {   // Reference 46.4
                    static char seq[20][12]; static int ns = 0; static uint32_t firstEv = 0;
                    if (ns == 0) firstEv = (uint32_t)ev;
                    const int d = prevEv >= 0 ? (int)(ev - prevEv + 0.5f) : -1;
                    nnlibc::Snprintf(seq[ns], sizeof(seq[ns]), "%d/%.0f", d, (double)(now - last) / 19200.0);
                    if (++ns == 20) {
                        XLOG("cutscene seq from %u: %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s %s\n", firstEv,
                             seq[0], seq[1], seq[2], seq[3], seq[4], seq[5], seq[6], seq[7], seq[8], seq[9], seq[10], seq[11],
                             seq[12], seq[13], seq[14], seq[15], seq[16], seq[17], seq[18], seq[19]);
                        ns = 0;
                    }
                }
                if (prevEv >= 0) {
                    const float d = ev - prevEv;
                    hist[d < 0.25f ? 0 : d < 1.25f ? 1 : d < 2.25f ? 2 : 3]++;
                    const float fr = ev - (float)(int)ev;
                    if (fr > fracMax) fracMax = fr;
                    if (++ticks == 60) {
                        XLOG("cutscene ticks: event advance 0:%u 1:%u 2:%u more:%u (largest fraction %.3f), step %.4f\n",
                             hist[0], hist[1], hist[2], hist[3], fracMax, step);
                        ticks = 0; hist[0] = hist[1] = hist[2] = hist[3] = 0; fracMax = 0;
                    }
                }
                prevEv = ev;
            }
        }
        uint32_t measuredNs = 0;   // Reference 46.5
        float lastLoad = 0;        // Reference 46.6
        void DebugDrLog(float budget) {
            const fsr::Config& cfg = fsr::Settings();
            if (cfg.log) {   // Reference 46.7
                static uint32_t calls = 0, spikes = 0;
                static double sum = 0, peak = 0;
                const double measured = (double)measuredNs * 1e-9;
                const uint32_t interval = *MainVar<uint32_t>(game::PresentInterval);
                const float limit = budget * (float)(interval ? interval : 2);
                lastLoad = (float)(measured / limit * 100.0 + 3.0);
                sum += measured; if (measured > peak) peak = measured;
                if (measured > limit) spikes++;
                if (++calls % 30 == 0) {
                    XLOG("dr: game GPU avg %.2f ms, max %.2f ms, over the limit %u of 30 | limit %.2f ms (budget %.2f x interval %u), render %dx%d, FG %s %.2f ms\n",
                         sum / 30 * 1000, peak * 1000, spikes, limit * 1000, budget * 1000, interval, fsr::RenderWidth(), fsr::RenderHeight(),
                         fg::Active() ? "on" : "off", fg::LastGpuUs() / 1000.0f);
                    sum = peak = 0; spikes = 0;
                }
            }
        }
        // Reference 46.8
        HOOK_DEFINE_INLINE(DrMeasure) {
            static void Callback(exl::hook::InlineCtx* ctx) {
                measuredNs = (uint32_t)ctx->X[0];
            }
        };

