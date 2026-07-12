#include "PsolaPitchShifter.h"
#include <algorithm>

void PsolaPitchShifter::prepare(double sr, int /*maxBlock*/) {
    sampleRate = sr;
    ringSize   = kMaxPeriod * 4;
    windowSize = kMaxPeriod * 2;

    inputRing.assign(static_cast<size_t>(ringSize), 0.0f);
    outputRing.assign(static_cast<size_t>(ringSize), 0.0f);
    windowSum.assign(static_cast<size_t>(ringSize), 0.0f);
    frame.assign(static_cast<size_t>(windowSize), 0.0f);

    generateHannWindow(windowSize);

    // 初始化位置：预填充 kMaxPeriod 个零样本，确保 PSOLA 能读取过去数据
    inWriteIdx   = kMaxPeriod;
    analysisIdx  = 0;
    synthesisIdx = 0;
    outReadIdx   = 0;

    smoothPeriod = 256.0f;
    smoothRatio  = 1.0f;
    wasVoiced    = false;
}

void PsolaPitchShifter::generateHannWindow(int size) {
    hannWindow.assign(static_cast<size_t>(size), 0.0f);
    for (int i = 0; i < size; ++i)
        hannWindow[static_cast<size_t>(i)] = 0.5f * (1.0f - std::cos(2.0f * 3.14159265358979f * i / (size - 1)));
}

void PsolaPitchShifter::process(const float* input, float* output, int numSamples,
                                 float detectedPitch, float pitchRatio) {
    // ── 1. 写入输入环形缓冲区 ────────────────────────────────
    for (int i = 0; i < numSamples; ++i) {
        int idx = static_cast<int>((inWriteIdx + i) % ringSize);
        if (idx < 0) idx += ringSize;
        inputRing[static_cast<size_t>(idx)] = input[i];
    }
    inWriteIdx += numSamples;

    // ── 2. 更新平滑参数 ─────────────────────────────────────
    bool isVoiced = (detectedPitch > 0.0f && pitchRatio > 0.5f && pitchRatio < 2.0f);

    if (isVoiced) {
        float targetPeriod = static_cast<float>(sampleRate) / detectedPitch;
        targetPeriod = std::clamp(targetPeriod, (float)kMinPeriod, (float)kMaxPeriod);

        smoothPeriod = smoothPeriod * 0.7f + targetPeriod * 0.3f;
        smoothRatio  = smoothRatio  * 0.7f + pitchRatio  * 0.3f;
        smoothRatio  = std::clamp(smoothRatio, 0.5f, 2.0f);

        if (!wasVoiced) {
            smoothPeriod = targetPeriod;
            smoothRatio  = pitchRatio;
            analysisIdx  = inWriteIdx - kMaxPeriod;
            synthesisIdx = outReadIdx + kMaxPeriod;
        }
        wasVoiced = true;
    } else {
        smoothRatio = smoothRatio * 0.9f + 1.0f * 0.1f;
        wasVoiced   = false;
    }

    // ── 3. PSOLA 处理循环 ───────────────────────────────────
    float outputPeriod = smoothPeriod * smoothRatio;
    outputPeriod = std::clamp(outputPeriod, (float)kMinPeriod * 0.5f, (float)kMaxPeriod * 2.0f);

    long outNeeded = outReadIdx + numSamples + kMaxPeriod;

    while (synthesisIdx < outNeeded) {
        if (analysisIdx + kMaxPeriod > inWriteIdx)
            break;

        if (analysisIdx < outReadIdx - ringSize)
            analysisIdx = outReadIdx - ringSize / 2;

        doPsolaStep(smoothPeriod, outputPeriod);

        analysisIdx  += static_cast<long>(std::round(smoothPeriod));
        synthesisIdx += static_cast<long>(std::round(outputPeriod));
    }

    // ── 4. 读取输出 ─────────────────────────────────────────
    for (int i = 0; i < numSamples; ++i) {
        long pos = outReadIdx + i;
        int idx = static_cast<int>(pos % ringSize);
        if (idx < 0) idx += ringSize;

        float sum = windowSum[static_cast<size_t>(idx)];

        if (sum > 0.001f) {
            output[i] = outputRing[static_cast<size_t>(idx)] / sum;
        } else {
            long inPos = pos - kMaxPeriod;
            int inIdx = static_cast<int>(inPos % ringSize);
            if (inIdx < 0) inIdx += ringSize;
            output[i] = inputRing[static_cast<size_t>(inIdx)];
        }

        outputRing[static_cast<size_t>(idx)] = 0.0f;
        windowSum[static_cast<size_t>(idx)]  = 0.0f;
    }
    outReadIdx += numSamples;

    if (outReadIdx > ringSize * 100) {
        long offset = outReadIdx - ringSize * 2;
        outReadIdx   -= offset;
        inWriteIdx   -= offset;
        analysisIdx  -= offset;
        synthesisIdx -= offset;
    }
}

void PsolaPitchShifter::doPsolaStep(float /*inPeriod*/, float /*outPeriod*/) {
    int halfWin = windowSize / 2;

    // ── 分析：从 inputRing 读取分析帧并加窗 ──────────────────
    for (int i = 0; i < windowSize; ++i) {
        long srcIdx = analysisIdx - halfWin + i;
        // 处理负索引
        while (srcIdx < 0) srcIdx += ringSize;
        frame[static_cast<size_t>(i)] = inputRing[static_cast<size_t>(srcIdx % ringSize)] * hannWindow[static_cast<size_t>(i)];
    }

    // ── 合成：overlap-add 到 outputRing ──────────────────────
    for (int i = 0; i < windowSize; ++i) {
        long dstIdx = synthesisIdx - halfWin + i;
        while (dstIdx < 0) dstIdx += ringSize;
        int ringIdx = static_cast<int>(dstIdx % ringSize);
        outputRing[static_cast<size_t>(ringIdx)] += frame[static_cast<size_t>(i)];
        windowSum[static_cast<size_t>(ringIdx)]  += hannWindow[static_cast<size_t>(i)];
    }
}
