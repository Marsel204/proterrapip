#pragma once
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en" data-theme="dark">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ProTerra · Irrigation Console</title>
<style>
  :root{
    --bg:#0b0f14;
    --surface:#121821;
    --surface-2:#18202c;
    --border:#232e3d;
    --border-strong:#314054;
    --ink:#f1f5f9;
    --muted:#94a3b8;
    --accent:#16a34a;
    --accent-ink:#ffffff;
    --accent-soft:rgba(22,163,74,.14);
    --info:#38bdf8;
    --info-soft:rgba(56,189,248,.13);
    --warn:#f59e0b;
    --warn-soft:rgba(245,158,11,.14);
    --danger:#ef4444;
    --danger-soft:rgba(239,68,68,.14);
    --danger-ink:#fca5a5;
    --ok-ink:#86efac;
    --warn-ink:#fcd34d;
    --grid:rgba(148,163,184,.12);
    --radius:10px;
    --radius-sm:7px;
    --mono:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;
    --sans:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Inter,sans-serif;
  }
  [data-theme="light"]{
    --bg:#f5f6f8;
    --surface:#ffffff;
    --surface-2:#f1f4f8;
    --border:#dfe5ee;
    --border-strong:#c4cfde;
    --ink:#0f172a;
    --muted:#475569;
    --accent:#15803d;
    --accent-ink:#ffffff;
    --accent-soft:rgba(21,128,61,.11);
    --info:#0284c7;
    --info-soft:rgba(2,132,199,.10);
    --warn:#b45309;
    --warn-soft:rgba(180,83,9,.10);
    --danger:#dc2626;
    --danger-soft:rgba(220,38,38,.10);
    --danger-ink:#991b1b;
    --ok-ink:#166534;
    --warn-ink:#92400e;
    --grid:rgba(15,23,42,.08);
  }
  *{box-sizing:border-box}
  [hidden]{display:none!important}
  html,body{
    margin:0;padding:0;background:var(--bg);color:var(--ink);
    font-family:var(--sans);font-size:14px;line-height:1.45;
    -webkit-font-smoothing:antialiased;
  }
  .app{max-width:980px;margin:0 auto;padding:16px;display:flex;flex-direction:column;gap:16px}

  /* Header */
  .topbar{
    display:grid;grid-template-columns:1fr auto 1fr;align-items:center;gap:12px;
    background:var(--surface);border:1px solid var(--border);border-radius:var(--radius);
    padding:10px 14px;
  }
  @media(max-width:760px){
    .topbar{grid-template-columns:1fr auto;grid-template-areas:"brand right" "tabs tabs"}
    .brand{grid-area:brand}.tabs{grid-area:tabs;width:100%}.top-right{grid-area:right}
  }
  .brand{display:flex;align-items:center;gap:10px;min-width:0}
  .mark{
    width:30px;height:30px;border-radius:7px;flex:0 0 auto;
    background:var(--surface-2);border:1px solid var(--border-strong);
    display:grid;place-items:center;color:var(--accent);
  }
  .brand-name{font-size:14.5px;font-weight:700;letter-spacing:-.015em;line-height:1.2}
  .brand-meta{
    display:flex;align-items:center;gap:6px;margin-top:2px;
    font-family:var(--mono);font-size:11px;color:var(--muted);white-space:nowrap;overflow:hidden;text-overflow:ellipsis;
  }
  .dot{width:7px;height:7px;border-radius:50%;background:var(--accent);flex:0 0 auto}
  .dot.stale{background:var(--danger)}

  /* Segmented Tab Bar */
  .tabs{
    display:inline-grid;grid-template-columns:1fr 1fr;gap:4px;
    background:var(--surface-2);border:1px solid var(--border);border-radius:8px;padding:3px;
  }
  .tab-btn{
    display:inline-flex;align-items:center;justify-content:center;gap:6px;
    min-height:36px;padding:0 18px;border:0;border-radius:6px;
    background:transparent;color:var(--muted);font-family:var(--sans);font-size:13px;font-weight:600;
    cursor:pointer;transition:background .15s,color .15s;white-space:nowrap;
  }
  .tab-btn:hover{color:var(--ink)}
  .tab-btn[aria-selected="true"]{
    background:var(--surface);color:var(--ink);
    box-shadow:0 1px 2px rgba(0,0,0,.18);border:1px solid var(--border-strong);
  }
  .tab-btn:focus-visible,.btn:focus-visible,input:focus-visible{outline:2px solid var(--info);outline-offset:2px}

  .top-right{display:flex;align-items:center;justify-content:flex-end;gap:8px}
  .badge{
    display:inline-flex;align-items:center;gap:6px;height:28px;padding:0 10px;border-radius:999px;
    font-family:var(--mono);font-size:11px;font-weight:700;letter-spacing:.02em;
    background:var(--surface-2);border:1px solid var(--border-strong);color:var(--muted);white-space:nowrap;
  }
  .badge.ok{background:var(--accent-soft);border-color:var(--accent);color:var(--ok-ink)}
  .badge.run{background:var(--info-soft);border-color:var(--info);color:var(--info)}
  .badge.warn{background:var(--warn-soft);border-color:var(--warn);color:var(--warn-ink)}
  .badge.err{background:var(--danger-soft);border-color:var(--danger);color:var(--danger-ink)}

  /* Buttons */
  .btn{
    display:inline-flex;align-items:center;justify-content:center;gap:6px;
    min-height:38px;padding:0 14px;border-radius:var(--radius-sm);
    border:1px solid var(--border-strong);background:var(--surface-2);color:var(--ink);
    font-family:var(--sans);font-size:13px;font-weight:600;cursor:pointer;
    transition:background .15s,border-color .15s,opacity .15s;white-space:nowrap;
  }
  .btn:hover:not(:disabled){border-color:var(--ink)}
  .btn:disabled{opacity:.42;cursor:not-allowed}
  .btn-sm{min-height:32px;padding:0 10px;font-size:12px}
  .btn-icon{width:38px;padding:0}
  .btn-primary{background:var(--accent);border-color:var(--accent);color:var(--accent-ink)}
  .btn-primary:hover:not(:disabled){opacity:.9;border-color:var(--accent)}
  .btn-danger-outline{background:var(--danger-soft);border-color:var(--danger);color:var(--danger-ink)}
  .btn-danger-outline:hover:not(:disabled){background:var(--danger);color:#fff}
  .btn.active{background:var(--ink);border-color:var(--ink);color:var(--bg)}

  /* Banners */
  .banner{
    display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap;
    border-radius:var(--radius);padding:12px 14px;border:1px solid var(--border);background:var(--surface);
  }
  .banner-fault{display:none;background:var(--danger-soft);border-color:var(--danger)}
  .banner-fault.show{display:flex}
  .banner-warn{background:var(--warn-soft);border-color:var(--warn)}
  .banner-title{font-size:13.5px;font-weight:700}
  .banner-sub{font-size:12px;color:var(--muted);margin-top:2px}

  /* Panels */
  .tabpanel{display:flex;flex-direction:column;gap:16px}
  .tabpanel[hidden]{display:none}

  .card{
    background:var(--surface);border:1px solid var(--border);border-radius:var(--radius);
    padding:16px;display:flex;flex-direction:column;gap:14px;
  }
  .card-head{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap}
  .card-title{margin:0;font-size:14px;font-weight:700;letter-spacing:-.01em;display:flex;align-items:center;gap:8px}
  .meta-code{font-family:var(--mono);font-size:11px;color:var(--muted)}

  /* Auto KPIs */
  .kpi-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px}
  @media(max-width:740px){.kpi-grid{grid-template-columns:1fr}}
  .kpi{
    background:var(--surface);border:1px solid var(--border);border-radius:var(--radius);
    padding:14px 16px;display:flex;flex-direction:column;gap:10px;
  }
  .kpi-head{display:flex;align-items:center;justify-content:space-between;gap:8px;font-size:12px;font-weight:600;color:var(--muted)}
  .kpi-val{font-family:var(--mono);font-size:28px;font-weight:700;letter-spacing:-.03em;font-variant-numeric:tabular-nums;line-height:1.05}
  .kpi-unit{font-size:13px;font-weight:600;color:var(--muted);margin-left:3px}
  .kpi-foot{display:flex;justify-content:space-between;gap:8px;flex-wrap:wrap;font-family:var(--mono);font-size:11.5px;color:var(--muted)}

  .track{position:relative;height:6px;border-radius:999px;background:var(--surface-2);overflow:hidden}
  .track-fill{height:100%;width:0;border-radius:999px;background:var(--info);transition:width .25s ease}
  .track-mark{position:absolute;top:0;bottom:0;width:2px;background:var(--ink);opacity:.65}

  /* Charts */
  .charts-grid{display:grid;grid-template-columns:1.35fr 1fr;gap:12px}
  @media(max-width:820px){.charts-grid{grid-template-columns:1fr}}
  .chart-wrap{
    position:relative;width:100%;height:220px;border-radius:var(--radius-sm);
    background:var(--surface-2);border:1px solid var(--border);overflow:hidden;
  }
  canvas.cv{width:100%;height:100%;display:block;cursor:crosshair}
  .chart-tip{
    position:absolute;top:8px;right:8px;pointer-events:none;
    font-family:var(--mono);font-size:11px;color:var(--ink);
    background:var(--surface);border:1px solid var(--border-strong);border-radius:6px;padding:3px 8px;
    opacity:0;transition:opacity .12s;
  }
  .chart-tip.show{opacity:1}
  .legend{display:flex;flex-wrap:wrap;gap:14px;font-family:var(--mono);font-size:11px;color:var(--muted)}
  .leg{display:inline-flex;align-items:center;gap:6px}
  .leg i{width:14px;height:0;border-top:2px solid currentColor;display:inline-block}
  .leg i.dash{border-top-style:dashed}

  /* Form */
  .form-grid{display:grid;grid-template-columns:1.5fr repeat(4,1fr);gap:10px}
  @media(max-width:640px){.form-grid{grid-template-columns:1fr 1fr}}
  .field{display:flex;flex-direction:column;gap:5px}
  .field label{font-size:11.5px;font-weight:600;color:var(--muted)}
  .field input{
    width:100%;height:38px;padding:0 10px;border-radius:var(--radius-sm);
    border:1px solid var(--border-strong);background:var(--surface-2);color:var(--ink);
    font-family:var(--mono);font-size:13px;
  }
  .toggles{display:flex;flex-wrap:wrap;gap:16px;padding-top:2px}
  .chk{display:inline-flex;align-items:center;gap:8px;font-size:13px;cursor:pointer;min-height:36px;user-select:none}
  .chk input{width:16px;height:16px;accent-color:var(--accent);cursor:pointer}
  .row{display:flex;flex-wrap:wrap;align-items:center;gap:8px}
  .between{display:flex;align-items:center;justify-content:space-between;gap:10px;flex-wrap:wrap}

  /* Manual Bench Grid */
  .bench-grid{display:grid;grid-template-columns:1fr 1fr;gap:12px}
  @media(max-width:740px){.bench-grid{grid-template-columns:1fr}}
  .preset-row{display:grid;grid-template-columns:repeat(4,1fr);gap:8px}
  .btn-group-3{display:grid;grid-template-columns:repeat(3,1fr);gap:8px}
  input[type=range]{width:100%;height:6px;accent-color:var(--info);cursor:pointer}
  .kv-list{display:grid;grid-template-columns:1fr 1fr;gap:8px}
  .kv{background:var(--surface-2);border:1px solid var(--border);border-radius:var(--radius-sm);padding:9px 11px}
  .kv-k{font-size:11px;color:var(--muted);font-weight:600}
  .kv-v{font-family:var(--mono);font-size:16px;font-weight:700;font-variant-numeric:tabular-nums;margin-top:2px}

  /* 16x2 LCD Simulator */
  .lcd-screen{
    font-family:var(--mono);font-size:14px;line-height:1.55;letter-spacing:.06em;white-space:pre;
    background:#0c2218;color:#7ef7b8;border:1px solid #1d4d37;border-radius:var(--radius-sm);
    padding:12px 14px;overflow-x:auto;
  }
  .diag-table{display:flex;flex-direction:column;gap:6px;font-size:12.5px}
  .diag-row{display:flex;justify-content:space-between;gap:8px;padding:6px 0;border-bottom:1px solid var(--border)}
  .diag-row:last-child{border-bottom:0;padding-bottom:0}
  .diag-row span:first-child{color:var(--muted)}
  .diag-row span:last-child{font-family:var(--mono);font-weight:600}

  svg.ico{width:15px;height:15px;flex:0 0 auto;stroke:currentColor;fill:none;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}
  @media(prefers-reduced-motion:reduce){*{transition:none!important}}
