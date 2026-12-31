// The customise panel: what the user picks overrides the style's own colours.
const panel = $('.custom');
const storeKey = 'underdeck-mock';
const swatches = ['#ff5d73', '#ffb020', '#7ddc6f', '#2fe0c2', '#5cb8ff', '#9d7bff', '#f36fd8', '#f2f2f2'];
const grounds = ['#000000', '#0b0c12', '#13233a', '#1f3b30', '#3a1c2e', '#2b2b2b', '#ece7dd', '#ffffff'];
// Everything that can be made see-through, each on its own.
const layers = [['background', 'Background'], ['side', 'Side column (Paper)'], ['buttons', 'Buttons'],
  ['sliders', 'Seek and volume'], ['art', 'Cover art'], ['text', 'Text'], ['graphs', 'Graphs and dials']];
let view = 'look';
let choice = load();

function load() {
  const empty = { hidden: [], dim: 35, card: null, alpha: {} };
  try { return { ...empty, ...JSON.parse(localStorage.getItem(storeKey)) }; }
  catch { return empty; }
}

// Black or white, whichever reads better on the colour. Keeps any pick legible.
function inkFor(hex) {
  const [r, g, b] = [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16) / 255)
    .map((v) => (v <= .04045 ? v / 12.92 : ((v + .055) / 1.055) ** 2.4));
  return .2126 * r + .7152 * g + .0722 * b > .18 ? '#14130f' : '#f7f6f2';
}

function set(name, value) {
  if (value) stage.style.setProperty(name, value);
  else stage.style.removeProperty(name);
}

function apply() {
  const { ground, background, accent, ink, card, picture, dim } = choice;
  const text = ink || (background === 'picture' ? '#f7f6f2' : ground && inkFor(ground));
  set('--bg', ground);
  set('--ink', text);
  set('--dim', text && `color-mix(in srgb, ${text} 72%, transparent)`);
  set('--chip', text && `color-mix(in srgb, ${text} 12%, transparent)`);
  set('--rail', text && `color-mix(in srgb, ${text} 18%, transparent)`);
  set('--accent', accent);
  set('--on-accent', accent && inkFor(accent));
  set('--card', card === null ? null : `color-mix(in srgb, ${text || 'var(--ink)'} ${card}%, transparent)`);

  const shade = `rgba(0,0,0,${dim / 100})`;
  const wash = $('.wash');
  wash.style.background = {
    art: 'linear-gradient(120deg, var(--art-a), var(--art-b))',
    gradient: `linear-gradient(120deg, ${accent || 'var(--art-a)'}, ${ground || '#10122a'})`,
    plain: 'none',
    picture: picture && `linear-gradient(${shade}, ${shade}), url(${picture}) center / cover`,
  }[background] || '';
  const strength = background === 'art' || background === 'gradient' ? 1 - dim / 100 : 1;
  wash.style.setProperty('--wash', background ? strength : '');
  if (!background) wash.style.removeProperty('--wash');

  for (const [id] of layers) {
    const value = choice.alpha[id];
    set(`--o-${id}`, value === undefined ? null : `${value}%`);
  }

  stats.forEach((s) => { s.hidden = choice.hidden.includes(s.id); });
  buildStats();
  showStats();
  placeTiles();
  if (typeof applyExtras === 'function') applyExtras();
  stage.dispatchEvent(new Event('applied'));
  // A large picture may not fit in storage; the look still applies until reload.
  try { localStorage.setItem(storeKey, JSON.stringify(choice)); } catch { /* not saved */ }
}

// Cockpit has dials on the left and bars on the right; the tiles left share the height.
function placeTiles() {
  if (stage.dataset.theme !== 'cockpit') return;
  const tiles = [...document.querySelectorAll('.tile')];
  const dials = tiles.filter((t) => ['cpu', 'gpu'].includes(t.dataset.id));
  const bars = tiles.filter((t) => !dials.includes(t));
  [[dials, 1], [bars, 3]].forEach(([column, x]) => {
    const rows = 12 / column.length;
    column.forEach((t, i) => { t.style.gridArea = `${i * rows + 1} / ${x} / ${(i + 1) * rows + 1} / ${x + 1}`; });
  });
}

