#include "PluginEditor.h"

namespace
{
const juce::Colour backgroundColour { 0xff05080f };
const juce::Colour primaryColour { 0xff00f0ff };
const juce::Colour secondaryColour { 0xffff2d75 };
const juce::Colour textDimColour { 0xff7a8d99 };

juce::Colour hueForSound(int index)
{
  const float hues[] = { 0.0f, 55.0f, 180.0f, 280.0f, 30.0f, 120.0f };
  return juce::Colour::fromHSV(hues[juce::jlimit(0, 5, index)] / 360.0f, 1.0f, 1.0f, 1.0f);
}
}

RicochetAudioProcessorEditor::RicochetAudioProcessorEditor(RicochetAudioProcessor& p)
  : AudioProcessorEditor(&p), processor(p)
{
  setSize(820, 540);
  startTimerHz(60);

  configureSlider(bpmSlider, bpmLabel, "BPM");
  configureSlider(gravitySlider, gravityLabel, "Gravity");
  configureSlider(bounceSlider, bounceLabel, "Bounce");
  configureSlider(frictionSlider, frictionLabel, "Friction");
  configureSlider(reverbSlider, reverbLabel, "Reverb");
  configureSlider(gainSlider, gainLabel, "Gain");
  configureCombo(soundBox, { "Kick", "Snare", "HiHat", "Clap", "Tom", "Rim" });
  configureCombo(modeBox, { "Throw", "Zone" });
  hostTempoButton.setButtonText("Use Host Tempo");
  hostTempoButton.setColour(juce::ToggleButton::textColourId, textDimColour);
  hostTempoButton.setColour(juce::ToggleButton::tickColourId, primaryColour);
  addAndMakeVisible(hostTempoButton);
  randomizeButton.setButtonText("Randomize");
  clearButton.setButtonText("Clear");
  addAndMakeVisible(randomizeButton);
  addAndMakeVisible(clearButton);

  bpmAttachment = std::make_unique<SliderAttachment>(processor.parameters, "bpm", bpmSlider);
  hostTempoAttachment = std::make_unique<ButtonAttachment>(processor.parameters, "hostTempo", hostTempoButton);
  gravityAttachment = std::make_unique<SliderAttachment>(processor.parameters, "gravity", gravitySlider);
  bounceAttachment = std::make_unique<SliderAttachment>(processor.parameters, "bounce", bounceSlider);
  frictionAttachment = std::make_unique<SliderAttachment>(processor.parameters, "friction", frictionSlider);
  reverbAttachment = std::make_unique<SliderAttachment>(processor.parameters, "reverb", reverbSlider);
  gainAttachment = std::make_unique<SliderAttachment>(processor.parameters, "gain", gainSlider);
  soundAttachment = std::make_unique<ComboAttachment>(processor.parameters, "sound", soundBox);
  modeAttachment = std::make_unique<ComboAttachment>(processor.parameters, "mode", modeBox);

  randomizeButton.onClick = [this] { randomize(); };
  clearButton.onClick = [this] { clearAll(); };
}

void RicochetAudioProcessorEditor::configureCombo(juce::ComboBox& box, const juce::StringArray& items)
{
  for (int i = 0; i < items.size(); ++i) box.addItem(items[i], i + 1);
  box.setColour(juce::ComboBox::backgroundColourId, juce::Colours::black.withAlpha(0.35f));
  box.setColour(juce::ComboBox::outlineColourId, primaryColour.withAlpha(0.35f));
  box.setColour(juce::ComboBox::textColourId, primaryColour);
  addAndMakeVisible(box);
}

void RicochetAudioProcessorEditor::configureSlider(juce::Slider& slider, juce::Label& label, const juce::String& text)
{
  slider.setSliderStyle(juce::Slider::LinearHorizontal);
  slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 54, 18);
  slider.setColour(juce::Slider::trackColourId, primaryColour.withAlpha(0.25f));
  slider.setColour(juce::Slider::thumbColourId, primaryColour);
  slider.setColour(juce::Slider::textBoxTextColourId, primaryColour);
  slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
  label.setText(text, juce::dontSendNotification);
  label.setJustificationType(juce::Justification::centred);
  label.setColour(juce::Label::textColourId, textDimColour);
  addAndMakeVisible(slider);
  addAndMakeVisible(label);
}

