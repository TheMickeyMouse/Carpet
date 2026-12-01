#pragma once
#include "Utils/Numeric.h"

using namespace Quasi;

namespace Carpet {
    struct FrameTimer {
        static constexpr u32 FRAMETIME_HISTORY_NUM = 120; // 2 sec of data
        u32 frameTimeNs[FRAMETIME_HISTORY_NUM] {};
        u32 frameStartNs = 0;
        u32 totalTimeNs = 0;
        u32 fIndex = 0;

        void Start(u32 thisFrameStartNs) {
            frameStartNs = thisFrameStartNs;
        }
        void End(u32 thisFrameEndNs) {
            Add(thisFrameEndNs - frameStartNs);
        }

        void Add(u32 thisFrameNs) {
            totalTimeNs -= frameTimeNs[fIndex];
            frameTimeNs[fIndex] = thisFrameNs;
            totalTimeNs += frameTimeNs[fIndex];
            fIndex = (fIndex + 1) % FRAMETIME_HISTORY_NUM;
        }
        float AvgMs() const {
            return (float)totalTimeNs / FRAMETIME_HISTORY_NUM / 1000'000.0f;
        }
    };
}
