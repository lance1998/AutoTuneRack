#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

// ── 参数 ID ────────────────────────────────────────────────────────────────
namespace ParamIDs {
    inline const char* retuneSpeed      = "retuneSpeed";      // 修正速度 0-100ms
    inline const char* scale            = "scale";            // 音阶类型
    inline const char* key              = "key";              // 调性 0-11
    inline const char* formantCorrect   = "formantCorrect";   // 共振峰校正开关
    inline const char* inputType        = "inputType";        // 输入声部类型
    inline const char* correctionAmount = "correctionAmount"; // 修正比例 0-100%
    inline const char* dryWet           = "dryWet";           // 干湿比 0-100%
    inline const char* bypass           = "bypass";           // 旁路
}

// ── 枚举 ───────────────────────────────────────────────────────────────────
namespace Params {

    enum ScaleType {
        Chromatic = 0,
        Major,
        Minor,
        HarmonicMinor,
        MelodicMinor,
        MajorPentatonic,
        MinorPentatonic,
        Blues,
        Dorian,
        Phrygian,
        Lydian,
        Mixolydian,
        Aeolian,
        Locrian,
        NumScales
    };

    enum InputType {
        Soprano = 0,    // 女高音  350-1050 Hz
        Alto,           // 女低音  200-700 Hz
        Tenor,          // 男高音  150-500 Hz
        LowMale,        // 男低音  70-300 Hz
        Instrument,     // 乐器    50-1000 Hz
        NumInputTypes
    };

    inline const char* scaleNames[] = {
        "Chromatic", "Major", "Minor", "Harmonic Minor", "Melodic Minor",
        "Major Pentatonic", "Minor Pentatonic", "Blues",
        "Dorian", "Phrygian", "Lydian", "Mixolydian", "Aeolian", "Locrian"
    };

    inline const char* keyNames[] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

    inline const char* inputTypeNames[] = {
        "Soprano", "Alto", "Tenor", "Low Male", "Instrument"
    };

    struct FreqRange { float minHz, maxHz; };

    inline FreqRange getInputTypeRange(int type) {
        switch (type) {
            case Soprano:    return { 350.0f, 1050.0f };
            case Alto:       return { 200.0f,  700.0f };
            case Tenor:      return { 150.0f,  500.0f };
            case LowMale:    return {  70.0f,  300.0f };
            case Instrument: return {  50.0f, 1000.0f };
            default:         return {  70.0f,  700.0f };
        }
    }

    inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout() {
        std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

        // Retune Speed: 0ms (机器人) - 100ms (自然)
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::retuneSpeed, 1 },
            "Retune Speed",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
            10.0f,
            juce::AudioParameterFloatAttributes()
                .withLabel("ms")
                .withStringFromValueFunction([](float v, int) {
                    return juce::String(v, 1) + " ms";
                })));

        // 音阶类型
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ ParamIDs::scale, 1 },
            "Scale",
            juce::StringArray(scaleNames, static_cast<int>(NumScales)),
            static_cast<int>(Major)));

        // 调性
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ ParamIDs::key, 1 },
            "Key",
            juce::StringArray(keyNames, 12),
            0)); // C

        // 共振峰校正
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ ParamIDs::formantCorrect, 1 },
            "Formant Correct",
            true));

        // 输入类型
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{ ParamIDs::inputType, 1 },
            "Input Type",
            juce::StringArray(inputTypeNames, static_cast<int>(NumInputTypes)),
            static_cast<int>(Tenor)));

        // 修正比例
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::correctionAmount, 1 },
            "Correction Amount",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f),
            100.0f,
            juce::AudioParameterFloatAttributes()
                .withLabel("%")
                .withStringFromValueFunction([](float v, int) {
                    return juce::String(v, 1) + " %";
                })));

        // 干湿比
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{ ParamIDs::dryWet, 1 },
            "Dry/Wet",
            juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f),
            100.0f,
            juce::AudioParameterFloatAttributes()
                .withLabel("%")
                .withStringFromValueFunction([](float v, int) {
                    return juce::String(v, 1) + " %";
                })));

        // 旁路
        params.push_back(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{ ParamIDs::bypass, 1 },
            "Bypass",
            false));

        return { params.begin(), params.end() };
    }

} // namespace Params
