#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
constexpr double twoPi = juce::MathConstants<double>::twoPi;
constexpr int subdivisionsPerBar = 16;
}

RicochetAudioProcessor::RicochetAudioProcessor()
  : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
    parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout RicochetAudioProcessor::createParameterLayout()
{
  std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
  params.push_back(std::make_unique<juce::AudioParameterFloat>("bpm", "BPM", juce::NormalisableRange<float>(60.0f, 200.0f), 120.0f));
  params.push_back(std::make_unique<juce::AudioParameterBool>("hostTempo", "Use Host Tempo", true));
  params.push_back(std::make_unique<juce::AudioParameterFloat>("gravity", "Gravity", juce::NormalisableRange<float>(0.0f, 1.0f), 0.3f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>("bounce", "Bounce", juce::NormalisableRange<float>(0.1f, 1.0f), 0.8f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>("friction", "Friction", juce::NormalisableRange<float>(0.0f, 0.1f), 0.005f));
  params.push_back(std::make_unique<juce::AudioParameterChoice>("sound", "Sound",
    juce::StringArray { "Kick", "Snare", "HiHat", "Clap", "Tom", "Rim" }, 0));
  params.push_back(std::make_unique<juce::AudioParameterChoice>("mode", "Mode",
    juce::StringArray { "Throw", "Zone" }, 0));
  params.push_back(std::make_unique<juce::AudioParameterFloat>("reverb", "Reverb", juce::NormalisableRange<float>(0.0f, 1.0f), 0.4f));
  params.push_back(std::make_unique<juce::AudioParameterFloat>("gain", "Output Gain", juce::NormalisableRange<float>(0.0f, 1.0f), 0.7f));
  return { params.begin(), params.end() };
}

bool RicochetAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
  const auto& out = layouts.getMainOutputChannelSet();
  return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void RicochetAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
  currentSampleRate = sampleRate;
  queue.clear();
  lastSubdivision = -1;
  for (auto& voice : voices) { voice.active = false; voice.age = 0.0; }

  juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32>(samplesPerBlock), static_cast<juce::uint32>(getTotalNumOutputChannels()) };
  reverb.prepare(spec);
  reverb.reset();
  lowpass.prepare(spec);
  lowpass.coefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass(sampleRate, 12000.0, 0.707f);
}

void RicochetAudioProcessor::triggerSound(Sound sound, float velocity)
{
  const auto slot = nextVoiceSlot;
  nextVoiceSlot = (nextVoiceSlot + 1) % static_cast<int>(voices.size());
  auto& voice = voices[static_cast<size_t>(slot)];
  voice.sound = sound;
  voice.active = true;
  voice.age = 0.0;
  voice.velocity = juce::jlimit(0.0f, 1.0f, velocity);
}

void RicochetAudioProcessor::triggerSoundByIndex(int index, float velocity)
{
  if (index < 0 || index > 5) return;
  triggerSound(static_cast<Sound>(index), velocity);
}

float RicochetAudioProcessor::renderVoice(const Voice& voice, int, double sampleRate)
{
  const auto t = voice.age;
  const auto v = static_cast<double>(voice.velocity);
  if (t > 0.6) return 0.0f;
  switch (voice.sound)
  {
    case Sound::kick:
    {
      const double freq = (150.0 * (0.7 + v * 0.3)) * std::pow(2.0, -t * 12.0) + 30.0;
      const double envelope = std::exp(-t * 7.0) * v;
      const double clickEnv = std::exp(-t * 80.0) * v * 0.4;
      const double clickFreq = 800.0 * std::exp(-t * 60.0) + 100.0;
      return static_cast<float>(envelope * std::sin(twoPi * freq * t) + clickEnv * std::sin(twoPi * clickFreq * t));
    }
    case Sound::snare:
    {
      const double body = std::exp(-t * 18.0) * v * 0.6;
      const double noise = (juce::Random::getSystemRandom().nextFloat() * 2.0f - 1.0f) * std::exp(-t * 12.0) * v * 0.7;
      return static_cast<float>(body * (std::sin(twoPi * 200.0 * std::exp(-t * 25.0) * t)) + noise);
    }
    case Sound::hihat:
    {
      const auto sample = juce::Random::getSystemRandom().nextFloat() * 2.0f - 1.0f;
      return sample * static_cast<float>(std::exp(-t * 30.0) * v * 0.45);
    }
    case Sound::clap:
    {
      const double burst = std::exp(-std::pow((t - 0.01) * 80.0, 2.0)) * v * 0.5;
      const double tail = std::exp(-t * 14.0) * v * 0.4;
      const auto noise = juce::Random::getSystemRandom().nextFloat() * 2.0f - 1.0f;
      return static_cast<float>((burst + tail) * noise);
    }
    case Sound::tom:
    {
      const double freq = (120.0 + v * 60.0) * std::exp(-t * 6.0) + 50.0;
      return static_cast<float>(std::exp(-t * 6.0) * v * std::sin(twoPi * freq * t));
    }
    case Sound::rim:
    {
      const double body = std::exp(-t * 80.0) * v * 0.3;
      const double resonant = std::exp(-t * 50.0) * v * 0.2;
      return static_cast<float>(body * std::sin(twoPi * 800.0 * t) + resonant * std::sin(twoPi * 350.0 * t));
    }
  }
  return 0.0f;
  (void)sampleRate;
}

