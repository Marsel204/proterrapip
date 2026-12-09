#pragma once
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en" data-theme="dark">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ProTerra · Adaptive Duration Irrigation</title>
<style>
  :root{
    --bg:#090e17;
    --bg-grad:radial-gradient(1100px 420px at 12% -10%, rgba(56,189,248,.10), transparent 60%),
              radial-gradient(900px 400px at 88% -8%, rgba(34,197,94,.09), transparent 55%);
    --surface:#111827;
    --surface-2:#172133;
    --surface-glass:rgba(17,24,39,.78);
    --border:#243247;
    --border-strong:#334663;
    --ink:#f1f5f9;
    --muted:#94a3b8;
    --soil:#38bdf8;
    --flow:#22c55e;
    --warn:#f59e0b;
    --danger:#ef4444;
    --danger-ink:#fecaca;
    --ok-ink:#86efac;
    --grid:rgba(148,163,184,.13);
    --radius:14px;
    --radius-sm:9px;
    --shadow:0 8px 28px rgba(0,0,0,.28);
    --mono:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;
    --sans:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Inter,sans-serif;
  }
  [data-theme="light"]{
    --bg:#f1f5f9;
    --bg-grad:radial-gradient(1000px 380px at 10% -10%, rgba(2,132,199,.08), transparent 60%),
              radial-gradient(900px 380px at 90% -10%, rgba(22,163,74,.08), transparent 55%);
    --surface:#ffffff;
    --surface-2:#f8fafc;
    --surface-glass:rgba(255,255,255,.86);
    --border:#dbe3ee;
    --border-strong:#bfd0e3;
    --ink:#0f172a;
    --muted:#475569;
    --soil:#0284c7;
    --flow:#16a34a;
    --warn:#d97706;
    --danger:#dc2626;
    --danger-ink:#991b1b;
    --ok-ink:#166534;
    --grid:rgba(15,23,42,.08);
    --shadow:0 4px 18px rgba(15,23,42,.06);
  }
  *{box-sizing:border-box}
  html,body{margin:0;padding:0;background:var(--bg);background-image:var(--bg-grad);background-attachment:fixed;
    color:var(--ink);font-family:var(--sans);font-size:14px;line-height:1.45;-webkit-font-smoothing:antialiased}
  .app{max-width:1100px;margin:0 auto;padding:16px;display:flex;flex-direction:column;gap:14px}

  .topbar{
    position:sticky;top:10px;z-index:20;
    display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:12px;
    background:var(--surface-glass);backdrop-filter:blur(12px);-webkit-backdrop-filter:blur(12px);
    border:1px solid var(--border);border-radius:var(--radius);padding:12px 16px;box-shadow:var(--shadow);
  }
  .brand{display:flex;align-items:center;gap:11px;min-width:0}
  .logo{
    width:36px;height:36px;border-radius:10px;flex:0 0 auto;
    background:linear-gradient(135deg, rgba(34,197,94,.22), rgba(56,189,248,.22));
    border:1px solid var(--border-strong);display:grid;place-items:center;color:var(--flow);
  }
  .brand-txt h1{margin:0;font-size:15.5px;font-weight:700;letter-spacing:-.015em;white-space:nowrap}
  .brand-meta{display:flex;align-items:center;gap:8px;flex-wrap:wrap;margin-top:2px;font-family:var(--mono);font-size:11px;color:var(--muted)}
  .live-dot{display:inline-flex;align-items:center;gap:5px;font-weight:700;color:var(--flow)}
  .live-dot i{width:7px;height:7px;border-radius:50%;background:var(--flow);display:inline-block;
    box-shadow:0 0 0 3px rgba(34,197,94,.22);animation:pulse 1.8s infinite}
  .live-dot.stale{color:var(--danger)}
  .live-dot.stale i{background:var(--danger);box-shadow:0 0 0 3px rgba(239,68,68,.24);animation:none}
  @keyframes pulse{0%,100%{opacity:1}50%{opacity:.4}}
  @media(prefers-reduced-motion:reduce){.live-dot i{animation:none} *{transition:none!important}}

  .top-actions{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
  .state-pill{
    font-family:var(--mono);font-size:11px;font-weight:700;letter-spacing:.03em;
    padding:6px 11px;border-radius:999px;background:var(--surface-2);border:1px solid var(--border-strong);color:var(--ink)
  }
  .state-pill.ok{border-color:rgba(34,197,94,.5);color:var(--flow)}
  .state-pill.run{border-color:rgba(56,189,248,.6);color:var(--soil)}
  .state-pill.warn{border-color:rgba(245,158,11,.6);color:var(--warn)}
  .state-pill.err{background:rgba(239,68,68,.16);border-color:var(--danger);color:var(--danger-ink)}

  .btn{
    display:inline-flex;align-items:center;justify-content:center;gap:6px;
    min-height:36px;padding:7px 13px;border-radius:var(--radius-sm);
    border:1px solid var(--border-strong);background:var(--surface-2);color:var(--ink);
    font-family:var(--sans);font-size:12.5px;font-weight:600;cursor:pointer;
    transition:background .15s,border-color .15s,opacity .15s;
  }
  .btn:hover{border-color:var(--soil)}
  .btn:focus-visible{outline:2px solid var(--soil);outline-offset:2px}
  .btn-sm{min-height:30px;padding:4px 10px;font-size:11.5px}
  .btn-icon{width:36px;padding:0}
  .btn-primary{background:var(--flow);border-color:var(--flow);color:#042412}
  .btn-primary:hover{opacity:.92;border-color:var(--flow)}
  .btn-blue{background:var(--soil);border-color:var(--soil);color:#062033}
  .btn-blue:hover{opacity:.92;border-color:var(--soil)}
  .btn-warn{background:var(--warn);border-color:var(--warn);color:#261300}
  .btn-danger{background:var(--danger);border-color:var(--danger);color:#fff}
  .btn-danger:hover{opacity:.92;border-color:var(--danger)}
  .btn.active{background:var(--soil);border-color:var(--soil);color:#062033}

  .fault-banner{
    display:none;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap;
    background:rgba(239,68,68,.14);border:1px solid var(--danger);border-radius:var(--radius);padding:12px 16px
  }
  .fault-banner.show{display:flex}

  .kpi-grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:12px}
  @media(max-width:860px){.kpi-grid{grid-template-columns:repeat(2,minmax(0,1fr))}}
  @media(max-width:480px){.kpi-grid{grid-template-columns:1fr}}
  .kpi{
    background:var(--surface);border:1px solid var(--border);border-radius:var(--radius);
    padding:13px 15px;box-shadow:var(--shadow);display:flex;flex-direction:column;gap:8px;position:relative;overflow:hidden
  }
  .kpi::before{content:"";position:absolute;top:0;left:0;right:0;height:2.5px;background:var(--accent-bar,var(--border))}
  .kpi-top{display:flex;align-items:center;justify-content:space-between;gap:8px}
  .kpi-title{display:flex;align-items:center;gap:6px;font-size:12px;font-weight:600;color:var(--muted);min-width:0}
  .kpi-title span{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
  .kpi-val-row{display:flex;align-items:baseline;justify-content:space-between;gap:8px}
  .kpi-val{font-family:var(--mono);font-size:25px;font-weight:700;letter-spacing:-.025em;font-variant-numeric:tabular-nums;line-height:1.1}
  .kpi-unit{font-size:12px;font-weight:600;color:var(--muted);margin-left:3px}
  .kpi-sub{font-family:var(--mono);font-size:11px;color:var(--muted);display:flex;justify-content:space-between;gap:6px}
  .mini-bar{position:relative;height:7px;border-radius:999px;background:var(--surface-2);overflow:hidden;border:1px solid var(--border)}
  .mini-bar .fill{height:100%;width:0;border-radius:999px;transition:width .25s ease}
  .mini-bar .mark{position:absolute;top:0;bottom:0;width:2px;background:var(--ink);opacity:.85}
  .chip{font-family:var(--mono);font-size:10px;font-weight:700;padding:2px 7px;border-radius:999px;white-space:nowrap}
  .chip-dry{background:rgba(239,68,68,.18);color:var(--danger-ink);border:1px solid rgba(239,68,68,.45)}
  .chip-ok{background:rgba(34,197,94,.16);color:var(--ok-ink);border:1px solid rgba(34,197,94,.4)}
  .chip-off{background:var(--surface-2);color:var(--muted);border:1px solid var(--border)}

  .charts-grid{display:grid;grid-template-columns:1fr 1fr;gap:14px}
  @media(max-width:860px){.charts-grid{grid-template-columns:1fr}}
  .card{
    background:var(--surface);border:1px solid var(--border);border-radius:var(--radius);
    padding:15px 16px;box-shadow:var(--shadow);display:flex;flex-direction:column;gap:12px
  }
  .card-head{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:8px}
  .card-title{display:flex;align-items:center;gap:8px}
  .card-title h2{margin:0;font-size:14px;font-weight:700;letter-spacing:-.01em}
  .pin-tag{font-family:var(--mono);font-size:10.5px;color:var(--muted);background:var(--surface-2);
    border:1px solid var(--border);padding:2px 7px;border-radius:6px}
  .chart-tools{display:flex;align-items:center;gap:5px;flex-wrap:wrap}
  .legend{display:flex;flex-wrap:wrap;align-items:center;gap:14px;font-size:11.5px;color:var(--muted)}
  .leg-item{display:inline-flex;align-items:center;gap:6px;font-family:var(--mono);font-size:11px}
  .leg-line{width:16px;height:0;border-top:2.5px solid currentColor;display:inline-block}
  .leg-line.dashed{border-top-style:dashed}
  .chart-wrap{position:relative;width:100%;height:240px;border-radius:var(--radius-sm);
    background:var(--surface-2);border:1px solid var(--border);overflow:hidden}
  canvas.chart-cv{width:100%;height:100%;display:block;cursor:crosshair}
  .chart-tip{
    position:absolute;top:8px;right:10px;pointer-events:none;
    font-family:var(--mono);font-size:11px;color:var(--ink);
    background:var(--surface-glass);backdrop-filter:blur(6px);
    border:1px solid var(--border-strong);border-radius:7px;padding:4px 9px;
    opacity:0;transition:opacity .12s
  }
  .chart-tip.show{opacity:1}
  .chart-foot{display:flex;flex-wrap:wrap;justify-content:space-between;gap:8px;font-family:var(--mono);font-size:11px;color:var(--muted)}

  .controls-grid{display:grid;grid-template-columns:1.2fr 1fr;gap:14px}
  @media(max-width:860px){.controls-grid{grid-template-columns:1fr}}
  .cfg-grid{display:grid;grid-template-columns:1.4fr .75fr .75fr .75fr .75fr;gap:8px;align-items:end;
    background:var(--surface-2);border:1px solid var(--border);border-radius:var(--radius-sm);padding:11px 12px}
  @media(max-width:600px){.cfg-grid{grid-template-columns:1fr 1fr}}
  .field{display:flex;flex-direction:column;gap:4px;min-width:0}
  .field label{font-family:var(--mono);font-size:10.5px;color:var(--muted)}
  .field input[type=text],.field input[type=number]{
    width:100%;height:34px;padding:0 8px;border-radius:7px;border:1px solid var(--border-strong);
    background:var(--surface);color:var(--ink);font-family:var(--mono);font-size:12px
  }
  .field input:focus{outline:2px solid var(--soil);outline-offset:1px;border-color:var(--soil)}
  .chk{display:inline-flex;align-items:center;gap:7px;font-size:12.5px;cursor:pointer;user-select:none;min-height:32px}
  .chk input{width:16px;height:16px;accent-color:var(--flow);cursor:pointer}
  .row{display:flex;flex-wrap:wrap;align-items:center;gap:8px}
  .slider-box{background:var(--surface-2);border:1px solid var(--border);border-radius:var(--radius-sm);padding:11px 12px;display:flex;flex-direction:column;gap:9px}
  input[type=range]{width:100%;height:6px;accent-color:var(--soil);cursor:pointer}
  .lcd-preview{
    font-family:var(--mono);font-size:12px;line-height:1.5;letter-spacing:.04em;
    background:#0c2b1e;color:#7ef7b8;border:1px solid #1d573e;border-radius:var(--radius-sm);
    padding:9px 12px;display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap
  }
  .sys-foot{font-family:var(--mono);font-size:11px;color:var(--muted);background:var(--surface-2);
    border:1px solid var(--border);border-radius:var(--radius-sm);padding:8px 11px;display:flex;justify-content:space-between;align-items:center;flex-wrap:wrap;gap:6px}
  svg.ico{width:16px;height:16px;flex:0 0 auto;stroke:currentColor;fill:none;stroke-width:1.9;stroke-linecap:round;stroke-linejoin:round}
</style>
</head>
<body>
<div class="app">

  <!-- STICKY HEADER -->
  <header class="topbar">
    <div class="brand">
      <div class="logo" aria-hidden="true">
        <svg class="ico" style="width:20px;height:20px" viewBox="0 0 24 24"><path d="M12 2.69l5.66 5.66a8 8 0 1 1-11.31 0z"/></svg>
      </div>
      <div class="brand-txt">
        <h1>ProTerra · Adaptive Duration Irrigation</h1>
        <div class="brand-meta">
          <span class="live-dot" id="live-ind"><i></i><span id="live-txt">LIVE</span></span>
          <span id="net-info">Connecting...</span>
        </div>
      </div>
    </div>
    <div class="top-actions">
      <span class="state-pill" id="state-pill">---</span>
      <button type="button" class="btn btn-primary" onclick="post('/api/action?cmd=start_auto')">Mulai Auto</button>
      <button type="button" class="btn" onclick="post('/api/action?cmd=standby')">Standby</button>
      <button type="button" class="btn btn-danger" onclick="post('/api/action?cmd=stop')">STOP ALL</button>
      <button type="button" class="btn btn-icon" aria-label="Toggle theme" onclick="toggleTheme()">
        <svg class="ico" viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M4.93 4.93l1.41 1.41m11.32 11.32 1.41 1.41M2 12h2m16 0h2M4.93 19.07l1.41-1.41m11.32-11.32 1.41-1.41"/></svg>
      </button>
    </div>
  </header>

  <!-- FAULT BANNER -->
  <div class="fault-banner" id="fault-box" role="alert">
    <div>
      <strong style="color:var(--danger-ink)">ALARM GANGGUAN:</strong>
      <span id="fault-text" style="font-family:var(--mono);margin-left:6px">---</span>
    </div>
    <button type="button" class="btn btn-warn" onclick="post('/api/action?cmd=reset_alarm')">Reset Alarm</button>
  </div>

  <!-- 4-COLUMN KPI STRIP -->
  <section class="kpi-grid" aria-label="Live sensor and adaptive estimator metrics">
    <div class="kpi" style="--accent-bar:var(--soil)">
      <div class="kpi-top">
        <div class="kpi-title">
          <svg class="ico" style="color:var(--soil)" viewBox="0 0 24 24" aria-hidden="true"><path d="M12 2.69l5.66 5.66a8 8 0 1 1-11.31 0z"/></svg>
          <span id="k-s-name">Selada</span>
        </div>
        <span class="chip chip-off" id="k-s-chip">--</span>
      </div>
      <div class="kpi-val-row">
        <div class="kpi-val" style="color:var(--soil)"><span id="k-s-pct">0.0</span><span class="kpi-unit">%</span></div>
        <span class="pin-tag">D35</span>
      </div>
      <div class="mini-bar"><div class="fill" id="k-s-bar" style="background:var(--soil)"></div><div class="mark" id="k-s-mark"></div></div>
      <div class="kpi-sub"><span id="k-s-raw">raw ----</span><span id="k-s-rng">target --</span></div>
    </div>

    <div class="kpi" style="--accent-bar:var(--warn)">
      <div class="kpi-top">
        <div class="kpi-title">
          <svg class="ico" style="color:var(--warn)" viewBox="0 0 24 24" aria-hidden="true"><path d="M3 3v18h18"/><path d="m19 9-5 5-4-4-3 3"/></svg>
          <span>Adaptive Gain (K̂)</span>
        </div>
        <span class="chip chip-off" id="k-est-chip">INIT</span>
      </div>
      <div class="kpi-val-row">
        <div class="kpi-val" style="color:var(--warn)"><span id="k-hat">1.00</span><span class="kpi-unit">pp/s</span></div>
        <span class="pin-tag" id="k-cyc">Cyc 0/6</span>
      </div>
      <div class="kpi-sub"><span id="k-tinfo">T_next: 3.0s</span><span id="k-dm">g: -- · ΔM: +0.0%</span></div>
    </div>

    <div class="kpi" style="--accent-bar:var(--flow)">
      <div class="kpi-top">
        <div class="kpi-title">
          <svg class="ico" style="color:var(--flow)" viewBox="0 0 24 24" aria-hidden="true"><path d="M2 12c2-3 4-3 6 0s4 3 6 0 4-3 6 0"/><path d="M2 17c2-3 4-3 6 0s4 3 6 0 4-3 6 0"/></svg>
          <span>Water Flow · YF-S201</span>
        </div>
        <span class="pin-tag">D27</span>
      </div>
      <div class="kpi-val-row">
        <div class="kpi-val" style="color:var(--flow)"><span id="k-flow">0.00</span><span class="kpi-unit">L/m</span></div>
      </div>
      <div class="kpi-sub"><span>Vol: <strong id="k-vol">0.000</strong> L</span><span>Pulsa: <strong id="k-pls">0</strong></span></div>
    </div>

    <div class="kpi" style="--accent-bar:var(--border-strong)">
      <div class="kpi-top">
        <div class="kpi-title">
          <svg class="ico" viewBox="0 0 24 24" aria-hidden="true"><path d="M13 2 3 14h9l-1 8 10-12h-9l1-8z"/></svg>
          <span>Pump &amp; Buzzer</span>
        </div>
        <span class="chip chip-off" id="k-act-chip">IDLE</span>
      </div>
      <div class="kpi-val-row">
        <div class="kpi-val"><span id="k-pwm">0</span><span class="kpi-unit">% PWM</span></div>
        <span class="pin-tag" id="k-rem">0.0s</span>
      </div>
      <div class="mini-bar"><div class="fill" id="k-pwm-bar" style="background:var(--soil)"></div></div>
      <div class="kpi-sub"><span>Pump(D14): <strong id="k-pump">OFF</strong></span><span>Bz(D32): <strong id="k-bz">OFF</strong></span></div>
    </div>
  </section>

  <!-- LIVE STREAMING GRAPHS -->
  <section class="charts-grid" aria-label="Real-time telemetry graphs">
    <div class="card">
      <div class="card-head">
        <div class="card-title">
          <h2>Soil Moisture Trend (0–100%)</h2>
          <span class="pin-tag">GPIO35</span>
        </div>
        <div class="chart-tools">
          <button type="button" class="btn btn-sm active" data-win="60" onclick="setWindow(60,this)">30s</button>
          <button type="button" class="btn btn-sm" data-win="120" onclick="setWindow(120,this)">60s</button>
          <button type="button" class="btn btn-sm" data-win="240" onclick="setWindow(240,this)">2m</button>
          <button type="button" class="btn btn-sm" id="btn-pause" onclick="togglePause()">Pause</button>
          <button type="button" class="btn btn-sm" onclick="clearGraphs()">Clear</button>
        </div>
      </div>
      <div class="legend">
        <span class="leg-item" style="color:var(--soil)"><i class="leg-line"></i><span id="leg-soil">Selada (D35)</span></span>
        <span class="leg-item" style="color:var(--warn)"><i class="leg-line dashed"></i>M_on (Min)</span>
        <span class="leg-item" style="color:var(--flow)"><i class="leg-line dashed"></i>M_target (Max)</span>
      </div>
      <div class="chart-wrap">
        <canvas id="soil-cv" class="chart-cv" aria-label="Real-time soil moisture chart"></canvas>
        <div class="chart-tip" id="soil-tip"></div>
      </div>
      <div class="chart-foot">
        <span id="soil-stats">Buffer: 0 pts · 2 Hz</span>
        <span>β=0.85 · λ=0.50 · T=[2..10s] · Cap=45s</span>
      </div>
    </div>

    <div class="card">
      <div class="card-head">
        <div class="card-title">
          <h2>Water Flow Rate (L/min)</h2>
          <span class="pin-tag">GPIO27 · YF-S201</span>
        </div>
        <div class="chart-tools">
          <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=reset_vol')">Reset Vol</button>
        </div>
      </div>
      <div class="legend">
        <span class="leg-item" style="color:var(--flow)"><i class="leg-line"></i>Debit (L/menit)</span>
        <span class="leg-item" style="color:var(--muted)" id="flow-peak">Peak: 0.00 L/m</span>
      </div>
      <div class="chart-wrap">
        <canvas id="flow-cv" class="chart-cv" aria-label="Real-time water flow chart"></canvas>
        <div class="chart-tip" id="flow-tip"></div>
      </div>
      <div class="chart-foot">
        <span>450 pulses/L · 2 ms glitch filter</span>
        <span id="flow-vol-foot">Total: 0.000 L</span>
      </div>
    </div>
  </section>

  <!-- BOTTOM CONTROL DECK -->
  <section class="controls-grid" aria-label="Adaptive parameters, LCD status, and bench controls">
    <div class="card">
      <div class="card-head">
        <div class="card-title">
          <h2>Adaptive Parameters &amp; 16×2 LCD</h2>
          <span class="pin-tag" id="save-msg">NVS Flash</span>
        </div>
        <div class="row">
          <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=reset_k')">Reset K̂</button>
          <button type="button" class="btn btn-sm btn-blue" onclick="saveConfig()">Simpan &amp; Terapkan</button>
        </div>
      </div>
      <div class="cfg-grid">
        <div class="field"><label for="in-name">Tanaman</label><input type="text" id="in-name" maxlength="20" value="Selada"></div>
        <div class="field"><label for="in-min">M_on %</label><input type="number" id="in-min" min="0" max="100" value="45"></div>
        <div class="field"><label for="in-max">Target %</label><input type="number" id="in-max" min="0" max="100" value="60"></div>
        <div class="field"><label for="in-soak">Soak (s)</label><input type="number" id="in-soak" min="3" max="300" value="15"></div>
        <div class="field"><label for="in-duty">Duty %</label><input type="number" id="in-duty" min="45" max="100" value="100"></div>
      </div>
      <div class="row">
        <label class="chk"><input type="checkbox" id="in-en" checked> Aktifkan Sensor D35</label>
        <label class="chk"><input type="checkbox" id="chk-bz" onchange="saveOptions()"> Buzzer saat siram</label>
        <label class="chk"><input type="checkbox" id="chk-flow" onchange="saveOptions()"> Proteksi No-Flow YF-S201</label>
      </div>
      <div class="lcd-preview">
        <div>
          <div id="lcd-l0">Selada        0%</div>
          <div id="lcd-l1">F:0.0L/m V:0.00</div>
        </div>
        <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=rescan_lcd')">Rescan LCD</button>
      </div>
    </div>

    <div class="card">
      <div class="card-head">
        <div class="card-title">
          <h2>Kontrol Manual Aktuator</h2>
          <span class="pin-tag">D14 &amp; D32</span>
        </div>
      </div>
      <div class="slider-box">
        <div class="kpi-top">
          <span style="font-size:12.5px;font-weight:600">Pompa MOSFET PWM (GPIO14)</span>
          <strong style="font-family:var(--mono)" id="slider-val">0%</strong>
        </div>
        <input type="range" id="pwm-slider" min="0" max="100" step="5" value="0" aria-label="Manual pump PWM"
               oninput="document.getElementById('slider-val').textContent=this.value+'%'"
               onchange="setManualPump(this.value)">
        <div class="row">
          <button type="button" class="btn btn-sm" onclick="setManualPump(0)">OFF</button>
          <button type="button" class="btn btn-sm btn-blue" onclick="setManualPump(45)">45%</button>
          <button type="button" class="btn btn-sm btn-blue" onclick="setManualPump(70)">70%</button>
          <button type="button" class="btn btn-sm btn-warn" onclick="setManualPump(100)">100%</button>
        </div>
      </div>
      <div class="row">
        <button type="button" class="btn btn-sm btn-blue" onclick="post('/api/buzzer?mode=beep')">Buzzer Beep 0.5s</button>
        <button type="button" class="btn btn-sm btn-warn" onclick="post('/api/buzzer?mode=on')">Buzzer ON</button>
        <button type="button" class="btn btn-sm" onclick="post('/api/buzzer?mode=off')">Buzzer OFF</button>
      </div>
      <div class="sys-foot">
        <span id="diag-lcd">LCD(D21/D22): --</span>
        <span id="diag-up">Sesi: 0.0s · Up: 0s</span>
      </div>
    </div>
  </section>
</div>

<script>
const MAX_BUF = 240;
let winPts = 60;
let paused = false;
let formSynced = false;
let lastOkMs = Date.now();
let peakFlow = 0;

const hist = { t: [], soil: [], flow: [] };
let lastState = null;

function cssVar(name) {
  return getComputedStyle(document.documentElement).getPropertyValue(name).trim();
}
function toggleTheme() {
  const cur = document.documentElement.getAttribute('data-theme') || 'dark';
  document.documentElement.setAttribute('data-theme', cur === 'dark' ? 'light' : 'dark');
  drawAllCharts();
}
function setWindow(pts, btn) {
  winPts = pts;
  document.querySelectorAll('[data-win]').forEach(b => b.classList.remove('active'));
  if (btn) btn.classList.add('active');
  drawAllCharts();
}
function togglePause() {
  paused = !paused;
  const b = document.getElementById('btn-pause');
  b.textContent = paused ? 'Resume' : 'Pause';
  b.classList.toggle('active', paused);
}
function clearGraphs() {
  hist.t.length = 0; hist.soil.length = 0; hist.flow.length = 0;
  peakFlow = 0;
  drawAllCharts();
}
async function post(url) {
  try {
    const r = await fetch(url, { method: 'POST' });
    const d = await r.json();
    if (d && d.status) applyState(d.status, false);
    return d;
  } catch (e) { return null; }
}
function syncForm(s) {
  document.getElementById('in-name').value = s.soilName;
  document.getElementById('in-min').value  = s.soilMin;
  document.getElementById('in-max').value  = s.soilMax;
  document.getElementById('in-soak').value = s.soakSec;
  document.getElementById('in-duty').value = s.fixedDuty;
  document.getElementById('in-en').checked = s.soilEn;
}
async function saveConfig() {
  const p = new URLSearchParams({
    name: document.getElementById('in-name').value.trim() || 'Selada',
    min: document.getElementById('in-min').value,
    max: document.getElementById('in-max').value,
    soak: document.getElementById('in-soak').value,
    duty: document.getElementById('in-duty').value,
    en: document.getElementById('in-en').checked ? '1' : '0'
  });
  document.getElementById('save-msg').textContent = 'Saving...';
  const d = await post('/api/config?' + p.toString());
  if (d && d.status) syncForm(d.status);
  document.getElementById('save-msg').textContent = 'Saved NVS';
  setTimeout(() => { document.getElementById('save-msg').textContent = 'NVS Flash'; }, 2000);
}
async function saveOptions() {
  const p = new URLSearchParams({
    bzOnPump: document.getElementById('chk-bz').checked ? '1' : '0',
    flowProt: document.getElementById('chk-flow').checked ? '1' : '0'
  });
  await post('/api/options?' + p.toString());
}
function setManualPump(duty) {
  document.getElementById('pwm-slider').value = duty;
  document.getElementById('slider-val').textContent = duty + '%';
  post('/api/pump?duty=' + duty);
}

function applyState(s, pushSample = true) {
  lastState = s;
  lastOkMs = Date.now();
  document.getElementById('live-ind').classList.remove('stale');
  document.getElementById('live-txt').textContent = paused ? 'PAUSED' : 'LIVE';
  document.getElementById('net-info').textContent = `IP ${s.ip} · ${s.rssi} dBm`;

  const sp = document.getElementById('state-pill');
  sp.textContent = s.manual ? 'MANUAL' : s.state;
  sp.className = 'state-pill ' + (
    s.state === 'GANGGUAN' ? 'err' :
    s.manual ? 'warn' :
    s.state === 'PENYIRAMAN' ? 'run' :
    s.state === 'PEMANTAUAN' || s.state === 'PERESAPAN' ? 'ok' : ''
  );

  const fb = document.getElementById('fault-box');
  fb.classList.toggle('show', s.state === 'GANGGUAN');
  if (s.state === 'GANGGUAN') document.getElementById('fault-text').textContent = s.fault;

  document.getElementById('k-s-name').textContent = s.soilName;
  document.getElementById('leg-soil').textContent = `${s.soilName} (D35)`;
  document.getElementById('k-s-pct').textContent  = s.soilPct.toFixed(1);
  document.getElementById('k-s-raw').textContent  = `raw ${s.soilRaw}`;
  document.getElementById('k-s-rng').textContent  = `${s.soilMin}-${s.soilMax}%`;
  document.getElementById('k-s-bar').style.width  = Math.min(100, Math.max(0, s.soilPct)) + '%';
  document.getElementById('k-s-mark').style.left  = Math.min(100, Math.max(0, s.soilMin)) + '%';

  const c = document.getElementById('k-s-chip');
  if (!s.soilEn) { c.className = 'chip chip-off'; c.textContent = 'DISABLED'; }
  else if (s.soilPct < s.soilMin) { c.className = 'chip chip-dry'; c.textContent = '< MIN'; }
  else { c.className = 'chip chip-ok'; c.textContent = 'OK'; }

  // Adaptive estimator KPI
  document.getElementById('k-hat').textContent = s.kHat.toFixed(2);
  const kc = document.getElementById('k-est-chip');
  kc.textContent = s.kValid ? 'LEARNED' : 'PROBE';
  kc.className = 'chip ' + (s.kValid ? 'chip-ok' : 'chip-off');
  document.getElementById('k-cyc').textContent = `Cyc ${s.cycle}/${s.maxCycles}`;
  document.getElementById('k-tinfo').textContent = `T_next: ${s.nextPulseS.toFixed(1)}s`;
  const gTxt = (typeof s.lastG === 'number' && s.lastG > 0) ? s.lastG.toFixed(2) : '--';
  document.getElementById('k-dm').textContent = `g: ${gTxt} · ΔM: ${s.lastDeltaM >= 0 ? '+' : ''}${s.lastDeltaM.toFixed(1)}%`;

  document.getElementById('k-flow').textContent = s.flowLpm.toFixed(2);
  document.getElementById('k-vol').textContent  = s.volL.toFixed(3);
  document.getElementById('k-pls').textContent  = s.pulses;
  document.getElementById('flow-vol-foot').textContent = `Total: ${s.volL.toFixed(3)} L`;

  document.getElementById('k-pwm').textContent = Math.round(s.dutyPct);
  document.getElementById('k-pwm-bar').style.width = Math.round(s.dutyPct) + '%';
  document.getElementById('k-rem').textContent = s.remS > 0 ? `${s.remS.toFixed(1)}s left` : 'idle';
  document.getElementById('k-pump').textContent = s.pumpOn ? 'ON' : 'OFF';
  document.getElementById('k-bz').textContent   = s.buzzerOn ? 'ON' : 'OFF';
  const ac = document.getElementById('k-act-chip');
  ac.textContent = s.pumpOn ? 'ACTIVE' : (s.state === 'PERESAPAN' ? 'SOAK' : 'IDLE');
  ac.className = 'chip ' + (s.pumpOn ? 'chip-ok' : 'chip-off');

  // Mirror 16x2 LCD lines
  if (s.state === 'GANGGUAN') {
    document.getElementById('lcd-l0').textContent = 'ALARM! Reset Web';
    document.getElementById('lcd-l1').textContent = (s.fault || 'Gangguan').slice(0, 16);
  } else {
    const padName = (s.soilName || 'Selada').slice(0, 11).padEnd(11, ' ');
    const pctStr = String(Math.round(s.soilPct)).padStart(3, ' ') + '%';
    document.getElementById('lcd-l0').textContent = `${padName} ${pctStr}`;
    if (s.state === 'PENYIRAMAN') {
      document.getElementById('lcd-l1').textContent = `S${s.cycle} ${s.remS.toFixed(1).padStart(4, ' ')}s K:${s.kHat.toFixed(2)}`;
    } else if (s.state === 'PERESAPAN') {
      document.getElementById('lcd-l1').textContent = `RSP ${String(Math.ceil(s.remS)).padStart(3, ' ')}s K:${s.kHat.toFixed(2)}`;
    } else {
      document.getElementById('lcd-l1').textContent = `F:${s.flowLpm.toFixed(1)}L/m V:${s.volL.toFixed(2)}`;
    }
  }

  if (!formSynced) {
    formSynced = true;
    syncForm(s);
  }
  document.getElementById('chk-bz').checked   = s.bzOnPump;
  document.getElementById('chk-flow').checked = s.flowProt;

  if (document.activeElement.id !== 'pwm-slider') {
    document.getElementById('pwm-slider').value = Math.round(s.dutyPct);
    document.getElementById('slider-val').textContent = Math.round(s.dutyPct) + '%';
  }

  document.getElementById('diag-lcd').textContent = s.lcdOk ? `LCD(${s.lcdAddr} · D21/D22): OK` : 'LCD(D21/D22): Offline';
  document.getElementById('diag-up').textContent  = `Sesi: ${s.sessionS.toFixed(1)}s/45s · Up: ${s.uptimeS}s`;

  if (pushSample && !paused) {
    const ts = new Date().toTimeString().slice(0, 8);
    hist.t.push(ts);
    hist.soil.push(s.soilPct);
    hist.flow.push(s.flowLpm);
    if (s.flowLpm > peakFlow) peakFlow = s.flowLpm;
    if (hist.t.length > MAX_BUF) {
      hist.t.shift(); hist.soil.shift(); hist.flow.shift();
    }
    document.getElementById('soil-stats').textContent = `Buffer: ${hist.t.length} pts · 2 Hz`;
    document.getElementById('flow-peak').textContent  = `Peak: ${peakFlow.toFixed(2)} L/m`;
    drawAllCharts();
  }
}

function setupCanvas(cv) {
  const dpr = Math.min(window.devicePixelRatio || 1, 2);
  const w = cv.clientWidth || 500;
  const h = cv.clientHeight || 240;
  if (cv.width !== Math.round(w * dpr) || cv.height !== Math.round(h * dpr)) {
    cv.width = Math.round(w * dpr);
    cv.height = Math.round(h * dpr);
  }
  const ctx = cv.getContext('2d');
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  return { ctx, w, h };
}

let soilHoverIdx = -1;
let flowHoverIdx = -1;

function drawSoilChart() {
  const cv = document.getElementById('soil-cv');
  const { ctx, w, h } = setupCanvas(cv);
  ctx.clearRect(0, 0, w, h);

  const pad = { l: 42, r: 14, t: 14, b: 26 };
  const pw = w - pad.l - pad.r;
  const ph = h - pad.t - pad.b;

  const cGrid = cssVar('--grid');
  const cMuted = cssVar('--muted');
  const cSoil = cssVar('--soil');
  const cWarn = cssVar('--warn');
  const cFlow = cssVar('--flow');

  ctx.font = '10.5px ' + cssVar('--mono');
  ctx.textAlign = 'right';
  ctx.textBaseline = 'middle';
  for (let v = 0; v <= 100; v += 25) {
    const y = pad.t + ph * (1 - v / 100);
    ctx.strokeStyle = cGrid;
    ctx.lineWidth = 1;
    ctx.beginPath(); ctx.moveTo(pad.l, y); ctx.lineTo(w - pad.r, y); ctx.stroke();
    ctx.fillStyle = cMuted;
    ctx.fillText(v + '%', pad.l - 6, y);
  }

  if (lastState && lastState.soilEn) {
    const drawBandLine = (val, col) => {
      const y = pad.t + ph * (1 - Math.min(100, Math.max(0, val)) / 100);
      ctx.save();
      ctx.strokeStyle = col;
      ctx.globalAlpha = 0.55;
      ctx.setLineDash([4, 4]);
      ctx.lineWidth = 1.3;
      ctx.beginPath(); ctx.moveTo(pad.l, y); ctx.lineTo(w - pad.r, y); ctx.stroke();
      ctx.restore();
    };
    drawBandLine(lastState.soilMin, cWarn);
    drawBandLine(lastState.soilMax, cFlow);
  }

  const total = hist.t.length;
  const count = Math.min(total, winPts);
  const start = total - count;
  if (count < 2) {
    ctx.fillStyle = cMuted;
    ctx.textAlign = 'center';
    ctx.fillText('Waiting for live samples...', pad.l + pw / 2, pad.t + ph / 2);
    return;
  }

  const xAt = i => pad.l + (i / Math.max(1, winPts - 1)) * pw;
  const yAt = v => pad.t + ph * (1 - Math.min(100, Math.max(0, v)) / 100);
  const xOff = winPts - count;

  ctx.save();
  ctx.beginPath();
  for (let i = 0; i < count; i++) {
    const x = xAt(xOff + i), y = yAt(hist.soil[start + i]);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  }
  ctx.lineTo(xAt(xOff + count - 1), pad.t + ph);
  ctx.lineTo(xAt(xOff), pad.t + ph);
  ctx.closePath();
  const grad = ctx.createLinearGradient(0, pad.t, 0, pad.t + ph);
  grad.addColorStop(0, cSoil);
  grad.addColorStop(1, 'transparent');
  ctx.globalAlpha = 0.2;
  ctx.fillStyle = grad;
  ctx.fill();

  ctx.globalAlpha = 1;
  ctx.strokeStyle = cSoil;
  ctx.lineWidth = 2.4;
  ctx.lineJoin = 'round';
  ctx.lineCap = 'round';
  ctx.beginPath();
  for (let i = 0; i < count; i++) {
    const x = xAt(xOff + i), y = yAt(hist.soil[start + i]);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  }
  ctx.stroke();

  const lx = xAt(xOff + count - 1), ly = yAt(hist.soil[start + count - 1]);
  ctx.fillStyle = cSoil;
  ctx.beginPath(); ctx.arc(lx, ly, 4, 0, Math.PI * 2); ctx.fill();
  ctx.restore();

  ctx.fillStyle = cMuted;
  ctx.textAlign = 'center';
  ctx.textBaseline = 'top';
  ctx.fillText(hist.t[start], xAt(xOff), h - 18);
  ctx.fillText(hist.t[total - 1], xAt(winPts - 1) - 18, h - 18);

  if (soilHoverIdx >= 0 && soilHoverIdx < count) {
    const idx = start + soilHoverIdx;
    const hx = xAt(xOff + soilHoverIdx);
    ctx.strokeStyle = cMuted;
    ctx.lineWidth = 1;
    ctx.setLineDash([3, 3]);
    ctx.beginPath(); ctx.moveTo(hx, pad.t); ctx.lineTo(hx, pad.t + ph); ctx.stroke();
    ctx.setLineDash([]);
    const tip = document.getElementById('soil-tip');
    tip.textContent = `${hist.t[idx]} · ${hist.soil[idx].toFixed(1)}%`;
    tip.classList.add('show');
  }
}

function drawFlowChart() {
  const cv = document.getElementById('flow-cv');
  const { ctx, w, h } = setupCanvas(cv);
  ctx.clearRect(0, 0, w, h);

  const pad = { l: 46, r: 14, t: 14, b: 26 };
  const pw = w - pad.l - pad.r;
  const ph = h - pad.t - pad.b;

  const cGrid = cssVar('--grid');
  const cMuted = cssVar('--muted');
  const cFlow = cssVar('--flow');

  const total = hist.t.length;
  const count = Math.min(total, winPts);
  const start = total - count;

  let yMax = 2.0;
  for (let i = start; i < total; i++) if (hist.flow[i] > yMax) yMax = hist.flow[i];
  yMax = Math.ceil(yMax * 1.2 * 2) / 2;

  ctx.font = '10.5px ' + cssVar('--mono');
  ctx.textAlign = 'right';
  ctx.textBaseline = 'middle';
  for (let k = 0; k <= 4; k++) {
    const v = (yMax * k) / 4;
    const y = pad.t + ph * (1 - k / 4);
    ctx.strokeStyle = cGrid;
    ctx.lineWidth = 1;
    ctx.beginPath(); ctx.moveTo(pad.l, y); ctx.lineTo(w - pad.r, y); ctx.stroke();
    ctx.fillStyle = cMuted;
    ctx.fillText(v.toFixed(1), pad.l - 6, y);
  }

  if (count < 2) {
    ctx.fillStyle = cMuted;
    ctx.textAlign = 'center';
    ctx.fillText('Waiting for flow telemetry...', pad.l + pw / 2, pad.t + ph / 2);
    return;
  }

  const xAt = i => pad.l + (i / Math.max(1, winPts - 1)) * pw;
  const yAt = v => pad.t + ph * (1 - Math.min(yMax, Math.max(0, v)) / yMax);
  const xOff = winPts - count;

  ctx.save();
  ctx.beginPath();
  for (let i = 0; i < count; i++) {
    const x = xAt(xOff + i), y = yAt(hist.flow[start + i]);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  }
  ctx.lineTo(xAt(xOff + count - 1), pad.t + ph);
  ctx.lineTo(xAt(xOff), pad.t + ph);
  ctx.closePath();
  const grad = ctx.createLinearGradient(0, pad.t, 0, pad.t + ph);
  grad.addColorStop(0, cFlow);
  grad.addColorStop(1, 'transparent');
  ctx.globalAlpha = 0.22;
  ctx.fillStyle = grad;
  ctx.fill();

  ctx.globalAlpha = 1;
  ctx.strokeStyle = cFlow;
  ctx.lineWidth = 2.2;
  ctx.lineJoin = 'round';
  ctx.beginPath();
  for (let i = 0; i < count; i++) {
    const x = xAt(xOff + i), y = yAt(hist.flow[start + i]);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  }
  ctx.stroke();

  const lx = xAt(xOff + count - 1), ly = yAt(hist.flow[start + count - 1]);
  ctx.fillStyle = cFlow;
  ctx.beginPath(); ctx.arc(lx, ly, 4, 0, Math.PI * 2); ctx.fill();
  ctx.restore();

  ctx.fillStyle = cMuted;
  ctx.textAlign = 'center';
  ctx.textBaseline = 'top';
  ctx.fillText(hist.t[start], xAt(xOff), h - 18);
  ctx.fillText(hist.t[total - 1], xAt(winPts - 1) - 18, h - 18);

  if (flowHoverIdx >= 0 && flowHoverIdx < count) {
    const idx = start + flowHoverIdx;
    const hx = xAt(xOff + flowHoverIdx);
    ctx.strokeStyle = cMuted;
    ctx.lineWidth = 1;
    ctx.setLineDash([3, 3]);
    ctx.beginPath(); ctx.moveTo(hx, pad.t); ctx.lineTo(hx, pad.t + ph); ctx.stroke();
    ctx.setLineDash([]);
    const tip = document.getElementById('flow-tip');
    tip.textContent = `${hist.t[idx]} · ${hist.flow[idx].toFixed(2)} L/min`;
    tip.classList.add('show');
  }
}

function drawAllCharts() {
  drawSoilChart();
  drawFlowChart();
}

function bindHover(canvasId, tipId, padL, padR, setter) {
  const cv = document.getElementById(canvasId);
  cv.addEventListener('pointermove', e => {
    const rect = cv.getBoundingClientRect();
    const x = e.clientX - rect.left;
    const pw = rect.width - padL - padR;
    const count = Math.min(hist.t.length, winPts);
    if (count < 2) return;
    const xOff = winPts - count;
    const slot = Math.round(((x - padL) / pw) * (winPts - 1)) - xOff;
    setter(Math.max(0, Math.min(count - 1, slot)));
    drawAllCharts();
  });
  cv.addEventListener('pointerleave', () => {
    setter(-1);
    document.getElementById(tipId).classList.remove('show');
    drawAllCharts();
  });
}
bindHover('soil-cv', 'soil-tip', 42, 14, v => { soilHoverIdx = v; });
bindHover('flow-cv', 'flow-tip', 46, 14, v => { flowHoverIdx = v; });

window.addEventListener('resize', drawAllCharts);

async function poll() {
  if (document.hidden) return;
  try {
    const r = await fetch('/api/status', { cache: 'no-store' });
    const s = await r.json();
    applyState(s, true);
  } catch (e) {
    if (Date.now() - lastOkMs > 2500) {
      document.getElementById('live-ind').classList.add('stale');
      document.getElementById('live-txt').textContent = 'OFFLINE';
    }
  }
}

poll();
setInterval(poll, 500);
</script>
</body>
</html>
)rawliteral";