void RicochetAudioProcessorEditor::paint(juce::Graphics& g)
{
  g.fillAll(backgroundColour);
  g.setColour(juce::Colours::black.withAlpha(0.6f));
  g.fillRoundedRectangle(playArea.toFloat(), 10.0f);
  g.setColour(primaryColour.withAlpha(0.22f));
  g.drawRoundedRectangle(playArea.toFloat(), 10.0f, 1.0f);

  for (const auto& zone : zones)
  {
    g.setColour(hueForSound(zone.soundIndex).withAlpha(0.18f));
    g.fillRect(zone.bounds);
    g.setColour(hueForSound(zone.soundIndex));
    g.drawRect(zone.bounds, 1.5f);
  }

  for (const auto& ball : balls)
  {
    g.setColour(hueForSound(juce::Range<int>(0, 5).clip(static_cast<int>(processor.parameters.getRawParameterValue("sound")->load() * 5.0f))));
    g.fillEllipse(ball.x - ball.radius, ball.y - ball.radius, ball.radius * 2.0f, ball.radius * 2.0f);
  }

  if (isDragging)
  {
    g.setColour(primaryColour.withAlpha(0.5f));
    g.drawLine(static_cast<float>(dragStart.x), static_cast<float>(dragStart.y),
               static_cast<float>(dragCurrent.x), static_cast<float>(dragCurrent.y), 2.0f);
  }

  if (placingZone)
  {
    const auto x = std::min(placingZoneStart.x, dragCurrent.x);
    const auto y = std::min(placingZoneStart.y, dragCurrent.y);
    const auto w = std::abs(dragCurrent.x - placingZoneStart.x);
    const auto h = std::abs(dragCurrent.y - placingZoneStart.y);
    g.setColour(secondaryColour.withAlpha(0.5f));
    g.drawRect(juce::Rectangle<int>(x, y, w, h).toFloat(), 1.5f);
  }

  g.setFont(juce::FontOptions(28.0f, juce::Font::bold));
  g.setColour(primaryColour);
  g.drawText("RICOCHET", getLocalBounds().removeFromTop(58), juce::Justification::centred);
}

void RicochetAudioProcessorEditor::resized()
{
  auto bounds = getLocalBounds().reduced(16);
  bounds.removeFromTop(52);
  auto controls = bounds.removeFromBottom(120);
  playArea = bounds.reduced(0, 4);

  auto topControls = controls.removeFromTop(46);
  bpmSlider.setBounds(topControls.removeFromLeft(190).reduced(5));
  soundBox.setBounds(topControls.removeFromLeft(140).reduced(5));
  modeBox.setBounds(topControls.removeFromLeft(110).reduced(5));
  hostTempoButton.setBounds(topControls.removeFromLeft(140).reduced(5));
  randomizeButton.setBounds(topControls.removeFromLeft(110).reduced(5));
  clearButton.setBounds(topControls.removeFromLeft(80).reduced(5));

  auto sliderArea = controls;
  auto layoutSlider = [] (juce::Rectangle<int> area, juce::Label& label, juce::Slider& slider)
  {
    label.setBounds(area.removeFromTop(20));
    slider.setBounds(area);
  };
  layoutSlider(sliderArea.removeFromLeft(150).reduced(6), gravityLabel, gravitySlider);
  layoutSlider(sliderArea.removeFromLeft(150).reduced(6), bounceLabel, bounceSlider);
  layoutSlider(sliderArea.removeFromLeft(150).reduced(6), frictionLabel, frictionSlider);
  layoutSlider(sliderArea.removeFromLeft(150).reduced(6), reverbLabel, reverbSlider);
  layoutSlider(sliderArea.removeFromLeft(150).reduced(6), gainLabel, gainSlider);

  bpmLabel.setVisible(false);
}

void RicochetAudioProcessorEditor::mouseDown(const juce::MouseEvent& event)
{
  if (event.mods.isRightButtonDown())
  {
    for (auto it = balls.rbegin(); it != balls.rend(); ++it)
    {
      const auto dx = event.position.x - it->x;
      const auto dy = event.position.y - it->y;
      if (dx * dx + dy * dy < it->radius * it->radius)
      {
        balls.erase(std::next(it).base());
        return;
      }
    }
    for (auto it = zones.rbegin(); it != zones.rend(); ++it)
    {
      if (it->bounds.contains(event.position))
      {
        zones.erase(std::next(it).base());
        return;
      }
    }
    return;
  }

  isDragging = true;
  dragStart = event.getPosition();
  dragCurrent = dragStart;
  if (modeBox.getSelectedId() == 2)
  {
    placingZone = true;
    placingZoneStart = dragStart;
  }
  else
  {
    placingZone = false;
  }
  repaint();
}

void RicochetAudioProcessorEditor::mouseDrag(const juce::MouseEvent& event)
{
  if (!isDragging) return;
  dragCurrent = event.getPosition();
  repaint();
}

void RicochetAudioProcessorEditor::mouseUp(const juce::MouseEvent& event)
{
  if (placingZone)
  {
    const auto x = static_cast<float>(std::min(placingZoneStart.x, dragCurrent.x));
    const auto y = static_cast<float>(std::min(placingZoneStart.y, dragCurrent.y));
    const auto w = static_cast<float>(std::abs(dragCurrent.x - placingZoneStart.x));
    const auto h = static_cast<float>(std::abs(dragCurrent.y - placingZoneStart.y));
    Zone zone;
    zone.bounds = juce::Rectangle<float>(x, y, std::max(30.0f, w), std::max(30.0f, h));
    zone.soundIndex = static_cast<int>(processor.parameters.getRawParameterValue("sound")->load());
    zones.push_back(zone);
  }
  else
  {
    spawnBallsFromDrag();
  }
  isDragging = false;
  placingZone = false;
  (void)event;
  repaint();
}

