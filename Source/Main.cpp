#include <JuceHeader.h>
#include "BandwidthComputer.h"

//TODO
//  

//==============================================================================
class GPUBandWidthTesterApplication  : public juce::JUCEApplication
{
public:
    //==============================================================================
    GPUBandWidthTesterApplication() 
    {}

    const juce::String getApplicationName() override       { return ProjectInfo::projectName; }
    const juce::String getApplicationVersion() override    { return ProjectInfo::versionString; }
    bool moreThanOneInstanceAllowed() override             { return false; }

    //==============================================================================
    void initialise (const juce::String& commandLine) override
    {
        checkArguments();

        mainWindow.reset (new MainWindow (getApplicationName(), arguments));
    }

    void shutdown() override
    {
        writeResults();

        mainWindow = nullptr; // (deletes our window)
    }

    //==============================================================================
    void systemRequestedQuit() override
    {
        // This is called when the app is being asked to quit: you can ignore this
        // request and let the app carry on running, or call quit() to allow the app to close.
        quit();
    }

    void anotherInstanceStarted (const juce::String& commandLine) override
    {
        // When another instance of the app is launched while this one is running,
        // this method is invoked, and the commandLine parameter tells you what
        // the other instance's command-line arguments were.
    }

    //==============================================================================
    /*
        This class implements the desktop window that contains an instance of
        our BandwidthComputer class.
    */
    class MainWindow    : public juce::DocumentWindow
    {
    public:
        MainWindow (juce::String name, int* args)
            : DocumentWindow (name,
                              juce::Desktop::getInstance().getDefaultLookAndFeel()
                                                          .findColour (juce::ResizableWindow::backgroundColourId),
                              DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);

            setContentOwned (new BandwidthComputer(args[0], args[1], args[2]), true);

            setVisible (true);
        }

        void closeButtonPressed() override
        {
            // This is called when the user tries to close this window. Here, we'll just
            // ask the app to quit when this happens, but you can change this to do
            // whatever you need.
            JUCEApplication::getInstance()->systemRequestedQuit();
        }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

protected:
    int arguments[3];

private:
    std::unique_ptr<MainWindow> mainWindow;
    BandwidthComputer* cmp = nullptr;

    File resFile;
    DynamicObject* resultsObject;
    Time timestamp;

    void createFile()
    {
        File folder = File::getSpecialLocation(File::SpecialLocationType::currentApplicationFile).getParentDirectory().getChildFile("GPU bandwidth results");
        if (!folder.exists()) { folder.createDirectory(); }

        resFile = File(folder.getChildFile(generateFileName())).getNonexistentSibling();

        resFile.create();

    }

    String generateFileName()
    {
        timestamp = Time::getCurrentTime();
        String timeString = timestamp.formatted("[%d-%m-%Y_%H-%M-%S]");
        return "GPUBandWidthTest" + timeString + ".json";
    }

    void fillSpecs()
    {
        auto* specs = new DynamicObject();
        specs->setProperty("Timestamp", timestamp.formatted("%Y-%m-%dT%H:%M:%SZ"));
        specs->setProperty("MinBlockSize", 1 << arguments[0]);
        specs->setProperty("MaxBlockSize", 1 << arguments[1]);
        specs->setProperty("NumBlockSizes", (1 << arguments[1]) / (1 << arguments[0]));
        specs->setProperty("NumTests",   arguments[2]);
        specs->setProperty("GPUVendor",  cmp->vendor);
        specs->setProperty("GPUModel",   cmp->renderer);
        specs->setProperty("VRAM(MB)", "");
        specs->setProperty("DeviceOS", SystemStats::getOperatingSystemName());
        specs->setProperty("DeviceManufacturer", SystemStats::getDeviceManufacturer());
        specs->setProperty("NumPhysicalCPUs", SystemStats::getNumPhysicalCpus());
        specs->setProperty("CPUVendor", SystemStats::getCpuVendor());
        specs->setProperty("CPUModel", SystemStats::getCpuModel());
        specs->setProperty("CPUClockSpeed", SystemStats::getCpuSpeedInMegahertz());
        specs->setProperty("RAM(MB)", SystemStats::getMemorySizeInMegabytes());

        resultsObject->setProperty("specs", specs);
    }

    void fillResults()
    {

        auto* resObject = new DynamicObject();
        Array<unsigned long long>& results = (cmp->results);

        for (int coeff = 1; coeff <= cmp->getNumBlocksizes(); coeff++)
        {
            Array<juce::var> row;
            for (int test = 0; test < arguments[2]; test++)
            {
                row.add((juce::int64)(results[(coeff - 1) * arguments[2] + test]));
            }
            resObject->setProperty(String((1 << arguments[0]) * coeff), row);
        }
        resultsObject->setProperty("results", resObject);
    }

    void writeResults()
    {
        cmp = static_cast<BandwidthComputer*>(mainWindow->getContentComponent());
        if (cmp == nullptr || cmp->running) { return; }

        resultsObject = new juce::DynamicObject();

        createFile();
        fillSpecs();
        fillResults();

        var v = var(resultsObject);
        resFile.appendText(JSON::toString(v, true));

    }

    void checkArguments()
    {

        StringArray args = JUCEApplication::getCommandLineParameterArray();

        if (args.size() < 3
            || args[0].getIntValue() > args[1].getIntValue()
            || args[0].getIntValue() < 0
            || args[1].getIntValue() < 0
            || (args[2].getIntValue() <= 0))
        {
            args = StringArray("7", "13", "20");
        }

        arguments[0] = args[0].getIntValue();
        arguments[1] = args[1].getIntValue();
        arguments[2] = args[2].getIntValue();

    }
    
};

//==============================================================================
// This macro generates the main() routine that launches the app.
START_JUCE_APPLICATION (GPUBandWidthTesterApplication)
