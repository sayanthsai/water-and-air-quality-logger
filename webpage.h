// Web page shown by the ESP32
#pragma once
#include <Arduino.h>

const char PAGE_HTML[] PROGMEM = R"HTMLPAGE(
<!doctype html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1">
<meta name="theme-color" content="#071b2b">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="black-translucent">
<title>AquaSense Buoy</title>
<style>
:root{
  --bg-1:#0d3350; --bg-2:#071b2b; --bg-3:#040f19;
  --card-bg:rgba(255,255,255,0.055); --card-border:rgba(255,255,255,0.12);
  --text-main:#eaf6ff; --text-dim:#8fb3c9;
  --accent:#22d3ee; --accent-warm:#f2b134;
  --good:#34d399; --fair:#f2c14e; --poor:#f2924e; --bad:#ff6b5f; --unknown:#7f97a6;
  --radius:18px;
}
*{box-sizing:border-box;margin:0;padding:0;}
html,body{height:100%;}
body{
  font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Helvetica,Arial,sans-serif;
  background:
    radial-gradient(circle at 15% -10%, var(--bg-1) 0%, transparent 55%),
    linear-gradient(180deg, var(--bg-2) 0%, var(--bg-3) 100%);
  color:var(--text-main);
  min-height:100vh;
  padding-bottom:36px;
  -webkit-font-smoothing:antialiased;
}

header.topbar{
  position:sticky; top:0; z-index:10;
  background:rgba(7,27,43,0.88); backdrop-filter:blur(10px);
}
.topbar-inner{
  display:flex; align-items:center; justify-content:space-between;
  padding:14px 18px 10px;
}
.brand{display:flex; flex-direction:column; line-height:1.15;}
.brand-name{font-size:1.15rem; font-weight:700; display:flex; gap:8px; align-items:center;}
.brand-eyebrow{font-size:0.62rem; letter-spacing:.14em; text-transform:uppercase; color:var(--text-dim); margin-top:2px;}
.status-pill{display:flex; align-items:center; gap:6px; font-size:0.78rem; color:var(--text-dim); background:rgba(255,255,255,0.05); padding:6px 12px; border-radius:20px; border:1px solid var(--card-border);}
.dot{width:8px;height:8px;border-radius:50%;background:var(--unknown);transition:background .3s;}
.dot.ok{background:var(--good); box-shadow:0 0 8px var(--good);}
.dot.bad{background:var(--bad); box-shadow:0 0 8px var(--bad);}

/* Signature wave divider */
.wave-divider{position:relative; height:22px; overflow:hidden;}
.wave-divider svg{position:absolute; top:0; left:0; width:200%; height:100%;}
.wave-front{animation:waveScroll 11s linear infinite; color:var(--accent); opacity:.55;}
.wave-back{animation:waveScroll 17s linear infinite reverse; color:var(--accent-warm); opacity:.28;}
@keyframes waveScroll{ from{transform:translateX(0);} to{transform:translateX(-50%);} }
@media (prefers-reduced-motion: reduce){ .wave-front,.wave-back{animation:none;} }

main{max-width:1100px; margin:0 auto; padding:18px 16px 0;}

