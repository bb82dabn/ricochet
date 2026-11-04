// audio.js — Web Audio API drum synthesizer

const Audio = (() => {
  let ctx = null
  let masterGain = null

  function init() {
    if (ctx) return
    ctx = new (window.AudioContext || window.webkitAudioContext)()
    masterGain = ctx.createGain()
    masterGain.gain.value = 0.7
    masterGain.connect(ctx.destination)
  }

  function ensureRunning() {
    if (!ctx) init()
    if (ctx.state === 'suspended') ctx.resume()
  }

  // --- Sound generators ---
  // velocity: 0..1 normalized intensity

  function kick(velocity = 0.8) {
    ensureRunning()
    const t = ctx.currentTime
    const v = Math.min(1, velocity)

    const osc = ctx.createOscillator()
    const gain = ctx.createGain()
    osc.type = 'sine'
    osc.frequency.setValueAtTime(150 * (0.7 + v * 0.3), t)
    osc.frequency.exponentialRampToValueAtTime(30, t + 0.15)
    gain.gain.setValueAtTime(v * 1.0, t)
    gain.gain.exponentialRampToValueAtTime(0.001, t + 0.4)
    osc.connect(gain)
    gain.connect(masterGain)
    osc.start(t)
    osc.stop(t + 0.4)

    // Click transient
    const click = ctx.createOscillator()
    const clickGain = ctx.createGain()
    click.type = 'square'
    click.frequency.setValueAtTime(800, t)
    click.frequency.exponentialRampToValueAtTime(100, t + 0.02)
    clickGain.gain.setValueAtTime(v * 0.3, t)
    clickGain.gain.exponentialRampToValueAtTime(0.001, t + 0.03)
    click.connect(clickGain)
    clickGain.connect(masterGain)
    click.start(t)
    click.stop(t + 0.03)
  }

  function snare(velocity = 0.8) {
    ensureRunning()
    const t = ctx.currentTime
    const v = Math.min(1, velocity)

    // Body
    const osc = ctx.createOscillator()
    const oscGain = ctx.createGain()
    osc.type = 'triangle'
    osc.frequency.setValueAtTime(200, t)
    osc.frequency.exponentialRampToValueAtTime(100, t + 0.05)
    oscGain.gain.setValueAtTime(v * 0.5, t)
    oscGain.gain.exponentialRampToValueAtTime(0.001, t + 0.12)
    osc.connect(oscGain)
    oscGain.connect(masterGain)
    osc.start(t)
    osc.stop(t + 0.12)

    // Noise
    const noise = createNoise(0.15)
    const noiseGain = ctx.createGain()
    const noiseFilter = ctx.createBiquadFilter()
    noiseFilter.type = 'highpass'
    noiseFilter.frequency.value = 3000
    noiseGain.gain.setValueAtTime(v * 0.6, t)
    noiseGain.gain.exponentialRampToValueAtTime(0.001, t + 0.15)
    noise.connect(noiseFilter)
    noiseFilter.connect(noiseGain)
    noiseGain.connect(masterGain)
    noise.start(t)
    noise.stop(t + 0.15)
  }

  function hihat(velocity = 0.6) {
    ensureRunning()
    const t = ctx.currentTime
    const v = Math.min(1, velocity)

    const noise = createNoise(0.08)
    const gain = ctx.createGain()
    const filter = ctx.createBiquadFilter()
    filter.type = 'bandpass'
    filter.frequency.value = 10000
    filter.Q.value = 1.5
    gain.gain.setValueAtTime(v * 0.35, t)
    gain.gain.exponentialRampToValueAtTime(0.001, t + 0.08)
    noise.connect(filter)
    filter.connect(gain)
    gain.connect(masterGain)
    noise.start(t)
    noise.stop(t + 0.08)
  }

  function clap(velocity = 0.7) {
    ensureRunning()
    const t = ctx.currentTime
    const v = Math.min(1, velocity)

    // Multiple noise bursts for that flammy clap feel
    for (let i = 0; i < 3; i++) {
      const offset = i * 0.01
      const noise = createNoise(0.12)
      const gain = ctx.createGain()
      const filter = ctx.createBiquadFilter()
      filter.type = 'bandpass'
      filter.frequency.value = 2500
      filter.Q.value = 2
      gain.gain.setValueAtTime(0, t + offset)
      gain.gain.linearRampToValueAtTime(v * 0.4, t + offset + 0.005)
      gain.gain.exponentialRampToValueAtTime(0.001, t + offset + 0.12)
      noise.connect(filter)
      filter.connect(gain)
      gain.connect(masterGain)
      noise.start(t + offset)
      noise.stop(t + offset + 0.12)
    }
  }

  function tom(velocity = 0.8) {
    ensureRunning()
    const t = ctx.currentTime
    const v = Math.min(1, velocity)

    const osc = ctx.createOscillator()
    const gain = ctx.createGain()
    osc.type = 'sine'
    osc.frequency.setValueAtTime(120 + v * 60, t)
    osc.frequency.exponentialRampToValueAtTime(50, t + 0.2)
    gain.gain.setValueAtTime(v * 0.7, t)
    gain.gain.exponentialRampToValueAtTime(0.001, t + 0.25)
    osc.connect(gain)
    gain.connect(masterGain)
    osc.start(t)
    osc.stop(t + 0.25)
  }

  function rim(velocity = 0.6) {
    ensureRunning()
    const t = ctx.currentTime
    const v = Math.min(1, velocity)

    const osc = ctx.createOscillator()
    const gain = ctx.createGain()
    osc.type = 'square'
    osc.frequency.setValueAtTime(800, t)
    gain.gain.setValueAtTime(v * 0.3, t)
    gain.gain.exponentialRampToValueAtTime(0.001, t + 0.04)
    osc.connect(gain)
    gain.connect(masterGain)
    osc.start(t)
    osc.stop(t + 0.04)

    // Resonant body
    const osc2 = ctx.createOscillator()
    const gain2 = ctx.createGain()
    osc2.type = 'triangle'
    osc2.frequency.setValueAtTime(350, t)
    gain2.gain.setValueAtTime(v * 0.15, t)
    gain2.gain.exponentialRampToValueAtTime(0.001, t + 0.06)
    osc2.connect(gain2)
    gain2.connect(masterGain)
    osc2.start(t)
    osc2.stop(t + 0.06)
  }

  // --- Helpers ---
  function createNoise(duration) {
    const bufferSize = ctx.sampleRate * duration
    const buffer = ctx.createBuffer(1, bufferSize, ctx.sampleRate)
    const data = buffer.getChannelData(0)
    for (let i = 0; i < bufferSize; i++) {
      data[i] = Math.random() * 2 - 1
    }
    const source = ctx.createBufferSource()
    source.buffer = buffer
    return source
  }

  // Play a sound by name
  function play(name, velocity) {
    const sounds = { kick, snare, hihat, clap, tom, rim }
    const fn = sounds[name]
    if (fn) fn(velocity)
  }

  return {
    init,
    ensureRunning,
    play,
    kick,
    snare,
    hihat,
    clap,
    tom,
    rim
  }
})()
