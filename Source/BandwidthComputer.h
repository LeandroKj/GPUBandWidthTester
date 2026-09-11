#pragma once

#include <JuceHeader.h>

//==============================================================================
class BandwidthComputer  : public juce::OpenGLAppComponent
{
public:
    //==============================================================================
    BandwidthComputer(unsigned int minExp, unsigned int maxExp, unsigned int numTests);
    ~BandwidthComputer() override;

    //==============================================================================
    void initialise() override;
    void shutdown() override;
    void render() override;

    //==============================================================================
    void paint (juce::Graphics& g) override;
    void resized() override;


    String vendor, renderer;

    Array<unsigned long long> results;
    unsigned int getNumBlocksizes();
    bool running = true;

private:
    //==============================================================================
    AudioBuffer<float> testData;

    unsigned int MAX_TEST_BLOCKSIZE_EXP = 0;
    unsigned int MIN_TEST_BLOCKSIZE_EXP = 0;
    unsigned int MAX_TEST_BLOCKSIZE     = 0;
    unsigned int MIN_TEST_BLOCKSIZE     = 0;
    unsigned int NUM_BLOCKSIZES         = 0;
    unsigned int NUM_TESTS              = 0;

    unsigned int timer = 0;
    unsigned int ssbo = 0;

    unsigned int trivialShader = 0;

    void generateRandomData();
    void executeTest();

    void createShader();

    Random generator;

    unsigned int currentCoeff = 1;
    unsigned int currentIteration = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BandwidthComputer)
};
