// game.js — Main game loop, wires everything together

;(function () {
  const canvas = document.getElementById('canvas')
  const DT = 1  // fixed timestep multiplier
  const SETTINGS_STORAGE_KEY = 'ricochet.settings.v1'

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
  const gravityValue = document.getElementById('gravity-value')
  const bounceValue = document.getElementById('bounce-value')
  const frictionValue = document.getElementById('friction-value')
  const soundSelect = document.getElementById('sound-select')
  const modeSelect = document.getElementById('mode-select')
  const btnPlay = document.getElementById('btn-play')
  const btnClear = document.getElementById('btn-clear')
  const btnRandomize = document.getElementById('btn-randomize')
  const ballCountEl = document.getElementById('ball-count')
  const zoneCountEl = document.getElementById('zone-count')
  const hintEl = document.getElementById('hint')

  function clampNumber(value, min, max, fallback) {
    const num = Number(value)
    if (!Number.isFinite(num)) return fallback
    return Math.max(min, Math.min(max, num))
  }

  function persistSettings() {
    try {
      localStorage.setItem(SETTINGS_STORAGE_KEY, JSON.stringify({
        version: 1,
        bpm: parseInt(bpmSlider.value),
        gravity: parseInt(gravitySlider.value),
        bounce: parseInt(bounceSlider.value),
        friction: parseInt(frictionSlider.value),
        sound: soundSelect.value,
        mode: modeSelect.value
      }))
    } catch (err) {
      console.warn('Failed to persist settings:', err)
    }
  }

  function loadPersistedSettings() {
    try {
      const raw = localStorage.getItem(SETTINGS_STORAGE_KEY)
      if (!raw) return
      const parsed = JSON.parse(raw)

      bpmSlider.value = clampNumber(parsed.bpm, 60, 200, parseInt(bpmSlider.value))
      gravitySlider.value = clampNumber(parsed.gravity, 0, 100, parseInt(gravitySlider.value))
      bounceSlider.value = clampNumber(parsed.bounce, 10, 100, parseInt(bounceSlider.value))
      frictionSlider.value = clampNumber(parsed.friction, 0, 100, parseInt(frictionSlider.value))

      if (typeof parsed.sound === 'string' && Array.from(soundSelect.options).some(opt => opt.value === parsed.sound)) {
        soundSelect.value = parsed.sound
      }
      if (typeof parsed.mode === 'string' && Array.from(modeSelect.options).some(opt => opt.value === parsed.mode)) {
        modeSelect.value = parsed.mode
      }
    } catch (err) {
      console.warn('Failed to load settings:', err)
      localStorage.removeItem(SETTINGS_STORAGE_KEY)
    }
  }

  function updateControlReadouts() {
    bpmDisplay.textContent = bpmSlider.value + ' BPM'
    gravityValue.textContent = gravitySlider.value + '%'
    bounceValue.textContent = bounceSlider.value + '%'
    frictionValue.textContent = frictionSlider.value + '%'
    hintEl.textContent = modeSelect.value === 'zone'
      ? 'Drag to place a trigger zone. Right-click removes objects.'
      : 'Click and drag to throw. Right-click removes objects.'
  }

  function applyControls() {
    Clock.setBPM(parseInt(bpmSlider.value))
    Physics.setGravity(parseInt(gravitySlider.value) / 100)
    Physics.setBounce(parseInt(bounceSlider.value) / 100)
    Physics.setFriction(1 - parseInt(frictionSlider.value) / 1000)
    Input.setSound(soundSelect.value)
    Input.setMode(modeSelect.value)
    updateControlReadouts()
  }

  loadPersistedSettings()
  applyControls()

  bpmSlider.addEventListener('input', () => {
    Clock.setBPM(parseInt(bpmSlider.value))
    updateControlReadouts()
    persistSettings()
  })

  gravitySlider.addEventListener('input', () => {
    Physics.setGravity(parseInt(gravitySlider.value) / 100)
    updateControlReadouts()
    persistSettings()
  })

  bounceSlider.addEventListener('input', () => {
    Physics.setBounce(parseInt(bounceSlider.value) / 100)
    updateControlReadouts()
    persistSettings()
  })

  frictionSlider.addEventListener('input', () => {
    Physics.setFriction(1 - parseInt(frictionSlider.value) / 1000)
    updateControlReadouts()
    persistSettings()
  })

  soundSelect.addEventListener('change', () => {
    Input.setSound(soundSelect.value)
    persistSettings()
  })

  modeSelect.addEventListener('change', () => {
    Input.setMode(modeSelect.value)
    updateControlReadouts()
    persistSettings()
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
      const zx = Math.random() * Math.max(1, W - zw - 100) + 50
      const zy = Math.random() * Math.max(1, H - zh - 220) + 80  // avoid bottom HUD
      const sound = sounds[Math.floor(Math.random() * sounds.length)]
      Physics.addZone(zx, zy, zw, zh, sound)
    }

    // Add 5-10 random balls
    const numBalls = 5 + Math.floor(Math.random() * 6)
    for (let i = 0; i < numBalls; i++) {
      const bx = Math.random() * Math.max(1, W - 100) + 50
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
