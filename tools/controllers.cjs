// Controller artwork, described once.
// Each controller returns SVG shapes plus the button hotspots on top of them,
// so the picture and the C++ hotspot table always agree.
// Button labels are not drawn here: the app draws them with the pixel font.

// Two body palettes: dark (GamePad, Pro) and white (Wii Remote, Nunchuk, Classic).
const DARK = {
  body: '#2e3448', shade: '#1d2130', button: '#4b5574', buttonEdge: '#6c789c',
  screen: '#0b0e16', screenGlow: '#16234a', glyph: '#c9d2ea', led: '#3ee8ff',
};
const WHITE = {
  body: '#e8ebf2', shade: '#b9bfcf', button: '#cfd4e0', buttonEdge: '#9aa2b8',
  screen: '#1b1e29', screenGlow: '#1b1e29', glyph: '#5b6275', led: '#3ee8ff',
};

// Small SVG helpers.
const rect = (x, y, w, h, r, fill, extra = '') =>
  `<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${fill}" ${extra}/>`;
const circle = (cx, cy, r, fill, extra = '') =>
  `<circle cx="${cx}" cy="${cy}" r="${r}" fill="${fill}" ${extra}/>`;

// Draws in a local coordinate system shifted by (ox, oy).
class Part {
  constructor(pal) {
    this.pal = pal;
    this.ox = 0;
    this.oy = 0;
    this.svg = [];
    this.spots = [];
    this.sticks = {};
  }
  draw(s) { this.svg.push(s); }
  body(x, y, w, h, r, extra = '') { this.draw(rect(this.ox + x, this.oy + y, w, h, r, this.pal.body, extra)); }

  // A button: drawn idle and recorded as a hotspot. `fill` overrides the palette color.
  button(btn, shape, cx, cy, w, h, label = '', fill = this.pal.button) {
    const x = this.ox + cx, y = this.oy + cy, p = this.pal;
    const edge = `stroke="${p.buttonEdge}" stroke-width="3"`;
    if (shape === 'circle') this.draw(circle(x, y, w / 2, fill, edge));
    else this.draw(rect(x - w / 2, y - h / 2, w, h, Math.min(w, h) * 0.3, fill, edge));
    this.spots.push({ btn, shape, cx: x, cy: y, w, h, label });
  }

  // A stick: dark well, cap, and (optionally) a click hotspot.
  stick(side, cx, cy, r, clickBtn, cap = this.pal.button) {
    const x = this.ox + cx, y = this.oy + cy;
    this.draw(circle(x, y, r * 1.35, this.pal.shade));
    if (clickBtn) this.button(clickBtn, 'circle', cx, cy, r * 2, r * 2);
    else this.draw(circle(x, y, r, cap, `stroke="${this.pal.buttonEdge}" stroke-width="3"`));
    this.sticks[side] = { cx: x, cy: y, r: r * 0.9 };
  }

  // A D-pad: cross plus four arm hotspots.
  dpad(cx, cy, arm, t) {
    const x = this.ox + cx, y = this.oy + cy;
    this.draw(rect(x - t / 2, y - arm - t / 2, t, 2 * arm + t, 4, this.pal.button));
    this.draw(rect(x - arm - t / 2, y - t / 2, 2 * arm + t, t, 4, this.pal.button));
    this.button('Up', 'rect', cx, cy - arm, t, t);
    this.button('Down', 'rect', cx, cy + arm, t, t);
    this.button('Left', 'rect', cx - arm, cy, t, t);
    this.button('Right', 'rect', cx + arm, cy, t, t);
  }

  // A, B, X, Y in a diamond (Nintendo layout: X top, A right).
  diamond(cx, cy, gap, size) {
    this.button('X', 'circle', cx, cy - gap, size, size, 'X');
    this.button('Y', 'circle', cx - gap, cy, size, size, 'Y');
    this.button('A', 'circle', cx + gap, cy, size, size, 'A');
    this.button('B', 'circle', cx, cy + gap, size, size, 'B');
  }
}

