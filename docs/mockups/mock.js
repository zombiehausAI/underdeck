// Behaviour for the mock-ups only. Every track, player and reading here is made up.
const $ = (selector) => document.querySelector(selector);
const stage = $('.stage');

const themes = [['aurora', '1 · Aurora'], ['cockpit', '2 · Cockpit'], ['paper', '3 · Paper']];
const tracks = [
  { title: 'Night Shift Arcade', artist: 'The Paper Lanterns', length: 227, a: '#ff6b8b', b: '#6a5cff', c: '#ffd36e' },
  { title: 'Glacier Radio', artist: 'Mirela Stone', length: 194, a: '#3fe0d0', b: '#2457ff', c: '#d8fff6' },
  { title: 'A Very Long Song Title That Has To Be Cut Off Somewhere Sensible', artist: 'Halfway Orchestra', length: 312, a: '#ffa23f', b: '#c2255c', c: '#fff0b8' },
];
const players = ['Music', 'Browser', 'Video'];
const outputs = ['Speakers', 'Headset'];
const stats = [
  { id: 'cpu', name: 'CPU', unit: '%', value: 23, swing: 9, sub: () => `${jitter(61, 3)} °C · 4.8 GHz` },
  { id: 'gpu', name: 'GPU', unit: '%', value: 64, swing: 12, sub: () => `${jitter(58, 2)} °C · ${jitter(212, 9)} W` },
  { id: 'ram', name: 'Memory', unit: '%', value: 41, swing: 1, sub: () => '26 of 64 GB' },
  { id: 'vram', name: 'Video memory', unit: '%', value: 37, swing: 2, sub: () => '7.4 of 20 GB' },
  { id: 'net', name: 'Network', unit: 'MB/s', value: 12, swing: 7, sub: () => '↑ 1.3 MB/s' },
  { id: 'disk', name: 'Disk', unit: '%', value: 72, swing: 0, sub: () => '1.4 of 2 TB' },
];

let clockOptions = {};
let theme = 0, track = 0, position = 71, volume = 62, output = 0, player = 0;

function jitter(base, by) { return Math.round(base + (Math.random() - .5) * 2 * by); }
function clockText(seconds) { return `${Math.floor(seconds / 60)}:${String(Math.floor(seconds % 60)).padStart(2, '0')}`; }

function showTheme(index) {
  theme = (index + themes.length) % themes.length;
  stage.dataset.theme = themes[theme][0];
  stage.dispatchEvent(new Event("themechange"));
  $('.style-name').textContent = themes[theme][1];
}

function showTrack(index) {
  track = (index + tracks.length) % tracks.length;
  const t = tracks[track];
  stage.style.setProperty('--art-a', t.a);
  stage.style.setProperty('--art-b', t.b);
  $('.meta h1').textContent = t.title;
  $('.meta p').textContent = t.artist;
  $('.length').textContent = clockText(t.length);
  $('.art svg').innerHTML = `
    <rect width="100" height="100" fill="${t.b}"/>
    <circle cx="68" cy="34" r="24" fill="${t.c}"/>
    <path d="M0 62 Q30 38 56 64 T100 58 V100 H0Z" fill="${t.a}"/>
    <path d="M0 82 Q34 60 62 84 T100 78 V100 H0Z" fill="#14121f" opacity=".72"/>`;
  showProgress();
}

function showProgress() {
  $('.elapsed').textContent = clockText(position);
  $('.track').style.setProperty('--value', `${100 * position / tracks[track].length}%`);
}

function showVolume() {
  $('.volume').style.setProperty('--value', `${volume}%`);
  $('.output').textContent = outputs[output];
}

function showPlayers() {
  $('.players').replaceChildren(...players.map((name, i) => {
    const button = document.createElement('button');
    button.textContent = name;
    button.className = i === player ? 'on' : '';
    button.onclick = () => { player = i; position = 0; showPlayers(); showTrack(i); };
    return button;
  }));
}

