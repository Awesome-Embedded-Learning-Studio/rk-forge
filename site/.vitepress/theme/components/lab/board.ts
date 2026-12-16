// Perspective board model. Coordinates are local drawing units, not a PCB footprint.
export const parts = [
  {
    name: 'RK3588',
    title: '主控芯片怎样启动 Linux？',
    href: '/tutorial/rk3588/00_platform',
    x: 495,
    y: 308,
    w: 226,
    h: 214,
    z: 32,
  },
  {
    name: 'LPDDR',
    title: '内存什么时候能用？',
    href: '/textbook/03-read-boot-log/01-power-on-to-login',
    x: 708,
    y: 255,
    w: 141,
    h: 213,
    z: 19,
  },
  {
    name: 'UART',
    title: '从串口收到第一帧数据',
    href: '/textbook/05-linux-applications/02-first-frame-from-serial',
    x: 883,
    y: 497,
    w: 134,
    h: 50,
    z: 71,
    pin: [909.5, 496.5],
  },
  {
    name: 'LAN',
    title: '用网线启动开发板',
    href: '/tutorial/rk3588/06_network',
    x: 74,
    y: 164,
    w: 188,
    h: 164,
    z: 123,
  },
  {
    name: 'USB 3.0',
    title: 'Linux 怎样识别板上的外设？',
    href: '/tutorial/rk3588/07_peripherals',
    x: 65,
    y: 432,
    w: 168,
    h: 216,
    z: 100,
  },
  {
    name: 'eMMC',
    title: '根文件系统里有什么？',
    href: '/tutorial/rk3588/05_rootfs',
    x: 286,
    y: 278,
    w: 130,
    h: 154,
    z: 18,
  },
  {
    name: 'DSI',
    title: '让液晶屏显示第一幅画面',
    href: '/tutorial/rk3588/03_lcd',
    x: 717,
    y: 570,
    w: 168,
    h: 66,
    z: 23,
  },
  {
    name: 'GPIO',
    title: 'Linux 怎么知道板子上接了什么？',
    href: '/textbook/03-read-boot-log/02-how-linux-knows-hardware',
    x: 534,
    y: 54,
    w: 510,
    h: 55,
    z: 71,
    pin: [696.5, 41.5],
  },
] as const

export type Point = { x: number; y: number }
export type View = { turn: number; tilt: number; zoom: number }
type Paint = string | Texture
type Texture = { width: number; height: number; pixels: Uint8ClampedArray; preview?: Texture }
type Brick = {
  x: number
  y: number
  w: number
  h: number
  z: number
  base: number
  top: Paint
  side: string
  front?: Paint
  left?: Paint
  part?: number
}
type Pen = CanvasRenderingContext2D
const W = 1024,
  H = 640,
  radius = 24
const silver = '#aeb5b4',
  black = '#141a20',
  gold = '#f3c06a'

