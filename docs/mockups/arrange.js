// Arrange mode: drag any part to move it, drag its corner to resize it, or hide it.
// Uses the CSS translate and scale properties, so each style's own layout stays underneath.
const parts = { clock: '.clock', players: '.players', art: '.art', title: '.meta', seek: '.progress',
  transport: '.transport', sound: '.sound',
  ...Object.fromEntries(stats.map((s) => [s.id, `[data-id="${s.id}"]`])) };
let arranging = false, chosen = null, drag = null;

// Each style keeps its own arrangement.
function places() {
  choice.places ??= {};
  return (choice.places[stage.dataset.theme] ??= {});
}

function place() {
  for (const [name, selector] of Object.entries(parts)) {
    const el = $(selector);
    if (!el) continue;
    const p = places()[name] ?? {};
    el.style.translate = p.x || p.y ? `${p.x || 0}px ${p.y || 0}px` : '';
    el.style.scale = p.size ?? '';
    el.style.display = p.gone && !arranging ? 'none' : '';
    if (name === 'clock') { p.gone = false; el.style.display = ''; }
    el.classList.toggle('gone', Boolean(p.gone));
    el.classList.toggle('part', arranging);
    el.classList.toggle('chosen', arranging && name === chosen);
  }
}

function arrange(on) {
  arranging = on;
  chosen = null;
  stage.classList.toggle('arranging', on);
  $('.arrange-bar').hidden = !on;
  panel.hidden = true;
  apply();
}

stage.addEventListener('pointerdown', (event) => {
  if (!arranging || event.target.closest('.arrange-bar')) return;
  event.stopPropagation();
  event.preventDefault();
  const found = Object.entries(parts).find(([, selector]) => event.target.closest(selector));
  if (!found) return;
  chosen = found[0];
  const p = (places()[chosen] ??= {});
  const box = event.target.closest(found[1]).getBoundingClientRect();
  // The bottom right corner resizes; anywhere else moves.
  const resize = event.clientX > box.right - 40 && event.clientY > box.bottom - 40;
  drag = { p, resize, x: event.clientX, y: event.clientY, px: p.x || 0, py: p.y || 0, size: p.size || 1, width: box.width };
  stage.setPointerCapture(event.pointerId);
  place();
}, true);

stage.addEventListener('pointermove', (event) => {
  if (!drag) return;
  const zoom = Number(stage.style.getPropertyValue('--scale')) || 1;
  const snap = (v) => Math.round(v / 8) * 8;
  if (drag.resize) {
    const grown = drag.size * (1 + (event.clientX - drag.x) / drag.width);
    drag.p.size = Math.round(Math.min(3, Math.max(.4, grown)) * 20) / 20;
  } else {
    drag.p.x = snap(drag.px + (event.clientX - drag.x) / zoom);
    drag.p.y = snap(drag.py + (event.clientY - drag.y) / zoom);
  }
  place();
});

for (const end of ['pointerup', 'pointercancel']) {
  stage.addEventListener(end, () => {
    if (!drag) return;
    // A part dropped with its middle off the screen goes back to where it was.
    const box = $(parts[chosen]).getBoundingClientRect(), view = stage.getBoundingClientRect();
    const x = box.x + box.width / 2, y = box.y + box.height / 2;
    if (x < view.left || x > view.right || y < view.top || y > view.bottom) Object.assign(drag.p, { x: drag.px, y: drag.py });
    drag = null;
    apply();
  });
}

// Nothing plays or skips while arranging.
stage.addEventListener('click', (event) => {
  if (arranging && !event.target.closest('.arrange-bar')) { event.stopPropagation(); event.preventDefault(); }
}, true);

$('.arrange-bar').append(
  Object.assign(document.createElement('span'), { textContent: 'Drag to move · corner to resize' }),
  // The clock holds the Customise button, so it can never be hidden.
  ...[['Hide / show', () => { if (chosen && chosen !== 'clock') { const p = (places()[chosen] ??= {}); p.gone = !p.gone; } }],
    ['Reset this style', () => { choice.places[stage.dataset.theme] = {}; }],
    ['Done', () => arrange(false)]].map(([label, act]) => {
    const el = Object.assign(document.createElement('button'), { textContent: label });
    el.onclick = () => { act(); apply(); };
    return el;
  }),
);
stage.addEventListener('applied', place);
stage.addEventListener('themechange', () => { chosen = null; place(); });
