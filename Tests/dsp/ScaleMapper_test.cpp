#include <juce_core/juce_core.h>
#include <cmath>
#include "../../Source/dsp/ScaleMapper.h"

class ScaleMapperTest final : public juce::UnitTest
{
public:
    ScaleMapperTest() : UnitTest ("ScaleMapper") {}

    void runTest() override
    {
        beginTest ("freqToMidi edge cases");

        {
            float freq = 0.0f;
            // log2(0) will be -inf, so freqToMidi(0) should be -inf
            float result = ScaleMapper::freqToMidi(freq);
            expect (std::isinf (result) && result < 0.0f, "freqToMidi(0) should be -inf");
        }

        {
            float freq = -100.0f;
            // log2(negative) is NaN, so freqToMidi(negative) should be NaN
            float result = ScaleMapper::freqToMidi(freq);
            expect (std::isnan (result), "freqToMidi(negative) should be NaN");
        }

        {
            float freq = 440.0f;
            float result = ScaleMapper::freqToMidi(freq);
            expectEquals (result, 69.0f, "freqToMidi(440) should be 69");
        }
    }
};

static ScaleMapperTest scaleMapperTest;
