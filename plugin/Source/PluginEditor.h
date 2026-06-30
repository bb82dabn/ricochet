#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

class RicochetAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
  explicit RicochetAudioProcessorEditor(RicochetAudioProcessor&);
  ~RicochetAudioProcessorEditor() override = default;

  void paint(juce::Graphics&) override;
  void resized() override;
  void timerCallback() override;
  void mouseDown(const juce::MouseEvent&) override;
  void mouseDrag(const juce::MouseEvent&) override;
  void mouseUp(const juce::MouseEvent&) override;

private:
  using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
  using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
  using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

  struct Ball
  {
    float x = 0, y = 0, vx = 0, vy = 0, radius = 18;
  };

  struct Zone
  {
    juce::Rectangle<float> bounds;
    int soundIndex = 0;
  };

  void configureSlider(juce::Slider&, juce::Label&, const juce::String&);
  void configureCombo(juce::ComboBox&, const juce::StringArray&);
  void spawnBallsFromDrag();
  void stepPhysics(float dt);
  void clearAll();
  void randomize();

  RicochetAudioProcessor& processor;
  juce::Rectangle<int> playArea;
  bool isDragging = false;
  juce::Point<int> dragStart;
  juce::Point<int> dragCurrent;
  juce::Point<int> placingZoneStart;
  bool placingZone = false;

  std::vector<Ball> balls;
  std::vector<Zone> zones;

  juce::Slider bpmSlider;
  juce::Slider gravitySlider;
  juce::Slider bounceSlider;
  juce::Slider frictionSlider;
  juce::Slider reverbSlider;
  juce::Slider gainSlider;
  juce::ToggleButton hostTempoButton;
  juce::ComboBox soundBox;
  juce::ComboBox modeBox;
  juce::Label bpmLabel, gravityLabel, bounceLabel, frictionLabel, reverbLabel, gainLabel;
  juce::TextButton randomizeButton;
  juce::TextButton clearButton;

  std::unique_ptr<SliderAttachment> bpmAttachment;
  std::unique_ptr<ButtonAttachment> hostTempoAttachment;
  std::unique_ptr<SliderAttachment> gravityAttachment;
  std::unique_ptr<SliderAttachment> bounceAttachment;
  std::unique_ptr<SliderAttachment> frictionAttachment;
  std::unique_ptr<SliderAttachment> reverbAttachment;
  std::unique_ptr<SliderAttachment> gainAttachment;
  std::unique_ptr<ComboAttachment> soundAttachment;
  std::unique_ptr<ComboAttachment> modeAttachment;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RicochetAudioProcessorEditor)
};