.health-banners{display:grid; grid-template-columns:1fr; gap:12px; margin-bottom:16px;}
@media(min-width:700px){.health-banners{grid-template-columns:1fr 1fr;}}
.banner{
  display:flex; align-items:center; gap:16px;
  background:var(--card-bg); border:1px solid var(--card-border);
  border-radius:var(--radius); padding:16px 20px;
}
.ring{
  --pct:0; --ring-color:var(--unknown);
  width:60px; height:60px; border-radius:50%; flex:none;
  background:conic-gradient(var(--ring-color) calc(var(--pct)*1%), rgba(255,255,255,0.08) 0);
  display:flex; align-items:center; justify-content:center; position:relative;
}
.ring::before{content:"";position:absolute; inset:6px; border-radius:50%; background:#0a2233;}
.ring span{position:relative; z-index:1; font-size:0.72rem; font-weight:700;}
.banner-label{font-size:0.78rem; color:var(--text-dim); display:flex; align-items:center; gap:6px;}
.banner-value{font-size:1.35rem; font-weight:700; margin-top:2px;}

.cards-grid{display:grid; grid-template-columns:1fr; gap:12px; margin-bottom:20px;}
@media(min-width:600px){.cards-grid{grid-template-columns:1fr 1fr;}}
@media(min-width:1000px){.cards-grid{grid-template-columns:repeat(4,1fr);}}
.card{background:var(--card-bg); border:1px solid var(--card-border); border-radius:var(--radius); padding:16px;}
.card-head{display:flex; align-items:center; gap:8px; color:var(--text-dim); font-size:0.82rem; margin-bottom:10px;}
.card-value{font-size:1.9rem; font-weight:700; display:flex; align-items:baseline; gap:6px; font-variant-numeric:tabular-nums;}
.card-value .unit{font-size:0.85rem; color:var(--text-dim); font-weight:400;}
.card-sub{font-size:0.78rem; color:var(--text-dim); margin-top:2px;}
.spark{width:100%; height:38px; margin-top:8px; display:block;}

.history-section, .log-table-section{background:var(--card-bg); border:1px solid var(--card-border); border-radius:var(--radius); padding:16px; margin-bottom:20px;}
.history-head{display:flex; flex-wrap:wrap; align-items:center; justify-content:space-between; gap:10px; margin-bottom:10px;}
.history-head h2{font-size:0.95rem; font-weight:700;}
.tabs{display:flex; flex-wrap:wrap; gap:6px;}
.tab{background:rgba(255,255,255,0.06); border:1px solid var(--card-border); color:var(--text-dim); padding:6px 12px; border-radius:20px; font-size:0.74rem; cursor:pointer;}
.tab.active{background:var(--accent); border-color:var(--accent); color:#04222b; font-weight:700;}
.main-chart{width:100%; height:210px; display:block;}
.chart-footer{display:flex; flex-wrap:wrap; justify-content:space-between; align-items:center; gap:10px; margin-top:10px; font-size:0.78rem; color:var(--text-dim);}
.chart-actions button{background:rgba(255,255,255,0.08); border:1px solid var(--card-border); color:var(--text-main); padding:7px 13px; border-radius:10px; font-size:0.76rem; cursor:pointer; margin-left:6px;}
.chart-actions button.danger{border-color:rgba(255,107,95,0.5); color:#ffb0a6;}

summary{cursor:pointer; font-weight:700; font-size:0.9rem; padding:4px 0;}
.table-wrap{overflow-x:auto; margin-top:10px;}
table{width:100%; border-collapse:collapse; font-size:0.76rem;}
th,td{padding:6px 10px; text-align:left; border-bottom:1px solid var(--card-border); white-space:nowrap;}
th{color:var(--text-dim); font-weight:600;}

footer{max-width:1100px; margin:0 auto; padding:10px 18px 0; display:flex; flex-wrap:wrap; gap:14px; font-size:0.72rem; color:var(--text-dim);}

.banner.status-Excellent, .banner.status-Good{ }
</style>
</head>
<body>
<header class="topbar">
  <div class="topbar-inner">
    <div class="brand">
      <div class="brand-name">🌊 AquaSense Buoy</div>
      <div class="brand-eyebrow">Water &amp; Environment Monitor</div>
    </div>
    <div class="status-pill"><span class="dot" id="connDot"></span><span id="connText">Connecting…</span></div>
  </div>
  <div class="wave-divider" aria-hidden="true">
    <svg class="wave-back" viewBox="0 0 2400 40" preserveAspectRatio="none" fill="none" stroke="currentColor" stroke-width="3">
      <path d="M0,20 C100,35 200,5 300,20 C400,35 500,5 600,20 C700,35 800,5 900,20 C1000,35 1100,5 1200,20 C1300,35 1400,5 1500,20 C1600,35 1700,5 1800,20 C1900,35 2000,5 2100,20 C2200,35 2300,5 2400,20"/>
    </svg>
    <svg class="wave-front" viewBox="0 0 2400 40" preserveAspectRatio="none" fill="none" stroke="currentColor" stroke-width="3">
      <path d="M0,22 C100,8 200,36 300,22 C400,8 500,36 600,22 C700,8 800,36 900,22 C1000,8 1100,36 1200,22 C1300,8 1400,36 1500,22 C1600,8 1700,36 1800,22 C1900,8 2000,36 2100,22 C2200,8 2300,36 2400,22"/>
    </svg>
  </div>
</header>

<main>
  <section class="health-banners">
    <div class="banner" id="waterBanner">
      <div class="ring" id="waterRing"><span id="waterRingPct">--</span></div>
      <div>
        <div class="banner-label">💧 Water Health</div>
        <div class="banner-value" id="waterHealthText">--</div>
      </div>
    </div>
    <div class="banner" id="envBanner">
      <div class="ring" id="envRing"><span id="envRingPct">--</span></div>
      <div>
        <div class="banner-label">🌍 Environment Health</div>
        <div class="banner-value" id="envHealthText">--</div>
      </div>
    </div>
  </section>

  <section class="cards-grid">
    <div class="card">
      <div class="card-head"><span>🌡️</span><span>Water Temperature</span></div>
      <div class="card-value"><span id="waterTemp">--</span><span class="unit">°C</span></div>
      <canvas class="spark" id="sparkWaterTemp"></canvas>
    </div>
    <div class="card">
      <div class="card-head"><span>💧</span><span>Water TDS</span></div>
      <div class="card-value"><span id="tdsPpm">--</span><span class="unit">ppm</span></div>
      <div class="card-sub" id="tdsVoltage">-- V</div>
      <canvas class="spark" id="sparkTds"></canvas>
    </div>
    <div class="card">
      <div class="card-head"><span>☁️</span><span>Air Temp &amp; Humidity</span></div>
      <div class="card-value"><span id="airTemp">--</span><span class="unit">°C</span></div>
      <div class="card-sub"><span id="humidity">--</span>% RH</div>
      <canvas class="spark" id="sparkAir"></canvas>
    </div>
    <div class="card">
      <div class="card-head"><span>💨</span><span>Air Quality</span></div>
      <div class="card-value"><span id="co2ppm">--</span><span class="unit">ppm CO₂eq</span></div>
      <div class="card-sub" id="mqVoltage">-- V</div>
      <canvas class="spark" id="sparkMq"></canvas>
    </div>
  </section>

  <section class="history-section">
    <div class="history-head">
      <h2>📊 History</h2>
      <div class="tabs" id="metricTabs">
        <button data-metric="waterTemp" class="tab active">Water Temp</button>
        <button data-metric="tdsPpm" class="tab">TDS</button>
        <button data-metric="airTemp" class="tab">Air Temp</button>
        <button data-metric="humidity" class="tab">Humidity</button>
        <button data-metric="co2ppm" class="tab">Air Quality</button>
      </div>
    </div>
    <canvas id="mainChart" class="main-chart"></canvas>
    <div class="chart-footer">
      <span id="chartInfo">Waiting for data…</span>
      <div class="chart-actions">
        <button id="exportBtn">📥 Export CSV</button>
        <button id="clearBtn" class="danger">🗑️ Clear Log</button>
      </div>
    </div>
  </section>

  <section class="log-table-section">
    <details>
      <summary>📋 Recent readings (raw log)</summary>
      <div class="table-wrap">
        <table id="logTable">
          <thead><tr><th>Logged</th><th>Water °C</th><th>TDS ppm</th><th>Air °C</th><th>RH %</th><th>CO₂eq</th></tr></thead>
          <tbody></tbody>
        </table>
      </div>
    </details>
  </section>
</main>

<footer>
  <span>AP: <b id="apSsid">--</b></span>
  <span>IP: <b>192.168.4.1</b></span>
  <span id="clientsText">Devices: --</span>
  <span id="uptimeText">Uptime: --</span>
</footer>

<script>
const els = {
  connDot: document.getElementById('connDot'),
  connText: document.getElementById('connText'),
  waterBanner: document.getElementById('waterBanner'),
  envBanner: document.getElementById('envBanner'),
  waterRing: document.getElementById('waterRing'),
  waterRingPct: document.getElementById('waterRingPct'),
  envRing: document.getElementById('envRing'),
  envRingPct: document.getElementById('envRingPct'),
  waterHealthText: document.getElementById('waterHealthText'),
  envHealthText: document.getElementById('envHealthText'),
  waterTemp: document.getElementById('waterTemp'),
  tdsPpm: document.getElementById('tdsPpm'),
  tdsVoltage: document.getElementById('tdsVoltage'),
  airTemp: document.getElementById('airTemp'),
  humidity: document.getElementById('humidity'),
  co2ppm: document.getElementById('co2ppm'),
  mqVoltage: document.getElementById('mqVoltage'),
  apSsid: document.getElementById('apSsid'),
  clientsText: document.getElementById('clientsText'),
  uptimeText: document.getElementById('uptimeText'),
  chartInfo: document.getElementById('chartInfo'),
};

const shortSeries = { waterTemp:[], tdsPpm:[], airTemp:[], humidity:[], co2ppm:[] };
const SHORT_MAX = 40;
let longHistory = [];
let selectedMetric = 'waterTemp';
let baseUptime = 0;
let uptimeTimerStart = Date.now();

const METRIC_META = {
  waterTemp:{label:'Water Temp', unit:'°C', color:'#22d3ee'},
  tdsPpm:{label:'TDS', unit:'ppm', color:'#34d399'},
  airTemp:{label:'Air Temp', unit:'°C', color:'#f2c14e'},
  humidity:{label:'Humidity', unit:'%', color:'#c084fc'},
  co2ppm:{label:'Air Quality', unit:'ppm CO₂eq', color:'#f2924e'},
};
const STATUS_PCT = {Excellent:96, Good:75, Fair:50, Moderate:50, Poor:28, Unsafe:10, Hazardous:10, Unknown:0};
const STATUS_COLOR = {Excellent:'var(--good)', Good:'var(--good)', Fair:'var(--fair)', Moderate:'var(--fair)', Poor:'var(--poor)', Unsafe:'var(--bad)', Hazardous:'var(--bad)', Unknown:'var(--unknown)'};

function setConn(ok){
  els.connDot.className = 'dot ' + (ok ? 'ok' : 'bad');
  els.connText.textContent = ok ? 'Live' : 'Offline';
}
function fmt(n, d=1){
  return (n===null || n===undefined || isNaN(n)) ? '--' : Number(n).toFixed(d);
}

async function fetchData(){
  try{
    const res = await fetch('/api/data', {cache:'no-store'});
    if(!res.ok) throw new Error('bad status');
    const d = await res.json();
    setConn(true);
    applyData(d);
  }catch(e){ setConn(false); }
}

function applyData(d){
  els.waterTemp.textContent = d.waterTempOk ? fmt(d.waterTemp,1) : '--';
  els.tdsPpm.textContent = fmt(d.tdsPpm,0);
  els.tdsVoltage.textContent = fmt(d.tdsVoltage,3) + ' V';
  els.airTemp.textContent = d.dhtOk ? fmt(d.airTemp,1) : '--';
  els.humidity.textContent = d.dhtOk ? fmt(d.humidity,1) : '--';
  els.co2ppm.textContent = fmt(d.co2ppm,0);
  els.mqVoltage.textContent = fmt(d.mqVoltage,3) + ' V';

  setBanner(els.waterBanner, els.waterHealthText, els.waterRing, els.waterRingPct, d.waterStatus);
  setBanner(els.envBanner, els.envHealthText, els.envRing, els.envRingPct, d.envStatus);

  els.apSsid.textContent = d.apSsid || '--';
  els.clientsText.textContent = 'Devices: ' + (d.clients !== undefined ? d.clients : '--');
  baseUptime = d.uptime || 0;
  uptimeTimerStart = Date.now();
  updateUptimeText();

  pushShort('waterTemp', d.waterTempOk ? d.waterTemp : null);
  pushShort('tdsPpm', d.tdsPpm);
  pushShort('airTemp', d.dhtOk ? d.airTemp : null);
  pushShort('humidity', d.dhtOk ? d.humidity : null);
  pushShort('co2ppm', d.co2ppm);

  drawSpark('sparkWaterTemp', shortSeries.waterTemp, METRIC_META.waterTemp.color);
  drawSpark('sparkTds', shortSeries.tdsPpm, METRIC_META.tdsPpm.color);
  drawSpark('sparkAir', shortSeries.airTemp, METRIC_META.airTemp.color);
  drawSpark('sparkMq', shortSeries.co2ppm, METRIC_META.co2ppm.color);
}

function setBanner(bannerEl, textEl, ringEl, pctEl, status){
  const s = status || 'Unknown';
  textEl.textContent = s;
  bannerEl.className = 'banner status-' + s;
  const pct = STATUS_PCT[s] !== undefined ? STATUS_PCT[s] : 0;
  ringEl.style.setProperty('--pct', pct);
  ringEl.style.setProperty('--ring-color', STATUS_COLOR[s] || 'var(--unknown)');
  pctEl.textContent = s === 'Unknown' ? '--' : pct + '%';
}

function pushShort(key, value){
  const arr = shortSeries[key];
  arr.push(value);
  if(arr.length > SHORT_MAX) arr.shift();
}

function updateUptimeText(){
  const elapsed = Math.floor((Date.now() - uptimeTimerStart) / 1000);
  const total = baseUptime + elapsed;
  const h = Math.floor(total/3600), m = Math.floor((total%3600)/60), s = total%60;
  els.uptimeText.textContent = 'Uptime: ' + h + 'h ' + m + 'm ' + s + 's';
}
setInterval(updateUptimeText, 1000);

async function fetchHistory(){
  try{
    const res = await fetch('/api/history', {cache:'no-store'});
    if(!res.ok) throw new Error('bad status');
    longHistory = await res.json();
    renderMainChart();
    renderLogTable();
  }catch(e){ /* keep last known history on failure */ }
}

function renderMainChart(){
  const meta = METRIC_META[selectedMetric];
  const values = longHistory.map(p => p[selectedMetric]);
  drawChart('mainChart', values, meta.color);
  els.chartInfo.textContent = longHistory.length === 0
    ? 'No history yet — the first entry logs automatically.'
    : longHistory.length + ' logged points · ' + meta.label + ' (' + meta.unit + ')';
}

function renderLogTable(){
  const tbody = document.querySelector('#logTable tbody');
  tbody.innerHTML = '';
  const rows = longHistory.slice(-25).reverse();
  for(const r of rows){
    const tr = document.createElement('tr');
    tr.innerHTML = '<td>' + formatAgo(r.t) + '</td>' +
      '<td>' + fmt(r.waterTemp,1) + '</td>' +
      '<td>' + fmt(r.tdsPpm,0) + '</td>' +
      '<td>' + fmt(r.airTemp,1) + '</td>' +
      '<td>' + fmt(r.humidity,1) + '</td>' +
      '<td>' + fmt(r.co2ppm,0) + '</td>';
    tbody.appendChild(tr);
  }
}

function formatAgo(t){
  const now = baseUptime + Math.floor((Date.now()-uptimeTimerStart)/1000);
  const diff = Math.max(0, now - t);
  if(diff < 60) return diff + 's ago';
  if(diff < 3600) return Math.floor(diff/60) + 'm ago';
  return Math.floor(diff/3600) + 'h ' + Math.floor((diff%3600)/60) + 'm ago';
}

document.getElementById('metricTabs').addEventListener('click', (e)=>{
  const btn = e.target.closest('.tab');
  if(!btn) return;
  document.querySelectorAll('.tab').forEach(t=>t.classList.remove('active'));
  btn.classList.add('active');
  selectedMetric = btn.dataset.metric;
  renderMainChart();
});

document.getElementById('exportBtn').addEventListener('click', ()=>{
  window.location.href = '/api/export';
});

document.getElementById('clearBtn').addEventListener('click', async ()=>{
  if(!confirm('Clear all logged history? This cannot be undone.')) return;
  try{
    await fetch('/api/reset', {method:'POST'});
    await fetchHistory();
  }catch(e){ alert('Failed to clear log'); }
});

// ---- Canvas drawing (no external chart library — AP mode has no internet) ----
function prepCanvas(id){
  const canvas = document.getElementById(id);
  const dpr = window.devicePixelRatio || 1;
  const rect = canvas.getBoundingClientRect();
  canvas.width = Math.max(1, rect.width * dpr);
  canvas.height = Math.max(1, rect.height * dpr);
  const ctx = canvas.getContext('2d');
  ctx.setTransform(dpr,0,0,dpr,0,0);
  return {ctx, w:rect.width, h:rect.height};
}

function drawSpark(id, values, color){
  const clean = values.filter(v => v!==null && v!==undefined && !isNaN(v));
  const {ctx, w, h} = prepCanvas(id);
  ctx.clearRect(0,0,w,h);
  if(clean.length < 2) return;
  const min = Math.min(...clean), max = Math.max(...clean);
  const range = (max-min) || 1;
  ctx.beginPath();
  clean.forEach((v,i)=>{
    const x = (i/(clean.length-1)) * (w-4) + 2;
    const y = h - 4 - ((v-min)/range) * (h-8);
    if(i===0) ctx.moveTo(x,y); else ctx.lineTo(x,y);
  });
  ctx.strokeStyle = color;
  ctx.lineWidth = 2;
  ctx.lineJoin = 'round';
  ctx.stroke();
}

function drawChart(id, values, color){
  const {ctx, w, h} = prepCanvas(id);
  ctx.clearRect(0,0,w,h);
  const padL = 40, padR = 10, padT = 10, padB = 10;
  const plotW = w - padL - padR, plotH = h - padT - padB;

  const clean = values.filter(v => v!==null && v!==undefined && !isNaN(v));
  if(clean.length < 2){
    ctx.fillStyle = '#8fb3c9';
    ctx.font = '12px sans-serif';
    ctx.fillText('Waiting for enough data…', padL, h/2);
    return;
  }
  const min = Math.min(...clean), max = Math.max(...clean);
  const range = (max-min) || 1;

  ctx.strokeStyle = 'rgba(255,255,255,0.08)';
  ctx.lineWidth = 1;
  ctx.font = '10px sans-serif';
  ctx.fillStyle = '#8fb3c9';
  const gridLines = 4;
  for(let i=0;i<=gridLines;i++){
    const y = padT + (plotH/gridLines)*i;
    ctx.beginPath();
    ctx.moveTo(padL,y);
    ctx.lineTo(w-padR,y);
    ctx.stroke();
    const val = max - (range/gridLines)*i;
    ctx.fillText(val.toFixed(1), 2, y+3);
  }

  const pts = [];
  values.forEach((v,i)=>{
    if(v===null || v===undefined || isNaN(v)) return;
    const x = padL + (i/(values.length-1)) * plotW;
    const y = padT + plotH - ((v-min)/range)*plotH;
    pts.push([x,y]);
  });
  if(pts.length < 2) return;

  ctx.beginPath();
  pts.forEach(([x,y],i)=>{ if(i===0) ctx.moveTo(x,y); else ctx.lineTo(x,y); });
  ctx.strokeStyle = color;
  ctx.lineWidth = 2;
  ctx.lineJoin = 'round';
  ctx.stroke();

  ctx.lineTo(pts[pts.length-1][0], padT+plotH);
  ctx.lineTo(pts[0][0], padT+plotH);
  ctx.closePath();
  ctx.fillStyle = color + '22';
  ctx.fill();
}

fetchData();
fetchHistory();
setInterval(fetchData, 2000);
setInterval(fetchHistory, 15000);
</script>
</body>
</html>
)HTMLPAGE";