function buildStats() {
  $('.stats').innerHTML = stats.filter((s) => !s.hidden).map((s) => `
    <article class="tile" data-id="${s.id}">
      <h2>${s.name}</h2>
      <svg class="ring" viewBox="0 0 100 100"><circle class="back" cx="50" cy="50" r="45"/><circle class="fill" cx="50" cy="50" r="45" stroke-dasharray="282.7"/></svg>
      <div class="value"><span></span><small>${s.unit}</small></div>
      <div class="sub"></div>
      <svg class="graph" viewBox="0 0 100 40" preserveAspectRatio="none"><path class="area"/><path class="spark"/></svg>
      <div class="bar"><i></i></div>
    </article>`).join('');
  for (const s of stats) {
    s.history ??= Array.from({ length: 40 }, () => jitter(s.value, s.swing));
  }
}

function showStats() {
  for (const s of stats.filter((s) => !s.hidden)) {
    s.history.push(jitter(s.value, s.swing));
    s.history.shift();
    const now = s.history.at(-1);
    const tile = $(`[data-id="${s.id}"]`);
    const top = Math.max(100, ...s.history) === 100 && s.unit === '%' ? 100 : Math.max(...s.history) * 1.2;
    const line = s.history.map((v, i) => `${i ? 'L' : 'M'}${(i * 100 / 39).toFixed(1)} ${(38 - 36 * v / top).toFixed(1)}`).join('');
    const share = s.unit === '%' ? now : Math.min(100, now * 4);
    tile.querySelector('.value span').textContent = now;
    tile.querySelector('.sub').textContent = s.sub();
    tile.querySelector('.spark').setAttribute('d', line);
    tile.querySelector('.area').setAttribute('d', `${line}L100 40L0 40Z`);
    tile.querySelector('.ring .fill').style.strokeDashoffset = 282.7 * (1 - share / 100);
    tile.querySelector('.bar i').style.width = `${share}%`;
  }
}

function showClock() {
  const now = new Date();
  $('.time').textContent = now.toLocaleTimeString('en-GB', { hour: '2-digit', minute: '2-digit', ...clockOptions });
  $('.date').textContent = now.toLocaleDateString('en-GB', { weekday: 'long', day: 'numeric', month: 'long' });
}

for (const slider of document.querySelectorAll('.slider')) {
  const set = (event) => {
    const box = slider.getBoundingClientRect();
    const share = Math.min(1, Math.max(0, (event.clientX - box.left) / box.width));
    if (slider.dataset.kind === 'seek') { position = share * tracks[track].length; showProgress(); }
    else { volume = share * 100; stage.classList.remove('muted'); showVolume(); }
  };
  slider.onpointerdown = (event) => { slider.setPointerCapture(event.pointerId); set(event); };
  slider.onpointermove = (event) => { if (slider.hasPointerCapture(event.pointerId)) set(event); };
}

$('.play').onclick = () => stage.classList.toggle('paused');
$('.mute').onclick = () => stage.classList.toggle('muted');
$('.prev').onclick = () => { position = 0; showTrack(track - 1); };
$('.next').onclick = () => { position = 0; showTrack(track + 1); };
$('.output').onclick = () => { output = (output + 1) % outputs.length; showVolume(); };
$('.time').onclick = () => showTheme(theme + 1);
addEventListener('keydown', (event) => { if ('123'.includes(event.key)) showTheme(Number(event.key) - 1); });

function fit() { stage.style.setProperty('--scale', Math.min(innerWidth / 2560, innerHeight / 720)); }
addEventListener('resize', fit);
addEventListener('hashchange', () => showTheme(Number(location.hash.slice(1)) - 1 || 0));

fit();
buildStats();
showPlayers();
showTrack(0);
showVolume();
showClock();
showStats();
showTheme(Number(location.hash.slice(1)) - 1 || 0);
setInterval(() => { showStats(); showClock(); }, 1000);
setInterval(() => {
  if (stage.classList.contains('paused')) return;
  position = (position + .25) % tracks[track].length;
  showProgress();
}, 250);
