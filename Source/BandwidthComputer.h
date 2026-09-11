#pragma once

#include <JuceHeader.h>


//==============================================================================
/*
    This component lives inside our window, and this is where you should put all
    your controls and content.
*/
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

private:
    //==============================================================================
    AudioBuffer<float> testData;

    unsigned int MAX_TEST_BLOCKSIZE_EXP = 0;
    unsigned int MIN_TEST_BLOCKSIZE_EXP = 0;
    unsigned int MAX_TEST_BLOCKSIZE     = 0;
    unsigned int MIN_TEST_BLOCKSIZE     = 0;
    unsigned int NUM_BLOCKSIZES         = 0;
    unsigned int NUM_TESTS              = 0;

    unsigned int timerId = 0;
    unsigned int SSBOId = 0;

    void generateRandomData();
    void executeTest();

    Random generator;

    unsigned int currentCoeff = 1;
    unsigned int currentIteration = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BandwidthComputer)
};