function texture(w: number, h: number, paint: (c: Pen) => void) {
  const canvas = document.createElement('canvas')
  canvas.width = w * 2
  canvas.height = h * 2
  const c = canvas.getContext('2d')!
  c.scale(2, 2)
  paint(c)
  // Filter the supersampled silkscreen before it is mapped onto the model.
  const image = document.createElement('canvas')
  image.width = w
  image.height = h
  const target = image.getContext('2d')!
  target.drawImage(canvas, 0, 0, w, h)
  const result: Texture = { width: w, height: h, pixels: target.getImageData(0, 0, w, h).data }
  // Prefilter fine traces once, rather than sampling a full-size PCB on every drag.
  if (w >= 100 && h >= 60) {
    const width = Math.ceil(w / 2),
      height = Math.ceil(h / 2)
    target.clearRect(0, 0, w, h)
    target.imageSmoothingQuality = 'high'
    target.drawImage(canvas, 0, 0, width, height)
    result.preview = { width, height, pixels: target.getImageData(0, 0, width, height).data }
  }
  return result
}
function rect(c: Pen, x: number, y: number, w: number, h: number, color: string, r = 0) {
  c.fillStyle = color
  c.beginPath()
  c.roundRect(x, y, w, h, r)
  c.fill()
}
function print(c: Pen, text: string, x: number, y: number, size = 13, color = '#d9ede1') {
  c.fillStyle = color
  c.font = `bold ${size}px monospace`
  c.fillText(text, x, y)
}
function metal(c: Pen, w: number, h: number) {
  const g = c.createLinearGradient(0, 0, w, h)
  ;['#868f95', '#eef1e9', '#b5bfbe', '#fcfaf3', '#8e9a9f'].forEach((s, i) => g.addColorStop(i / 4, s))
  c.fillStyle = g
  c.fillRect(0, 0, w, h)
  c.strokeStyle = '#ffffffaa'
  c.lineWidth = 3
  c.strokeRect(2, 2, w - 4, h - 4)
}
function socket(w: number, h: number, kind: 'usb' | 'lan' | 'typec' | 'hdmi') {
  return texture(w, h, (c) => {
    metal(c, w, h)
    const r = kind === 'typec' ? 19 : 4
    rect(c, 5, 5, w - 10, h - 10, '#444d50', r)
    rect(c, 9, 9, w - 18, h - 18, '#10181d', r)
    if (kind === 'lan') {
      rect(c, 12, 7, 35, 18, '#d7ed75', 3)
      rect(c, w - 47, 7, 35, 18, '#ffb043', 3)
      rect(c, 25, 29, w - 50, 57, '#070c10')
      for (let i = 0; i < 8; i++) rect(c, 38 + i * 12, 71, 5, 28, gold)
    } else {
      rect(c, 15, h * 0.38, w - 30, h * 0.25, kind === 'usb' ? '#1879cf' : '#828e89', 3)
      for (let i = 0; i < 8; i++) rect(c, 19 + (i * (w - 40)) / 8, h * 0.53, 4, 4, gold)
    }
  })
}
function shield(w: number, h: number) {
  return texture(w, h, (c) => {
    metal(c, w, h)
    for (const y of [h * 0.2, h * 0.73]) {
      rect(c, 18, y, w * 0.35, 11, '#7c888e', 2)
      rect(c, 20, y + 2, w * 0.31, 9, '#cfd5d5', 2)
      rect(c, w - 34, y - 2, 8, 15, '#3c464b', 1)
    }
    c.strokeStyle = '#67747c99'
    c.strokeRect(w - 14, 3, 1, h - 6)
  })
}
function chip(w: number, h: number, text: string) {
  return texture(w, h, (c) => {
    const main = text === 'RK3588'
    const g = c.createLinearGradient(0, 0, w * 0.8, h)
    g.addColorStop(0, '#46494b')
    g.addColorStop(1, '#191c21')
    c.fillStyle = g
    c.fillRect(0, 0, w, h)
    c.strokeStyle = '#ffffff38'
    c.lineWidth = 2
    c.strokeRect(2, 2, w - 4, h - 4)
    rect(c, 9, 9, 7, 7, '#9ca4a1', 4)
    if (main) {
      print(c, 'Rockchip', 30, 67, 27, '#deded6')
      print(c, text, 27, 116, 41, '#f5f3e9')
      print(c, 'ARM64   8 CORE', 31, 145, 14, '#c3c6c4')
      print(c, 'AELS  /  3588', 31, 167, 12, '#969f9e')
      for (let i = 0; i < 100; i++)
        if ((i * 47) % 19 < 9)
          rect(c, w - 40 + (i % 10) * 2.6, h - 41 + Math.floor(i / 10) * 2.6, 2.3, 2.3, '#ddd')
    } else {
      print(c, text, 14, h / 2, 17, '#bcc6bf')
      print(c, 'K4  2X16', 14, h / 2 + 17, 10, '#98a6a2')
    }
  })
}

