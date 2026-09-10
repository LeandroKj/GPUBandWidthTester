#include "BandwidthComputer.h"

//==============================================================================
BandwidthComputer::BandwidthComputer(unsigned int minExp, unsigned int maxExp, unsigned int numTests)
    : MIN_TEST_BLOCKSIZE_EXP(minExp)
    , MAX_TEST_BLOCKSIZE_EXP(maxExp)
    , NUM_TESTS(numTests)
{
    MIN_TEST_BLOCKSIZE = 1 << MIN_TEST_BLOCKSIZE_EXP;
    MAX_TEST_BLOCKSIZE = 1 << MAX_TEST_BLOCKSIZE_EXP;
    NUM_BLOCKSIZES = MAX_TEST_BLOCKSIZE / MIN_TEST_BLOCKSIZE;

    setSize (800, 600);
}

BandwidthComputer::~BandwidthComputer()
{
    // This shuts down the GL system and stops the rendering calls.
    shutdownOpenGL();
}

//==============================================================================
void BandwidthComputer::initialise()
{
    vendor = String((char*)gl::glGetString(gl::GL_VENDOR));
    renderer = String((char*)gl::glGetString(gl::GL_RENDERER));

    testData.setSize(1, MAX_TEST_BLOCKSIZE);
    results.setSize(NUM_BLOCKSIZES, NUM_TESTS);
    generateRandomData();

    gl::glGenQueries(1, &timerId);

    gl::glGenBuffers(1, &SSBOId);
    gl::glBindBuffer(gl::GL_SHADER_STORAGE_BUFFER, SSBOId);
    gl::glBufferData(gl::GL_SHADER_STORAGE_BUFFER, sizeof(float) * MAX_TEST_BLOCKSIZE, nullptr, gl::GL_DYNAMIC_DRAW);
}

void BandwidthComputer::shutdown()
{
    gl::glDeleteQueries(1, &timerId);
    gl::glDeleteBuffers(1, &SSBOId);

    testData.setSize(0, 0);
    results.setSize(0, 0);

}

void BandwidthComputer::render()
{

    if (currentIteration < NUM_TESTS && currentCoeff <= NUM_BLOCKSIZES)
    {
        executeTest();
        float blue = (float)(((currentCoeff - 1) * NUM_TESTS + currentIteration)) / (float)(NUM_TESTS * NUM_BLOCKSIZES);
        gl::glClearColor(1.0f -  blue, 0.0f, blue, 1.0f);
    }
    else
    {
        gl::glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
    }

    gl::glClear(gl::GL_COLOR_BUFFER_BIT);

}

//==============================================================================
void BandwidthComputer::paint (juce::Graphics& g)
{
    // You can add your component specific drawing code here!
    // This will draw over the top of the openGL background.
}

void BandwidthComputer::resized()
{
    // This is called when the BandwidthComputer is resized.
    // If you add any child components, this is where you should
    // update their positions.
}

unsigned int BandwidthComputer::getNumBlocksizes()
{
    return NUM_BLOCKSIZES;
}

void BandwidthComputer::generateRandomData()
{
    generator.setSeed(Time::currentTimeMillis());
    generator.fillBitsRandomly((void*)testData.getWritePointer(0) , sizeof(float) * MAX_TEST_BLOCKSIZE);
}

void BandwidthComputer::executeTest()
{

    gl::glBindBuffer(gl::GL_SHADER_STORAGE_BUFFER, SSBOId);
    gl::glClearBufferData(gl::GL_SHADER_STORAGE_BUFFER, gl::GL_R32F, gl::GL_RED, gl::GL_FLOAT, nullptr);

    unsigned int size = MIN_TEST_BLOCKSIZE * currentCoeff;
    unsigned int sizeInBytes = size * sizeof(float);

    generator.setSeed(currentIteration);
    unsigned int idx = generator.nextInt(Range<int>(0, 1 + MAX_TEST_BLOCKSIZE - size));

    /*idx = 0;
    if (currentExp >= MAX_TEST_BLOCKSIZE_EXP)
    {
        sizeInBytes -= 1;
    }*/

    void* ptr = (void*)(&testData.getReadPointer(0)[idx]);

    //Test effettivo
    gl::glBeginQuery(gl::GL_TIME_ELAPSED, timerId);
    gl::glBufferSubData(gl::GL_SHADER_STORAGE_BUFFER, 0, sizeInBytes, ptr);
    gl::glEndQuery(gl::GL_TIME_ELAPSED);

    //Scrittura del risultato su un array
    auto resultsData = results.getArrayOfWritePointers();
    unsigned long long* resPtr = (unsigned long long*) &(resultsData[currentCoeff - 1][currentIteration]);
    gl::glGetQueryObjectui64v(timerId, gl::GL_QUERY_RESULT, resPtr);

    currentIteration++;
    if (currentIteration >= NUM_TESTS)
    {   
        currentIteration = 0;
        currentCoeff++;
    }
}
