#include "PluginProcessor.h"
#include "PluginEditor.h"

AutoTuneRackProcessor::AutoTuneRackProcessor()
    : juce::AudioProcessor(getBusesProperties()),
      apvts(*this, nullptr, "PARAMS", Params::createParameterLayout())
{
}

void AutoTuneRackProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    autotuner.prepare(sampleRate, samplesPerBlock);

    const int latency = autotuner.getLatencySamples();
    setLatencySamples(latency);

    // 初始化旁路延迟线
    const int numChannels = getTotalNumOutputChannels();
    bypassDelayLines.resize(static_cast<size_t>(numChannels));
    for (auto& line : bypassDelayLines) {
        line.assign(static_cast<size_t>(latency), 0.0f);
    }
    delayWriteIndex = 0;
}

void AutoTuneRackProcessor::releaseResources() {
}

void AutoTuneRackProcessor::reset() {
    autotuner.reset();
}

void AutoTuneRackProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer,
                                                   juce::MidiBuffer&) {
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    const int latency = getLatencySamples();

    if (latency <= 0)
        return;

    for (int ch = 0; ch < numChannels; ++ch) {
        float* data = buffer.getWritePointer(ch);
        auto& delayLine = bypassDelayLines[static_cast<size_t>(ch)];

        for (int i = 0; i < numSamples; ++i) {
            const float input = data[i];
            data[i] = delayLine[static_cast<size_t>(delayWriteIndex)];
            delayLine[static_cast<size_t>(delayWriteIndex)] = input;
            delayWriteIndex = (delayWriteIndex + 1) % latency;
        }
    }
}

void AutoTuneRackProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;

    int totalInputChannels  = getTotalNumInputChannels();
    int totalOutputChannels = getTotalNumOutputChannels();

    // 清空多余输出通道
    for (int i = totalInputChannels; i < totalOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    // ── 原子读取参数（音频线程安全）──────────────────────────
    float retuneSpeed      = apvts.getRawParameterValue(ParamIDs::retuneSpeed)->load(std::memory_order_acquire);
    int   scaleType        = static_cast<int>(apvts.getRawParameterValue(ParamIDs::scale)->load(std::memory_order_acquire));
    int   key              = static_cast<int>(apvts.getRawParameterValue(ParamIDs::key)->load(std::memory_order_acquire));
    bool  formantCorrect   = apvts.getRawParameterValue(ParamIDs::formantCorrect)->load(std::memory_order_acquire) > 0.5f;
    int   inputType        = static_cast<int>(apvts.getRawParameterValue(ParamIDs::inputType)->load(std::memory_order_acquire));
    float correctionAmount = apvts.getRawParameterValue(ParamIDs::correctionAmount)->load(std::memory_order_acquire);
    float dryWet           = apvts.getRawParameterValue(ParamIDs::dryWet)->load(std::memory_order_acquire);
    bool  bypass           = apvts.getRawParameterValue(ParamIDs::bypass)->load(std::memory_order_acquire) > 0.5f;

    // ── 更新 Autotuner 参数 ──────────────────────────────────
    autotuner.setRetuneSpeed(retuneSpeed);
    autotuner.setScale(scaleType, key);
    autotuner.setFormantCorrect(formantCorrect);
    autotuner.setInputType(inputType);
    autotuner.setCorrectionAmount(correctionAmount);
    autotuner.setDryWet(dryWet);
    autotuner.setBypass(bypass);

    // ── 处理音频 ─────────────────────────────────────────────
    autotuner.process(buffer);
}

juce::AudioProcessorEditor* AutoTuneRackProcessor::createEditor() {
    return new AutoTuneRackEditor(*this);
}

void AutoTuneRackProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    if (xml != nullptr)
        copyXmlToBinary(*xml, destData);
}

void AutoTuneRackProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

// ── JUCE 插件工厂函数 ────────────────────────────────────────
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new AutoTuneRackProcessor();
}
