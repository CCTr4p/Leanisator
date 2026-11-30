#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Params.h"
#include "SyrupChain.h"

class LeanisatorProcessor : public juce::AudioProcessor {
public:
    LeanisatorProcessor();
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Leanisator"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> outLevel { 0.f };                       // read by the editor for the animation
    std::atomic<float> noteIn { -1.f }, noteOut { -1.f };       // detected / target note (MIDI), -1 when nothing is sung

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    syrup::SyrupChain chain;
    std::vector<float> scratch;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LeanisatorProcessor)
};
