#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "PitchDetector.h"
#include "ScaleMapper.h"
#include "PsolaPitchShifter.h"
#include "FormantCorrector.h"

/**
 * 自动调音整合器
 *
 * 串联完整处理链:
 *   输入 → 音高检测 → 音阶映射 → Retune Speed 平滑 → [LPC 逆滤波] → PSOLA 变调 → [LPC 重合成] → Dry/Wet → 输出
 *
 * 线程安全: 所有方法设计为在音频线程中调用，无锁、无内存分配。
 */
class Autotuner {
public:
    void prepare(double sampleRate, int maxBlockSize);

    /** 处理音频块（原地修改 buffer） */
    void process(juce::AudioBuffer<float>& buffer);

    // ── 参数设置（从 UI/Parameter 线程调用）──────────────────
    void setRetuneSpeed(float ms)       { retuneSpeedMs.store(ms, std::memory_order_release); }
    void setScale(int scaleType, int key);
    void setFormantCorrect(bool enabled){ formantCorrect.store(enabled, std::memory_order_release); pitchShifter.setFormantCorrect(enabled); }
    void setInputType(int type);
    void setCorrectionAmount(float pct) { scaleMapper.setCorrectionAmount(pct); }
    void setDryWet(float pct)           { dryWet.store(pct / 100.0f, std::memory_order_release); }
    void setBypass(bool b)              { bypass.store(b, std::memory_order_release); }

    // ── 实时信息（给 UI 显示用，原子读取，线程安全）──────────
    float getDetectedPitch() const      { return detectedPitch.load(std::memory_order_acquire); }
    float getTargetPitch() const        { return smoothedTargetFreq.load(std::memory_order_acquire); }
    int   getDetectedNote() const       { return detectedNote.load(std::memory_order_acquire); }
    int   getTargetNote() const         { return targetNote.load(std::memory_order_acquire); }

    /** 获取固有延迟样本数 */
    int getLatencySamples() const { return pitchShifter.getLatencySamples(); }

    /** 重置 DSP 状态 */
    void reset();

private:
    PitchDetector      pitchDetector;
    ScaleMapper        scaleMapper;
    PsolaPitchShifter  pitchShifter;
    FormantCorrector   formantCorrector;

    // 参数（音频线程读取，UI 线程写入，原子操作保证线程安全）
    std::atomic<float> retuneSpeedMs { 10.0f };
    std::atomic<bool>  formantCorrect { true };
    std::atomic<float> dryWet { 1.0f };
    std::atomic<bool>  bypass { false };

    // Retune Speed 平滑状态（音频线程写入，UI 线程读取，原子操作）
    std::atomic<float> smoothedTargetFreq { 0.0f };
    std::atomic<float> detectedPitch { 0.0f };
    std::atomic<int>   detectedNote { -1 };
    std::atomic<int>   targetNote { -1 };

    // 采样率
    double sampleRate = 44100.0;

    // 临时缓冲区（在 prepare 中预分配）
    std::vector<float> monoBuffer;
    std::vector<float> residualBuffer;
    std::vector<float> processedBuffer;
    std::vector<float> dryBuffer;
};