// ---------------------------------------------------------------- GamePad
function gamepad() {
  const p = new Part(DARK);
  p.button('ZL', 'rect', 170, 24, 190, 26, 'ZL');
  p.button('ZR', 'rect', 830, 24, 190, 26, 'ZR');
  p.button('L', 'rect', 170, 60, 210, 30, 'L');
  p.button('R', 'rect', 830, 60, 210, 30, 'R');
  p.body(40, 80, 920, 480, 90);
  p.draw(rect(285, 125, 430, 380, 18, DARK.screen));
  p.draw(rect(305, 145, 390, 340, 8, DARK.screenGlow));
  p.stick('L', 160, 220, 46, 'StickL');
  p.dpad(160, 400, 38, 36);
  p.diamond(840, 220, 44, 50);
  p.stick('R', 840, 400, 46, 'StickR');
  p.button('Minus', 'circle', 230, 510, 34, 34, '-');
  p.button('Plus', 'circle', 770, 510, 34, 34, '+');
  p.button('Home', 'circle', 500, 532, 40, 40, 'H');
  p.button('Tv', 'rect', 584, 532, 54, 28, 'TV');
  return { name: 'gamepad', w: 1000, h: 580, part: p };
}

// --------------------------------------------------------- Pro Controller
function pro() {
  const p = new Part(DARK);
  p.button('ZL', 'rect', 220, 26, 180, 28, 'ZL');
  p.button('ZR', 'rect', 780, 26, 180, 28, 'ZR');
  p.button('L', 'rect', 220, 64, 200, 32, 'L');
  p.button('R', 'rect', 780, 64, 200, 32, 'R');
  p.body(120, 250, 200, 400, 100, 'transform="rotate(10 220 450)"');   // left grip
  p.body(680, 250, 200, 400, 100, 'transform="rotate(-10 780 450)"');  // right grip
  p.body(110, 90, 780, 360, 150);
  p.stick('L', 260, 220, 44, 'StickL');
  p.dpad(370, 360, 36, 34);
  p.diamond(740, 220, 42, 48);
  p.stick('R', 630, 360, 44, 'StickR');
  p.button('Minus', 'circle', 430, 200, 32, 32, '-');
  p.button('Plus', 'circle', 570, 200, 32, 32, '+');
  p.button('Home', 'circle', 500, 250, 40, 40, 'H');
  return { name: 'pro', w: 1000, h: 700, part: p };
}

// ------------------------------------------------------------ Wii Remote
function remoteInto(p) {
  p.body(70, 20, 160, 860, 40);
  p.draw(rect(p.ox + 100, p.oy + 32, 100, 18, 9, p.pal.screen));  // IR window
  p.button('B', 'rect', 250, 300, 34, 110, 'B');                  // back trigger, shown at the side
  p.dpad(150, 145, 36, 34);
  p.button('A', 'circle', 150, 265, 80, 80, 'A');
  p.button('Minus', 'circle', 104, 360, 32, 32, '-');
  p.button('Home', 'circle', 150, 360, 34, 34, 'H');
  p.button('Plus', 'circle', 196, 360, 32, 32, '+');
  p.button('One', 'circle', 150, 620, 48, 48, '1');
  p.button('Two', 'circle', 150, 700, 48, 48, '2');
  for (let i = 0; i < 4; ++i) p.draw(rect(p.ox + 112 + i * 22, p.oy + 832, 12, 12, 2, p.pal.led));  // player LEDs
}

function wiimote() {
  const p = new Part(WHITE);
  remoteInto(p);
  return { name: 'wiimote', w: 300, h: 900, part: p };
}

// ------------------------------------------------- Wii Remote + Nunchuk
function nunchukInto(p) {
  p.draw(`<path d="M${p.ox + 150} ${p.oy + 100} C ${p.ox + 150} ${p.oy - 40}, ${p.ox - 60} ${p.oy - 40}, ${p.ox - 90} ${p.oy + 60}" ` +
         `stroke="${p.pal.shade}" stroke-width="12" fill="none"/>`);  // cable
  p.button('Z', 'rect', 150, 120, 120, 50, 'Z');
  p.body(50, 140, 200, 520, 100);
  p.stick('L', 150, 260, 48);
  p.button('C', 'circle', 150, 400, 66, 66, 'C');
}