function model() {
  const pieces: Brick[] = []
  function box(
    x: number,
    y: number,
    w: number,
    h: number,
    z: number,
    top: Paint,
    side = '#20282c',
    extra: Partial<Brick> = {},
  ) {
    pieces.push({ x, y, w, h, z, base: 0, top, side, ...extra })
  }
  const pcb = texture(W, H, (c) => {
    let seed = 1517
    const random = () => (seed = (seed * 16807) % 2147483647) / 2147483647
    c.beginPath()
    c.roundRect(0, 0, W, H, radius)
    c.clip()
    const base = c.createLinearGradient(0, 0, W, H)
    base.addColorStop(0, '#1c6a60')
    base.addColorStop(0.58, '#125147')
    base.addColorStop(1, '#063c3b')
    c.fillStyle = base
    c.fillRect(0, 0, W, H)
    c.lineWidth = 1.6
    for (let i = 0; i < 260; i++) {
      const x = Math.floor(random() * 94) * 10,
        y = Math.floor(random() * 61) * 10
      const dx = 20 + random() * 130,
        bend = random() > 0.5 ? -45 : 45
      c.strokeStyle = i % 3 ? '#9fcf902e' : '#041f284d'
      c.beginPath()
      c.moveTo(x, y)
      c.lineTo(x + dx, y)
      c.lineTo(x + dx + 45, y + bend)
      c.lineTo(x + dx + 98, y + bend)
      c.stroke()
      rect(c, x - 2, y - 2, 5, 5, '#a8a568', 3)
      rect(c, x - 1, y - 1, 3, 3, '#132929', 2)
    }
    for (let i = 0; i < 3600; i++) rect(c, random() * W, random() * H, 1.4, 1.4, '#edfff922')
    c.strokeStyle = '#b5d9c9'
    c.beginPath()
    c.roundRect(7, 7, W - 14, H - 14, 20)
    c.stroke()
    for (const x of [42, W - 42])
      for (const y of [40, H - 40]) {
        rect(c, x - 24, y - 24, 48, 48, '#dfbb70', 24)
        rect(c, x - 16, y - 16, 32, 32, '#574e31', 16)
        rect(c, x - 14, y - 11, 28, 25, '#161f20', 14)
        for (let i = 0; i < 8; i++)
          rect(
            c,
            x + 20 * Math.cos((i * Math.PI) / 4) - 2,
            y + 20 * Math.sin((i * Math.PI) / 4) - 2,
            4,
            4,
            '#75582b',
            2,
          )
      }
    // Solder pads, passives and via fences are baked into the board once.
    function bank(x: number, y: number, cols: number, rows: number) {
      for (let i = 0; i < cols; i++)
        for (let j = 0; j < rows; j++) {
          const u = x + i * 27,
            v = y + j * 14
          rect(c, u, v, 20, 8, '#b5bfb2', 1)
          rect(c, u + 4, v - 1, 12, 10, random() < 0.45 ? '#be995e' : '#24282b', 1)
          rect(c, u + 4, v + 7, 12, 2, '#0007')
        }
    }
    bank(184, 90, 6, 5)
    bank(183, 206, 1, 19)
    bank(229, 376, 5, 4)
    bank(384, 109, 9, 4)
    bank(383, 439, 9, 4)
    bank(644, 380, 5, 4)
    bank(821, 93, 5, 3)
    bank(824, 319, 6, 5)
    bank(982, 145, 1, 12)
    bank(252, 482, 4, 6)
    bank(815, 542, 5, 3)
    bank(646, 465, 5, 3)
    for (let i = 0; i < 36; i++) {
      rect(c, 975, 105 + i * 12, 5, 5, '#a39058', 3)
      rect(c, 975, 106 + i * 12, 3, 3, '#152832', 2)
    }
    print(c, 'RK-FORGE', 95, 40, 31)
    print(c, 'DEVKIT  /  REV 01', 97, 59, 12)
    print(c, 'GPIO   01', 285, 100)
    print(c, '40', 772, 100)
    print(c, 'UART   GND   RX   TX', 813, 453, 13)
    print(c, 'PWR', 109, 568)
    print(c, 'HDMI', 321, 604)
    print(c, 'LCD  /  DSI', 682, 629)
    print(c, 'U1', 387, 189)
    print(c, 'U12', 650, 140)
    print(c, 'U8', 223, 192)
    print(c, 'RESET', 846, 64)
    print(c, 'MASK', 904, 64)
    print(c, 'AELS  •  RK3588', 807, 612, 15)
    parts.forEach(({ x, y, w, h }) => {
      c.strokeStyle = '#d5e4cbcc'
      c.strokeRect(x - w / 2 - 5, y - h / 2 - 5, w + 10, h + 10)
    })
    // Main package on a green substrate, eMMC, two DRAM packages.
    box(382, 201, 226, 214, 11, '#468373', '#152d2d', { part: 0 })
    box(391, 210, 208, 196, 32, chip(208, 196, 'RK3588'), black, { base: 11, part: 0 })
    box(221, 201, 130, 154, 18, chip(130, 154, 'eMMC'), black, { part: 5 })
    for (const y of [149, 260]) box(638, y, 141, 101, 19, chip(141, 101, 'LPDDR'), black, { part: 1 })
    for (const [x, y, n] of [
      [826, 163, 105],
      [298, 438, 34],
      [551, 526, 54],
      [152, 535, 30],
      [846, 388, 45],
    ]) {
      box(x, y, n, n, 18, '#303539', black)
      for (let i = 5; i < n - 2; i += 7)
        for (const k of [-6, n]) {
          rect(c, x + i, y + k, 3, 6, silver)
          rect(c, x + k, y + i, 6, 3, silver)
        }
    }
    // Plated headers. Each pin has its own vertical faces.
    function header(x: number, y: number, columns: number, rows: number, part: number) {
      box(x, y, columns * 25, rows * 25, 27, '#26292f', '#14181c', { part })
      for (let i = 0; i < columns; i++)
        for (let j = 0; j < rows; j++) {
          const u = x + i * 25,
            v = y + j * 25
          box(u + 3, v + 3, 19, 19, 29, '#49433a', black, { base: 27, part })
          box(u + 9, v + 9, 7, 7, 71, '#ffe09a', '#cb9241', { base: 29, part })
        }
    }
    header(284, 29, 20, 2, 7)
    header(822, 484, 5, 1, 2)
    // Edge connectors with recessed contact faces.
    box(-21, 82, 189, 164, 123, shield(189, 164), silver, { left: socket(164, 123, 'lan'), part: 3 })
    for (const y of [310, 424])
      box(-22, y, 170, 106, 100, shield(170, 106), silver, { left: socket(106, 100, 'usb'), part: 4 })
    box(100, 573, 133, 83, 43, shield(133, 83), silver, { front: socket(133, 43, 'typec') })
    box(376, 547, 142, 109, 55, shield(142, 109), silver, { front: socket(142, 55, 'hdmi') })
    box(633, 537, 168, 66, 23, '#f1e9d3', '#bdbaac', { part: 6 })
    box(638, 570, 158, 24, 28, '#35383c', black, { base: 23, part: 6 })
    for (let i = 0; i < 25; i++) box(648 + i * 5.7, 530, 3, 23, 26, gold, '#ad853d', { base: 23, part: 6 })
    for (const x of [847, 909]) {
      box(x, 13, 40, 35, 21, silver, '#696e70')
      box(x + 8, 19, 24, 23, 33, '#33373b', black, { base: 21 })
    }
    for (let i = 0; i < 3; i++) {
      const x = 193 + i * 37
      box(x, 468, 24, 42, 30, '#777c81', '#383c40')
      const u = 820 + i * 48
      rect(c, u, 286, 26, 12, silver, 2)
      c.shadowColor = i === 0 ? '#89ff99' : '#ff841a'
      c.shadowBlur = 26
      rect(c, u + 6, 284, 14, 16, i === 0 ? '#9effad' : '#ffb149', 2)
      c.shadowBlur = 0
    }
    // Ambient contact shadows sit under components, not on the screen plane.
    c.shadowColor = '#001416bb'
    c.shadowBlur = 19
    c.shadowOffsetY = 9
    c.shadowOffsetX = 4
    for (const p of pieces) if (!p.base) rect(c, p.x, p.y, p.w, p.h, '#082e27', 2)
  })
  return { pieces, pcb }
}