</style>
</head>
<body>
<div class="app">

  <!-- TOP NAVIGATION -->
  <header class="topbar">
    <div class="brand">
      <div class="mark" aria-hidden="true">
        <svg class="ico" viewBox="0 0 24 24"><path d="M12 2.7 17.7 8.3a8 8 0 1 1-11.4 0z"/></svg>
      </div>
      <div style="min-width:0">
        <div class="brand-name">ProTerra</div>
        <div class="brand-meta">
          <span class="dot" id="live-dot" aria-hidden="true"></span>
          <span id="live-meta">Connecting...</span>
        </div>
      </div>
    </div>

    <div class="tabs" role="tablist" aria-label="Operating mode">
      <button type="button" class="tab-btn" role="tab" id="tab-auto" aria-selected="true" aria-controls="panel-auto" onclick="selectTab('auto')">
        <svg class="ico" viewBox="0 0 24 24" aria-hidden="true"><path d="M12 2v4m0 12v4M4.9 4.9l2.8 2.8m8.6 8.6 2.8 2.8M2 12h4m12 0h4"/></svg>
        Auto
      </button>
      <button type="button" class="tab-btn" role="tab" id="tab-manual" aria-selected="false" aria-controls="panel-manual" onclick="selectTab('manual')">
        <svg class="ico" viewBox="0 0 24 24" aria-hidden="true"><path d="M14.7 6.3a1 1 0 0 0 0 1.4l1.6 1.6a1 1 0 0 0 1.4 0l3.77-3.77a6 6 0 0 1-7.94 7.94l-6.91 6.91a2.12 2.12 0 0 1-3-3l6.91-6.91a6 6 0 0 1 7.94-7.94z"/></svg>
        Manual
      </button>
    </div>

    <div class="top-right">
      <span class="badge" id="state-badge">---</span>
      <button type="button" class="btn btn-sm btn-danger-outline" onclick="post('/api/action?cmd=stop')">Stop</button>
      <button type="button" class="btn btn-icon" id="theme-btn" aria-label="Switch color theme" onclick="toggleTheme()">
        <svg class="ico" viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M4.93 4.93l1.41 1.41m11.32 11.32 1.41 1.41M2 12h2m16 0h2M4.93 19.07l1.41-1.41m11.32-11.32 1.41-1.41"/></svg>
      </button>
    </div>
  </header>

  <!-- GLOBAL FAULT BANNER -->
  <div class="banner banner-fault" id="fault-banner" role="alert">
    <div>
      <div class="banner-title" style="color:var(--danger-ink)">Safety Fault Active</div>
      <div class="banner-sub" id="fault-msg">---</div>
    </div>
    <button type="button" class="btn btn-sm btn-danger-outline" onclick="post('/api/action?cmd=reset_alarm')">Reset Alarm</button>
  </div>

  <!-- =================================================================== -->
  <!-- TAB 1: AUTO (ALL AUTOMATIC ADAPTIVE IRRIGATION)                     -->
  <!-- =================================================================== -->
  <main class="tabpanel" id="panel-auto" role="tabpanel" aria-labelledby="tab-auto">

    <!-- Auto Mode Control Strip -->
    <section class="banner">
      <div>
        <div class="banner-title" id="auto-headline">Standby</div>
        <div class="banner-sub" id="auto-sub">Automatic adaptive watering is paused.</div>
      </div>
      <div class="row">
        <button type="button" class="btn btn-primary" id="btn-start-auto" onclick="post('/api/action?cmd=start_auto')">Start Auto</button>
        <button type="button" class="btn" id="btn-standby" onclick="post('/api/action?cmd=standby')">Pause to Standby</button>
      </div>
    </section>

    <!-- 3 Key Automatic Metrics -->
    <section class="kpi-grid" aria-label="Automatic irrigation metrics">
      <div class="kpi">
        <div class="kpi-head">
          <span id="a-plant">Selada</span>
          <span class="meta-code" id="a-soil-status">--</span>
        </div>
        <div class="kpi-val"><span id="a-soil-pct">0.0</span><span class="kpi-unit">%</span></div>
        <div class="track">
          <div class="track-fill" id="a-soil-bar"></div>
          <div class="track-mark" id="a-mark-min" title="Start threshold"></div>
          <div class="track-mark" id="a-mark-max" title="Target moisture"></div>
        </div>
        <div class="kpi-foot">
          <span id="a-soil-range">Range 45–60%</span>
          <span id="a-soil-raw">Raw ----</span>
        </div>
      </div>

      <div class="kpi">
        <div class="kpi-head">
          <span>Adaptive Gain (K̂)</span>
          <span class="meta-code" id="a-k-mode">Probe</span>
        </div>
        <div class="kpi-val"><span id="a-khat">1.00</span><span class="kpi-unit">pp/s</span></div>
        <div class="kpi-foot">
          <span id="a-next-t">Next pulse: 3.0s</span>
          <span id="a-last-g">Last g: --</span>
        </div>
        <div class="kpi-foot">
          <span id="a-dm">Last ΔM: +0.0%</span>
          <span id="a-last-p">Last T: 3.0s</span>
        </div>
      </div>

      <div class="kpi">
        <div class="kpi-head">
          <span>Episode &amp; Flow</span>
          <span class="meta-code" id="a-cyc">Cycle 0/6</span>
        </div>
        <div class="kpi-val"><span id="a-flow">0.00</span><span class="kpi-unit">L/min</span></div>
        <div class="kpi-foot">
          <span id="a-session">Session: 0.0s / 45s</span>
          <span id="a-rem">Idle</span>
        </div>
        <div class="kpi-foot">
          <span id="a-vol">Vol: 0.000 L</span>
          <span id="a-pump">Pump: OFF</span>
        </div>
      </div>
    </section>

    <!-- Live Telemetry Charts -->
    <section class="charts-grid" aria-label="Live sensor trends">
      <div class="card">
        <div class="card-head">
          <h2 class="card-title">Soil Moisture Trend</h2>
          <div class="row">
            <button type="button" class="btn btn-sm active" data-win="60" onclick="setWindow(60,this)">30s</button>
            <button type="button" class="btn btn-sm" data-win="120" onclick="setWindow(120,this)">60s</button>
            <button type="button" class="btn btn-sm" data-win="240" onclick="setWindow(240,this)">2m</button>
            <button type="button" class="btn btn-sm" id="btn-pause" onclick="togglePause()">Pause</button>
            <button type="button" class="btn btn-sm" onclick="clearGraphs()">Clear</button>
          </div>
        </div>
        <div class="legend">
          <span class="leg" style="color:var(--info)"><i></i>Moisture</span>
          <span class="leg" style="color:var(--warn)"><i class="dash"></i>Start (M_on)</span>
          <span class="leg" style="color:var(--accent)"><i class="dash"></i>Target</span>
        </div>
        <div class="chart-wrap">
          <canvas id="soil-cv" class="cv" aria-label="Soil moisture live chart"></canvas>
          <div class="chart-tip" id="soil-tip"></div>
        </div>
        <div class="kpi-foot">
          <span id="soil-pts">0 samples · 2 Hz</span>
          <span>β=0.85 · λ=0.50 · Bounds 2–10s</span>
        </div>
      </div>

      <div class="card">
        <div class="card-head">
          <h2 class="card-title">Water Flow Rate</h2>
          <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=reset_vol')">Reset Vol</button>
        </div>
        <div class="legend">
          <span class="leg" style="color:var(--accent)"><i></i>Flow (L/min)</span>
          <span class="leg" id="flow-peak">Peak: 0.00</span>
        </div>
        <div class="chart-wrap">
          <canvas id="flow-cv" class="cv" aria-label="Water flow live chart"></canvas>
          <div class="chart-tip" id="flow-tip"></div>
        </div>
        <div class="kpi-foot">
          <span>YF-S201 · 450 pulses/L</span>
          <span id="flow-vol-foot">Total: 0.000 L</span>
        </div>
      </div>
    </section>

    <!-- Adaptive Parameters (NVS) -->
    <section class="card">
      <div class="card-head">
        <div>
          <h2 class="card-title">Adaptive Configuration</h2>
          <div class="meta-code" style="margin-top:2px">Stored in ESP32 NVS Flash · persists across reboots</div>
        </div>
        <span class="meta-code" id="save-status">Saved</span>
      </div>
      <div class="form-grid">
        <div class="field"><label for="in-name">Plant Name</label><input type="text" id="in-name" maxlength="20" value="Selada"></div>
        <div class="field"><label for="in-min">Start M_on (%)</label><input type="number" id="in-min" min="0" max="100" value="45"></div>
        <div class="field"><label for="in-max">Target (%)</label><input type="number" id="in-max" min="0" max="100" value="60"></div>
        <div class="field"><label for="in-soak">Soak Wait (s)</label><input type="number" id="in-soak" min="3" max="300" value="15"></div>
        <div class="field"><label for="in-duty">Pump Duty (%)</label><input type="number" id="in-duty" min="45" max="100" value="100"></div>
      </div>
      <div class="toggles">
        <label class="chk"><input type="checkbox" id="in-en" checked> Enable Soil Sensor (GPIO35)</label>
        <label class="chk"><input type="checkbox" id="chk-bz" onchange="saveOptions()"> Buzzer During Watering</label>
        <label class="chk"><input type="checkbox" id="chk-flow" onchange="saveOptions()"> No-Flow Protection (YF-S201)</label>
      </div>
      <div class="between">
        <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=reset_k')">Reset Learned K̂</button>
        <button type="button" class="btn btn-primary" onclick="saveConfig()">Save Settings</button>
      </div>
    </section>
  </main>

  <!-- =================================================================== -->
  <!-- TAB 2: MANUAL (COMPONENT BENCH TESTING)                             -->
  <!-- =================================================================== -->
  <main class="tabpanel" id="panel-manual" role="tabpanel" aria-labelledby="tab-manual" hidden>

    <section class="banner" id="manual-banner">
      <div>
        <div class="banner-title" id="manual-title">Component Test Bench</div>
        <div class="banner-sub" id="manual-sub">Test every actuator and sensor independently.</div>
      </div>
      <div class="row">
        <button type="button" class="btn btn-sm" id="btn-enter-manual" onclick="post('/api/action?cmd=enter_manual')">Pause Auto &amp; Enter Manual</button>
        <button type="button" class="btn btn-sm btn-danger-outline" onclick="post('/api/action?cmd=stop')">Stop All</button>
      </div>
    </section>

    <section class="bench-grid" aria-label="Hardware component tests">
      <!-- 1. Pump MOSFET -->
      <div class="card">
        <div class="card-head">
          <h2 class="card-title">Pump MOSFET</h2>
          <span class="meta-code">GPIO14 · 1 kHz PWM</span>
        </div>
        <div class="between">
          <span class="meta-code">Output Duty</span>
          <strong class="mono" style="font-size:20px" id="m-pwm-val">0%</strong>
        </div>
        <input type="range" id="pwm-slider" min="0" max="100" step="5" value="0" aria-label="Manual pump PWM duty"
               oninput="document.getElementById('m-pwm-val').textContent=this.value+'%'"
               onchange="setManualPump(this.value)">
        <div class="preset-row">
          <button type="button" class="btn btn-sm" onclick="setManualPump(0)">OFF</button>
          <button type="button" class="btn btn-sm" onclick="setManualPump(45)">45%</button>
          <button type="button" class="btn btn-sm" onclick="setManualPump(70)">70%</button>
          <button type="button" class="btn btn-sm" onclick="setManualPump(100)">100%</button>
        </div>
        <div class="kpi-foot">
          <span>State: <strong id="m-pump-state">OFF</strong></span>
          <span>Adjusting pauses Auto</span>
        </div>
      </div>

      <!-- 2. Buzzer -->
      <div class="card">
        <div class="card-head">
          <h2 class="card-title">Active 5V Buzzer</h2>
          <span class="meta-code">GPIO32 · NPN</span>
        </div>
        <div class="kv-list">
          <div class="kv">
            <div class="kv-k">Current Output</div>
            <div class="kv-v" id="m-bz-state">OFF</div>
          </div>
          <div class="kv">
            <div class="kv-k">Auto Watering Beep</div>
            <div class="kv-v" id="m-bz-auto">ON</div>
          </div>
        </div>
        <div class="btn-group-3">
          <button type="button" class="btn btn-sm" onclick="post('/api/buzzer?mode=beep')">Beep 0.5s</button>
          <button type="button" class="btn btn-sm" onclick="post('/api/buzzer?mode=on')">Hold ON</button>
          <button type="button" class="btn btn-sm" onclick="post('/api/buzzer?mode=off')">OFF</button>
        </div>
      </div>

      <!-- 3. Soil Moisture Sensor -->
      <div class="card">
        <div class="card-head">
          <h2 class="card-title">Soil Moisture Sensor</h2>
          <span class="meta-code">GPIO35 · ADC1</span>
        </div>
        <div class="kv-list">
          <div class="kv">
            <div class="kv-k">Moisture</div>
            <div class="kv-v"><span id="m-soil-pct">0.0</span>%</div>
          </div>
          <div class="kv">
            <div class="kv-k">Raw 12-bit ADC</div>
            <div class="kv-v" id="m-soil-raw">0</div>
          </div>
        </div>
        <div class="track"><div class="track-fill" id="m-soil-bar"></div></div>
        <div class="between">
          <span class="meta-code">Cal: Dry 2445 · Wet 1050</span>
          <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=read_soil')">Read Now</button>
        </div>
      </div>

      <!-- 4. Water Flow Sensor -->
      <div class="card">
        <div class="card-head">
          <h2 class="card-title">Water Flow Sensor</h2>
          <span class="meta-code">GPIO27 · YF-S201</span>
        </div>
        <div class="kv-list">
          <div class="kv">
            <div class="kv-k">Flow Rate</div>
            <div class="kv-v"><span id="m-flow-lpm">0.00</span> L/m</div>
          </div>
          <div class="kv">
            <div class="kv-k">Total Volume</div>
            <div class="kv-v"><span id="m-flow-vol">0.000</span> L</div>
          </div>
        </div>
        <div class="between">
          <span class="meta-code">Interrupt pulses: <strong id="m-flow-pls">0</strong> (450/L)</span>
          <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=reset_vol')">Reset Counter</button>
        </div>
      </div>

      <!-- 5. 16x2 I2C LCD -->
      <div class="card">
        <div class="card-head">
          <h2 class="card-title">16×2 I2C LCD</h2>
          <span class="meta-code" id="m-lcd-addr">GPIO21/22 · --</span>
        </div>
        <div class="lcd-screen" aria-label="16 by 2 LCD live mirror"><div id="lcd-l0">Selada        0%</div><div id="lcd-l1">F:0.0L/m V:0.00 </div></div>
        <div class="row">
          <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=test_lcd')">Test Pattern (2s)</button>
          <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=rescan_lcd')">Rescan I2C</button>
        </div>
      </div>

      <!-- 6. System Diagnostics -->
      <div class="card">
        <div class="card-head">
          <h2 class="card-title">System Diagnostics</h2>
          <span class="meta-code">ESP32</span>
        </div>
        <div class="diag-table">
          <div class="diag-row"><span>Controller State</span><span id="d-state">---</span></div>
          <div class="diag-row"><span>Network</span><span id="d-net">---</span></div>
          <div class="diag-row"><span>Learned K̂ (NVS)</span><span id="d-khat">---</span></div>
          <div class="diag-row"><span>Uptime</span><span id="d-up">0s</span></div>
        </div>
        <div class="row">
          <button type="button" class="btn btn-sm" id="btn-m-reset-alarm" onclick="post('/api/action?cmd=reset_alarm')" disabled>Reset Alarm</button>
          <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=reset_k')">Reset K̂</button>
        </div>
      </div>
    </section>
  </main>