function button(label, on, click, colour) {
  const el = document.createElement('button');
  el.textContent = label;
  el.className = `${on ? 'on' : ''} ${colour ? 'swatch' : ''}`;
  if (colour) { el.style.background = colour; el.setAttribute('aria-label', colour); }
  el.onclick = () => { click(); apply(); draw(); };
  return el;
}

function row(title, ...items) {
  const el = document.createElement('div');
  el.className = 'row';
  el.innerHTML = `<h3>${title}</h3>`;
  el.append(...items);
  return el;
}

function input(type, value, change) {
  const el = document.createElement('input');
  Object.assign(el, { type, value: value ?? '' });
  if (type === 'file') el.accept = 'image/*';
  el.oninput = () => { change(el); apply(); };
  return el;
}

function colours(key, list) {
  return [
    button('Style', !choice[key], () => { choice[key] = null; }),
    ...list.map((c) => button('', choice[key] === c, () => { choice[key] = c; }, c)),
    input('color', choice[key] || '#888888', (el) => { choice[key] = el.value; }),
  ];
}

function slider(label, value, change) {
  const el = document.createElement('label');
  el.append(label, input('range', value, (range) => { change(Number(range.value)); }));
  return el;
}

function tabs() {
  const tab = (id, name) => button(name, view === id, () => { view = id; });
  return row('', tab('look', 'Look'), tab('alpha', 'Transparency'), tab('more', 'More'),
    button('Move and resize', false, () => setTimeout(() => arrange(true))));
}

function drawAlpha() {
  const sliders = layers.map(([id, name]) => slider(name, choice.alpha[id] ?? 100, (v) => { choice.alpha[id] = v; }));
  sliders.push(slider('Card strength', choice.card ?? 8, (v) => { choice.card = v; }));
  const grid = document.createElement('div');
  grid.className = 'sliders';
  grid.append(...sliders);
  const solid = button('All solid', false, () => { choice.alpha = {}; choice.card = null; });
  panel.replaceChildren(tabs(), grid, row('', solid, button('Done', false, () => { panel.hidden = true; })));
}

function draw() {
  if (view === 'alpha') return drawAlpha();
  if (view === 'more') return drawMore();
  const backgrounds = [[null, 'Style'], ['plain', 'Plain'], ['art', 'Cover art'], ['gradient', 'Gradient']];
  const picture = input('file', null, (el) => {
    const reader = new FileReader();
    reader.onload = () => { choice.picture = reader.result; choice.background = 'picture'; apply(); };
    if (el.files[0]) reader.readAsDataURL(el.files[0]);
  });
  panel.replaceChildren(
    tabs(),
    row('Style', ...themes.map(([, name], i) => button(name, theme === i, () => showTheme(i)))),
    row('Background', ...backgrounds.map(([id, name]) => button(name, (choice.background || null) === id, () => { choice.background = id; })), picture),
    row('Background colour', ...colours('ground', grounds)),
    row('Accent', ...colours('accent', swatches)),
    row('Text', ...colours('ink', ['#ffffff', '#000000'])),
    row('Darken picture', input('range', choice.dim, (el) => { choice.dim = Number(el.value); })),
    row('Panels', ...stats.map((s) => button(s.name, !s.hidden, () => {
      choice.hidden = s.hidden ? choice.hidden.filter((id) => id !== s.id) : [...choice.hidden, s.id];
    }))),
    row('', button('Reset all', false, () => { choice = { hidden: [], dim: 35, card: null, alpha: {} }; }),
      button('Done', false, () => { panel.hidden = true; })),
  );
}

$('.open-custom').onclick = () => { panel.hidden = !panel.hidden; draw(); };
stage.addEventListener('themechange', placeTiles);
apply();
