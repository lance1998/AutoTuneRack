#pragma once

#include <vector>
#include <cmath>

/**
 * TD-PSOLA 音高修正器
 *
 * 基于 Time-Domain Pitch-Synchronous Overlap-Add 算法。
 * 借鉴 Autotalent (Tom Baran) 的实现思路，用现代 C++ 重写。
 *
 * 原理:
 *   1. 在输入信号上以基音周期为 hop 提取分析帧
 *   2. 对分析帧加 Hann 窗
 *   3. 以目标基音周期为 hop 重叠相加到输出
 *   4. 归一化（除以窗函数和）
 *
 * 特点:
 *   - 时域操作，延迟低（~2 个基音周期）
 *   - 小幅修正天然保留共振峰
 *   - 实时友好，无内存分配
 */
class PsolaPitchShifter {
public:
    void prepare(double sampleRate, int maxBlockSize);

    /**
     * 处理一个音频块
     * @param input  输入样本
     * @param output 输出样本
     * @param numSamples 样本数
     * @param detectedPitch 检测到的基频 (Hz)，< 0 表示无声/清音
     * @param pitchRatio 目标音高比例 (targetFreq / detectedFreq)
     */
    void process(const float* input, float* output, int numSamples,
                 float detectedPitch, float pitchRatio);

    void setFormantCorrect(bool enabled) { formantCorrect = enabled; }

    /** 获取固有延迟（样本数） */
    int getLatencySamples() const { return kMaxPeriod; }

private:
    static constexpr int kMaxPeriod = 1024;  // 最大基音周期 (~43Hz @ 44.1kHz)
    static constexpr int kMinPeriod = 32;    // 最小基音周期 (~1378Hz)

    double sampleRate   = 44100.0;
    bool   formantCorrect = true;

    // 环形缓冲区
    int ringSize = 0;
    std::vector<float> inputRing;    // 输入环形缓冲区
    std::vector<float> outputRing;   // 输出环形缓冲区
    std::vector<float> windowSum;    // 窗函数和（归一化用）

    // 绝对位置索引（long 类型，取模映射到环形缓冲区）
    long inWriteIdx   = 0;   // 输入写入位置
    long analysisIdx  = 0;   // PSOLA 分析读取位置
    long synthesisIdx = 0;   // PSOLA 合成写入位置
    long outReadIdx   = 0;   // 输出读取位置

    // 窗函数
    std::vector<float> hannWindow;
    int windowSize = 0;

    // 临时帧缓冲区
    std::vector<float> frame;

    // 平滑参数
    float smoothPeriod = 256.0f;
    float smoothRatio  = 1.0f;
    bool  wasVoiced    = false;

    /** 执行一次 PSOLA 分析-合成步骤 */
    void doPsolaStep(float inPeriod, float outPeriod);

    /** 生成 Hann 窗 */
    void generateHannWindow(int size);
};
