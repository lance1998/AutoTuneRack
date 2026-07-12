#include "ScaleMapper.h"
#include "../Parameters.h"

void ScaleMapper::setScale(int scaleType, int key) {
    currentScale = scaleType;
    currentKey   = key;
    buildScale(scaleType);
}

void ScaleMapper::buildScale(int scaleType) {
    scaleNotes.fill(false);

    // 各音阶相对于根音的半音偏移
    static constexpr int scaleIntervals[Params::NumScales][12] = {
        // Chromatic (全部)
        { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 },
        // Major (Ionian): W-W-H-W-W-W-H
        { 0, 2, 4, 5, 7, 9, 11, -1, -1, -1, -1, -1 },
        // Minor (Aeolian natural): W-H-W-W-H-W-W
        { 0, 2, 3, 5, 7, 8, 10, -1, -1, -1, -1, -1 },
        // Harmonic Minor: W-H-W-W-H-WH-H
        { 0, 2, 3, 5, 7, 8, 11, -1, -1, -1, -1, -1 },
        // Melodic Minor (ascending): W-H-W-W-W-W-H
        { 0, 2, 3, 5, 7, 9, 11, -1, -1, -1, -1, -1 },
        // Major Pentatonic: W-W-WH-W-WH
        { 0, 2, 4, 7, 9, -1, -1, -1, -1, -1, -1, -1 },
        // Minor Pentatonic: WH-W-W-WH-W
        { 0, 3, 5, 7, 10, -1, -1, -1, -1, -1, -1, -1 },
        // Blues: WH-W-H-H-WH-W
        { 0, 3, 5, 6, 7, 10, -1, -1, -1, -1, -1, -1 },
        // Dorian: W-H-W-W-W-H-W
        { 0, 2, 3, 5, 7, 9, 10, -1, -1, -1, -1, -1 },
        // Phrygian: H-W-W-W-H-W-W
        { 0, 1, 3, 5, 7, 8, 10, -1, -1, -1, -1, -1 },
        // Lydian: W-W-W-H-W-W-H
        { 0, 2, 4, 6, 7, 9, 11, -1, -1, -1, -1, -1 },
        // Mixolydian: W-W-H-W-W-H-W
        { 0, 2, 4, 5, 7, 9, 10, -1, -1, -1, -1, -1 },
        // Aeolian (= Natural Minor)
        { 0, 2, 3, 5, 7, 8, 10, -1, -1, -1, -1, -1 },
        // Locrian: H-W-W-H-W-W-W
        { 0, 1, 3, 5, 6, 8, 10, -1, -1, -1, -1, -1 },
    };

    // Chromatic 特殊处理：全部启用
    if (scaleType == Params::Chromatic) {
        scaleNotes.fill(true);
        return;
    }

    // 设置音阶中的音符
    for (int i = 0; i < 12; ++i) {
        int interval = scaleIntervals[scaleType][i];
        if (interval < 0) break;
        int note = (currentKey + interval) % 12;
        scaleNotes[static_cast<size_t>(note)] = true;
    }
}

float ScaleMapper::freqToMidi(float frequency) {
    return 69.0f + 12.0f * std::log2(frequency / 440.0f);
}

float ScaleMapper::midiToFreq(float midi) {
    return 440.0f * std::pow(2.0f, (midi - 69.0f) / 12.0f);
}

int ScaleMapper::getNearestScaleNote(float frequency) const {
    float midi = freqToMidi(frequency);
    int midiRounded = static_cast<int>(std::round(midi));
    int noteClass = ((midiRounded % 12) + 12) % 12;

    // 如果当前音符已在音阶中，直接返回
    if (scaleNotes[static_cast<size_t>(noteClass)])
        return midiRounded;

    // 向上下搜索最近的音阶音符
    int bestNote = midiRounded;
    int bestDist = 999;

    for (int dir : { -1, 1 }) {
        int offset = dir;
        while (offset <= 6 && offset >= -6) {
            int candidateClass = ((noteClass + offset) % 12 + 12) % 12;
            if (scaleNotes[static_cast<size_t>(candidateClass)]) {
                if (std::abs(offset) < bestDist) {
                    bestDist  = std::abs(offset);
                    bestNote  = midiRounded + offset;
                }
                break;
            }
            offset += dir;
        }
    }

    return bestNote;
}

float ScaleMapper::mapToScale(float frequency) const {
    if (frequency <= 0.0f)
        return frequency;

    int targetMidi = getNearestScaleNote(frequency);
    float targetFreq = midiToFreq(static_cast<float>(targetMidi));

    // 按 correctionAmount 比例修正
    // correctionAmount=1.0 → 完全修正到目标
    // correctionAmount=0.0 → 不修正
    return frequency + (targetFreq - frequency) * correctionAmount;
}
