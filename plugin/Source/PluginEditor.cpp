#include "PluginEditor.h"

namespace
{
const juce::Colour backgroundColour { 0xff05080f };
const juce::Colour primaryColour { 0xff00f0ff };
const juce::Colour secondaryColour { 0xffff2d75 };
const juce::Colour textDimColour { 0xff7a8d99 };

float hueForSoundIndex(int index)
{
  const float hues[] = { 0.0f, 55.0f, 180.0f, 280.0f, 30.0f, 120.0f };
  return hues[juce::jlimit(0, 5, index)];
}

juce::Colour colourForHue(float hue, float shift = 0.0f)
{
  const auto wrapped = std::fmod(hue + shift + 360.0f, 360.0f) / 360.0f;
  return juce::Colour::fromHSV(wrapped, 1.0f, 1.0f, 1.0f);
}

juce::Colour colourForSound(int index, float shift = 0.0f)
{
  return colourForHue(hueForSoundIndex(index), shift);
}

juce::String soundLabel(int index)
{
  const juce::StringArray labels { "KI", "SN", "HH", "CL", "TO", "RI" };
  return labels[juce::jlimit(0, 5, index)];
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
  g.setColour(juce::Colours::black.withAlpha(0.72f));
  g.fillRoundedRectangle(playArea.toFloat(), 10.0f);
  g.setColour(primaryColour.withAlpha(0.22f));
  g.drawRoundedRectangle(playArea.toFloat(), 10.0f, 1.0f);

  g.saveState();
  g.reduceClipRegion(playArea);

  for (const auto& trail : trails)
  {
    g.setColour(colourForHue(trail.hue, hueShift).withAlpha(juce::jlimit(0.0f, 0.65f, trail.life * 0.55f)));
    g.fillEllipse(trail.x - trail.size * trail.life, trail.y - trail.size * trail.life, trail.size * trail.life * 2.0f, trail.size * trail.life * 2.0f);
  }

  for (const auto& ripple : ripples)
  {
    const auto colour = colourForHue(ripple.hue, hueShift);
    g.setColour(colour.withAlpha(ripple.alpha));
    g.drawEllipse(ripple.x - ripple.radius, ripple.y - ripple.radius, ripple.radius * 2.0f, ripple.radius * 2.0f, 2.0f + (1.0f - ripple.radius / ripple.maxRadius) * 3.0f);
    if (ripple.radius > 20.0f)
    {
      g.setColour(colour.brighter(0.4f).withAlpha(ripple.alpha * 0.35f));
      g.drawEllipse(ripple.x - ripple.radius * 0.6f, ripple.y - ripple.radius * 0.6f, ripple.radius * 1.2f, ripple.radius * 1.2f, 1.0f);
    }
  }

  for (const auto& zone : zones)
  {
    const auto colour = colourForHue(zone.hue, hueShift);
    g.setColour(colour.withAlpha(0.10f + zone.flash * 0.35f));
    g.fillRect(zone.bounds);
    g.setColour(colour.withAlpha(0.35f + zone.flash * 0.6f));
    g.drawRect(zone.bounds, 1.5f + zone.flash * 2.0f);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.setColour(colour.brighter(0.5f).withAlpha(0.55f + zone.flash * 0.45f));
    g.drawText(soundLabel(zone.soundIndex), zone.bounds.toNearestInt(), juce::Justification::centred);
  }

  for (const auto& ball : balls)
  {
    const auto colour = colourForHue(ball.hue, hueShift);
    const auto speed = std::sqrt(ball.vx * ball.vx + ball.vy * ball.vy);
    const auto speedGlow = juce::jlimit(0.0f, 1.0f, speed / 15.0f);
    g.setColour(colour.withAlpha(0.18f + speedGlow * 0.25f));
    g.fillEllipse(ball.x - ball.radius * (1.7f + speedGlow), ball.y - ball.radius * (1.7f + speedGlow), ball.radius * (3.4f + speedGlow * 2.0f), ball.radius * (3.4f + speedGlow * 2.0f));
    g.setColour(colour.brighter(0.35f).withAlpha(0.92f));
    g.fillEllipse(ball.x - ball.radius * 0.62f, ball.y - ball.radius * 0.62f, ball.radius * 1.24f, ball.radius * 1.24f);
    g.setFont(juce::FontOptions(std::max(8.0f, ball.radius * 0.48f), juce::Font::bold));
    g.setColour(juce::Colours::black.withAlpha(0.72f));
    g.drawText(soundLabel(ball.soundIndex), static_cast<int>(ball.x - ball.radius), static_cast<int>(ball.y - ball.radius * 0.5f), static_cast<int>(ball.radius * 2.0f), static_cast<int>(ball.radius), juce::Justification::centred);
  }

  g.restoreState();

  if (isDragging)
  {
    g.setColour(colourForSound(static_cast<int>(processor.parameters.getRawParameterValue("sound")->load()), hueShift).withAlpha(0.65f));
    g.drawLine(static_cast<float>(dragStart.x), static_cast<float>(dragStart.y),
               static_cast<float>(dragCurrent.x), static_cast<float>(dragCurrent.y), 2.0f);
  }

  if (placingZone)
  {
    const auto x = std::min(placingZoneStart.x, dragCurrent.x);
    const auto y = std::min(placingZoneStart.y, dragCurrent.y);
    const auto w = std::abs(dragCurrent.x - placingZoneStart.x);
    const auto h = std::abs(dragCurrent.y - placingZoneStart.y);
    g.setColour(colourForSound(static_cast<int>(processor.parameters.getRawParameterValue("sound")->load()), hueShift).withAlpha(0.65f));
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

  if (!playArea.contains(event.getPosition()))
    return;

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
    zone.hue = hueForSoundIndex(zone.soundIndex);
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
  const auto dx = (dragStart.x - dragCurrent.x) * 0.15f;
  const auto dy = (dragStart.y - dragCurrent.y) * 0.15f;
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
  ball.mass = ball.radius * ball.radius;
  ball.soundIndex = static_cast<int>(processor.parameters.getRawParameterValue("sound")->load());
  ball.hue = hueForSoundIndex(ball.soundIndex);
  balls.push_back(ball);
  addRipple(ball.x, ball.y, ball.hue, 0.3f);
  processor.triggerSoundByIndex(ball.soundIndex, 0.3f);
}

void RicochetAudioProcessorEditor::addRipple(float x, float y, float hue, float intensity)
{
  if (ripples.size() >= 80)
    ripples.erase(ripples.begin());

  Ripple ripple;
  ripple.x = x;
  ripple.y = y;
  ripple.hue = hue;
  ripple.maxRadius = 60.0f + intensity * 120.0f;
  ripple.alpha = 0.55f + intensity * 0.35f;
  ripple.speed = 2.0f + intensity * 4.0f;
  ripples.push_back(ripple);
}

void RicochetAudioProcessorEditor::addTrail(const Ball& ball)
{
  if (trails.size() >= 600)
    trails.erase(trails.begin());

  auto& random = juce::Random::getSystemRandom();
  Trail trail;
  trail.x = ball.x;
  trail.y = ball.y;
  trail.vx = -ball.vx * 0.2f + (random.nextFloat() - 0.5f) * 2.0f;
  trail.vy = -ball.vy * 0.2f + (random.nextFloat() - 0.5f) * 2.0f;
  trail.hue = ball.hue;
  trail.size = 2.0f + random.nextFloat() * 3.0f;
  trails.push_back(trail);
}

void RicochetAudioProcessorEditor::triggerCollision(Ball& ball, float x, float y, float speed)
{
  const auto velocity = juce::jlimit(0.0f, 1.0f, speed / 15.0f);
  processor.triggerSoundByIndex(ball.soundIndex, velocity);
  addRipple(x, y, ball.hue, velocity);
}

void RicochetAudioProcessorEditor::stepPhysics(float dt)
{
  const auto gravity = static_cast<float>(processor.parameters.getRawParameterValue("gravity")->load());
  const auto bounce = static_cast<float>(processor.parameters.getRawParameterValue("bounce")->load());
  const auto friction = 1.0f - static_cast<float>(processor.parameters.getRawParameterValue("friction")->load());
  constexpr float minTriggerSpeed = 0.8f;
  constexpr float maxSpeed = 25.0f;

  for (auto& ball : balls)
  {
    ball.wallCooldown = std::max(0.0f, ball.wallCooldown - dt);
    ball.zoneCooldown = std::max(0.0f, ball.zoneCooldown - dt);

    ball.vy += gravity * dt;
    ball.vx *= friction;
    ball.vy *= friction;

    const auto speedBeforeClamp = std::sqrt(ball.vx * ball.vx + ball.vy * ball.vy);
    if (speedBeforeClamp > maxSpeed)
    {
      const auto scale = maxSpeed / speedBeforeClamp;
      ball.vx *= scale;
      ball.vy *= scale;
    }

    ball.x += ball.vx * dt;
    ball.y += ball.vy * dt;

    bool wallHit = false;
    float hitX = ball.x;
    float hitY = ball.y;

    if (ball.x - ball.radius < playArea.getX())
    {
      ball.x = static_cast<float>(playArea.getX()) + ball.radius;
      ball.vx = std::abs(ball.vx) * bounce;
      wallHit = true;
      hitX = static_cast<float>(playArea.getX());
      hitY = ball.y;
    }
    if (ball.x + ball.radius > playArea.getRight())
    {
      ball.x = static_cast<float>(playArea.getRight()) - ball.radius;
      ball.vx = -std::abs(ball.vx) * bounce;
      wallHit = true;
      hitX = static_cast<float>(playArea.getRight());
      hitY = ball.y;
    }
    if (ball.y - ball.radius < playArea.getY())
    {
      ball.y = static_cast<float>(playArea.getY()) + ball.radius;
      ball.vy = std::abs(ball.vy) * bounce;
      wallHit = true;
      hitX = ball.x;
      hitY = static_cast<float>(playArea.getY());
    }
    if (ball.y + ball.radius > playArea.getBottom())
    {
      ball.y = static_cast<float>(playArea.getBottom()) - ball.radius;
      ball.vy = -std::abs(ball.vy) * bounce;
      wallHit = true;
      hitX = ball.x;
      hitY = static_cast<float>(playArea.getBottom());
    }

    const auto wallSpeed = std::sqrt(ball.vx * ball.vx + ball.vy * ball.vy);
    if (wallHit && ball.wallCooldown <= 0.0f && wallSpeed > minTriggerSpeed)
    {
      triggerCollision(ball, hitX, hitY, wallSpeed);
      ball.wallCooldown = 3.0f;
    }

    for (auto& zone : zones)
    {
      if (zone.bounds.contains(ball.x, ball.y) && ball.zoneCooldown <= 0.0f && wallSpeed > minTriggerSpeed)
      {
        ball.zoneCooldown = 7.0f;
        zone.flash = 1.0f;
        const auto velocity = juce::jlimit(0.0f, 1.0f, wallSpeed / 15.0f);
        processor.triggerSoundByIndex(zone.soundIndex, velocity);
        addRipple(zone.bounds.getCentreX(), zone.bounds.getCentreY(), zone.hue, velocity);
      }
    }

    if (wallSpeed > 2.0f)
      addTrail(ball);
  }

  for (size_t i = 0; i < balls.size(); ++i)
  {
    for (size_t j = i + 1; j < balls.size(); ++j)
    {
      auto& a = balls[i];
      auto& b = balls[j];
      const auto dx = b.x - a.x;
      const auto dy = b.y - a.y;
      const auto distance = std::sqrt(dx * dx + dy * dy);
      const auto minDistance = a.radius + b.radius;
      if (distance <= 0.0f || distance >= minDistance)
        continue;

      const auto nx = dx / distance;
      const auto ny = dy / distance;
      const auto overlap = (minDistance - distance) * 0.5f;
      a.x -= nx * overlap;
      a.y -= ny * overlap;
      b.x += nx * overlap;
      b.y += ny * overlap;

      const auto relVx = a.vx - b.vx;
      const auto relVy = a.vy - b.vy;
      const auto relDot = relVx * nx + relVy * ny;
      if (relDot <= 0.0f)
        continue;

      const auto totalMass = a.mass + b.mass;
      const auto impulse = (2.0f * relDot) / totalMass;
      a.vx -= impulse * b.mass * nx * bounce;
      a.vy -= impulse * b.mass * ny * bounce;
      b.vx += impulse * a.mass * nx * bounce;
      b.vy += impulse * a.mass * ny * bounce;

      if (a.wallCooldown <= 0.0f && b.wallCooldown <= 0.0f && relDot > minTriggerSpeed)
      {
        triggerCollision(a, (a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, relDot);
        a.wallCooldown = 3.0f;
        b.wallCooldown = 3.0f;
      }
    }
  }

  for (auto& zone : zones)
    zone.flash = zone.flash < 0.01f ? 0.0f : zone.flash * 0.92f;

  for (auto it = ripples.begin(); it != ripples.end();)
  {
    it->radius += it->speed * dt;
    it->alpha *= 0.97f;
    if (it->radius >= it->maxRadius || it->alpha < 0.01f)
      it = ripples.erase(it);
    else
      ++it;
  }

  for (auto it = trails.begin(); it != trails.end();)
  {
    it->x += it->vx * dt;
    it->y += it->vy * dt;
    it->life -= dt * 0.03f;
    if (it->life <= 0.0f)
      it = trails.erase(it);
    else
      ++it;
  }

  balls.erase(std::remove_if(balls.begin(), balls.end(), [] (const Ball& ball) { return ball.x < -50.0f || ball.x > 5000.0f || ball.y > 5000.0f; }), balls.end());
  hueShift = std::fmod(hueShift + dt * 0.3f, 360.0f);
}

void RicochetAudioProcessorEditor::clearAll()
{
  balls.clear();
  zones.clear();
  ripples.clear();
  trails.clear();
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
    zone.hue = hueForSoundIndex(zone.soundIndex);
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
    ball.mass = ball.radius * ball.radius;
    ball.soundIndex = r.nextInt(6);
    ball.hue = hueForSoundIndex(ball.soundIndex);
    balls.push_back(ball);
  }
  repaint();
}

void RicochetAudioProcessorEditor::timerCallback()
{
  stepPhysics(1.0f);
  repaint();
}
