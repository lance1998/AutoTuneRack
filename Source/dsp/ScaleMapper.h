#pragma once

#include <array>
#include <cstddef>

/**
 * 音阶映射器
 *
 * 将检测到的频率映射到目标音阶中最近的音符。
 * 支持 14 种常见音阶和全部 12 个调性。
 */
class ScaleMapper {
public:
    void setScale(int scaleType, int key);
    void setCorrectionAmount(float percent) { correctionAmount = percent / 100.0f; }

    /**
     * 将频率映射到目标音阶。
     * @return 目标频率 (Hz)
     */
    float mapToScale(float frequency) const;

    /** 获取当前频率对应的 MIDI 音符编号（浮点） */
    static float freqToMidi(float frequency);

    /** MIDI 音符编号转频率 */
    static float midiToFreq(float midi);

    /** 获取最近的目标 MIDI 音符（整数） */
    int getNearestScaleNote(float frequency) const;

    /** 音阶中是否包含某个音级 (0-11) */
    bool isNoteInScale(int noteClass) const { return scaleNotes[static_cast<size_t>(noteClass)]; }

private:
    std::array<bool, 12> scaleNotes{};
    int  currentKey  = 0;  // 0=C, 1=C#, ... 11=B
    int  currentScale = 1; // Major
    float correctionAmount = 1.0f;

    /** 根据音阶类型构建音级表 */
    void buildScale(int scaleType);
};
