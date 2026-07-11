#include "PluginEditor.h"
#include "Parameters.h"

// ═══════════════════════════════════════════════════════════════════════════
// 构造 / 析构
// ═══════════════════════════════════════════════════════════════════════════

AutoTuneRackEditor::AutoTuneRackEditor(AutoTuneRackProcessor& p)
    : juce::AudioProcessorEditor(&p), processor(p)
{
    // ── 旋钮设置 ─────────────────────────────────────────────
    setupKnob(retuneSpeedDial, retuneSpeedLabel);
    setupKnob(correctionAmountDial, correctionLabel);
    setupKnob(dryWetDial, dryWetLabel);

    retuneSpeedAttach = std::make_unique<SliderAttachment>(
        processor.getAPVTS(), ParamIDs::retuneSpeed, retuneSpeedDial);
    correctionAttach = std::make_unique<SliderAttachment>(
        processor.getAPVTS(), ParamIDs::correctionAmount, correctionAmountDial);
    dryWetAttach = std::make_unique<SliderAttachment>(
        processor.getAPVTS(), ParamIDs::dryWet, dryWetDial);

    // ── 下拉框设置 ───────────────────────────────────────────
    setupComboBox(scaleCombo, scaleLabel);
    setupComboBox(keyCombo, keyLabel);
    setupComboBox(inputTypeCombo, inputTypeLabel);

    // 填充选项
    for (int i = 0; i < Params::NumScales; ++i)
        scaleCombo.addItem(Params::scaleNames[i], i + 1);
    for (int i = 0; i < 12; ++i)
        keyCombo.addItem(Params::keyNames[i], i + 1);
    for (int i = 0; i < Params::NumInputTypes; ++i)
        inputTypeCombo.addItem(Params::inputTypeNames[i], i + 1);

    scaleAttach = std::make_unique<ComboAttachment>(
        processor.getAPVTS(), ParamIDs::scale, scaleCombo);
    keyAttach = std::make_unique<ComboAttachment>(
        processor.getAPVTS(), ParamIDs::key, keyCombo);
    inputTypeAttach = std::make_unique<ComboAttachment>(
        processor.getAPVTS(), ParamIDs::inputType, inputTypeCombo);

    // ── 开关设置 ─────────────────────────────────────────────
    setupButton(formantButton);
    setupButton(bypassButton);

    formantAttach = std::make_unique<ButtonAttachment>(
        processor.getAPVTS(), ParamIDs::formantCorrect, formantButton);
    bypassAttach = std::make_unique<ButtonAttachment>(
        processor.getAPVTS(), ParamIDs::bypass, bypassButton);

    // ── 音高显示 ─────────────────────────────────────────────
    pitchDisplay.setJustificationType(juce::Justification::centred);
    pitchDisplay.setFont(juce::FontOptions(16.0f));
    pitchDisplay.setColour(juce::Label::textColourId, juce::Colour(textColor));
    pitchDisplay.setText("Pitch: --", juce::dontSendNotification);
    addAndMakeVisible(pitchDisplay);

    // ── 窗口大小 ─────────────────────────────────────────────
    setSize(520, 420);

    // 启动定时器更新音高显示（30fps）
    startTimerHz(30);
}

AutoTuneRackEditor::~AutoTuneRackEditor() {
    stopTimer();
}

// ═══════════════════════════════════════════════════════════════════════════
// UI 设置辅助
// ═══════════════════════════════════════════════════════════════════════════

void AutoTuneRackEditor::setupKnob(juce::Slider& slider, juce::Label& label) {
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
    slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(greenColor));
    slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(accentColor));
    slider.setColour(juce::Slider::thumbColourId, juce::Colour(orangeColor));
    slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(textColor));
    slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(panelColor));
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(accentColor));
    addAndMakeVisible(slider);

    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, juce::Colour(textColor));
    label.setFont(juce::FontOptions(14.0f));
    addAndMakeVisible(label);
}

void AutoTuneRackEditor::setupComboBox(juce::ComboBox& combo, juce::Label& label) {
    combo.setColour(juce::ComboBox::backgroundColourId, juce::Colour(panelColor));
    combo.setColour(juce::ComboBox::textColourId, juce::Colour(textColor));
    combo.setColour(juce::ComboBox::outlineColourId, juce::Colour(accentColor));
    combo.setColour(juce::ComboBox::arrowColourId, juce::Colour(greenColor));
    combo.setColour(juce::PopupMenu::backgroundColourId, juce::Colour(panelColor));
    combo.setColour(juce::PopupMenu::textColourId, juce::Colour(textColor));
    combo.setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(accentColor));
    addAndMakeVisible(combo);

    label.setJustificationType(juce::Justification::centredLeft);
    label.setColour(juce::Label::textColourId, juce::Colour(textColor));
    label.setFont(juce::FontOptions(14.0f));
    addAndMakeVisible(label);
}

