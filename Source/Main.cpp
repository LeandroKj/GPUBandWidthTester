#include <JuceHeader.h>
#include "BandwidthComputer.h"

//TODO
//  Parametri hard-coded
//  Allocare meglio la memoria
//  Creare barriera opengl tra le varie call
//  Eseguire su diverse GPU
//  Mettere risultati in un unico file json
//      -Dati sistema generali
//      -GPU n1
//          -Dati della gpu n1
//          -risultati nella gpu n1
//      -Altre GPU
//
//
//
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
        arguments = JUCEApplication::getCommandLineParameterArray();

        if (arguments[0].getIntValue() > arguments[1].getIntValue() || (arguments[2].getIntValue() <= 0))
        {
            shutdown();
        }

        mainWindow.reset (new MainWindow (getApplicationName(), arguments));
    }

    void shutdown() override
    {
        // Add your application's shutdown code here..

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
        MainWindow (juce::String name, StringArray& args)
            : DocumentWindow (name,
                              juce::Desktop::getInstance().getDefaultLookAndFeel()
                                                          .findColour (juce::ResizableWindow::backgroundColourId),
                              DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar (true);

            setContentOwned (new BandwidthComputer(args[0].getIntValue(), args[1].getIntValue(), args[2].getIntValue()), true);

            setVisible (true);
        }

        void closeButtonPressed() override
        {
            // This is called when the user tries to close this window. Here, we'll just
            // ask the app to quit when this happens, but you can change this to do
            // whatever you need.
            JUCEApplication::getInstance()->systemRequestedQuit();
        }

        /* Note: Be careful if you override any DocumentWindow methods - the base
           class uses a lot of them, so by overriding you might break its functionality.
           It's best to do all your work in your content component instead, but if
           you really have to override any DocumentWindow methods, make sure your
           subclass also calls the superclass's method.
        */

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainWindow)
    };

protected:
    StringArray arguments;

private:
    std::unique_ptr<MainWindow> mainWindow;
    BandwidthComputer* cmp = nullptr;

    File csvFile, specsFile;

    void createFiles()
    {
        cmp = static_cast<BandwidthComputer*>(mainWindow->getContentComponent());

        File folder = File::getSpecialLocation(File::SpecialLocationType::currentApplicationFile).getParentDirectory().getChildFile("results");
        if (!folder.exists()) { folder.createDirectory(); }

        csvFile = File(folder.getChildFile(generateFileName())).getNonexistentSibling();
        specsFile = csvFile.withFileExtension(".txt");

        csvFile.create();
        specsFile.create();

    }

    String generateFileName()
    {
        String dateAndTime = Time::getCurrentTime().formatted("[%d-%m-%Y_%H-%M-%S]");
        return "GPUBandWidthTest" + dateAndTime + ".csv";
    }

    void fillSpecsFile()
    {
        specsFile.appendText(arguments[0] + "\n");
        specsFile.appendText(arguments[1] + "\n");
        specsFile.appendText(arguments[2] + "\n");
        specsFile.appendText(cmp->vendor + "\n");
        specsFile.appendText(cmp->renderer + "\n");
        specsFile.appendText("VRAM\n");
        specsFile.appendText(SystemStats::getDeviceManufacturer() + "\n");
        specsFile.appendText(String(SystemStats::getNumPhysicalCpus()) + "\n");
        specsFile.appendText(SystemStats::getCpuVendor() + "\n");
        specsFile.appendText(SystemStats::getCpuModel() + "\n");
        specsFile.appendText(String(SystemStats::getCpuSpeedInMegahertz()) + "\n");
        specsFile.appendText(String(SystemStats::getMemorySizeInMegabytes()) + "\n");
    }

    void fillCSVFile()
    {
        auto results = (cmp->results).getArrayOfReadPointers();
        unsigned long long nanos;

        for (int coeff = 1; coeff <= cmp->getNumBlocksizes(); coeff++)
        {
            csvFile.appendText(String((1 << arguments[0].getIntValue()) * coeff) + ";");
            for (int test = 0; test < arguments[2].getIntValue(); test++)
            {
                memcpy((void*)&nanos, (void*)(&results[coeff - 1][test]), 8);
                csvFile.appendText(String(nanos) + ";");
            }
            csvFile.appendText("\n");
        }
    }

    void writeResults()
    {
        createFiles();
        fillSpecsFile();
        fillCSVFile();
    }
    
};

//==============================================================================
// This macro generates the main() routine that launches the app.
START_JUCE_APPLICATION (GPUBandWidthTesterApplication)
