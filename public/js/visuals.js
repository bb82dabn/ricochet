// visuals.js — Psychedelic visual renderer with trails, ripples, and color shifting

const Visuals = (() => {
  let canvas, ctxV
  let W, H
  let hueShift = 0
  const ripples = []
  const trails = []
  const MAX_RIPPLES = 80
  const MAX_TRAILS = 600

  function init(canvasEl) {
    canvas = canvasEl
    ctxV = canvas.getContext('2d')
    resize()
  }

  function resize() {
    W = window.innerWidth
    H = window.innerHeight
    canvas.width = W
    canvas.height = H
  }

  function getSize() { return { W, H } }

  // --- Ripple effect ---
  function addRipple(x, y, hue, intensity) {
    if (ripples.length >= MAX_RIPPLES) ripples.shift()
    ripples.push({
      x, y,
      radius: 5,
      maxRadius: 60 + intensity * 120,
      alpha: 0.6 + intensity * 0.4,
      hue: hue || 0,
      speed: 2 + intensity * 4
    })
  }

  // --- Trail particles ---
  function addTrail(x, y, vx, vy, hue) {
    if (trails.length >= MAX_TRAILS) trails.shift()
    trails.push({
      x, y,
      vx: vx * 0.2 + (Math.random() - 0.5) * 2,
      vy: vy * 0.2 + (Math.random() - 0.5) * 2,
      alpha: 0.8,
      hue: hue || 0,
      size: 2 + Math.random() * 3,
      life: 1.0
    })
  }

  // --- Main render ---
  function render(dt, beatPhase, beat) {
    hueShift += dt * 0.3  // Slow global hue rotation

    // Psychedelic fading trail effect
    ctxV.globalCompositeOperation = 'source-over'
    ctxV.fillStyle = `rgba(0, 0, 0, 0.12)`
    ctxV.fillRect(0, 0, W, H)

    // Beat pulse background flash
    if (beatPhase < 0.08) {
      const pulseAlpha = (1 - beatPhase / 0.08) * 0.04
      const pulseHue = (beat * 90 + hueShift) % 360
      ctxV.fillStyle = `hsla(${pulseHue}, 100%, 50%, ${pulseAlpha})`
      ctxV.fillRect(0, 0, W, H)
    }

    ctxV.globalCompositeOperation = 'lighter'

    // Render trails
    for (let i = trails.length - 1; i >= 0; i--) {
      const t = trails[i]
      t.x += t.vx * dt
      t.y += t.vy * dt
      t.life -= dt * 0.03
      t.alpha = t.life * 0.6

      if (t.life <= 0) {
        trails.splice(i, 1)
        continue
      }

      const th = (t.hue + hueShift) % 360
      ctxV.fillStyle = `hsla(${th}, 100%, 60%, ${t.alpha})`
      ctxV.beginPath()
      ctxV.arc(t.x, t.y, t.size * t.life, 0, Math.PI * 2)
      ctxV.fill()
    }

    // Render ripples
    for (let i = ripples.length - 1; i >= 0; i--) {
      const r = ripples[i]
      r.radius += r.speed * dt
      r.alpha *= 0.97

      if (r.radius >= r.maxRadius || r.alpha < 0.01) {
        ripples.splice(i, 1)
        continue
      }

      const rh = (r.hue + hueShift) % 360
      const progress = r.radius / r.maxRadius
      const lineWidth = 2 + (1 - progress) * 4

      ctxV.strokeStyle = `hsla(${rh}, 100%, 60%, ${r.alpha})`
      ctxV.lineWidth = lineWidth
      ctxV.beginPath()
      ctxV.arc(r.x, r.y, r.radius, 0, Math.PI * 2)
      ctxV.stroke()

      // Secondary inner ripple
      if (r.radius > 20) {
        ctxV.strokeStyle = `hsla(${(rh + 40) % 360}, 100%, 70%, ${r.alpha * 0.4})`
        ctxV.lineWidth = 1
        ctxV.beginPath()
        ctxV.arc(r.x, r.y, r.radius * 0.6, 0, Math.PI * 2)
        ctxV.stroke()
      }
    }

    // Render trigger zones
    ctxV.globalCompositeOperation = 'source-over'
    for (const zone of Physics.zones) {
      if (!zone.alive) continue
      const zh = (zone.hue + hueShift) % 360
      const flash = zone.flashIntensity

      // Zone background
      ctxV.fillStyle = `hsla(${zh}, 80%, 40%, ${0.08 + flash * 0.35})`
      ctxV.fillRect(zone.x, zone.y, zone.w, zone.h)

      // Zone border
      ctxV.strokeStyle = `hsla(${zh}, 100%, 60%, ${0.3 + flash * 0.7})`
      ctxV.lineWidth = 1 + flash * 3
      ctxV.strokeRect(zone.x, zone.y, zone.w, zone.h)

      // Zone label
      ctxV.fillStyle = `hsla(${zh}, 100%, 80%, ${0.4 + flash * 0.6})`
      ctxV.font = '10px Courier New'
      ctxV.textAlign = 'center'
      ctxV.fillText(zone.sound.toUpperCase(), zone.x + zone.w / 2, zone.y + zone.h / 2 + 4)

      // Flash glow
      if (flash > 0.1) {
        ctxV.shadowColor = `hsla(${zh}, 100%, 60%, ${flash})`
        ctxV.shadowBlur = flash * 30
        ctxV.strokeRect(zone.x, zone.y, zone.w, zone.h)
        ctxV.shadowBlur = 0
        ctxV.shadowColor = 'transparent'
      }
    }

    // Render balls
    ctxV.globalCompositeOperation = 'lighter'
    for (const ball of Physics.balls) {
      if (!ball.alive) continue
      const bh = (ball.hue + hueShift) % 360
      const speed = ball.speed()
      const speedGlow = Math.min(1, speed / 15)

      // Glow
      const gradient = ctxV.createRadialGradient(
        ball.x, ball.y, 0,
        ball.x, ball.y, ball.radius * (1.5 + speedGlow)
      )
      gradient.addColorStop(0, `hsla(${bh}, 100%, 70%, ${0.8 + speedGlow * 0.2})`)
      gradient.addColorStop(0.5, `hsla(${bh}, 100%, 50%, ${0.3 + speedGlow * 0.3})`)
      gradient.addColorStop(1, `hsla(${bh}, 100%, 40%, 0)`)

      ctxV.fillStyle = gradient
      ctxV.beginPath()
      ctxV.arc(ball.x, ball.y, ball.radius * (1.5 + speedGlow), 0, Math.PI * 2)
      ctxV.fill()

      // Core
      ctxV.fillStyle = `hsla(${bh}, 100%, 80%, 0.9)`
      ctxV.beginPath()
      ctxV.arc(ball.x, ball.y, ball.radius * 0.6, 0, Math.PI * 2)
      ctxV.fill()

      // Sound label inside ball
      ctxV.globalCompositeOperation = 'source-over'
      ctxV.fillStyle = `hsla(${bh}, 30%, 15%, 0.7)`
      ctxV.font = `${Math.max(8, ball.radius * 0.5)}px Courier New`
      ctxV.textAlign = 'center'
      ctxV.textBaseline = 'middle'
      ctxV.fillText(ball.sound.slice(0, 2).toUpperCase(), ball.x, ball.y)
      ctxV.globalCompositeOperation = 'lighter'

      // Speed trail particles
      if (speed > 2) {
        addTrail(ball.x, ball.y, -ball.vx, -ball.vy, ball.hue)
      }
    }

    // Reset composite
    ctxV.globalCompositeOperation = 'source-over'
  }

  // --- Drag preview ---
  function renderDragLine(startX, startY, endX, endY, sound) {
    const hue = Physics.soundHue(sound)
    const h = (hue + hueShift) % 360

    ctxV.globalCompositeOperation = 'lighter'
    ctxV.strokeStyle = `hsla(${h}, 100%, 60%, 0.5)`
    ctxV.lineWidth = 2
    ctxV.setLineDash([6, 4])
    ctxV.beginPath()
    ctxV.moveTo(startX, startY)
    ctxV.lineTo(endX, endY)
    ctxV.stroke()
    ctxV.setLineDash([])

    // Arrowhead
    const dx = endX - startX
    const dy = endY - startY
    const len = Math.sqrt(dx * dx + dy * dy)
    if (len > 10) {
      const nx = dx / len
      const ny = dy / len
      // Draw where the ball will launch (opposite direction)
      const launchX = startX - nx * 20
      const launchY = startY - ny * 20
      ctxV.fillStyle = `hsla(${h}, 100%, 60%, 0.6)`
      ctxV.beginPath()
      ctxV.arc(startX, startY, 6, 0, Math.PI * 2)
      ctxV.fill()
    }

    ctxV.globalCompositeOperation = 'source-over'
  }

  // --- Zone placement preview ---
  function renderZonePreview(x, y, w, h, sound) {
    const hue = Physics.soundHue(sound)
    const zh = (hue + hueShift) % 360

    ctxV.strokeStyle = `hsla(${zh}, 100%, 60%, 0.5)`
    ctxV.lineWidth = 2
    ctxV.setLineDash([8, 4])
    ctxV.strokeRect(x, y, w, h)
    ctxV.setLineDash([])

    ctxV.fillStyle = `hsla(${zh}, 80%, 40%, 0.15)`
    ctxV.fillRect(x, y, w, h)
  }

  return {
    init,
    resize,
    getSize,
    render,
    addRipple,
    addTrail,
    renderDragLine,
    renderZonePreview
  }
})()