void AutoTuneRackEditor::setupButton(juce::ToggleButton& button) {
    button.setColour(juce::ToggleButton::textColourId, juce::Colour(textColor));
    button.setColour(juce::ToggleButton::tickColourId, juce::Colour(greenColor));
    button.setColour(juce::ToggleButton::tickDisabledColourId, juce::Colour(accentColor));
    addAndMakeVisible(button);
}

// ═══════════════════════════════════════════════════════════════════════════
// 绘制
// ═══════════════════════════════════════════════════════════════════════════

void AutoTuneRackEditor::paint(juce::Graphics& g) {
    // 背景
    g.fillAll(juce::Colour(bgColor));

    // 标题
    g.setColour(juce::Colour(textColor));
    g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    g.drawText("AutoTune Rack", getLocalBounds().removeFromTop(40),
               juce::Justification::centred);

    // 副标题
    g.setColour(juce::Colour(greenColor));
    g.setFont(juce::FontOptions(12.0f));
    g.drawText("Real-Time Pitch Correction", getLocalBounds().removeFromTop(55),
               juce::Justification::centred);
}

void AutoTuneRackEditor::resized() {
    auto bounds = getLocalBounds();
    bounds.removeFromTop(60);  // 标题区域

    int margin = 15;
    int knobSize = 120;
    int rowHeight = 100;

    // ── 第一行：旋钮 ─────────────────────────────────────────
    auto row1 = bounds.removeFromTop(rowHeight).reduced(margin);

    auto knobArea1 = row1.removeFromLeft(knobSize);
    retuneSpeedDial.setBounds(knobArea1.withSize(knobSize, 80));
    retuneSpeedLabel.setBounds(knobArea1.removeFromBottom(20));

    row1.removeFromLeft(20);

    auto knobArea2 = row1.removeFromLeft(knobSize);
    correctionAmountDial.setBounds(knobArea2.withSize(knobSize, 80));
    correctionLabel.setBounds(knobArea2.removeFromBottom(20));

    row1.removeFromLeft(20);

    auto knobArea3 = row1.removeFromLeft(knobSize);
    dryWetDial.setBounds(knobArea3.withSize(knobSize, 80));
    dryWetLabel.setBounds(knobArea3.removeFromBottom(20));

    bounds.removeFromTop(10);

    // ── 第二行：下拉框 ───────────────────────────────────────
    auto row2 = bounds.removeFromTop(60).reduced(margin);

    auto comboArea1 = row2.removeFromLeft(150);
    scaleLabel.setBounds(comboArea1.removeFromTop(20));
    scaleCombo.setBounds(comboArea1);

    row2.removeFromLeft(15);

    auto comboArea2 = row2.removeFromLeft(80);
    keyLabel.setBounds(comboArea2.removeFromTop(20));
    keyCombo.setBounds(comboArea2);

    row2.removeFromLeft(15);

    auto comboArea3 = row2.removeFromLeft(140);
    inputTypeLabel.setBounds(comboArea3.removeFromTop(20));
    inputTypeCombo.setBounds(comboArea3);

    bounds.removeFromTop(10);

    // ── 第三行：开关 ─────────────────────────────────────────
    auto row3 = bounds.removeFromTop(40).reduced(margin);
    formantButton.setBounds(row3.removeFromLeft(160));
    row3.removeFromLeft(20);
    bypassButton.setBounds(row3.removeFromLeft(100));

    bounds.removeFromTop(10);

    // ── 第四行：音高显示 ─────────────────────────────────────
    pitchDisplay.setBounds(bounds.reduced(margin));
}

// ═══════════════════════════════════════════════════════════════════════════
// 定时器回调 - 更新音高显示
// ═══════════════════════════════════════════════════════════════════════════

void AutoTuneRackEditor::timerCallback() {
    auto& autotuner = processor.getAutotuner();

    float detected = autotuner.getDetectedPitch();
    float target   = autotuner.getTargetPitch();

    if (detected > 0.0f) {
        int detectedMidi = static_cast<int>(std::round(ScaleMapper::freqToMidi(detected)));
        int targetMidi   = static_cast<int>(std::round(ScaleMapper::freqToMidi(target)));

        juce::String text = "Pitch: ";
        text += midiToNoteName(detectedMidi);
        text += " (" + juce::String(detected, 1) + " Hz)";
        text += "  →  ";
        text += midiToNoteName(targetMidi);
        text += " (" + juce::String(target, 1) + " Hz)";

        pitchDisplay.setColour(juce::Label::textColourId, juce::Colour(greenColor));
        pitchDisplay.setText(text, juce::dontSendNotification);
    } else {
        pitchDisplay.setColour(juce::Label::textColourId, juce::Colour(textColor));
        pitchDisplay.setText("Pitch: -- (silent)", juce::dontSendNotification);
    }
}

juce::String AutoTuneRackEditor::midiToNoteName(int midi) {
    static const char* noteNames[] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };
    if (midi < 0 || midi > 127) return "--";
    int octave = (midi / 12) - 1;
    int note   = midi % 12;
    return juce::String(noteNames[note]) + juce::String(octave);
}
