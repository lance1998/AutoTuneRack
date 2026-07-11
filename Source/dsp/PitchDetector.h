#pragma once

#include <vector>
#include <cmath>

/**
 * YIN 音高检测器
 *
 * 基于 de Cheveigné & Kawahara (2002) 的 YIN 算法。
 * 流程: 差分函数 → 累积均值归一化 → 绝对阈值 → 抛物线插值
 *
 * 实时性能: O(N log N) per frame (差分函数可用 FFT 加速，此处用直接法)
 * 典型延迟: 1024 样本 @ 44.1kHz ≈ 23ms
 */
class PitchDetector {
public:
    void prepare(double sampleRate, int maxBlockSize);

    /** 检测基频。返回 Hz，< 0 表示无声/清音 */
    float detectPitch(const float* samples, int numSamples);

    void setThreshold(float t) { threshold = t; }

    /** 设置检测频率范围 */
    void setFrequencyRange(float minHz, float maxHz);

    /** 获取上一帧的 RMS（用于无声判断） */
    float getRMS() const { return lastRMS; }

private:
    double sampleRate   = 44100.0;
    int    maxBlockSize = 2048;
    float  threshold    = 0.15f;
    float  silenceThreshold = -60.0f; // dB

    int minTau = 2;    // 最小周期（对应最高频率）
    int maxTau = 1024; // 最大周期（对应最低频率）

    std::vector<float> yinBuffer;   // CMNDF 值
    float lastRMS = 0.0f;

    /** 抛物线插值，提高 tau 精度到亚采样级 */
    float parabolicInterpolation(int tau) const;

    /** 计算 RMS */
    static float computeRMS(const float* samples, int numSamples);
};
