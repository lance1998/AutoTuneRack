#include <juce_core/juce_core.h>

int main (int argc, char* argv[])
{
    juce::ignoreUnused(argc, argv);
    juce::UnitTestRunner runner;
    runner.runAllTests();

    // Return 0 if all tests passed, 1 otherwise
    for (int i = 0; i < runner.getNumResults(); ++i) {
        if (runner.getResult(i)->failures > 0) {
            return 1;
        }
    }
    return 0;
}
