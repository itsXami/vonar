#include <juce_core/juce_core.h>

// Without arguments every test runs. "2/4" runs the second of four parts, so the parts can run at the same time.
int main (int argc, char* argv[])
{
    juce::UnitTestRunner runner;
    runner.setAssertOnFailure (false);
    const auto part = juce::StringArray::fromTokens (argc > 1 ? argv[1] : "1/1", "/", "");
    const int index = part[0].getIntValue(), parts = part[1].getIntValue();
    if (index < 1 || index > parts) { std::printf ("Use 1/4 to 4/4\n"); return 2; }
    juce::Array<juce::UnitTest*> chosen;
    const auto& all = juce::UnitTest::getAllTests();
    for (int i = index - 1; i < all.size(); i += parts) chosen.add (all[i]);
    runner.runTests (chosen);
    int failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
        failures += runner.getResult (i)->failures;
    std::printf ("VOLT tests: %d result groups, %d failures\n", runner.getNumResults(), failures);
    return failures == 0 ? 0 : 1;
}
