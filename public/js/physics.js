// physics.js — Ball + Wall + Trigger Zone physics simulation

const Physics = (() => {
  const balls = []
  const zones = []
  const wallCollisions = []  // collected each frame for audio/visual triggers
  const zoneCollisions = []  // collected each frame

  // Tunable defaults (overwritten by HUD sliders)
  let gravity = 0.3
  let bounceFactor = 0.8
  let friction = 0.995

  const BALL_MIN_RADIUS = 12
  const BALL_MAX_RADIUS = 28
  const ZONE_DEFAULT_SIZE = 60
  const MAX_SPEED = 25
  const MIN_TRIGGER_SPEED = 0.8

  // --- Ball ---
  class Ball {
    constructor(x, y, vx, vy, sound, hue) {
      this.x = x
      this.y = y
      this.vx = vx
      this.vy = vy
      this.radius = BALL_MIN_RADIUS + Math.random() * (BALL_MAX_RADIUS - BALL_MIN_RADIUS)
      this.mass = this.radius * this.radius
      this.sound = sound || 'kick'
      this.hue = hue != null ? hue : Math.random() * 360
      this.alive = true
      this.age = 0
      this.lastWallHit = 0
      this.lastZoneHits = {}  // zoneId -> timestamp to debounce
    }

    speed() {
      return Math.sqrt(this.vx * this.vx + this.vy * this.vy)
    }
  }

  // --- Trigger Zone ---
  class Zone {
    constructor(x, y, w, h, sound, hue) {
      this.id = Date.now() + '_' + Math.random().toString(36).slice(2, 7)
      this.x = x
      this.y = y
      this.w = w || ZONE_DEFAULT_SIZE
      this.h = h || ZONE_DEFAULT_SIZE
      this.sound = sound || 'snare'
      this.hue = hue != null ? hue : Math.random() * 360
      this.flashIntensity = 0
      this.alive = true
    }

    contains(px, py) {
      return px >= this.x && px <= this.x + this.w &&
             py >= this.y && py <= this.y + this.h
    }

    center() {
      return { x: this.x + this.w / 2, y: this.y + this.h / 2 }
    }
  }

  // --- Simulation step ---
  function update(dt, canvasW, canvasH) {
    wallCollisions.length = 0
    zoneCollisions.length = 0
    const now = performance.now()

    for (const ball of balls) {
      if (!ball.alive) continue
      ball.age += dt

      // Gravity
      ball.vy += gravity * dt

      // Friction
      ball.vx *= friction
      ball.vy *= friction

      // Clamp speed
      const spd = ball.speed()
      if (spd > MAX_SPEED) {
        const scale = MAX_SPEED / spd
        ball.vx *= scale
        ball.vy *= scale
      }

      // Move
      ball.x += ball.vx * dt
      ball.y += ball.vy * dt

      // Wall collisions
      const wallDebounce = 50  // ms
      // Left
      if (ball.x - ball.radius < 0) {
        ball.x = ball.radius
        ball.vx = Math.abs(ball.vx) * bounceFactor
        if (now - ball.lastWallHit > wallDebounce && ball.speed() > MIN_TRIGGER_SPEED) {
          wallCollisions.push({ ball, wall: 'left', speed: ball.speed() })
          ball.lastWallHit = now
        }
      }
      // Right
      if (ball.x + ball.radius > canvasW) {
        ball.x = canvasW - ball.radius
        ball.vx = -Math.abs(ball.vx) * bounceFactor
        if (now - ball.lastWallHit > wallDebounce && ball.speed() > MIN_TRIGGER_SPEED) {
          wallCollisions.push({ ball, wall: 'right', speed: ball.speed() })
          ball.lastWallHit = now
        }
      }
      // Top
      if (ball.y - ball.radius < 0) {
        ball.y = ball.radius
        ball.vy = Math.abs(ball.vy) * bounceFactor
        if (now - ball.lastWallHit > wallDebounce && ball.speed() > MIN_TRIGGER_SPEED) {
          wallCollisions.push({ ball, wall: 'top', speed: ball.speed() })
          ball.lastWallHit = now
        }
      }
      // Bottom
      if (ball.y + ball.radius > canvasH) {
        ball.y = canvasH - ball.radius
        ball.vy = -Math.abs(ball.vy) * bounceFactor
        if (now - ball.lastWallHit > wallDebounce && ball.speed() > MIN_TRIGGER_SPEED) {
          wallCollisions.push({ ball, wall: 'bottom', speed: ball.speed() })
          ball.lastWallHit = now
        }
      }

      // Zone collisions
      for (const zone of zones) {
        if (!zone.alive) continue
        if (zone.contains(ball.x, ball.y)) {
          const debounce = 120
          const lastHit = ball.lastZoneHits[zone.id] || 0
          if (now - lastHit > debounce && ball.speed() > MIN_TRIGGER_SPEED) {
            zoneCollisions.push({ ball, zone, speed: ball.speed() })
            ball.lastZoneHits[zone.id] = now
            zone.flashIntensity = 1.0
          }
        }
      }
    }

    // Ball-ball collisions
    for (let i = 0; i < balls.length; i++) {
      for (let j = i + 1; j < balls.length; j++) {
        const a = balls[i], b = balls[j]
        if (!a.alive || !b.alive) continue
        const dx = b.x - a.x
        const dy = b.y - a.y
        const dist = Math.sqrt(dx * dx + dy * dy)
        const minDist = a.radius + b.radius
        if (dist < minDist && dist > 0) {
          // Separate
          const overlap = (minDist - dist) / 2
          const nx = dx / dist
          const ny = dy / dist
          a.x -= nx * overlap
          a.y -= ny * overlap
          b.x += nx * overlap
          b.y += ny * overlap

          // Elastic collision
          const relVx = a.vx - b.vx
          const relVy = a.vy - b.vy
          const relDot = relVx * nx + relVy * ny
          if (relDot > 0) {
            const totalMass = a.mass + b.mass
            const impulse = (2 * relDot) / totalMass
            a.vx -= impulse * b.mass * nx * bounceFactor
            a.vy -= impulse * b.mass * ny * bounceFactor
            b.vx += impulse * a.mass * nx * bounceFactor
            b.vy += impulse * a.mass * ny * bounceFactor

            const collisionSpeed = Math.abs(relDot)
            if (collisionSpeed > MIN_TRIGGER_SPEED) {
              wallCollisions.push({
                ball: a,
                otherBall: b,
                wall: 'ball',
                speed: collisionSpeed,
                x: (a.x + b.x) / 2,
                y: (a.y + b.y) / 2
              })
            }
          }
        }
      }
    }

    // Decay zone flash
    for (const zone of zones) {
      zone.flashIntensity *= 0.92
      if (zone.flashIntensity < 0.01) zone.flashIntensity = 0
    }

    // Remove dead objects
    for (let i = balls.length - 1; i >= 0; i--) {
      if (!balls[i].alive) balls.splice(i, 1)
    }
    for (let i = zones.length - 1; i >= 0; i--) {
      if (!zones[i].alive) zones.splice(i, 1)
    }
  }

  // --- Public API ---
  function addBall(x, y, vx, vy, sound) {
    const hue = soundHue(sound)
    const ball = new Ball(x, y, vx, vy, sound, hue)
    balls.push(ball)
    return ball
  }

  function addZone(x, y, w, h, sound) {
    const hue = soundHue(sound)
    const zone = new Zone(x, y, w, h, sound, hue)
    zones.push(zone)
    return zone
  }

  function soundHue(sound) {
    const map = {
      kick: 0,       // red
      snare: 55,     // yellow
      hihat: 180,    // cyan
      clap: 280,     // purple
      tom: 30,       // orange
      rim: 120       // green
    }
    return map[sound] != null ? map[sound] : Math.random() * 360
  }

  function clearAll() {
    balls.length = 0
    zones.length = 0
  }

  function removeAt(x, y) {
    // Check balls first
    for (let i = balls.length - 1; i >= 0; i--) {
      const b = balls[i]
      const dx = b.x - x, dy = b.y - y
      if (dx * dx + dy * dy < b.radius * b.radius) {
        b.alive = false
        return true
      }
    }
    // Check zones
    for (let i = zones.length - 1; i >= 0; i--) {
      if (zones[i].contains(x, y)) {
        zones[i].alive = false
        return true
      }
    }
    return false
  }

  function setGravity(v) { gravity = v }
  function setBounce(v) { bounceFactor = v }
  function setFriction(v) { friction = v }

  return {
    balls,
    zones,
    wallCollisions,
    zoneCollisions,
    update,
    addBall,
    addZone,
    clearAll,
    removeAt,
    setGravity,
    setBounce,
    setFriction,
    soundHue,
    ZONE_DEFAULT_SIZE
  }
})()
