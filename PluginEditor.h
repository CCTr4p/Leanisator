#pragma once
#include "PluginProcessor.h"

class LeanisatorLNF : public juce::LookAndFeel_V4 {
public:
    LeanisatorLNF();
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox(juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
};

class LeanisatorEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit LeanisatorEditor(LeanisatorProcessor&);
    ~LeanisatorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    struct Knob { juce::Slider s; std::unique_ptr<SA> a; juce::String label; juce::Point<float> centre; float diameter = 50.f; bool big = false; };
    struct Card { juce::String name, onId; juce::ToggleButton led; std::unique_ptr<BA> la; std::vector<std::unique_ptr<Knob>> knobs; juce::Rectangle<float> r; };
    struct Bubble { float x, y, r, s; };

    void timerCallback() override;
    void applyPreset(int index);
    void paintBackground(juce::Graphics&);
    void paintHeader(juce::Graphics&);
    void paintHero(juce::Graphics&);
    void paintCup(juce::Graphics&, float ox);
    void paintNote(juce::Graphics&);
    void paintCards(juce::Graphics&);

    LeanisatorProcessor& proc;
    LeanisatorLNF lnf;
    std::vector<std::unique_ptr<Card>> cards;
    juce::ComboBox keyBox, scaleBox, presetBox;
    std::unique_ptr<CA> keyA, scaleA;
    std::vector<Bubble> bubbles;
    juce::Path logoPath;
    float t = 0.f, lvl = 0.f, noteGlow = 0.f, shownOut = 57.f, shownIn = 57.f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LeanisatorEditor)
};