type Vertex = Point & { q: number }

// Rotate about the centre of the board, then divide by camera-space distance.
// q is proportional to inverse depth: nearer points have larger q.
function camera(turn: number, tilt: number) {
  const distance = 2300
  const co = Math.cos(turn),
    si = Math.sin(turn)
  const ct = Math.cos(tilt),
    st = Math.sin(tilt)
  return {
    x: W / 2 + distance * si * st,
    y: H / 2 + distance * co * st,
    project(x: number, y: number, z: number): Vertex {
      x -= W / 2
      y -= H / 2
      const near = x * si + y * co
      const q = distance / (distance - near * st - z * ct)
      return { x: (x * co - y * si) * q, y: (near * ct - z * st) * q, q }
    },
  }
}

// All faces and the hit-test share one depth buffer. This also handles a tall
// connector hiding part of a smaller chip without ordering the whole objects.
function frameBuffer(width: number, height: number, moving: boolean) {
  const image = new ImageData(width, height)
  const pixels = image.data
  const depth = new Float32Array(width * height)
  const ids = new Int8Array(width * height)
  function clear() {
    pixels.fill(0)
    depth.fill(0)
    ids.fill(-2)
  }
  function hit(x: number, y: number) {
    if (x < 0 || x >= width || y < 0 || y >= height) return -2
    return ids[Math.floor(y) * width + Math.floor(x)]
  }
  function markerVisible({ x, y, q }: Vertex, part: number, radius: number) {
    if (hit(x, y) !== part) return false
    // A sliver of chip showing through two sockets isn't room for a marker.
    // Don't let its white ring paint over the nearer connector.
    for (let i = 0; i < 8; i++) {
      const angle = (i * Math.PI) / 4
      const u = Math.floor(x + radius * Math.cos(angle))
      const v = Math.floor(y + radius * Math.sin(angle))
      if (u < 0 || u >= width || v < 0 || v >= height) return false
      const k = v * width + u
      if (ids[k] !== part && depth[k] > q * 1.025) return false
    }
    return true
  }
  // Scan a convex quad. Interpolate u/depth, v/depth and 1/depth in screen
  // space, then recover the texture coordinates at each pixel centre.
  function quad(points: Vertex[], paint: Paint, id = -1, light = 1) {
    const tex = typeof paint === 'string' ? null : moving && paint.preview ? paint.preview : paint
    const rgb = typeof paint === 'string' ? parseInt(paint.slice(1), 16) : 0
    const vertices = points.map(({ x, y, q }, i) => ({
      x,
      y,
      q,
      u: i === 1 || i === 2 ? q : 0,
      v: i >= 2 ? q : 0,
    }))
    const start = Math.max(0, Math.ceil(Math.min(...points.map((p) => p.y)) - 0.5))
    const end = Math.min(height, Math.ceil(Math.max(...points.map((p) => p.y)) - 0.5))
    for (let row = start; row < end; row++) {
      const y = row + 0.5
      let left = Infinity,
        right = -Infinity,
        lu = 0,
        lv = 0,
        lq = 0,
        ru = 0,
        rv = 0,
        rq = 0
      for (let k = 0; k < 4; k++) {
        const a = vertices[k],
          b = vertices[(k + 1) % 4]
        if (a.y > y === b.y > y) continue
        const t = (y - a.y) / (b.y - a.y)
        const x = a.x + (b.x - a.x) * t,
          q = a.q + (b.q - a.q) * t
        const u = a.u + (b.u - a.u) * t,
          v = a.v + (b.v - a.v) * t
        if (x < left) {
          left = x
          lu = u
          lv = v
          lq = q
        }
        if (x > right) {
          right = x
          ru = u
          rv = v
          rq = q
        }
      }
      if (right <= left) continue
      const first = Math.max(0, Math.ceil(left - 0.5)),
        last = Math.min(width, Math.ceil(right - 0.5))
      const inv = 1 / (right - left)
      for (let col = first; col < last; col++) {
        const index = row * width + col,
          t = (col + 0.5 - left) * inv,
          q = lq + (rq - lq) * t
        if (q < depth[index]) continue
        const at = 4 * index
        if (tex && moving) {
          const u = Math.min(tex.width - 1, Math.floor(((lu + (ru - lu) * t) * tex.width) / q))
          const v = Math.min(tex.height - 1, Math.floor(((lv + (rv - lv) * t) * tex.height) / q))
          const sample = (v * tex.width + u) * 4
          if (tex.pixels[sample + 3] < 128) continue
          pixels[at] = tex.pixels[sample] * light
          pixels[at + 1] = tex.pixels[sample + 1] * light
          pixels[at + 2] = tex.pixels[sample + 2] * light
        } else if (tex) {
          const u = Math.min(tex.width - 1, Math.max(0, ((lu + (ru - lu) * t) * tex.width) / q - 0.5))
          const v = Math.min(tex.height - 1, Math.max(0, ((lv + (rv - lv) * t) * tex.height) / q - 0.5))
          const x0 = Math.floor(u),
            y0 = Math.floor(v),
            fx = u - x0,
            fy = v - y0
          const a = (y0 * tex.width + x0) * 4,
            b = x0 === tex.width - 1 ? a : a + 4
          const dy = y0 === tex.height - 1 ? 0 : tex.width * 4
          const data = tex.pixels
          if (data[a + 3] < 128) continue
          for (let c = 0; c < 3; c++) {
            const upper = data[a + c] * (1 - fx) + data[b + c] * fx
            const lower = data[a + dy + c] * (1 - fx) + data[b + dy + c] * fx
            pixels[at + c] = (upper * (1 - fy) + lower * fy) * light
          }
        } else {
          pixels[at] = (rgb >> 16) * light
          pixels[at + 1] = ((rgb >> 8) & 255) * light
          pixels[at + 2] = (rgb & 255) * light
        }
        pixels[at + 3] = 255
        ids[index] = id
        depth[index] = q
      }
    }
  }
  return { image, clear, quad, hit, markerVisible }
}

