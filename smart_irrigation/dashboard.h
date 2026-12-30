#pragma once
#include <pgmspace.h>

// The dashboard web page. It loads nothing from the internet, so it also works
// when the ESP32 runs its own Wi-Fi network.
const char DASHBOARD_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Smart irrigation</title>
<link rel="icon" href="data:,">
<style>
:root {
  color-scheme: light dark;
  --page: #f9f9f9; --surface: #fff; --ink: #191919; --ink2: #666; --line: #e7e7e7;
  --water: #257de0; --track: #cce3fd; --button: #2370cd; --bad: #b3261e;
}
@media (prefers-color-scheme: dark) {
  :root {
    --page: #0b0b0b; --surface: #191919; --ink: #efefef; --ink2: #9c9c9c; --line: #303030;
    --water: #338ced; --track: #0f3563; --button: #2370cd; --bad: #ff8a80;
  }
}
* { box-sizing: border-box; }
body { margin: 0; background: var(--page); color: var(--ink); font: 16px/1.45 system-ui, sans-serif; }
main { max-width: 560px; margin: 0 auto; padding: 24px 16px 40px; display: grid; gap: 12px; }
header { display: flex; justify-content: space-between; align-items: baseline; gap: 12px; margin-bottom: 4px; }
h1 { font-size: 20px; margin: 0; }
h2 { font-size: 15px; font-weight: 500; margin: 0; color: var(--ink2); }
section { background: var(--surface); border: 1px solid var(--line); border-radius: 12px; padding: 18px; }
.muted { color: var(--ink2); font-size: 14px; margin: 0; }
.bad { color: var(--bad); }
.big { font-size: 56px; font-weight: 600; line-height: 1.15; }
.value { font-size: 32px; font-weight: 600; line-height: 1.3; }
.pair { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; }
.meter { position: relative; height: 12px; border-radius: 4px; background: var(--track); margin: 14px 0 12px; }
#fill { height: 100%; width: 0; border-radius: 4px; background: var(--water); transition: width .4s; }
.mark { position: absolute; top: -4px; height: 20px; width: 2px; background: var(--ink); }
#levels { display: flex; justify-content: space-between; margin-bottom: 8px; }
#plants { display: flex; flex-wrap: wrap; gap: 8px; margin: 12px 0; padding: 0; border: 0; }
#plants label { position: relative; margin: 0; }
#plants input { position: absolute; inset: 0; width: 100%; height: 100%; margin: 0; opacity: 0; cursor: pointer; }
#plants span { padding: 9px 14px; border: 1px solid #858585; border-radius: 10px; }
#plants input:checked + span { background: var(--button); border-color: var(--button); color: #fff; font-weight: 600; }
#plants input:focus-visible + span { outline: 3px solid var(--water); outline-offset: 2px; }
#plants input:disabled + span { opacity: .5; }
.row { display: flex; justify-content: space-between; align-items: center; gap: 16px; }
button { font: inherit; cursor: pointer; }
button:focus-visible { outline: 3px solid var(--water); outline-offset: 3px; }
button:disabled { opacity: .5; cursor: default; }
#pump { min-height: 48px; padding: 0 20px; border-radius: 10px; font-weight: 600; border: 2px solid var(--button); background: var(--button); color: #fff; white-space: nowrap; }
#pump.on { background: transparent; color: var(--ink); }
hr { border: 0; border-top: 1px solid var(--line); margin: 16px 0; }
.switch::before { content: ""; display: block; width: 26px; height: 26px; border-radius: 50%; background: #fff; transition: transform .15s; }
.switch[aria-checked="true"] { background: var(--button); }
.switch[aria-checked="true"]::before { transform: translateX(20px); }
#charts { outline: none; touch-action: pan-y; cursor: crosshair; }
#charts:focus-visible { outline: 3px solid var(--water); outline-offset: 6px; border-radius: 4px; }
.chart { margin-top: 14px; }
.chart strong { font-weight: 600; font-variant-numeric: tabular-nums; }
.chart svg { display: block; width: 100%; height: 96px; margin-top: 4px; }
.chart text { fill: var(--ink2); font-size: 12px; }
.grid { stroke: var(--line); }
.manual { fill: var(--ink2); opacity: .14; }
.line { fill: none; stroke: var(--water); stroke-width: 2; stroke-linejoin: round; stroke-linecap: round; }
.dot { fill: var(--water); stroke: var(--surface); stroke-width: 2; }
.cursor { stroke: var(--ink2); }
#manualNote { margin-top: 10px; }
.swatch { display: inline-block; width: 14px; height: 14px; margin-right: 6px; vertical-align: -2px; background: var(--ink2); opacity: .3; }
.demo .reading::after { content: " (manual)"; }
label { display: flex; justify-content: space-between; margin-top: 16px; }
label.plain { margin: 0; }
.row + .row, #plantHelp { margin-top: 10px; }
input[type="range"] { width: 100%; height: 28px; margin: 4px 0 0; accent-color: var(--water); }
input[type="number"] { width: 88px; min-height: 40px; padding: 0 10px; font: inherit; color: var(--ink); background: var(--page); border: 1px solid #858585; border-radius: 8px; }
input:focus-visible { outline: 3px solid var(--water); outline-offset: 2px; }
input:disabled { opacity: .5; }
.switch { flex: none; width: 52px; height: 32px; padding: 3px; border: 0; border-radius: 16px; background: #858585; }
.stale .big, .stale .value { opacity: .4; }
@media (prefers-reduced-motion: reduce) { * { transition: none !important; } }
</style>
</head>
<body>
<main id="app" class="stale">
  <header><h1>Smart irrigation</h1><p class="muted" id="link" role="status">Connecting</p></header>

  <section>
    <h2 class="reading">Soil moisture</h2>
    <div class="big" id="soil">--</div>
    <div class="meter" aria-hidden="true">
      <div id="fill"></div>
      <div class="mark" id="startMark"></div>
      <div class="mark" id="stopMark"></div>
    </div>
    <p class="muted" id="levels"><span id="startText"></span><span id="stopText"></span></p>
    <p class="muted" id="sensor">Waiting for the sensor</p>
  </section>

  <section>
    <h2 id="plantLabel">Plant and moisture levels</h2>
    <fieldset id="plants" aria-labelledby="plantLabel"></fieldset>
    <div class="row"><label class="plain" for="start">Start watering at (%)</label><input type="number" id="start" min="5" max="95" step="1" inputmode="numeric" aria-describedby="plantHelp" disabled></div>
    <div class="row"><label class="plain" for="stop">Stop watering at (%)</label><input type="number" id="stop" min="10" max="100" step="1" inputmode="numeric" aria-describedby="plantHelp" disabled></div>
    <p class="muted" id="plantHelp" role="status"></p>
  </section>

  <div class="pair">
    <section><h2 class="reading">Temperature</h2><div class="value" id="temperature">--</div></section>
    <section><h2 class="reading">Humidity</h2><div class="value" id="humidity">--</div></section>
  </div>

  <section>
    <div class="row">
      <div><h2>Pump</h2><div class="value" id="pumpState">--</div></div>
      <button id="pump" disabled>Turn on</button>
    </div>
    <p class="muted" id="note"></p>
    <hr>
    <div class="row">
      <div><div id="autoLabel">Automatic watering</div><p class="muted" id="autoHelp"></p></div>
      <button id="auto" class="switch" role="switch" aria-checked="false" aria-labelledby="autoLabel" aria-describedby="autoHelp" disabled></button>
    </div>
    <hr>
    <div class="row">
      <div><div id="delayLabel">Delay between automatic runs</div><p class="muted" id="delayHelp">Seconds, 0 to 3600</p></div>
      <input type="number" id="delay" min="0" max="3600" step="1" inputmode="numeric" aria-labelledby="delayLabel" aria-describedby="delayHelp" disabled>
    </div>
  </section>

  <section>
    <div class="row"><h2>History</h2><p class="muted" id="span"></p></div>
    <div id="charts" tabindex="0" role="group" aria-label="Graphs of past readings. Use the left and right arrow keys to read values."></div>
    <p class="muted" id="manualNote" hidden><span class="swatch"></span>Readings set by hand</p>
  </section>

  <section>
    <div class="row">
      <div><div id="demoLabel">Set readings by hand</div><p class="muted" id="demoHelp">For demos. Replaces the sensors, and the pump reacts for real.</p></div>
      <button id="demo" class="switch" role="switch" aria-checked="false" aria-labelledby="demoLabel" aria-describedby="demoHelp" disabled></button>
    </div>
    <label for="setSoil">Soil moisture <output id="setSoilOut" for="setSoil"></output></label>
    <input type="range" id="setSoil" min="0" max="100" value="50" disabled>
    <label for="setTemperature">Temperature <output id="setTemperatureOut" for="setTemperature"></output></label>
    <input type="range" id="setTemperature" min="0" max="50" value="25" disabled>
    <label for="setHumidity">Humidity <output id="setHumidityOut" for="setHumidity"></output></label>
    <input type="range" id="setHumidity" min="0" max="100" value="60" disabled>
  </section>
</main>
<script>
const $ = id => document.getElementById(id);
const sliders = [['setSoil', 'soil', '%'], ['setTemperature', 'temperature', ' °C'], ['setHumidity', 'humidity', '%']];
const editing = new Set();  // controls being changed right now, which updates must not overwrite
let plants = null, state = null, busy = false, request = 0;

function showSliderValues() {
  for (const [id, , unit] of sliders) $(id + 'Out').textContent = $(id).value + unit;
}

function show(s) {
  state = s;
  $('app').classList.remove('stale');
  $('link').textContent = 'Connected';
  $('link').classList.remove('bad');

  $('soil').textContent = s.soil === null ? '--' : s.soil + '%';
  $('fill').style.width = (s.soil || 0) + '%';
  $('sensor').textContent = s.soil === null
    ? 'No signal from the soil sensor. Check its wiring.'
    : (s.demo ? 'Set by hand. Real sensor: ' : 'Sensor reading: ') + s.soilMv + ' mV';
  $('sensor').classList.toggle('bad', s.soil === null);
  $('startMark').style.left = s.startPercent + '%';
  $('stopMark').style.left = s.stopPercent + '%';
  $('startText').textContent = 'Watering starts at ' + s.startPercent + '%';
  $('stopText').textContent = 'Stops at ' + s.stopPercent + '%';

  for (const input of $('plants').querySelectorAll('input')) {
    input.checked = +input.value === s.plant;
    input.disabled = false;
  }
  for (const [id, value] of [['start', s.plantStart], ['stop', s.plantStop]]) {
    $(id).disabled = false;
    if (!editing.has(id)) $(id).value = value;
  }
  showLevelsHelp();

  $('temperature').textContent = s.temperature === null ? '--' : s.temperature.toFixed(1) + ' °C';
  $('humidity').textContent = s.humidity === null ? '--' : s.humidity + '%';

  $('pumpState').textContent = s.pump ? 'On' : 'Off';
  $('pump').textContent = s.pump ? 'Turn off' : 'Turn on';
  $('pump').classList.toggle('on', s.pump);
  $('note').textContent = s.pump ? 'Stops by itself after ' + s.maxSeconds + ' seconds at most.' : {
    limit: 'Stopped after reaching the ' + s.maxSeconds + ' second limit.',
    wet: 'Stopped because the soil is wet enough.',
    sensor: 'Stopped because the soil sensor has no signal.'
  }[s.stopReason] || '';
  if (s.waitSeconds > 0) $('note').textContent += ' Automatic watering can start again in ' + s.waitSeconds + ' s.';

  $('auto').setAttribute('aria-checked', s.automatic);
  const weather = s.temperature === null || s.humidity === null
    ? 'set by the plant only, because the DHT11 has no signal' : 'set by the plant, temperature and humidity';
  $('autoHelp').textContent = 'Starts when soil moisture is ' + s.startPercent + '% or less (' + weather + ').'
    + (s.automatic ? ' Using the pump button turns this off.' : '');
  $('pump').disabled = $('auto').disabled = $('demo').disabled = busy;

  $('app').classList.toggle('demo', s.demo);
  $('demo').setAttribute('aria-checked', s.demo);
  for (const [id, name] of sliders) {
    $(id).disabled = !s.demo;
    if (!editing.has(id) && s[name] !== null) $(id).value = Math.round(s[name]);
  }
  showSliderValues();
  $('delay').disabled = false;
  if (!editing.has('delay')) $('delay').value = s.restSeconds;
}

function lost() {
  $('app').classList.add('stale');
  $('link').textContent = 'Connection lost';
  $('link').classList.add('bad');
  for (const control of document.querySelectorAll('button, input')) control.disabled = true;
}

function levelsValid() {
  const start = $('start'), stop = $('stop');
  return start.value !== '' && stop.value !== '' && start.checkValidity() && stop.checkValidity() && +stop.value >= +start.value + 5;
}

function showLevelsHelp() {
  const wrong = editing.has('start') && !levelsValid();
  $('plantHelp').classList.toggle('bad', wrong);
  $('plantHelp').textContent = wrong
    ? 'Not saved. Start must be 5 to 95, and stop at least 5 higher, up to 100.'
    : 'For normal weather. With the current weather, watering starts at ' + state.startPercent + '%. Changing a level switches to Custom.';
}

async function call(path, options) {
  const id = ++request;  // answers to older requests are ignored
  const abort = new AbortController();
  const timer = setTimeout(() => abort.abort(), 5000);
  try {
    const r = await fetch(path, { ...options, signal: abort.signal });
    if (!r.ok) throw new Error(r.status);
    const s = await r.json();
    if (id === request) { busy = false; show(s); }
  } catch (e) {
    if (id === request) { busy = false; lost(); }
  } finally {
    clearTimeout(timer);
  }
}

function send(path, values) {
  busy = true;
  $('pump').disabled = $('auto').disabled = $('demo').disabled = true;
  call(path, { method: 'POST', body: new URLSearchParams(values) });
}

function sendDemo(on) {
  const values = { on: on ? 1 : 0 };
  for (const [id, name] of sliders) values[name] = $(id).value;
  send('/api/demo', values);
}

$('pump').onclick = () => send('/api/pump', { on: state.pump ? 0 : 1 });
$('auto').onclick = () => send('/api/automatic', { on: state.automatic ? 0 : 1 });
$('demo').onclick = () => sendDemo(!state.demo);
for (const [id] of sliders) {
  $(id).oninput = () => { editing.add(id); showSliderValues(); };
  $(id).onchange = () => { editing.delete(id); sendDemo(true); };
}
// The two levels are sent together, and only once they make sense as a pair.
for (const id of ['start', 'stop']) {
  $(id).oninput = () => { editing.add('start'); editing.add('stop'); };
  $(id).onchange = () => {
    if (levelsValid()) {
      editing.delete('start');
      editing.delete('stop');
      send('/api/levels', { start: $('start').value, stop: $('stop').value });
    }
    showLevelsHelp();
  };
}
$('delay').oninput = () => editing.add('delay');
$('delay').onchange = () => {
  editing.delete('delay');
  if ($('delay').value !== '' && $('delay').checkValidity()) send('/api/delay', { seconds: $('delay').value });
  else $('delay').value = state.restSeconds;
};

// Graphs. Each point is [soil, temperature, humidity, set by hand].
const charts = [['Soil moisture', '%'], ['Temperature', ' °C'], ['Humidity', '%']];
let past = { boot: 0, next: 0, interval: 5, points: [] }, pastAt = 0;
let pick = null;  // the point being read, counted back from the newest

async function loadHistory() {
  const get = async after => {
    const r = await fetch('/api/history?after=' + after);
    if (!r.ok) throw new Error(r.status);
    return r.json();
  };
  let h = await get(past.next);
  if (h.boot !== past.boot && past.next > 0) h = await get(0);  // the ESP32 restarted
  const append = h.boot === past.boot && h.first === past.next;
  const points = (append ? past.points.concat(h.points) : h.points).slice(-h.max);
  past = { boot: h.boot, next: h.first + h.points.length, interval: h.interval, points };
  pastAt = Date.now();
  drawCharts();
}

function duration(seconds) {
  return seconds < 90 ? Math.round(seconds) + ' seconds' : Math.round(seconds / 60) + ' minutes';
}

function drawCharts() {
  const p = past.points, n = p.length, width = $('charts').clientWidth;
  if (n < 2) {
    $('span').textContent = 'Collecting data, one point every ' + past.interval + ' seconds';
    $('charts').textContent = '';
    return;
  }
  const left = 34, right = width - 8, top = 8, bottom = 78;
  const span = Math.max(n - 1, 24);  // samples across the graph
  const x = i => right - (n - 1 - i) / span * (right - left);
  if (pick !== null) pick = Math.min(Math.max(pick, 0), n - 1);
  const at = pick === null ? n - 1 : n - 1 - pick;

  $('span').textContent = pick === null ? 'Last ' + duration((n - 1) * past.interval)
    : new Date(pastAt - pick * past.interval * 1000).toLocaleTimeString();
  $('manualNote').hidden = !p.some(q => q[3]);

  let bands = '';
  for (let i = 0; i < n; i++) {
    if (!p[i][3]) continue;
    const from = i;
    while (i + 1 < n && p[i + 1][3]) i++;
    bands += `<rect class="manual" x="${x(from)}" y="${top}" width="${Math.max(x(i) - x(from), 2)}" height="${bottom - top}"/>`;
  }

  $('charts').innerHTML = charts.map(([name, unit], k) => {
    let low = 0, high = 100;
    if (k === 1) {  // temperature: fit the scale to the readings, at least 10 degrees tall
      const values = p.map(q => q[1]).filter(v => v !== null);
      low = values.length ? Math.floor(Math.min(...values) / 5) * 5 : 20;
      high = values.length ? Math.ceil(Math.max(...values) / 5) * 5 : 30;
      if (high - low < 10) { if (high - low === 0) low -= 5; high = low + 10; }
    }
    const y = v => bottom - (v - low) / (high - low) * (bottom - top);
    const grid = [low, (low + high) / 2, high].map(v =>
      `<line class="grid" x1="${left}" x2="${right}" y1="${y(v)}" y2="${y(v)}"/><text x="${left - 6}" y="${y(v) + 4}" text-anchor="end">${v}</text>`).join('');
    let path = '', drawing = false;
    p.forEach((q, i) => {  // a missing reading leaves a gap
      if (q[k] === null) { drawing = false; return; }
      path += (drawing ? 'L' : 'M') + x(i).toFixed(1) + ' ' + y(q[k]).toFixed(1);
      drawing = true;
    });
    const value = p[at][k];
    const dot = value === null ? '' : `<circle class="dot" cx="${x(at)}" cy="${y(value)}" r="5"/>`;
    const cursor = pick === null ? '' : `<line class="cursor" x1="${x(at)}" x2="${x(at)}" y1="${top}" y2="${bottom}"/>`;
    const times = k < 2 ? '' : `<text x="${left}" y="93">${duration(span * past.interval)} ago</text><text x="${right}" y="93" text-anchor="end">now</text>`;
    return `<div class="chart"><div class="row"><span>${name}</span><strong>${value === null ? '--' : (k === 1 ? value.toFixed(1) : value) + unit}</strong></div>`
      + `<svg aria-hidden="true">${bands}${grid}${cursor}<path class="line" d="${path}"/>${dot}${times}</svg></div>`;
  }).join('');
}

function pickAt(event) {
  const box = $('charts').getBoundingClientRect(), n = past.points.length;
  const back = (box.width - 8 - (event.clientX - box.left)) / (box.width - 42) * Math.max(n - 1, 24);
  pick = Math.round(back);
  drawCharts();
}
$('charts').onpointermove = $('charts').onpointerdown = pickAt;
$('charts').onpointerleave = $('charts').onblur = () => { pick = null; drawCharts(); };
$('charts').onkeydown = e => {
  if (e.key === 'ArrowLeft') pick = pick === null ? 0 : pick + 1;
  else if (e.key === 'ArrowRight') pick = pick === null ? 0 : pick - 1;
  else if (e.key === 'Escape') pick = null;
  else return;
  e.preventDefault();
  drawCharts();
};
addEventListener('resize', drawCharts);

async function loadPlants() {
  const r = await fetch('/api/plants');
  if (!r.ok) throw new Error(r.status);
  const list = await r.json();
  for (const [i, p] of list.entries()) {
    const label = document.createElement('label'), input = document.createElement('input'), name = document.createElement('span');
    Object.assign(input, { type: 'radio', name: 'plant', value: i, disabled: true });
    input.onchange = () => {
      editing.delete('start');
      editing.delete('stop');
      send('/api/plant', { plant: i });
    };
    name.textContent = p.name;
    label.append(input, name);
    $('plants').append(label);
  }
  plants = list;
}

async function poll() {
  try {
    if (!plants) await loadPlants();
    if (!busy) await call('/api/status');
    if (Date.now() - pastAt >= past.interval * 1000) await loadHistory();
  } catch (e) {
    lost();
  }
  setTimeout(poll, 2000);
}
poll();
</script>
</body>
</html>
)HTML";