</div>

<script>
const MAX_BUF = 240;
let activeTab = 'auto';
let winPts = 60;
let paused = false;
let formSynced = false;
let lastOkMs = Date.now();
let peakFlow = 0;
let lastState = null;
const hist = { t: [], soil: [], flow: [] };
let soilHoverIdx = -1;
let flowHoverIdx = -1;

const STATE_LABELS = {
  STANDBY: 'Standby',
  PEMANTAUAN: 'Monitoring',
  PENYIRAMAN: 'Watering',
  PERESAPAN: 'Soaking',
  GANGGUAN: 'Fault'
};

function cssVar(name) {
  return getComputedStyle(document.documentElement).getPropertyValue(name).trim();
}

function selectTab(tab) {
  activeTab = tab;
  const isAuto = tab === 'auto';
  document.getElementById('tab-auto').setAttribute('aria-selected', String(isAuto));
  document.getElementById('tab-manual').setAttribute('aria-selected', String(!isAuto));
  document.getElementById('panel-auto').hidden = !isAuto;
  document.getElementById('panel-manual').hidden = isAuto;
  if (isAuto) requestAnimationFrame(drawAllCharts);
}

document.querySelector('.tabs').addEventListener('keydown', e => {
  if (e.key === 'ArrowRight' || e.key === 'ArrowLeft') {
    e.preventDefault();
    const next = activeTab === 'auto' ? 'manual' : 'auto';
    selectTab(next);
    document.getElementById('tab-' + next).focus();
  }
});