export function boardRenderer(canvas: HTMLCanvasElement) {
  const ctx = canvas.getContext('2d')!
  const { pieces, pcb } = model()
  const reflection = texture(128, 64, (c) => metal(c, 128, 64))
  const rim = [
    [W - radius, H - radius],
    [radius, H - radius],
    [radius, radius],
    [W - radius, radius],
  ].flatMap(([x, y], corner) =>
    Array.from({ length: 9 }, (_, i) => {
      const angle = ((corner + i / 8) * Math.PI) / 2
      return { x: x + radius * Math.cos(angle), y: y + radius * Math.sin(angle) }
    }),
  )
  let buffer: ReturnType<typeof frameBuffer> | undefined
  const frames: Partial<Record<'drag' | 'still', ReturnType<typeof frameBuffer>>> = {}
  let ratio = 1
  function hit(x: number, y: number) {
    return buffer?.hit(x * ratio, y * ratio) ?? -2
  }
  function draw({ turn, tilt, zoom }: View, moving = false) {
    const width = canvas.clientWidth,
      height = canvas.clientHeight
    if (!width || !height) return
    // Keep the interaction buffer small and reuse both buffers across gestures.
    ratio = moving
      ? Math.min(1.4, Math.sqrt(220000 / (width * height)))
      : Math.min(Math.max(window.devicePixelRatio, 2), 2.5)
    const w = Math.round(width * ratio),
      h = Math.round(height * ratio)
    if (canvas.width !== w) canvas.width = w
    if (canvas.height !== h) canvas.height = h
    const key = moving ? 'drag' : 'still'
    const cached = frames[key]
    const frame =
      cached && cached.image.width === w && cached.image.height === h ? cached : frameBuffer(w, h, moving)
    frames[key] = buffer = frame
    frame.clear()
    const eye = camera(turn, tilt)
    // A projected face is not a parallelogram. Project all four corners,
    // including the connector tops, before fitting the view to the canvas.
    const faces: { corners: Vertex[]; paint: Paint; part?: number; light: number }[] = []
    let left = Infinity,
      right = -Infinity,
      top = Infinity,
      bottom = -Infinity
    function face(corners: Vertex[], paint: Paint, part?: number, light = 1) {
      for (const p of corners) {
        left = Math.min(left, p.x)
        right = Math.max(right, p.x)
        top = Math.min(top, p.y)
        bottom = Math.max(bottom, p.y)
      }
      faces.push({ corners, paint, part, light })
    }
    const project = eye.project
    for (const [i, a] of rim.entries()) {
      const b = rim[(i + 1) % rim.length]
      if ((eye.x - a.x) * (b.y - a.y) <= (eye.y - a.y) * (b.x - a.x)) continue
      face(
        [project(a.x, a.y, 0), project(b.x, b.y, 0), project(b.x, b.y, -24), project(a.x, a.y, -24)],
        '#0d5044',
        undefined,
        0.72,
      )
    }
    face([project(0, 0, 0), project(W, 0, 0), project(W, H, 0), project(0, H, 0)], pcb)
    for (const { x, y, w, h, z, base, side, front, left: port, part, top: lid } of pieces) {
      const endX = x + w,
        endY = y + h
      face([project(x, y, z), project(endX, y, z), project(endX, endY, z), project(x, endY, z)], lid, part)
      const wall = side === silver ? reflection : side
      // At close range different components can expose opposite side faces.
      if (eye.x < x || eye.x > endX) {
        const u = eye.x < x ? x : endX
        const paint = eye.x < x && port ? port : wall
        face(
          [project(u, y, z), project(u, endY, z), project(u, endY, base), project(u, y, base)],
          paint,
          part,
          paint === wall ? 0.76 : 1,
        )
      }
      if (eye.y < y || eye.y > endY) {
        const v = eye.y < y ? y : endY
        const paint = eye.y > endY && front ? front : wall
        face(
          [project(x, v, z), project(endX, v, z), project(endX, v, base), project(x, v, base)],
          paint,
          part,
          paint === wall ? 0.66 : 1,
        )
      }
    }
    const scale =
      Math.min(zoom * 0.89, 0.97) * Math.min((width - 12) / (right - left), (height - 66) / (bottom - top))
    const screen = ({ x, y, q }: Vertex) => ({
      x: width / 2 + (x - (left + right) / 2) * scale,
      y: height / 2 + 3 + (y - (top + bottom) / 2) * scale,
      q,
    })
    const pixel = (point: Vertex) => {
      const { x, y, q } = screen(point)
      return { x: x * ratio, y: y * ratio, q }
    }
    for (const f of faces) frame.quad(f.corners.map(pixel), f.paint, f.part, f.light)
    ctx.putImageData(frame.image, 0, 0)
    ctx.save()
    ctx.globalCompositeOperation = 'destination-over'
    ctx.shadowBlur = moving ? 0 : 22 * ratio
    ctx.shadowColor = '#12252188'
    ctx.fillStyle = '#132b2224'
    ctx.beginPath()
    for (const v of rim) {
      const p = pixel(project(v.x, v.y, -47))
      ctx.lineTo(p.x, p.y)
    }
    ctx.closePath()
    ctx.fill()
    ctx.restore()
    return parts.map((p, i) => {
      const anchor =
        'pin' in p ? project(p.pin[0], p.pin[1], p.z) : project(p.x + p.w * 0.32, p.y - p.h * 0.24, p.z)
      return { ...screen(anchor), visible: frame.markerVisible(pixel(anchor), i, 6 * ratio) }
    })
  }
  return { draw, hit }
}