function wiimoteNunchuk() {
  const p = new Part(WHITE);
  remoteInto(p);
  p.ox = 330; p.oy = 120;
  nunchukInto(p);
  return { name: 'wiimote_nunchuk', w: 640, h: 900, part: p };
}

// ------------------------------------------------- Classic Controller
function classic() {
  const p = new Part(WHITE);
  p.button('L', 'rect', 220, 26, 200, 30, 'L');
  p.button('R', 'rect', 780, 26, 200, 30, 'R');
  p.body(80, 230, 190, 300, 95, 'transform="rotate(12 175 380)"');   // left grip
  p.body(730, 230, 190, 300, 95, 'transform="rotate(-12 825 380)"'); // right grip
  p.body(60, 50, 880, 380, 140);
  p.button('ZL', 'rect', 340, 76, 110, 26, 'ZL');
  p.button('ZR', 'rect', 660, 76, 110, 26, 'ZR');
  p.dpad(200, 210, 38, 36);
  p.diamond(800, 210, 44, 50);
  p.button('Minus', 'circle', 420, 180, 32, 32, '-');
  p.button('Home', 'circle', 500, 180, 40, 40, 'H');
  p.button('Plus', 'circle', 580, 180, 32, 32, '+');
  p.stick('L', 360, 330, 42);
  p.stick('R', 640, 330, 42);
  return { name: 'classic', w: 1000, h: 560, part: p };
}

// ------------------------------------------------- GameCube controller
const INDIGO = {
  body: '#4d4c94', shade: '#2f2e66', button: '#6d6cb6', buttonEdge: '#8f8ed6',
  screen: '#1b1e29', screenGlow: '#1b1e29', glyph: '#e8e8ff', led: '#3ee8ff',
};

// Octagonal gate around a stick, like the notches on the real controller.
function octagon(p, cx, cy, r, fill) {
  const pts = [];
  for (let i = 0; i < 8; ++i) {
    const a = (i + 0.5) * Math.PI / 4;
    pts.push(`${(p.ox + cx + r * Math.cos(a)).toFixed(1)},${(p.oy + cy + r * Math.sin(a)).toFixed(1)}`);
  }
  p.draw(`<polygon points="${pts.join(' ')}" fill="${fill}"/>`);
}

function gamecube() {
  const p = new Part(INDIGO);
  p.button('L', 'rect', 230, 40, 220, 40, 'L');
  p.button('R', 'rect', 770, 40, 220, 40, 'R');
  p.body(120, 260, 210, 350, 105, 'transform="rotate(16 225 435)"');   // left grip
  p.body(670, 260, 210, 350, 105, 'transform="rotate(-16 775 435)"');  // right grip
  p.body(90, 80, 820, 360, 170);
  p.button('Z', 'rect', 770, 78, 140, 26, 'Z', '#7b5fd0');
  octagon(p, 270, 220, 72, INDIGO.shade);
  p.stick('L', 270, 220, 50);
  p.dpad(350, 395, 26, 28);
  p.button('Plus', 'circle', 500, 220, 38, 38, 'S');                    // Start
  p.button('A', 'circle', 730, 230, 104, 104, 'A', '#2fb36a');
  p.button('B', 'circle', 636, 296, 56, 56, 'B', '#d6404c');
  p.button('X', 'rect', 836, 214, 48, 92, 'X');
  p.button('Y', 'rect', 716, 150, 92, 44, 'Y');
  octagon(p, 650, 400, 60, INDIGO.shade);
  p.stick('R', 650, 400, 40, null, '#f2c230');                           // C-stick
  return { name: 'gamecube', w: 1000, h: 640, part: p };
}

module.exports = { WHITE, all: [gamepad(), pro(), wiimote(), wiimoteNunchuk(), classic(), gamecube()] };
