// clock.js — Grid-locked tempo system with quantization

const Clock = (() => {
  let bpm = 120
  let playing = false
  let beat = 0           // current beat index (0-3 for 4/4)
  let subdivision = 16   // quantize to 16th notes
  let subBeat = 0        // current subdivision index within a bar
  let lastTickTime = 0
  let beatPhase = 0      // 0..1 progress through current beat

  // Queue of collision events waiting to be quantized and fired
  const pendingHits = []

  // Callbacks
  const onBeatCallbacks = []
  const onHitCallbacks = []

  function msPerSubdivision() {
    // One bar = 4 beats. subdivisions per bar = subdivision.
    // ms per beat = 60000 / bpm
    // ms per subdivision = (4 beats per bar * ms per beat) / subdivision
    return (4 * 60000 / bpm) / subdivision
  }

  function msPerBeat() {
    return 60000 / bpm
  }

  function start() {
    playing = true
    lastTickTime = performance.now()
  }

  function stop() {
    playing = false
  }

  function toggle() {
    if (playing) stop()
    else start()
  }

  function setBPM(v) {
    bpm = Math.max(30, Math.min(300, v))
  }

  function getBPM() { return bpm }
  function isPlaying() { return playing }
  function getBeat() { return beat }
  function getBeatPhase() { return beatPhase }
  function getSubBeat() { return subBeat }

  // Enqueue a collision event for quantization
  function enqueueHit(event) {
    if (!playing) {
      // If clock is stopped, fire immediately (no quantization)
      for (const cb of onHitCallbacks) cb(event)
      return
    }
    pendingHits.push(event)
  }

  // Tick the clock — call each frame
  function tick(now) {
    if (!playing) return

    const elapsed = now - lastTickTime
    const subMs = msPerSubdivision()

    // Advance beat phase
    const beatMs = msPerBeat()
    beatPhase += elapsed / beatMs
    
    if (beatPhase >= 1.0) {
      beatPhase -= 1.0
      beat = (beat + 1) % 4

      // Fire beat callbacks
      for (const cb of onBeatCallbacks) cb(beat)
    }

    // Check if we've crossed a subdivision boundary
    const subElapsed = elapsed / subMs
    const prevSubBeat = subBeat
    subBeat = (subBeat + subElapsed) % subdivision

    // If we crossed a boundary, fire pending hits
    if (Math.floor(subBeat) !== Math.floor(prevSubBeat) || subElapsed >= 1) {
      // Fire all pending hits at this quantization point
      while (pendingHits.length > 0) {
        const hit = pendingHits.shift()
        for (const cb of onHitCallbacks) cb(hit)
      }
    }

    lastTickTime = now
  }

  function onBeat(cb) { onBeatCallbacks.push(cb) }
  function onHit(cb) { onHitCallbacks.push(cb) }

  return {
    start,
    stop,
    toggle,
    setBPM,
    getBPM,
    isPlaying,
    getBeat,
    getBeatPhase,
    getSubBeat,
    tick,
    enqueueHit,
    onBeat,
    onHit,
    msPerBeat
  }
})()
