#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "dsp/Autotuner.h"

/**
 * AutoTune Rack 插件处理器
 *
 * JUCE AudioProcessor 实现，负责:
 *   - APVTS 参数管理（线程安全）
 *   - 调用 Autotuner 进行实时音高修正
 *   - 插件状态序列化
 *   - 延迟上报给宿主（Monster Audio / DAW）
 */
class AutoTuneRackProcessor : public juce::AudioProcessor {
public:
    AutoTuneRackProcessor();
    ~AutoTuneRackProcessor() override = default;

    // ── AudioProcessor 接口 ──────────────────────────────────
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlockBypassed;
    void reset() override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "AutoTuneRack"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ── 公开访问 ─────────────────────────────────────────────
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    Autotuner& getAutotuner() { return autotuner; }

    static juce::AudioProcessor::BusesProperties getBusesProperties() {
        return BusesProperties()
            .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
            .withOutput ("Output", juce::AudioChannelSet::stereo(), true);
    }

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override {
        const auto& mainIn  = layouts.getMainInputChannelSet();
        const auto& mainOut = layouts.getMainOutputChannelSet();

        if (mainIn.isDisabled() || mainOut.isDisabled())
            return false;

        if (mainIn.size() > 2 || mainOut.size() > 2)
            return false;

        // 输入输出通道数必须匹配
        if (mainIn.size() != mainOut.size())
            return false;

        return true;
    }

private:
    juce::AudioProcessorValueTreeState apvts;
    Autotuner autotuner;

    // 旁路延迟线（用于旁路时匹配延迟补偿）
    std::vector<std::vector<float>> bypassDelayLines;
    int delayWriteIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoTuneRackProcessor)
};
