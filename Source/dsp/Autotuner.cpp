#include "Autotuner.h"
#include "../Parameters.h"
#include <cmath>
#include <algorithm>

void Autotuner::prepare(double sr, int maxBlockSize) {
    sampleRate = sr;

    pitchDetector.prepare(sr, maxBlockSize);
    pitchShifter.prepare(sr, maxBlockSize);
    formantCorrector.prepare(sr, maxBlockSize);
    scaleMapper.setScale(static_cast<int>(Params::Major), 0);

    // 预分配临时缓冲区
    monoBuffer.assign(static_cast<size_t>(maxBlockSize), 0.0f);
    residualBuffer.assign(static_cast<size_t>(maxBlockSize), 0.0f);
    processedBuffer.assign(static_cast<size_t>(maxBlockSize), 0.0f);
    dryBuffer.assign(static_cast<size_t>(maxBlockSize), 0.0f);

    smoothedTargetFreq.store(0.0f, std::memory_order_release);
    detectedPitch.store(0.0f, std::memory_order_release);
    detectedNote.store(-1, std::memory_order_release);
    targetNote.store(-1, std::memory_order_release);
}

void Autotuner::setScale(int scaleType, int key) {
    scaleMapper.setScale(scaleType, key);
}

void Autotuner::setInputType(int type) {
    auto range = Params::getInputTypeRange(type);
    pitchDetector.setFrequencyRange(range.minHz, range.maxHz);
}

void Autotuner::process(juce::AudioBuffer<float>& buffer) {
    const bool bypassed = bypass.load(std::memory_order_acquire);
    if (bypassed)
        return;

    int numSamples = buffer.getNumSamples();
    int numChannels = buffer.getNumChannels();

    // 缓存参数（音频线程中只读取一次原子变量）
    const float retuneSpeedMsLocal = retuneSpeedMs.load(std::memory_order_acquire);
    const bool  formantCorrectLocal = formantCorrect.load(std::memory_order_acquire);
    const float dryWetLocal = dryWet.load(std::memory_order_acquire);

    // ── 1. 混缩到单声道（用于音高检测）────────────────────────
    // 取第一个通道作为检测源
    const float* firstChannel = buffer.getReadPointer(0);
    std::copy(firstChannel, firstChannel + numSamples, monoBuffer.begin());

    // ── 2. 音高检测 ──────────────────────────────────────────
    float detectedPitchLocal = pitchDetector.detectPitch(monoBuffer.data(), numSamples);

    // ── 3. 音阶映射 + Retune Speed 平滑 ──────────────────────
    float pitchRatio = 1.0f;
    float smoothedTargetFreqLocal = smoothedTargetFreq.load(std::memory_order_relaxed);
    int detectedNoteLocal = -1;
    int targetNoteLocal = -1;

    if (detectedPitchLocal > 0.0f) {
        // 获取目标频率（音阶映射 + 修正比例）
        float targetFreq = scaleMapper.mapToScale(detectedPitchLocal);

        // 获取音符信息（给 UI 显示）
        detectedNoteLocal = static_cast<int>(std::round(ScaleMapper::freqToMidi(detectedPitchLocal)));
        targetNoteLocal = scaleMapper.getNearestScaleNote(detectedPitchLocal);

        // ── Retune Speed 平滑 ────────────────────────────────
        float frameTime = static_cast<float>(numSamples) / static_cast<float>(sampleRate);
        float retuneSec = retuneSpeedMsLocal / 1000.0f;

        float correctionRatio;
        if (retuneSec < 0.0001f) {
            correctionRatio = 1.0f;
            smoothedTargetFreqLocal = targetFreq;
        } else {
            correctionRatio = 1.0f - std::exp(-frameTime / retuneSec);
            smoothedTargetFreqLocal += (targetFreq - smoothedTargetFreqLocal) * correctionRatio;
        }

        if (smoothedTargetFreqLocal <= 0.0f)
            smoothedTargetFreqLocal = targetFreq;

        pitchRatio = smoothedTargetFreqLocal / detectedPitchLocal;
        pitchRatio = std::clamp(pitchRatio, 0.5f, 2.0f);
    } else {
        pitchRatio = 1.0f;
        detectedNoteLocal = -1;
        targetNoteLocal = -1;
    }

    // ── 4. 音高修正 ──────────────────────────────────────────
    for (int ch = 0; ch < numChannels; ++ch) {
        float* channelData = buffer.getWritePointer(ch);

        std::copy(channelData, channelData + numSamples, dryBuffer.begin());

        if (formantCorrectLocal && detectedPitchLocal > 0.0f) {
            formantCorrector.analyzeAndInverseFilter(channelData, residualBuffer.data(), numSamples);
            pitchShifter.process(residualBuffer.data(), processedBuffer.data(), numSamples,
                                 detectedPitchLocal, pitchRatio);
            formantCorrector.resynthesize(processedBuffer.data(), numSamples);
            std::copy(processedBuffer.begin(), processedBuffer.begin() + numSamples, channelData);
        } else {
            pitchShifter.process(channelData, processedBuffer.data(), numSamples,
                                 detectedPitchLocal, pitchRatio);
            std::copy(processedBuffer.begin(), processedBuffer.begin() + numSamples, channelData);
        }

        // ── 5. Dry/Wet 混合 ──────────────────────────────────
        for (int i = 0; i < numSamples; ++i) {
            channelData[i] = dryBuffer[static_cast<size_t>(i)] * (1.0f - dryWetLocal) + channelData[i] * dryWetLocal;
        }
    }

    // ── 6. 更新原子变量（供 UI 读取）──────────────────────────
    detectedPitch.store(detectedPitchLocal, std::memory_order_release);
    smoothedTargetFreq.store(smoothedTargetFreqLocal, std::memory_order_release);
    detectedNote.store(detectedNoteLocal, std::memory_order_release);
    targetNote.store(targetNoteLocal, std::memory_order_release);
}

void Autotuner::reset() {
    smoothedTargetFreq.store(0.0f, std::memory_order_release);
    detectedPitch.store(0.0f, std::memory_order_release);
    detectedNote.store(-1, std::memory_order_release);
    targetNote.store(-1, std::memory_order_release);

    std::fill(monoBuffer.begin(), monoBuffer.end(), 0.0f);
    std::fill(residualBuffer.begin(), residualBuffer.end(), 0.0f);
    std::fill(processedBuffer.begin(), processedBuffer.end(), 0.0f);
    std::fill(dryBuffer.begin(), dryBuffer.end(), 0.0f);
}
