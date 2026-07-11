#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

/**
 * AutoTune Rack 插件编辑器（UI）
 *
 * 布局:
 *   ┌──────────────────────────────────────────────┐
 *   │              AutoTune Rack                     │
 *   ├──────────┬──────────┬────────────────────────┤
 *   │ Retune   │ Correct  │       Dry/Wet          │
 *   │  Speed   │  Amount  │                        │
 *   ├──────────┼──────────┼────────────────────────┤
 *   │  Scale   │   Key    │     Input Type         │
 *   ├──────────┴──────────┼────────────────────────┤
 *   │ Formant [ON]        │      Bypass [OFF]      │
 *   ├─────────────────────┴────────────────────────┤
 *   │       Pitch: A3 (220Hz) → A3 (220Hz)         │
 *   └──────────────────────────────────────────────┘
 */
class AutoTuneRackEditor : public juce::AudioProcessorEditor,
                           private juce::Timer {
public:
    explicit AutoTuneRackEditor(AutoTuneRackProcessor&);
    ~AutoTuneRackEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    AutoTuneRackProcessor& processor;

    // ── 旋钮 ─────────────────────────────────────────────────
    juce::Slider retuneSpeedDial;
    juce::Slider correctionAmountDial;
    juce::Slider dryWetDial;

    juce::Label retuneSpeedLabel  { {}, "Retune Speed" };
    juce::Label correctionLabel   { {}, "Correction" };
    juce::Label dryWetLabel       { {}, "Dry / Wet" };

    // ── 下拉框 ───────────────────────────────────────────────
    juce::ComboBox scaleCombo;
    juce::ComboBox keyCombo;
    juce::ComboBox inputTypeCombo;

    juce::Label scaleLabel     { {}, "Scale" };
    juce::Label keyLabel       { {}, "Key" };
    juce::Label inputTypeLabel { {}, "Input Type" };

    // ── 开关 ─────────────────────────────────────────────────
    juce::ToggleButton formantButton { "Formant Correct" };
    juce::ToggleButton bypassButton  { "Bypass" };

    // ── 实时音高显示 ─────────────────────────────────────────
    juce::Label pitchDisplay;

    // ── APVTS 附件 ───────────────────────────────────────────
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> retuneSpeedAttach;
    std::unique_ptr<SliderAttachment> correctionAttach;
    std::unique_ptr<SliderAttachment> dryWetAttach;
    std::unique_ptr<ComboAttachment>  scaleAttach;
    std::unique_ptr<ComboAttachment>  keyAttach;
    std::unique_ptr<ComboAttachment>  inputTypeAttach;
    std::unique_ptr<ButtonAttachment> formantAttach;
    std::unique_ptr<ButtonAttachment> bypassAttach;

    // ── 颜色方案 ─────────────────────────────────────────────
    static constexpr uint32_t bgColor    = 0xFF1A1A2E;
    static constexpr uint32_t panelColor = 0xFF16213E;
    static constexpr uint32_t accentColor = 0xFF0F3460;
    static constexpr uint32_t textColor  = 0xFFE0E0E0;
    static constexpr uint32_t greenColor = 0xFF00D9A3;
    static constexpr uint32_t orangeColor = 0xFFFF6B35;

    void timerCallback() override;
    void setupKnob(juce::Slider& slider, juce::Label& label);
    void setupComboBox(juce::ComboBox& combo, juce::Label& label);
    void setupButton(juce::ToggleButton& button);

    // 音符名称
    static juce::String midiToNoteName(int midi);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AutoTuneRackEditor)
};