void RicochetAudioProcessor::advanceGrid()
{
  int currentSubdivision = -1;
  if (useHostTempo)
  {
    const auto playhead = getPlayHead();
    if (playhead != nullptr)
    {
      juce::AudioPlayHead::CurrentPositionInfo position;
      if (playhead->getCurrentPosition(position))
      {
        hostBpm = position.bpm > 0.0 ? position.bpm : hostBpm;
        hostPpq = position.ppqPosition;
        hostPositionValid = true;
        currentSubdivision = static_cast<int>(std::floor(hostPpq * 4.0)) % subdivisionsPerBar;
      }
    }
  }
  else
  {
    const auto dt = 1.0 / currentSampleRate;
    hostPpq += dt * internalBpm / 60.0;
    currentSubdivision = static_cast<int>(std::floor(hostPpq * 4.0)) % subdivisionsPerBar;
  }
  if (currentSubdivision != lastSubdivision)
  {
    lastSubdivision = currentSubdivision;
    for (const auto& hit : queue)
      triggerSound(hit.first, hit.second);
    queue.clear();
  }
}

void RicochetAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
  juce::ScopedNoDenormals noDenormals;
  buffer.clear();

  internalBpm = static_cast<double>(parameters.getRawParameterValue("bpm")->load());
  useHostTempo = static_cast<bool>(parameters.getRawParameterValue("hostTempo")->load());
  const auto reverbAmount = parameters.getRawParameterValue("reverb")->load();
  const auto outputGain = parameters.getRawParameterValue("gain")->load();

  juce::dsp::Reverb::Parameters reverbParameters;
  reverbParameters.roomSize = 0.55f;
  reverbParameters.damping = 0.45f;
  reverbParameters.wetLevel = reverbAmount * 0.45f;
  reverbParameters.dryLevel = 1.0f - reverbParameters.wetLevel * 0.5f;
  reverb.setParameters(reverbParameters);

  advanceGrid();

  const auto waveform = 0;
  auto* left = buffer.getWritePointer(0);
  auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
  const auto samples = buffer.getNumSamples();

  for (int sample = 0; sample < samples; ++sample)
  {
    float value = 0.0f;
    for (auto& voice : voices)
    {
      if (!voice.active) continue;
      value += renderVoice(voice, waveform, currentSampleRate);
      voice.age += 1.0 / currentSampleRate;
      if (voice.age > 0.6) voice.active = false;
    }
    left[sample] = value;
    if (right != nullptr) right[sample] = value;
  }

  juce::dsp::AudioBlock<float> block(buffer);
  juce::dsp::ProcessContextReplacing<float> context(block);
  reverb.process(context);
  lowpass.process(context);
  buffer.applyGain(outputGain);
}

void RicochetAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
  if (auto xml = parameters.copyState().createXml())
    copyXmlToBinary(*xml, destData);
}

void RicochetAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
  if (auto xml = getXmlFromBinary(data, sizeInBytes))
    parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* RicochetAudioProcessor::createEditor()
{
  return new RicochetAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
  return new RicochetAudioProcessor();
}
