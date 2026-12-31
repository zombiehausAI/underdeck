// The "More" tab: type, shape, graph colours, clock, and saving looks to share.
const fonts = [['Style', null], ['Sans', '"Noto Sans", sans-serif'], ['Serif', '"Noto Serif", serif'],
  ['Mono', '"Adwaita Mono", monospace']];

function applyExtras() {
  set('--font', choice.font);
  set('--radius', choice.radius === undefined ? null : `${choice.radius}px`);
  stage.classList.toggle('shaped', choice.radius !== undefined);
  for (const s of stats) {
    const tile = $(`[data-id="${s.id}"]`);
    if (tile && choice.tones?.[s.id]) tile.style.setProperty('--tone', choice.tones[s.id]);
  }
  clockOptions = { hour12: Boolean(choice.hour12), ...(choice.seconds && { second: '2-digit' }) };
  showClock();
}

function saveLook() {
  const link = document.createElement('a');
  const file = new Blob([JSON.stringify({ style: themes[theme][0], choice })], { type: 'application/json' });
  Object.assign(link, { href: URL.createObjectURL(file), download: 'my-look.underdeck.json' });
  link.click();
  URL.revokeObjectURL(link.href);
}

// A look from a friend is data only: a picture must be inside the file, never a web address.
function loadLook(file) {
  file.text().then((text) => {
    const look = JSON.parse(text);
    if (look.choice.picture && !look.choice.picture.startsWith('data:image/')) delete look.choice.picture;
    choice = { hidden: [], dim: 35, card: null, alpha: {}, ...look.choice };
    showTheme(Math.max(0, themes.findIndex(([id]) => id === look.style)));
    apply();
    draw();
  }).catch(() => alert('That file is not an Underdeck look.'));
}

function drawMore() {
  const loader = document.createElement('input');
  Object.assign(loader, { type: 'file', accept: '.json', onchange: () => loader.files[0] && loadLook(loader.files[0]) });
  const tones = stats.map((s) => {
    const label = document.createElement('label');
    label.append(input('color', choice.tones?.[s.id] ?? ($(`[data-id="${s.id}"]`) ? getComputedStyle($(`[data-id="${s.id}"]`)).getPropertyValue('--tone').trim() : '#5cb8ff'), (el) => { (choice.tones ??= {})[s.id] = el.value; }), s.name);
    return label;
  });
  panel.replaceChildren(
    tabs(),
    row('Font', ...fonts.map(([name, font]) => button(name, (choice.font ?? null) === font, () => { choice.font = font; }))),
    row('Corners', input('range', choice.radius ?? 28, (el) => { choice.radius = Number(el.value); }),
      button('Style', choice.radius === undefined, () => { delete choice.radius; })),
    row('Graph colours', ...tones, button('Style', !choice.tones, () => { delete choice.tones; })),
    row('Clock', button('12-hour', choice.hour12, () => { choice.hour12 = !choice.hour12; }),
      button('Seconds', choice.seconds, () => { choice.seconds = !choice.seconds; })),
    row('My look', button('Save to a file', false, saveLook), loader),
    row('', button('Done', false, () => { panel.hidden = true; })),
  );
}