function toggleTheme() {
  const cur = document.documentElement.getAttribute('data-theme') || 'dark';
  document.documentElement.setAttribute('data-theme', cur === 'dark' ? 'light' : 'dark');
  if (activeTab === 'auto') drawAllCharts();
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
  const st = document.getElementById('save-status');
  st.textContent = 'Saving...';
  const d = await post('/api/config?' + p.toString());
  if (d && d.status) syncForm(d.status);
  st.textContent = 'Saved to NVS';
  setTimeout(() => { st.textContent = 'Saved'; }, 2000);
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
  document.getElementById('m-pwm-val').textContent = duty + '%';
  post('/api/pump?duty=' + duty);
}

function applyState(s, pushSample = true) {
  lastState = s;
  lastOkMs = Date.now();
  document.getElementById('live-dot').classList.remove('stale');
  document.getElementById('live-meta').textContent = `${s.ip} · ${s.rssi} dBm`;

  const isFault = s.state === 'GANGGUAN';
  const isAutoActive = !s.manual && (s.state === 'PEMANTAUAN' || s.state === 'PENYIRAMAN' || s.state === 'PERESAPAN');
  const label = isFault ? 'Fault' : (s.manual ? 'Manual' : (STATE_LABELS[s.state] || s.state));

  const badge = document.getElementById('state-badge');
  badge.textContent = label;
  badge.className = 'badge ' + (
    isFault ? 'err' :
    s.manual ? 'warn' :
    s.state === 'PENYIRAMAN' ? 'run' :
    s.state === 'PEMANTAUAN' || s.state === 'PERESAPAN' ? 'ok' : ''
  );

  // Fault banner
  document.getElementById('fault-banner').classList.toggle('show', isFault);
  if (isFault) document.getElementById('fault-msg').textContent = s.fault;

  // Auto mode strip
  const hl = document.getElementById('auto-headline');
  const sub = document.getElementById('auto-sub');
  if (isFault) {
    hl.textContent = 'Stopped — Safety Fault';
    sub.textContent = `Fault: ${s.fault}. Reset alarm before restarting Auto.`;
  } else if (s.manual) {
    hl.textContent = 'Manual Override Active';
    sub.textContent = 'Automatic irrigation is paused while testing in Manual mode.';
  } else if (s.state === 'PENYIRAMAN') {
    hl.textContent = `Watering · Cycle ${s.cycle}/${s.maxCycles}`;
    sub.textContent = `Running adaptive pulse (${s.remS.toFixed(1)}s left) at ${Math.round(s.dutyPct)}% PWM.`;
  } else if (s.state === 'PERESAPAN') {
    hl.textContent = `Soaking · ${s.remS.toFixed(1)}s remaining`;
    sub.textContent = 'Waiting for water infiltration before reading settled moisture and updating K̂.';
  } else if (s.state === 'PEMANTAUAN') {
    hl.textContent = 'Monitoring Automatically';
    sub.textContent = `Will start adaptive watering when ${s.soilName} drops below ${s.soilMin}%.`;
  } else {
    hl.textContent = 'Standby';
    sub.textContent = 'Automatic adaptive irrigation is paused. Click Start Auto to begin.';
  }
  document.getElementById('btn-start-auto').hidden = isAutoActive;
  document.getElementById('btn-start-auto').disabled = isFault;
  document.getElementById('btn-standby').hidden = !isAutoActive;

  // Auto KPIs
  document.getElementById('a-plant').textContent = s.soilName;
  document.getElementById('a-soil-pct').textContent = s.soilPct.toFixed(1);
  document.getElementById('a-soil-range').textContent = `Range ${s.soilMin}–${s.soilMax}%`;
  document.getElementById('a-soil-raw').textContent = `Raw ${s.soilRaw}`;
  document.getElementById('a-soil-bar').style.width = Math.min(100, Math.max(0, s.soilPct)) + '%';
  document.getElementById('a-mark-min').style.left = Math.min(100, Math.max(0, s.soilMin)) + '%';
  document.getElementById('a-mark-max').style.left = Math.min(100, Math.max(0, s.soilMax)) + '%';
  document.getElementById('a-soil-status').textContent = !s.soilEn ? 'Disabled' : (s.soilPct < s.soilMin ? 'Below M_on' : 'In Range');

  document.getElementById('a-khat').textContent = s.kHat.toFixed(2);
  document.getElementById('a-k-mode').textContent = s.kValid ? 'Learned' : 'Initial Probe';
  document.getElementById('a-next-t').textContent = `Next T: ${s.nextPulseS.toFixed(1)}s`;
  const gTxt = (typeof s.lastG === 'number' && s.lastG > 0) ? `${s.lastG.toFixed(2)} pp/s` : '--';
  document.getElementById('a-last-g').textContent = `Last g: ${gTxt}`;
  document.getElementById('a-dm').textContent = `Last ΔM: ${s.lastDeltaM >= 0 ? '+' : ''}${s.lastDeltaM.toFixed(1)}%`;
  document.getElementById('a-last-p').textContent = `Last T: ${s.lastPulseS.toFixed(1)}s`;

  document.getElementById('a-cyc').textContent = `Cycle ${s.cycle}/${s.maxCycles}`;
  document.getElementById('a-flow').textContent = s.flowLpm.toFixed(2);
  document.getElementById('a-session').textContent = `Session: ${s.sessionS.toFixed(1)}s / 45s`;
  document.getElementById('a-rem').textContent = s.remS > 0 ? `${s.remS.toFixed(1)}s left` : 'Idle';
  document.getElementById('a-vol').textContent = `Vol: ${s.volL.toFixed(3)} L`;
  document.getElementById('a-pump').textContent = s.pumpOn ? `Pump: ON (${Math.round(s.dutyPct)}%)` : 'Pump: OFF';
  document.getElementById('flow-vol-foot').textContent = `Total: ${s.volL.toFixed(3)} L`;

  // Manual Bench Banner & Cards
  const mb = document.getElementById('manual-banner');
  mb.classList.toggle('banner-warn', isAutoActive);
  document.getElementById('manual-title').textContent = isAutoActive ? 'Auto Mode Is Currently Running' : 'Manual Bench Test Ready';
  document.getElementById('manual-sub').textContent = isAutoActive
    ? 'Pause Auto first (or move the pump slider) to test components without Auto overriding.'
    : 'Test each actuator and sensor below independently.';
  document.getElementById('btn-enter-manual').hidden = !isAutoActive;

  if (document.activeElement.id !== 'pwm-slider') {
    document.getElementById('pwm-slider').value = Math.round(s.dutyPct);
    document.getElementById('m-pwm-val').textContent = Math.round(s.dutyPct) + '%';
  }
  document.getElementById('m-pump-state').textContent = s.pumpOn ? `ON (${Math.round(s.dutyPct)}%)` : 'OFF';
  document.getElementById('m-bz-state').textContent = s.buzzerOn ? 'ON' : 'OFF';
  document.getElementById('m-bz-auto').textContent = s.bzOnPump ? 'Enabled' : 'Muted';
  document.getElementById('m-soil-pct').textContent = s.soilPct.toFixed(1);
  document.getElementById('m-soil-raw').textContent = s.soilRaw;
  document.getElementById('m-soil-bar').style.width = Math.min(100, Math.max(0, s.soilPct)) + '%';
  document.getElementById('m-flow-lpm').textContent = s.flowLpm.toFixed(2);
  document.getElementById('m-flow-vol').textContent = s.volL.toFixed(3);
  document.getElementById('m-flow-pls').textContent = s.pulses;
  document.getElementById('m-lcd-addr').textContent = s.lcdOk ? `GPIO21/22 · ${s.lcdAddr} OK` : 'GPIO21/22 · Offline';

  // Mirror 16x2 LCD
  if (s.lcdTest) {
    document.getElementById('lcd-l0').textContent = 'LCD TEST OK 16x2';
    document.getElementById('lcd-l1').textContent = '0123456789ABCDEF';
  } else if (isFault) {
    document.getElementById('lcd-l0').textContent = 'ALARM! Reset Web';
    document.getElementById('lcd-l1').textContent = (s.fault || 'Gangguan').slice(0, 16).padEnd(16, ' ');
  } else {
    const padName = (s.soilName || 'Selada').slice(0, 11).padEnd(11, ' ');
    const pctStr = String(Math.round(s.soilPct)).padStart(3, ' ') + '%';
    document.getElementById('lcd-l0').textContent = `${padName} ${pctStr}`;
    if (s.state === 'PENYIRAMAN') {
      document.getElementById('lcd-l1').textContent = `S${s.cycle} ${s.remS.toFixed(1).padStart(4, ' ')}s K:${s.kHat.toFixed(2)}`.padEnd(16, ' ');
    } else if (s.state === 'PERESAPAN') {
      document.getElementById('lcd-l1').textContent = `RSP ${String(Math.ceil(s.remS)).padStart(3, ' ')}s K:${s.kHat.toFixed(2)}`.padEnd(16, ' ');
    } else {
      document.getElementById('lcd-l1').textContent = `F:${s.flowLpm.toFixed(1)}L/m V:${s.volL.toFixed(2)}`.padEnd(16, ' ');
    }
  }

  // Diagnostics
  document.getElementById('d-state').textContent = label;
  document.getElementById('d-net').textContent = `${s.ip} (${s.rssi} dBm)`;
  document.getElementById('d-khat').textContent = `${s.kHat.toFixed(3)} pp/s (${s.kValid ? 'learned' : 'default'})`;
  document.getElementById('d-up').textContent = `${s.uptimeS}s`;
  document.getElementById('btn-m-reset-alarm').disabled = !isFault;

  if (!formSynced) {
    formSynced = true;
    syncForm(s);
  }
  document.getElementById('chk-bz').checked = s.bzOnPump;
  document.getElementById('chk-flow').checked = s.flowProt;

  if (pushSample && !paused) {
    const ts = new Date().toTimeString().slice(0, 8);
    hist.t.push(ts);
    hist.soil.push(s.soilPct);
    hist.flow.push(s.flowLpm);
    if (s.flowLpm > peakFlow) peakFlow = s.flowLpm;
    if (hist.t.length > MAX_BUF) {
      hist.t.shift(); hist.soil.shift(); hist.flow.shift();
    }
    document.getElementById('soil-pts').textContent = `${hist.t.length} samples · 2 Hz`;
    document.getElementById('flow-peak').textContent = `Peak: ${peakFlow.toFixed(2)}`;
    if (activeTab === 'auto') drawAllCharts();
  }
}

