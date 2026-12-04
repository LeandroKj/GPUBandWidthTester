#include "BandwidthComputer.h"

#include <iostream>
#include <fstream>
#include <string>
#include <sstream>

//==============================================================================
BandwidthComputer::BandwidthComputer(unsigned int minExp, unsigned int maxExp, unsigned int numTests)
    : MIN_TEST_BLOCKSIZE_EXP(minExp)
    , MAX_TEST_BLOCKSIZE_EXP(maxExp)
    , NUM_TESTS(numTests)
{
    MIN_TEST_BLOCKSIZE = 1 << MIN_TEST_BLOCKSIZE_EXP;
    MAX_TEST_BLOCKSIZE = 1 << MAX_TEST_BLOCKSIZE_EXP;
    NUM_BLOCKSIZES = MAX_TEST_BLOCKSIZE / MIN_TEST_BLOCKSIZE;

    setSize (50, 50);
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
    results.resize(NUM_BLOCKSIZES * NUM_TESTS);

    generateRandomData();

    gl::glGenQueries(1, &timer);

    gl::glGenBuffers(1, &ssbo);
    gl::glBindBuffer(gl::GL_SHADER_STORAGE_BUFFER, ssbo);
    gl::glBufferData(gl::GL_SHADER_STORAGE_BUFFER, sizeof(float) * MAX_TEST_BLOCKSIZE, nullptr, gl::GL_DYNAMIC_DRAW);

    createShader();

    OpenGLContext::getCurrentContext()->setSwapInterval(0);

}

void BandwidthComputer::shutdown()
{
    gl::glDeleteQueries(1, &timer);
    gl::glDeleteBuffers(1, &ssbo);

    gl::glDeleteProgram(trivialShader);

    testData.setSize(0, 0);
    results.clear();

}

void BandwidthComputer::render()
{

    running = currentIteration < NUM_TESTS && currentCoeff <= NUM_BLOCKSIZES;

    if (running)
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

    gl::glBindBuffer(gl::GL_SHADER_STORAGE_BUFFER, ssbo);
    gl::glClearBufferData(gl::GL_SHADER_STORAGE_BUFFER, gl::GL_R32F, gl::GL_RED, gl::GL_FLOAT, nullptr);

    gl::glUseProgram(trivialShader);

    unsigned int size = MIN_TEST_BLOCKSIZE * currentCoeff;
    unsigned int sizeInBytes = size * sizeof(float);
    unsigned int numWorkGroups = jmax(size / 32, 1u);

    generator.setSeed(currentIteration);
    unsigned int idx = generator.nextInt(Range<int>(0, 1 + MAX_TEST_BLOCKSIZE - size));

    void* ptr = (void*)(&testData.getReadPointer(0)[idx]);

    //Test effettivo
    gl::glFinish();
    gl::glBeginQuery(gl::GL_TIME_ELAPSED, timer);
    gl::glBufferSubData(gl::GL_SHADER_STORAGE_BUFFER, 0, sizeInBytes, ptr);
    gl::glDispatchCompute(numWorkGroups, 1, 1);
    gl::glEndQuery(gl::GL_TIME_ELAPSED);

    //Scrittura del risultato su un array
    GLuint64* resPtr = &(results.getReference((currentCoeff - 1) * NUM_TESTS + currentIteration));
    gl::glGetQueryObjectui64v(timer, gl::GL_QUERY_RESULT, resPtr);

    currentIteration++;
    if (currentIteration >= NUM_TESTS)
    {   
        currentIteration = 0;
        currentCoeff++;
    }
}

void BandwidthComputer::createShader()
{
    trivialShader = gl::glCreateProgram();
    unsigned int sh = gl::glCreateShader(gl::GL_COMPUTE_SHADER);

    const std::string src =
        R"(
            #version 430 core

            layout(local_size_x = 32, local_size_y = 1, local_size_z = 1) in;

            layout(binding = 0) buffer audio
            {
	            uint audioBuffer[];
            };

            void main()
            {
	            uint i = gl_GlobalInvocationID.x;

	            audioBuffer[i] ^= 1;
            }
        )";

    const char* ptr = src.c_str();

    gl::glShaderSource(sh, 1, &(ptr), nullptr);
    gl::glCompileShader(sh);
    gl::glAttachShader(trivialShader, sh);
    gl::glLinkProgram(trivialShader);
    gl::glDeleteShader(sh);
}
