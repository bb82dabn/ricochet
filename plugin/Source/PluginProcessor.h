#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class RicochetAudioProcessor final : public juce::AudioProcessor
{
public:
  enum class Sound { kick, snare, hihat, clap, tom, rim };

  RicochetAudioProcessor();
  ~RicochetAudioProcessor() override = default;

  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }

  const juce::String getName() const override { return "Ricochet"; }
  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  bool isMidiEffect() const override { return false; }
  double getTailLengthSeconds() const override { return 0.6; }

  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}

  void getStateInformation(juce::MemoryBlock& destData) override;
  void setStateInformation(const void* data, int sizeInBytes) override;

  void triggerSound(Sound sound, float velocity);
  void triggerSoundByIndex(int index, float velocity);

  juce::AudioProcessorValueTreeState parameters;

private:
  struct Voice
  {
    Sound sound { Sound::kick };
    double age = 0.0;
    double startTime = 0.0;
    float velocity = 0.8f;
    bool active = false;
  };

  static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
  float renderVoice(const Voice& voice, int waveform, double sampleRate);
  void advanceGrid();

  double currentSampleRate = 44100.0;
  bool useHostTempo = true;
  double internalBpm = 120.0;
  double hostBpm = 120.0;
  double hostPpq = 0.0;
  bool hostPositionValid = false;
  int lastSubdivision = -1;
  std::vector<std::pair<Sound, float>> queue;

  std::array<Voice, 8> voices;
  int nextVoiceSlot = 0;

  juce::dsp::Reverb reverb;
  juce::dsp::IIR::Filter<float> lowpass;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RicochetAudioProcessor)
};
