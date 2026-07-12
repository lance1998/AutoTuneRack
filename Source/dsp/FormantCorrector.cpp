#include "FormantCorrector.h"
#include <cmath>
#include <algorithm>

void FormantCorrector::prepare(double sr, int /*maxBlock*/) {
    sampleRate = sr;

    lpcCoeffs.assign(static_cast<size_t>(lpcOrder + 1), 0.0f);
    autocorr.assign(static_cast<size_t>(lpcOrder + 1), 0.0f);
    refCoeffs.assign(static_cast<size_t>(lpcOrder + 1), 0.0f);
    analysisState.assign(static_cast<size_t>(lpcOrder), 0.0f);
    synthesisState.assign(static_cast<size_t>(lpcOrder), 0.0f);

    lpcCoeffs[0] = 1.0f;
}

void FormantCorrector::computeAutocorrelation(const float* input, int numSamples) {
    // 自相关: r[k] = Σ_{n=0}^{N-1-k} x[n] * x[n+k]
    for (int k = 0; k <= lpcOrder; ++k) {
        float sum = 0.0f;
        for (int n = 0; n < numSamples - k; ++n)
            sum += input[n] * input[n + k];
        autocorr[static_cast<size_t>(k)] = sum;
    }
}

void FormantCorrector::levinsonDurbin() {
    // Levinson-Durbin 递归求解 LPC 系数
    // 参考: J. Makhoul, "Linear Prediction: A Tutorial Review," Proc. IEEE, 1975

    float error = autocorr[0];
    if (error < 1e-10f) {
        // 静音信号，LPC 系数设为全通
        std::fill(lpcCoeffs.begin(), lpcCoeffs.end(), 0.0f);
        lpcCoeffs[0] = 1.0f;
        return;
    }

    // 初始化
    lpcCoeffs[0] = 1.0f;
    for (int i = 1; i <= lpcOrder; ++i)
        lpcCoeffs[static_cast<size_t>(i)] = 0.0f;

    for (int i = 1; i <= lpcOrder; ++i) {
        // 计算反射系数 k[i]
        float acc = autocorr[static_cast<size_t>(i)];
        for (int j = 1; j < i; ++j)
            acc -= lpcCoeffs[static_cast<size_t>(j)] * autocorr[static_cast<size_t>(i - j)];

        float k = acc / error;

        // 限制反射系数（稳定性保证）
        k = std::clamp(k, -0.999f, 0.999f);
        refCoeffs[static_cast<size_t>(i)] = k;

        // 更新 LPC 系数（递归）
        lpcCoeffs[static_cast<size_t>(i)] = k;
        for (int j = 1; j < i; ++j) {
            // 保存旧值（因为需要同时更新）
            lpcCoeffs[static_cast<size_t>(j)] -= k * lpcCoeffs[static_cast<size_t>(i - j)];
        }

        // 更新误差
        error *= (1.0f - k * k);
        if (error < 1e-10f) break;
    }
}

void FormantCorrector::inverseFilter(const float* input, float* output, int numSamples) {
    // 逆滤波（分析滤波器）: e[n] = x[n] - Σ_{k=1}^{p} a[k] * x[n-k]
    for (int n = 0; n < numSamples; ++n) {
        float acc = input[n];
        for (int k = 1; k <= lpcOrder; ++k) {
            if (n - k >= 0)
                acc -= lpcCoeffs[static_cast<size_t>(k)] * input[n - k];
            else
                acc -= lpcCoeffs[static_cast<size_t>(k)] * analysisState[static_cast<size_t>(lpcOrder + (n - k))];
        }
        output[n] = acc;
    }

    // 保存最后 lpcOrder 个输入样本作为下一帧的状态
    for (int k = 1; k <= lpcOrder; ++k) {
        int srcIdx = numSamples - k;
        int dstIdx = lpcOrder - k;
        analysisState[static_cast<size_t>(dstIdx)] = (srcIdx >= 0) ? input[srcIdx] : 0.0f;
    }
}

void FormantCorrector::synthesisFilter(float* input, int numSamples) {
    // 重合成（合成滤波器）: y[n] = e[n] + Σ_{k=1}^{p} a[k] * y[n-k]
    // 原地处理（输入即输出）
    for (int n = 0; n < numSamples; ++n) {
        float acc = input[n];
        for (int k = 1; k <= lpcOrder; ++k) {
            if (n - k >= 0)
                acc += lpcCoeffs[static_cast<size_t>(k)] * input[n - k];
            else
                acc += lpcCoeffs[static_cast<size_t>(k)] * synthesisState[static_cast<size_t>(lpcOrder + (n - k))];
        }
        input[n] = acc;
    }

    // 保存最后 lpcOrder 个输出样本作为下一帧的状态
    for (int k = 1; k <= lpcOrder; ++k) {
        int srcIdx = numSamples - k;
        int dstIdx = lpcOrder - k;
        synthesisState[static_cast<size_t>(dstIdx)] = (srcIdx >= 0) ? input[srcIdx] : 0.0f;
    }
}

void FormantCorrector::analyzeAndInverseFilter(const float* input, float* residual, int numSamples) {
    // 1. 计算自相关
    computeAutocorrelation(input, numSamples);

    // 2. Levinson-Durbin 求 LPC 系数
    levinsonDurbin();

    // 3. 逆滤波得到残差
    inverseFilter(input, residual, numSamples);
}

void FormantCorrector::resynthesize(float* input, int numSamples) {
    // 用保存的 LPC 系数重新滤波（保留共振峰）
    synthesisFilter(input, numSamples);
}
