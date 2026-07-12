#include "PitchDetector.h"
#include <algorithm>

void PitchDetector::prepare(double sr, int maxBlock) {
    sampleRate   = sr;
    maxBlockSize = maxBlock;

    // YIN 缓冲区大小为 blockSize/2
    int yinSize = maxBlock / 2;
    yinBuffer.assign(static_cast<size_t>(yinSize), 0.0f);

    // 默认频率范围覆盖人声
    setFrequencyRange(70.0f, 1000.0f);
}

void PitchDetector::setFrequencyRange(float minHz, float maxHz) {
    // 周期 = sampleRate / frequency
    minTau = std::max(2, static_cast<int>(sampleRate / maxHz));
    maxTau = std::min(static_cast<int>(yinBuffer.size()),
                      static_cast<int>(sampleRate / minHz));
}

float PitchDetector::computeRMS(const float* samples, int numSamples) {
    float sum = 0.0f;
    for (int i = 0; i < numSamples; ++i)
        sum += samples[i] * samples[i];
    return std::sqrt(sum / numSamples);
}

float PitchDetector::detectPitch(const float* samples, int numSamples) {
    // ── 无声检测 ──────────────────────────────────────────
    lastRMS = computeRMS(samples, numSamples);
    float rmsDB = 20.0f * std::log10(lastRMS + 1e-12f);
    if (rmsDB < silenceThreshold)
        return -1.0f;

    int halfSize = numSamples / 2;
    int tauLimit = std::min(halfSize, maxTau);

    // ── Step 1: 差分函数 d(τ) = Σ (x[j] - x[j+τ])² ──────────
    for (int tau = 0; tau < tauLimit; ++tau) {
        float sum = 0.0f;
        for (int j = 0; j < tauLimit; ++j) {
            float delta = samples[j] - samples[j + tau];
            sum += delta * delta;
        }
        yinBuffer[static_cast<size_t>(tau)] = sum;
    }

    // ── Step 2: 累积均值归一化差分函数 (CMNDF) ──────────────
    // d'(0) = 1
    // d'(τ) = d(τ) / [ (1/τ) * Σ_{j=1}^{τ} d(j) ]
    yinBuffer[0] = 1.0f;
    float runningSum = 0.0f;
    for (int tau = 1; tau < tauLimit; ++tau) {
        runningSum += yinBuffer[static_cast<size_t>(tau)];
        if (runningSum <= 0.0001f) {
            yinBuffer[static_cast<size_t>(tau)] = 1.0f;
        } else {
            yinBuffer[static_cast<size_t>(tau)] = yinBuffer[static_cast<size_t>(tau)] * tau / runningSum;
        }
    }

    // ── Step 3: 绝对阈值法 ─────────────────────────────────
    // 找第一个低于阈值的 τ，然后继续到局部最小值
    int bestTau = -1;
    for (int tau = minTau; tau < tauLimit; ++tau) {
        if (yinBuffer[static_cast<size_t>(tau)] < threshold) {
            // 继续下降到局部最小值
            while (tau + 1 < tauLimit && yinBuffer[static_cast<size_t>(tau + 1)] < yinBuffer[static_cast<size_t>(tau)])
                ++tau;
            bestTau = tau;
            break;
        }
    }

    // 如果没有低于阈值的点，找全局最小值
    if (bestTau < 0) {
        float minVal = 1.0f;
        for (int tau = minTau; tau < tauLimit; ++tau) {
            if (yinBuffer[static_cast<size_t>(tau)] < minVal) {
                minVal = yinBuffer[static_cast<size_t>(tau)];
                bestTau = tau;
            }
        }
        // 如果最小值仍然太高，认为不可靠
        if (minVal > 0.5f)
            return -1.0f;
    }

    if (bestTau < 0 || bestTau >= tauLimit)
        return -1.0f;

    // ── Step 4: 抛物线插值 ─────────────────────────────────
    float refinedTau = parabolicInterpolation(bestTau);

    // ── Step 5: 计算 f0 ────────────────────────────────────
    float f0 = static_cast<float>(sampleRate) / refinedTau;
    return f0;
}

float PitchDetector::parabolicInterpolation(int tau) const {
    if (tau <= 0 || tau >= static_cast<int>(yinBuffer.size()) - 1)
        return static_cast<float>(tau);

    // 三点抛物线拟合: f(x) = a*x² + b*x + c
    // 在 x = -1, 0, 1 处取值 s0, s1, s2
    float s0 = yinBuffer[static_cast<size_t>(tau - 1)];
    float s1 = yinBuffer[static_cast<size_t>(tau)];
    float s2 = yinBuffer[static_cast<size_t>(tau + 1)];

    // 极值点: x = (s0 - s2) / (2 * (s0 - 2*s1 + s2))
    float denom = 2.0f * (s0 - 2.0f * s1 + s2);
    if (std::abs(denom) < 1e-10f)
        return static_cast<float>(tau);

    float shift = (s0 - s2) / denom;
    // 限制偏移在 [-0.5, 0.5] 范围内
    shift = std::clamp(shift, -0.5f, 0.5f);

    return static_cast<float>(tau) + shift;
}
