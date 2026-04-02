// game.js — Main game loop, wires everything together

;(function () {
  const canvas = document.getElementById('canvas')
  const DT = 1  // fixed timestep multiplier

  // --- Init subsystems ---
  Visuals.init(canvas)
  Input.init()
  Audio.init()

  // --- Beat indicator dots ---
  const beatIndicator = document.getElementById('beat-indicator')
  for (let i = 0; i < 4; i++) {
    const dot = document.createElement('span')
    dot.className = 'beat-dot'
    beatIndicator.appendChild(dot)
  }
  const beatDots = beatIndicator.querySelectorAll('.beat-dot')

  Clock.onBeat(beat => {
    beatDots.forEach((d, i) => { d.classList.toggle('active', i === beat) })
  })

  // --- Wire collision events to audio via clock quantization ---
  Clock.onHit(event => {
    const velocity = Math.min(1, event.speed / 15)
    const sound = event.zone ? event.zone.sound : event.ball.sound

    Audio.play(sound, velocity)

    // Visual ripple at collision point
    const rx = event.zone ? event.zone.center().x : (event.x != null ? event.x : event.ball.x)
    const ry = event.zone ? event.zone.center().y : (event.y != null ? event.y : event.ball.y)
    const hue = event.zone ? event.zone.hue : event.ball.hue
    Visuals.addRipple(rx, ry, hue, velocity)
  })

  // --- HUD wiring ---
  const bpmSlider = document.getElementById('bpm-slider')
  const bpmDisplay = document.getElementById('bpm-display')
  const gravitySlider = document.getElementById('gravity-slider')
  const bounceSlider = document.getElementById('bounce-slider')
  const frictionSlider = document.getElementById('friction-slider')
  const soundSelect = document.getElementById('sound-select')
  const modeSelect = document.getElementById('mode-select')
  const btnPlay = document.getElementById('btn-play')
  const btnClear = document.getElementById('btn-clear')
  const btnRandomize = document.getElementById('btn-randomize')
  const ballCountEl = document.getElementById('ball-count')
  const zoneCountEl = document.getElementById('zone-count')

  bpmSlider.addEventListener('input', () => {
    Clock.setBPM(parseInt(bpmSlider.value))
    bpmDisplay.textContent = bpmSlider.value + ' BPM'
  })

  gravitySlider.addEventListener('input', () => {
    Physics.setGravity(parseInt(gravitySlider.value) / 100)
  })

  bounceSlider.addEventListener('input', () => {
    Physics.setBounce(parseInt(bounceSlider.value) / 100)
  })

  frictionSlider.addEventListener('input', () => {
    Physics.setFriction(1 - parseInt(frictionSlider.value) / 1000)
  })

  soundSelect.addEventListener('change', () => {
    Input.setSound(soundSelect.value)
  })

  modeSelect.addEventListener('change', () => {
    Input.setMode(modeSelect.value)
  })

  btnPlay.addEventListener('click', () => {
    Audio.ensureRunning()
    Clock.toggle()
    btnPlay.innerHTML = Clock.isPlaying() ? '&#10074;&#10074;' : '&#9654;'
  })

  btnClear.addEventListener('click', () => {
    Physics.clearAll()
  })

  btnRandomize.addEventListener('click', () => {
    Audio.ensureRunning()
    const { W, H } = Visuals.getSize()
    const sounds = ['kick', 'snare', 'hihat', 'clap', 'tom', 'rim']

    // Add 3-5 random zones
    const numZones = 3 + Math.floor(Math.random() * 3)
    for (let i = 0; i < numZones; i++) {
      const zw = 40 + Math.random() * 80
      const zh = 40 + Math.random() * 80
      const zx = Math.random() * (W - zw - 200) + 50  // avoid HUD
      const zy = Math.random() * (H - zh - 100) + 80
      const sound = sounds[Math.floor(Math.random() * sounds.length)]
      Physics.addZone(zx, zy, zw, zh, sound)
    }

    // Add 5-10 random balls
    const numBalls = 5 + Math.floor(Math.random() * 6)
    for (let i = 0; i < numBalls; i++) {
      const bx = Math.random() * (W - 200) + 50
      const by = Math.random() * (H * 0.4) + 80
      const bvx = (Math.random() - 0.5) * 12
      const bvy = (Math.random() - 0.5) * 8
      const sound = sounds[Math.floor(Math.random() * sounds.length)]
      Physics.addBall(bx, by, bvx, bvy, sound)
    }

    // Auto-play if stopped
    if (!Clock.isPlaying()) {
      Clock.start()
      btnPlay.innerHTML = '&#10074;&#10074;'
    }
  })

  // --- Resize handler ---
  window.addEventListener('resize', () => {
    Visuals.resize()
  })

  // --- Main loop ---
  let lastTime = performance.now()

  function loop(now) {
    const rawDt = (now - lastTime) / 16.67  // normalize to ~60fps
    const dt = Math.min(rawDt, 3) * DT      // cap to avoid spiral of death
    lastTime = now

    // Tick clock
    Clock.tick(now)

    // Update physics
    const { W, H } = Visuals.getSize()
    Physics.update(dt, W, H)

    // Collect collisions and enqueue them for quantized playback
    for (const col of Physics.wallCollisions) {
      Clock.enqueueHit(col)
    }
    for (const col of Physics.zoneCollisions) {
      Clock.enqueueHit(col)
    }

    // Render
    Visuals.render(dt, Clock.getBeatPhase(), Clock.getBeat())

    // Render drag/zone preview
    const drag = Input.getDragState()
    if (drag.isDragging) {
      Visuals.renderDragLine(drag.startX, drag.startY, drag.currentX, drag.currentY, Input.getSound())
    }
    if (drag.isPlacingZone) {
      const x = Math.min(drag.startX, drag.currentX)
      const y = Math.min(drag.startY, drag.currentY)
      const w = Math.abs(drag.currentX - drag.startX)
      const h = Math.abs(drag.currentY - drag.startY)
      Visuals.renderZonePreview(x, y, Math.max(30, w), Math.max(30, h), Input.getSound())
    }

    // Update HUD counters
    ballCountEl.textContent = 'Balls: ' + Physics.balls.length
    zoneCountEl.textContent = 'Zones: ' + Physics.zones.length

    requestAnimationFrame(loop)
  }

  // Start the clock automatically
  Clock.start()
  btnPlay.innerHTML = '&#10074;&#10074;'

  requestAnimationFrame(loop)
})()
