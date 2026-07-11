#pragma once

#include <vector>

/**
 * 共振峰校正器（基于 LPC）
 *
 * 使用线性预测编码 (LPC) 分离频谱包络和激励信号：
 *   1. LPC 分析：提取频谱包络（共振峰信息）
 *   2. 逆滤波：得到残差（激励信号）
 *   3. （残差送入 PSOLA 变调）
 *   4. LPC 重合成：用原始包络重新滤波，保留共振峰
 *
 * 当 formantCorrect=true 时由 Autotuner 调用。
 * 小幅修正 (±2 半音) 时 TD-PSOLA 天然保留共振峰，可关闭此模块。
 */
class FormantCorrector {
public:
    void prepare(double sampleRate, int maxBlockSize);

    /**
     * LPC 分析 + 逆滤波
     * 输入原始信号，输出残差（激励）信号，保存 LPC 系数
     */
    void analyzeAndInverseFilter(const float* input, float* residual, int numSamples);

    /**
     * LPC 重合成
     * 输入变调后的残差，用保存的 LPC 系数重新滤波
     */
    void resynthesize(float* input, int numSamples);

    void setLPCOrder(int order) { lpcOrder = order; }

private:
    int lpcOrder = 30;  // LPC 阶数（人声通常 20-40）
    double sampleRate = 44100.0;

    std::vector<float> lpcCoeffs;   // LPC 系数 a[0..lpcOrder]
    std::vector<float> autocorr;    // 自相关函数
    std::vector<float> refCoeffs;   // 反射系数（Levinson-Durbin 用）
    std::vector<float> analysisState; // 分析滤波器状态
    std::vector<float> synthesisState; // 合成滤波器状态

    /** 计算自相关 */
    void computeAutocorrelation(const float* input, int numSamples);

    /** Levinson-Durbin 递归求解 LPC 系数 */
    void levinsonDurbin();

    /** 应用逆滤波（分析滤波器） */
    void inverseFilter(const float* input, float* output, int numSamples);

    /** 应用重合成滤波（合成滤波器） */
    void synthesisFilter(float* input, int numSamples);
};