function setupCanvas(cv) {
  const dpr = Math.min(window.devicePixelRatio || 1, 2);
  const w = cv.clientWidth || 460;
  const h = cv.clientHeight || 220;
  if (cv.width !== Math.round(w * dpr) || cv.height !== Math.round(h * dpr)) {
    cv.width = Math.round(w * dpr);
    cv.height = Math.round(h * dpr);
  }
  const ctx = cv.getContext('2d');
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  return { ctx, w, h };
}

function drawSoilChart() {
  const cv = document.getElementById('soil-cv');
  const { ctx, w, h } = setupCanvas(cv);
  ctx.clearRect(0, 0, w, h);

  const pad = { l: 40, r: 12, t: 14, b: 24 };
  const pw = w - pad.l - pad.r;
  const ph = h - pad.t - pad.b;
  const cGrid = cssVar('--grid'), cMuted = cssVar('--muted');
  const cInfo = cssVar('--info'), cWarn = cssVar('--warn'), cAcc = cssVar('--accent');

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
    const drawRef = (val, col) => {
      const y = pad.t + ph * (1 - Math.min(100, Math.max(0, val)) / 100);
      ctx.save();
      ctx.strokeStyle = col;
      ctx.globalAlpha = 0.65;
      ctx.setLineDash([4, 4]);
      ctx.lineWidth = 1.2;
      ctx.beginPath(); ctx.moveTo(pad.l, y); ctx.lineTo(w - pad.r, y); ctx.stroke();
      ctx.restore();
    };
    drawRef(lastState.soilMin, cWarn);
    drawRef(lastState.soilMax, cAcc);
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
  ctx.strokeStyle = cInfo;
  ctx.lineWidth = 2;
  ctx.lineJoin = 'round';
  ctx.beginPath();
  for (let i = 0; i < count; i++) {
    const x = xAt(xOff + i), y = yAt(hist.soil[start + i]);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  }
  ctx.stroke();

  const lx = xAt(xOff + count - 1), ly = yAt(hist.soil[start + count - 1]);
  ctx.fillStyle = cInfo;
  ctx.beginPath(); ctx.arc(lx, ly, 3.5, 0, Math.PI * 2); ctx.fill();
  ctx.restore();

  ctx.fillStyle = cMuted;
  ctx.textAlign = 'left';
  ctx.textBaseline = 'top';
  ctx.fillText(hist.t[start], pad.l, h - 16);
  ctx.textAlign = 'right';
  ctx.fillText(hist.t[total - 1], w - pad.r, h - 16);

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

  const pad = { l: 42, r: 12, t: 14, b: 24 };
  const pw = w - pad.l - pad.r;
  const ph = h - pad.t - pad.b;
  const cGrid = cssVar('--grid'), cMuted = cssVar('--muted'), cAcc = cssVar('--accent');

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
  ctx.strokeStyle = cAcc;
  ctx.lineWidth = 2;
  ctx.lineJoin = 'round';
  ctx.beginPath();
  for (let i = 0; i < count; i++) {
    const x = xAt(xOff + i), y = yAt(hist.flow[start + i]);
    if (i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
  }
  ctx.stroke();

  const lx = xAt(xOff + count - 1), ly = yAt(hist.flow[start + count - 1]);
  ctx.fillStyle = cAcc;
  ctx.beginPath(); ctx.arc(lx, ly, 3.5, 0, Math.PI * 2); ctx.fill();
  ctx.restore();

  ctx.fillStyle = cMuted;
  ctx.textAlign = 'left';
  ctx.textBaseline = 'top';
  ctx.fillText(hist.t[start], pad.l, h - 16);
  ctx.textAlign = 'right';
  ctx.fillText(hist.t[total - 1], w - pad.r, h - 16);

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
bindHover('soil-cv', 'soil-tip', 40, 12, v => { soilHoverIdx = v; });
bindHover('flow-cv', 'flow-tip', 42, 12, v => { flowHoverIdx = v; });

window.addEventListener('resize', () => { if (activeTab === 'auto') drawAllCharts(); });

async function poll() {
  if (document.hidden) return;
  try {
    const r = await fetch('/api/status', { cache: 'no-store' });
    const s = await r.json();
    applyState(s, true);
  } catch (e) {
    if (Date.now() - lastOkMs > 2500) {
      document.getElementById('live-dot').classList.add('stale');
      document.getElementById('live-meta').textContent = 'Offline';
    }
  }
}

poll();
setInterval(poll, 500);
</script>
</body>
</html>
)rawliteral";