void RicochetAudioProcessorEditor::spawnBallsFromDrag()
{
  if (playArea.isEmpty()) return;
  const auto dx = (dragCurrent.x - dragStart.x) * 0.15f;
  const auto dy = (dragCurrent.y - dragStart.y) * 0.15f;
  const auto speed = std::sqrt(dx * dx + dy * dy);
  auto vx = dx;
  auto vy = dy;
  if (speed > 20.0f) { vx *= 20.0f / speed; vy *= 20.0f / speed; }
  if (speed < 1.0f) { vx = (juce::Random::getSystemRandom().nextFloat() - 0.5f) * 6.0f; vy = -juce::Random::getSystemRandom().nextFloat() * 8.0f - 2.0f; }
  Ball ball;
  ball.x = static_cast<float>(dragStart.x);
  ball.y = static_cast<float>(dragStart.y);
  ball.vx = vx;
  ball.vy = vy;
  ball.radius = 14.0f + juce::Random::getSystemRandom().nextFloat() * 12.0f;
  balls.push_back(ball);
  processor.triggerSoundByIndex(static_cast<int>(processor.parameters.getRawParameterValue("sound")->load()), 0.3f);
}

void RicochetAudioProcessorEditor::stepPhysics(float dt)
{
  const auto gravity = static_cast<float>(processor.parameters.getRawParameterValue("gravity")->load()) * 60.0f;
  const auto bounce = static_cast<float>(processor.parameters.getRawParameterValue("bounce")->load());
  const auto friction = 1.0f - static_cast<float>(processor.parameters.getRawParameterValue("friction")->load());

  for (auto& ball : balls)
  {
    ball.vy += gravity * dt;
    ball.vx *= friction;
    ball.vy *= friction;
    ball.x += ball.vx * dt;
    ball.y += ball.vy * dt;

    if (ball.x - ball.radius < playArea.getX())
    {
      ball.x = static_cast<float>(playArea.getX()) + ball.radius;
      ball.vx = std::abs(ball.vx) * bounce;
      if (ball.vx * ball.vx + ball.vy * ball.vy > 1.0f)
        processor.triggerSoundByIndex(static_cast<int>(processor.parameters.getRawParameterValue("sound")->load()), std::min(1.0f, std::sqrt(ball.vx * ball.vx + ball.vy * ball.vy) / 15.0f));
    }
    if (ball.x + ball.radius > playArea.getRight())
    {
      ball.x = static_cast<float>(playArea.getRight()) - ball.radius;
      ball.vx = -std::abs(ball.vx) * bounce;
    }
    if (ball.y - ball.radius < playArea.getY())
    {
      ball.y = static_cast<float>(playArea.getY()) + ball.radius;
      ball.vy = std::abs(ball.vy) * bounce;
    }
    if (ball.y + ball.radius > playArea.getBottom())
    {
      ball.y = static_cast<float>(playArea.getBottom()) - ball.radius;
      ball.vy = -std::abs(ball.vy) * bounce;
    }

    for (const auto& zone : zones)
    {
      if (zone.bounds.contains(ball.x, ball.y) && (ball.vx * ball.vx + ball.vy * ball.vy) > 1.0f)
      {
        processor.triggerSoundByIndex(zone.soundIndex, std::min(1.0f, std::sqrt(ball.vx * ball.vx + ball.vy * ball.vy) / 15.0f));
      }
    }
  }

  balls.erase(std::remove_if(balls.begin(), balls.end(), [] (const Ball& ball) { return ball.x < -50.0f || ball.x > 5000.0f || ball.y > 5000.0f; }), balls.end());
}

void RicochetAudioProcessorEditor::clearAll()
{
  balls.clear();
  zones.clear();
  repaint();
}

void RicochetAudioProcessorEditor::randomize()
{
  clearAll();
  juce::Random r;
  for (int i = 0; i < 4 + r.nextInt(2); ++i)
  {
    Zone zone;
    const auto w = 40.0f + r.nextFloat() * 60.0f;
    const auto h = 40.0f + r.nextFloat() * 60.0f;
    zone.bounds = juce::Rectangle<float>(playArea.getX() + 20.0f + r.nextFloat() * std::max(1.0f, playArea.getWidth() - w - 40.0f),
                                         playArea.getY() + 60.0f + r.nextFloat() * std::max(1.0f, playArea.getHeight() - h - 120.0f), w, h);
    zone.soundIndex = r.nextInt(6);
    zones.push_back(zone);
  }
  for (int i = 0; i < 6 + r.nextInt(4); ++i)
  {
    Ball ball;
    ball.x = static_cast<float>(playArea.getX() + 20 + r.nextInt(playArea.getWidth() - 40));
    ball.y = static_cast<float>(playArea.getY() + 30 + r.nextInt(playArea.getHeight() / 2));
    ball.vx = (r.nextFloat() - 0.5f) * 12.0f;
    ball.vy = (r.nextFloat() - 0.5f) * 8.0f;
    ball.radius = 14.0f + r.nextFloat() * 12.0f;
    balls.push_back(ball);
  }
  repaint();
}

void RicochetAudioProcessorEditor::timerCallback()
{
  stepPhysics(1.0f / 60.0f);
  repaint();
}
