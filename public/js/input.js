// input.js — Mouse/touch input handler for throwing balls and placing zones

const Input = (() => {
  let mode = 'throw'  // 'throw' or 'zone'
  let selectedSound = 'kick'

  // Drag state
  let isDragging = false
  let dragStartX = 0
  let dragStartY = 0
  let dragCurrentX = 0
  let dragCurrentY = 0

  // Zone placement state
  let isPlacingZone = false
  let zoneStartX = 0
  let zoneStartY = 0

  const THROW_SCALE = 0.15
  const MAX_THROW_SPEED = 20

  function init() {
    const canvas = document.getElementById('canvas')

    // Prevent context menu
    canvas.addEventListener('contextmenu', e => e.preventDefault())

    // --- Mouse events ---
    canvas.addEventListener('mousedown', e => {
      if (e.button === 2) {
        // Right-click: remove object at cursor
        Physics.removeAt(e.clientX, e.clientY)
        return
      }

      Audio.ensureRunning()

      if (mode === 'throw') {
        isDragging = true
        dragStartX = e.clientX
        dragStartY = e.clientY
        dragCurrentX = e.clientX
        dragCurrentY = e.clientY
      } else if (mode === 'zone') {
        isPlacingZone = true
        zoneStartX = e.clientX
        zoneStartY = e.clientY
        dragCurrentX = e.clientX
        dragCurrentY = e.clientY
      }
    })

    canvas.addEventListener('mousemove', e => {
      dragCurrentX = e.clientX
      dragCurrentY = e.clientY
    })

    canvas.addEventListener('mouseup', e => {
      if (isDragging) {
        isDragging = false
        const dx = dragStartX - dragCurrentX
        const dy = dragStartY - dragCurrentY
        let vx = dx * THROW_SCALE
        let vy = dy * THROW_SCALE
        const spd = Math.sqrt(vx * vx + vy * vy)
        if (spd > MAX_THROW_SPEED) {
          vx = (vx / spd) * MAX_THROW_SPEED
          vy = (vy / spd) * MAX_THROW_SPEED
        }

        // If barely dragged, add a small random velocity
        if (spd < 1) {
          vx = (Math.random() - 0.5) * 6
          vy = -Math.random() * 8 - 2
        }

        Physics.addBall(dragStartX, dragStartY, vx, vy, selectedSound)
        Audio.play(selectedSound, 0.3)  // preview sound on throw
      }

      if (isPlacingZone) {
        isPlacingZone = false
        const x = Math.min(zoneStartX, dragCurrentX)
        const y = Math.min(zoneStartY, dragCurrentY)
        const w = Math.abs(dragCurrentX - zoneStartX)
        const h = Math.abs(dragCurrentY - zoneStartY)

        // Minimum zone size
        const zw = Math.max(30, w)
        const zh = Math.max(30, h)

        Physics.addZone(x, y, zw, zh, selectedSound)
      }
    })

    // --- Touch events ---
    canvas.addEventListener('touchstart', e => {
      e.preventDefault()
      Audio.ensureRunning()

      const touch = e.touches[0]
      if (mode === 'throw') {
        isDragging = true
        dragStartX = touch.clientX
        dragStartY = touch.clientY
        dragCurrentX = touch.clientX
        dragCurrentY = touch.clientY
      } else if (mode === 'zone') {
        isPlacingZone = true
        zoneStartX = touch.clientX
        zoneStartY = touch.clientY
        dragCurrentX = touch.clientX
        dragCurrentY = touch.clientY
      }
    }, { passive: false })

    canvas.addEventListener('touchmove', e => {
      e.preventDefault()
      const touch = e.touches[0]
      dragCurrentX = touch.clientX
      dragCurrentY = touch.clientY
    }, { passive: false })

    canvas.addEventListener('touchend', e => {
      e.preventDefault()
      if (isDragging) {
        isDragging = false
        const dx = dragStartX - dragCurrentX
        const dy = dragStartY - dragCurrentY
        let vx = dx * THROW_SCALE
        let vy = dy * THROW_SCALE
        const spd = Math.sqrt(vx * vx + vy * vy)
        if (spd > MAX_THROW_SPEED) {
          vx = (vx / spd) * MAX_THROW_SPEED
          vy = (vy / spd) * MAX_THROW_SPEED
        }
        if (spd < 1) {
          vx = (Math.random() - 0.5) * 6
          vy = -Math.random() * 8 - 2
        }
        Physics.addBall(dragStartX, dragStartY, vx, vy, selectedSound)
        Audio.play(selectedSound, 0.3)
      }
      if (isPlacingZone) {
        isPlacingZone = false
        const x = Math.min(zoneStartX, dragCurrentX)
        const y = Math.min(zoneStartY, dragCurrentY)
        const w = Math.max(30, Math.abs(dragCurrentX - zoneStartX))
        const h = Math.max(30, Math.abs(dragCurrentY - zoneStartY))
        Physics.addZone(x, y, w, h, selectedSound)
      }
    }, { passive: false })
  }

  function setMode(m) { mode = m }
  function setSound(s) { selectedSound = s }
  function getMode() { return mode }
  function getSound() { return selectedSound }

  function getDragState() {
    return {
      isDragging,
      isPlacingZone,
      startX: isDragging ? dragStartX : zoneStartX,
      startY: isDragging ? dragStartY : zoneStartY,
      currentX: dragCurrentX,
      currentY: dragCurrentY
    }
  }

  return {
    init,
    setMode,
    setSound,
    getMode,
    getSound,
    getDragState
  }
})()
