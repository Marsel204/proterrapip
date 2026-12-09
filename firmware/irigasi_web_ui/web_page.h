#pragma once
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ProTerra · Smart Adaptive Irrigation</title>
<style>
  :root{
    --sky-1:#6ec6f5;
    --sky-2:#4f9ef0;
    --sky-3:#3b82e6;
    --sky-grad:linear-gradient(135deg,#72c7f7 0%,#4f9cf0 100%);
    --sky-bar:linear-gradient(90deg,#71c6f7 0%,#4e92eb 100%);
    --sky-vert:linear-gradient(180deg,#74c8f8 0%,#4e9af0 100%);
    --shell:#ffffff;
    --card:#ffffff;
    --soft:#f1f5f9;
    --pill:#e9eef5;
    --line:#e2e8f0;
    --ink:#1e293b;
    --muted:#64748b;
    --ok:#16a34a;
    --ok-bg:#dcfce7;
    --warn:#d97706;
    --warn-bg:#fef3c7;
    --danger:#dc2626;
    --danger-bg:#fee2e2;
    --shadow-shell:0 24px 60px rgba(24,80,145,.22);
    --shadow-card:0 8px 24px rgba(30,64,115,.07);
    --shadow-blue:0 12px 28px rgba(79,156,240,.32);
    --sans:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Inter,sans-serif;
    --mono:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;
  }
  *{box-sizing:border-box}
  [hidden]{display:none!important}
  html,body{
    margin:0;padding:0;min-height:100%;
    background:linear-gradient(135deg,#78ccf8 0%,#5aa9f2 55%,#4b94eb 100%);
    color:var(--ink);font-family:var(--sans);font-size:14px;line-height:1.45;
    -webkit-font-smoothing:antialiased;
  }
  .stage{
    min-height:100vh;padding:24px;display:flex;align-items:center;justify-content:center;
  }
  .shell{
    width:100%;max-width:1080px;min-height:660px;
    background:var(--shell);border-radius:30px;box-shadow:var(--shadow-shell);
    display:grid;grid-template-columns:168px minmax(0,1fr);overflow:hidden;
    padding:12px 12px 12px 12px;gap:18px;
  }

  /* Curved Sky-Blue Left Sidebar (from reference) */
  .rail{
    background:var(--sky-vert);color:#fff;
    border-radius:24px 72px 72px 24px;
    padding:28px 16px 24px 18px;
    display:flex;flex-direction:column;justify-content:space-between;
    position:relative;
  }
  .rail-brand{display:flex;align-items:center;gap:9px;padding:0 4px 18px}
  .rail-logo{
    width:32px;height:32px;border-radius:10px;background:rgba(255,255,255,.22);
    display:grid;place-items:center;flex:0 0 auto;
  }
  .rail-brand span{font-size:15px;font-weight:700;letter-spacing:-.01em}
  .nav-list{display:flex;flex-direction:column;gap:8px;margin-top:12px}
  .nav-btn{
    display:flex;align-items:center;gap:12px;width:100%;min-height:44px;
    padding:0 12px;border:0;border-radius:14px;background:transparent;
    color:rgba(255,255,255,.84);font-family:var(--sans);font-size:13.5px;font-weight:600;
    cursor:pointer;text-align:left;transition:background .16s,color .16s;
  }
  .nav-btn:hover{background:rgba(255,255,255,.16);color:#fff}
  .nav-btn[aria-selected="true"]{
    background:rgba(255,255,255,.26);color:#fff;
    box-shadow:inset 0 0 0 1px rgba(255,255,255,.28);
  }
  .nav-btn:focus-visible,.btn:focus-visible,.pill-btn:focus-visible,.switch:focus-visible{
    outline:2px solid #1d4ed8;outline-offset:2px;
  }
  .rail-foot{display:flex;flex-direction:column;gap:10px;padding-top:16px}
  .rail-stop{
    display:flex;align-items:center;justify-content:center;gap:8px;width:100%;min-height:40px;
    border-radius:14px;border:1px solid rgba(255,255,255,.38);background:rgba(220,38,38,.22);
    color:#fff;font-family:var(--sans);font-size:12.5px;font-weight:700;cursor:pointer;
    transition:background .16s;
  }
  .rail-stop:hover{background:rgba(220,38,38,.88)}
  .rail-net{
    font-family:var(--mono);font-size:10.5px;color:rgba(255,255,255,.86);
    display:flex;align-items:center;gap:6px;padding:0 4px;
  }
  .dot{width:7px;height:7px;border-radius:50%;background:#86efac;flex:0 0 auto}
  .dot.stale{background:#fca5a5}

  /* Main Content Area */
  .content{
    padding:16px 20px 20px 6px;display:flex;flex-direction:column;gap:18px;min-width:0;
  }
  .header{
    display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap;
  }
  .hello h1{margin:0;font-size:22px;font-weight:800;letter-spacing:-.02em;color:var(--ink)}
  .hello p{margin:2px 0 0;font-size:12.5px;color:var(--muted)}
  .head-right{display:flex;align-items:center;gap:10px;flex-wrap:wrap}
  .status-chip{
    display:inline-flex;align-items:center;gap:7px;height:34px;padding:0 14px;border-radius:999px;
    background:var(--soft);color:var(--ink);font-size:12px;font-weight:700;
  }
  .status-chip i{width:8px;height:8px;border-radius:50%;background:var(--muted);display:inline-block}
  .status-chip.ok{background:var(--ok-bg);color:#166534}.status-chip.ok i{background:var(--ok)}
  .status-chip.run{background:#e0f2fe;color:#0369a1}.status-chip.run i{background:var(--sky-2)}
  .status-chip.warn{background:var(--warn-bg);color:#92400e}.status-chip.warn i{background:var(--warn)}
  .status-chip.err{background:var(--danger-bg);color:#991b1b}.status-chip.err i{background:var(--danger)}

  .fault-bar{
    display:none;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap;
    background:var(--danger-bg);border:1px solid #fecaca;border-radius:16px;padding:11px 16px;color:#991b1b;
  }
  .fault-bar.show{display:flex}

  /* Panels */
  .tabpanel{display:flex;flex-direction:column;gap:18px}

  /* Top 3 Hero Bento Modules (Reference: Solar Power / Power Usage / Zone Schematic) */
  .hero-grid{display:grid;grid-template-columns:1.1fr 1.05fr 1fr;gap:16px}
  .hero-blue{
    background:var(--sky-grad);color:#fff;border-radius:20px;padding:18px 18px 14px;
    box-shadow:var(--shadow-blue);display:flex;flex-direction:column;justify-content:space-between;min-height:196px;
  }
  .hero-top{display:flex;align-items:flex-start;justify-content:space-between;gap:8px}
  .hero-title{font-size:15px;font-weight:700;letter-spacing:-.01em}
  .hero-sub{font-size:11.5px;opacity:.88;margin-top:2px}
  .hero-big{font-family:var(--mono);font-size:30px;font-weight:800;letter-spacing:-.03em;line-height:1.05;font-variant-numeric:tabular-nums}
  .wave-wrap{position:relative;width:100%;height:78px;margin-top:8px}
  .wave-wrap canvas{width:100%;height:100%;display:block}
  .wave-foot{display:flex;justify-content:space-between;font-family:var(--mono);font-size:10.5px;opacity:.86;margin-top:4px}

  .hero-white{
    background:var(--card);border-radius:20px;padding:18px 18px 14px;
    box-shadow:var(--shadow-card);border:1px solid var(--soft);
    display:flex;flex-direction:column;justify-content:space-between;min-height:196px;
  }
  .bars-wrap{
    height:92px;display:flex;align-items:flex-end;justify-content:space-between;gap:8px;
    padding:8px 4px 4px;border-bottom:1px solid var(--line);
  }
  .bar-col{flex:1;height:100%;display:flex;flex-direction:column;align-items:center;justify-content:flex-end;gap:5px}
  .bar-fill{
    width:100%;max-width:14px;min-height:8px;border-radius:999px;
    background:var(--sky-vert);transition:height .25s ease;
  }
  .bar-lbl{font-family:var(--mono);font-size:10px;color:var(--muted)}
  .bar-meta{display:flex;justify-content:space-between;align-items:center;font-size:11.5px;color:var(--muted);padding-top:8px;font-family:var(--mono)}

  /* Zone Schematic Card (Reference: Bedroom card with blue header bar & numbered nodes) */
  .zone-card{
    background:var(--card);border-radius:20px;padding:14px 16px;
    box-shadow:var(--shadow-card);border:1px solid var(--soft);
    display:flex;flex-direction:column;justify-content:space-between;min-height:196px;
  }
  .zone-bar{
    background:var(--sky-bar);color:#fff;border-radius:10px;padding:7px 12px;
    font-size:13.5px;font-weight:700;display:flex;align-items:center;justify-content:space-between;
  }
  .zone-svg{width:100%;height:102px;display:block;margin:4px 0}
  .zone-ctrl{display:flex;align-items:center;justify-content:space-between;gap:8px;font-size:11.5px;color:var(--muted)}
  .zone-dots{display:flex;align-items:center;gap:6px}
  .zdot{
    display:inline-flex;align-items:center;justify-content:center;width:22px;height:22px;
    border-radius:50%;font-family:var(--mono);font-size:10px;font-weight:700;
    background:var(--pill);color:var(--muted);
  }
  .zdot.on{background:var(--sky-grad);color:#fff;box-shadow:0 3px 10px rgba(79,156,240,.35)}

  /* Bottom Split on Tab 1 Auto (Reference: Device Grid left + Rooms/Summary right) */
  .bottom-grid{display:grid;grid-template-columns:1.25fr 1fr;gap:18px;align-items:start}
  .sec-title{margin:0 0 10px;font-size:15px;font-weight:700;color:var(--ink);display:flex;align-items:center;justify-content:space-between;gap:8px}

  /* Reference-Style Device Tiles (White inactive -> Sky-Blue Gradient active) */
  .tile-grid-3{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px}
  .tile-grid-2{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px}
  .tile{
    background:var(--card);border:1px solid var(--soft);border-radius:18px;padding:14px;
    box-shadow:var(--shadow-card);display:flex;flex-direction:column;justify-content:space-between;gap:10px;
    transition:background .2s,color .2s,box-shadow .2s,transform .15s;
  }
  .tile.active{
    background:var(--sky-grad);border-color:transparent;color:#fff;box-shadow:var(--shadow-blue);
  }
  .tile-head{display:flex;align-items:flex-start;justify-content:space-between;gap:8px}
  .tile-name{font-size:12.5px;font-weight:700;line-height:1.25}
  .tile-pin{font-family:var(--mono);font-size:10.5px;color:var(--muted)}
  .tile.active .tile-pin,.tile.active .tile-sub{color:rgba(255,255,255,.88)}
  .tile-icon{height:40px;display:flex;align-items:center;justify-content:center;color:var(--ink)}
  .tile.active .tile-icon{color:#fff}
  .tile-foot{display:flex;align-items:center;justify-content:space-between;gap:8px}
  .tile-sub{font-size:11px;color:var(--muted);font-family:var(--mono)}

  /* Tactile Pill Switch (exact reference style) */
  .switch{
    position:relative;width:40px;height:22px;border-radius:999px;border:0;padding:0;
    background:#dbe4ee;cursor:pointer;transition:background .18s;flex:0 0 auto;
  }
  .switch::after{
    content:"";position:absolute;top:3px;left:3px;width:16px;height:16px;border-radius:50%;
    background:#fff;box-shadow:0 1px 3px rgba(0,0,0,.22);transition:transform .18s;
  }
  .switch[aria-checked="true"]{background:var(--sky-2)}
  .tile.active .switch[aria-checked="true"]{background:rgba(255,255,255,.35)}
  .switch[aria-checked="true"]::after{transform:translateX(18px)}

  /* Reference-Style Pill Buttons (Rooms / Presets) */
  .pill-grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px}
  .pill-btn{
    min-height:36px;padding:0 10px;border:0;border-radius:10px;
    background:var(--pill);color:var(--ink);font-family:var(--sans);font-size:12px;font-weight:600;
    cursor:pointer;transition:background .15s,color .15s,box-shadow .15s;
  }
  .pill-btn:hover{background:#dce5f0}
  .pill-btn.active{background:var(--sky-bar);color:#fff;box-shadow:0 6px 14px rgba(79,156,240,.28)}

  /* Compact NVS Settings Card */
  .cfg-card{
    background:var(--card);border:1px solid var(--soft);border-radius:18px;padding:14px 16px;
    box-shadow:var(--shadow-card);display:flex;flex-direction:column;gap:12px;
  }
  .form-row{display:grid;grid-template-columns:1.3fr repeat(4,1fr);gap:8px}
  .field{display:flex;flex-direction:column;gap:4px;min-width:0}
  .field label{font-size:10.5px;font-weight:700;color:var(--muted)}
  .field input{
    width:100%;height:34px;padding:0 8px;border-radius:9px;
    border:1px solid var(--line);background:var(--soft);color:var(--ink);
    font-family:var(--mono);font-size:12px;font-weight:600;
  }
  .btn{
    display:inline-flex;align-items:center;justify-content:center;gap:6px;
    min-height:36px;padding:0 14px;border-radius:10px;border:1px solid var(--line);
    background:var(--soft);color:var(--ink);font-family:var(--sans);font-size:12.5px;font-weight:700;
    cursor:pointer;transition:background .15s,box-shadow .15s,opacity .15s;white-space:nowrap;
  }
  .btn:hover:not(:disabled){background:#e2e8f0}
  .btn:disabled{opacity:.42;cursor:not-allowed}
  .btn-sky{background:var(--sky-bar);border-color:transparent;color:#fff;box-shadow:0 6px 14px rgba(79,156,240,.28)}
  .btn-sky:hover:not(:disabled){opacity:.93;background:var(--sky-bar)}
  .btn-danger{background:var(--danger-bg);border-color:#fecaca;color:#991b1b}
  .btn-sm{min-height:30px;padding:0 10px;font-size:11.5px;border-radius:8px}

  /* Bottom-Right Big Ambient Summary (Reference: Monday, 25 March · 24°C) */
  .ambient{
    display:flex;align-items:center;justify-content:space-between;gap:12px;
    padding:14px 4px 2px;
  }
  .ambient-left{font-size:15px;font-weight:600;color:var(--ink);line-height:1.3}
  .ambient-left small{display:block;font-size:11.5px;color:var(--muted);font-family:var(--mono);margin-top:3px}
  .ambient-right{display:flex;align-items:center;gap:10px}
  .ambient-val{font-family:var(--mono);font-size:30px;font-weight:800;letter-spacing:-.03em;font-variant-numeric:tabular-nums}
  .ambient-val span{font-size:13px;font-weight:600;color:var(--muted);margin-left:2px}

  /* Manual Tab Bench Components */
  .manual-banner{
    background:var(--soft);border-radius:16px;padding:12px 16px;
    display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap;
  }
  .manual-banner.warn{background:var(--warn-bg);color:#92400e}
  .slider-row{display:flex;align-items:center;gap:10px}
  input[type=range]{flex:1;height:6px;accent-color:var(--sky-2);cursor:pointer;-webkit-appearance:none;appearance:none;background:var(--pill);border-radius:999px}
  input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:16px;height:16px;border-radius:50%;background:var(--sky-2);border:2px solid #fff;box-shadow:0 1px 4px rgba(0,0,0,.22)}
  .tile.active input[type=range]{background:rgba(255,255,255,.35)}
  .tile.active input[type=range]::-webkit-slider-thumb{background:#fff;border-color:var(--sky-2)}
  .preset-4{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}
  .preset-5{display:grid;grid-template-columns:repeat(5,1fr);gap:6px}
  .sim-hero{display:grid;grid-template-columns:1.1fr 1fr;gap:14px}
  .sim-stat-grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px}
  @media(max-width:860px){.sim-hero{grid-template-columns:1fr}.sim-stat-grid{grid-template-columns:1fr 1fr}}
  .tile.active .pill-btn{background:rgba(255,255,255,.22);color:#fff}
  .tile.active .pill-btn.active{background:#fff;color:var(--sky-3);box-shadow:none}
  .lcd-box{
    font-family:var(--mono);font-size:13.5px;line-height:1.55;letter-spacing:.06em;white-space:pre;
    background:#0d271c;color:#86efac;border-radius:12px;padding:10px 12px;overflow-x:auto;
  }
  .kv-pair{display:grid;grid-template-columns:1fr 1fr;gap:8px}
  .kv{background:var(--soft);border-radius:10px;padding:8px 10px}
  .kv small{display:block;font-size:10.5px;color:var(--muted);font-weight:600}
  .kv strong{font-family:var(--mono);font-size:16px;font-variant-numeric:tabular-nums}

  .row{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
  .between{display:flex;align-items:center;justify-content:space-between;gap:8px;flex-wrap:wrap}
  svg.ico{width:17px;height:17px;flex:0 0 auto;stroke:currentColor;fill:none;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}

  /* Responsive */
  @media(max-width:920px){
    .hero-grid{grid-template-columns:1fr 1fr}
    .zone-card{grid-column:1/-1}
    .bottom-grid{grid-template-columns:1fr}
  }
  @media(max-width:720px){
    .stage{padding:10px}
    .shell{grid-template-columns:1fr;border-radius:22px;padding:10px;gap:12px}
    .rail{
      border-radius:18px;padding:12px 14px;flex-direction:row;align-items:center;gap:10px;flex-wrap:wrap;
    }
    .rail-brand{padding:0}
    .nav-list{flex-direction:row;margin-top:0;gap:6px}
    .nav-btn{width:auto;min-height:38px;padding:0 12px}
    .rail-foot{flex-direction:row;padding-top:0;align-items:center}
    .rail-stop{width:auto;padding:0 12px;min-height:36px}
    .rail-net{display:none}
    .content{padding:6px 6px 10px}
    .hero-grid{grid-template-columns:1fr}
    .tile-grid-3,.tile-grid-2{grid-template-columns:1fr}
    .form-row{grid-template-columns:1fr 1fr}
  }
  @media(prefers-reduced-motion:reduce){*{transition:none!important}}
</style>
</head>
<body>
<div class="stage">
  <div class="shell">

    <!-- CURVED SKY-BLUE LEFT SIDEBAR -->
    <aside class="rail" aria-label="Main navigation">
      <div>
        <div class="rail-brand">
          <div class="rail-logo" aria-hidden="true">
            <svg class="ico" viewBox="0 0 24 24"><path d="M12 2.7 17.7 8.3a8 8 0 1 1-11.4 0z"/></svg>
          </div>
          <span>ProTerra</span>
        </div>

        <nav class="nav-list" role="tablist" aria-label="Control tabs">
          <button type="button" class="nav-btn" role="tab" id="tab-auto" aria-selected="true" aria-controls="panel-auto" onclick="selectTab('auto')">
            <svg class="ico" viewBox="0 0 24 24" aria-hidden="true"><path d="M3 10.5 12 3l9 7.5V20a1 1 0 0 1-1 1h-5v-6H9v6H4a1 1 0 0 1-1-1z"/></svg>
            <span>Auto</span>
          </button>
          <button type="button" class="nav-btn" role="tab" id="tab-manual" aria-selected="false" aria-controls="panel-manual" onclick="selectTab('manual')">
            <svg class="ico" viewBox="0 0 24 24" aria-hidden="true"><rect x="3" y="4" width="18" height="12" rx="2"/><path d="M8 20h8M12 16v4"/></svg>
            <span>Manual</span>
          </button>
          <button type="button" class="nav-btn" role="tab" id="tab-sim" aria-selected="false" aria-controls="panel-sim" onclick="selectTab('sim')">
            <svg class="ico" viewBox="0 0 24 24" aria-hidden="true"><path d="M3 12h4l3-7 4 14 3-7h4"/></svg>
            <span>Simulate</span>
          </button>
        </nav>
      </div>

      <div class="rail-foot">
        <button type="button" class="rail-stop" onclick="post('/api/action?cmd=stop')">
          <svg class="ico" style="width:14px;height:14px" viewBox="0 0 24 24" aria-hidden="true"><rect x="5" y="5" width="14" height="14" rx="2"/></svg>
          <span>Stop All</span>
        </button>
        <div class="rail-net">
          <span class="dot" id="live-dot" aria-hidden="true"></span>
          <span id="live-ip">Connecting...</span>
        </div>
      </div>
    </aside>

    <!-- WHITE MAIN CANVAS -->
    <div class="content">
      <header class="header">
        <div class="hello">
          <h1 id="page-title">Auto Irrigation</h1>
          <p id="page-sub">Adaptive pulse-and-soak watering based on live soil response</p>
        </div>
        <div class="head-right">
          <span class="status-chip run" id="sim-badge" hidden><i></i><span>SIM Humidity</span></span>
          <span class="status-chip" id="state-chip"><i></i><span id="state-text">Standby</span></span>
        </div>
      </header>

      <!-- FAULT BANNER -->
      <div class="fault-bar" id="fault-bar" role="alert">
        <div><strong>Safety Fault:</strong> <span id="fault-msg">---</span></div>
        <button type="button" class="btn btn-sm btn-danger" onclick="post('/api/action?cmd=reset_alarm')">Reset Alarm</button>
      </div>

      <!-- =============================================================== -->
      <!-- TAB 1: AUTO (ALL AUTOMATIC)                                     -->
      <!-- =============================================================== -->
      <main class="tabpanel" id="panel-auto" role="tabpanel" aria-labelledby="tab-auto">

        <!-- TOP 3 HERO MODULES (Reference layout) -->
        <section class="hero-grid" aria-label="Live telemetry overview">
          <!-- 1. Blue Gradient Wave Card: Soil Moisture -->
          <div class="hero-blue">
            <div class="hero-top">
              <div>
                <div class="hero-title" id="h-plant">Soil Moisture</div>
                <div class="hero-sub" id="h-range">Target 45–60% · Raw ----</div>
              </div>
              <div class="hero-big"><span id="h-soil">0.0</span><span style="font-size:16px;font-weight:600">%</span></div>
            </div>
            <div class="wave-wrap">
              <canvas id="soil-cv" aria-label="Live soil moisture wave"></canvas>
            </div>
            <div class="wave-foot">
              <span id="w-start">--:--</span>
              <span id="w-mid">Live 2 Hz</span>
              <span id="w-end">--:--</span>
            </div>
          </div>

          <!-- 2. White Vertical Bars Card: Adaptive Gain & Flow -->
          <div class="hero-white">
            <div class="hero-top">
              <div>
                <div class="hero-title">Adaptive Response</div>
                <div class="hero-sub" id="h-ksub">Initial probe · 3.0s</div>
              </div>
              <svg class="ico" style="color:var(--sky-2);width:20px;height:20px" viewBox="0 0 24 24" aria-hidden="true"><path d="M13 2 3 14h9l-1 8 10-12h-9l1-8z"/></svg>
            </div>
            <div class="bars-wrap" id="flow-bars" aria-label="Recent response bars"></div>
            <div class="bar-meta">
              <span id="b-last-g">g: --</span>
              <span id="b-dm">ΔM: +0.0%</span>
              <span id="b-next-t">Next: 3.0s</span>
            </div>
          </div>

          <!-- 3. Plant Zone Schematic Card (mirrors Bedroom schematic card) -->
          <div class="zone-card">
            <div class="zone-bar">
              <span id="z-name">Selada Zone</span>
              <span style="font-family:var(--mono);font-size:11px" id="z-cyc">Cyc 0/6</span>
            </div>
            <svg class="zone-svg" viewBox="0 0 240 100" aria-label="Irrigation zone schematic">
              <!-- Pipe from pump to pot -->
              <path d="M 52 54 L 52 24 L 122 24 L 122 40" fill="none" stroke="#93c5fd" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/>
              <!-- Pump box (02) -->
              <rect x="28" y="54" width="48" height="28" rx="8" fill="#e0f2fe" stroke="#4f9cf0" stroke-width="1.6"/>
              <circle cx="52" cy="68" r="7" fill="none" stroke="#3b82e6" stroke-width="1.6"/>
              <circle cx="24" cy="52" r="8" fill="#4f9cf0"/><text x="24" y="55.5" text-anchor="middle" fill="#fff" font-size="8.5" font-weight="700" font-family="monospace">02</text>
              <!-- Flow sensor on pipe (03) -->
              <rect x="76" y="16" width="26" height="16" rx="5" fill="#fff" stroke="#4f9cf0" stroke-width="1.5"/>
              <circle cx="89" cy="11" r="8" fill="#4f9cf0"/><text x="89" y="14.5" text-anchor="middle" fill="#fff" font-size="8.5" font-weight="700" font-family="monospace">03</text>
              <!-- Plant pot & soil (01) -->
              <path d="M 102 58 L 178 58 L 170 90 L 110 90 Z" fill="url(#potGrad)"/>
              <defs><linearGradient id="potGrad" x1="0" y1="0" x2="0" y2="1"><stop offset="0%" stop-color="#74c8f8"/><stop offset="100%" stop-color="#4e9af0"/></linearGradient></defs>
              <!-- Leaves -->
              <path d="M 140 58 C 140 42 124 38 122 48 C 128 52 135 54 140 58 Z" fill="#22c55e"/>
              <path d="M 140 58 C 140 40 158 36 160 47 C 154 51 146 54 140 58 Z" fill="#16a34a"/>
              <!-- Soil probe -->
              <rect x="155" y="45" width="7" height="22" rx="2" fill="#fff" stroke="#1e293b" stroke-width="1.4"/>
              <circle cx="176" cy="48" r="8" fill="#4f9cf0"/><text x="176" y="51.5" text-anchor="middle" fill="#fff" font-size="8.5" font-weight="700" font-family="monospace">01</text>
              <!-- Water drops when watering -->
              <g id="svg-drops" opacity="0">
                <circle cx="122" cy="47" r="2.6" fill="#38bdf8"/>
                <circle cx="122" cy="54" r="2.2" fill="#38bdf8"/>
              </g>
            </svg>
            <div class="zone-ctrl">
              <span id="z-status">Idle · 0.0s/45s</span>
              <div class="zone-dots" title="01 Soil · 02 Pump · 03 Flow">
                <span class="zdot" id="zd-soil">01</span>
                <span class="zdot" id="zd-pump">02</span>
                <span class="zdot" id="zd-flow">03</span>
              </div>
            </div>
          </div>
        </section>

        <!-- BOTTOM SPLIT (Reference: Controls & Config left + Presets & Big Readout right) -->
        <section class="bottom-grid">
          <div style="display:flex;flex-direction:column;gap:14px">
            <h2 class="sec-title">
              <span>Automatic Controls</span>
              <span style="font-size:11.5px;font-weight:600;color:var(--muted)" id="auto-status-line">Standby</span>
            </h2>

            <!-- 3 Reference-Style Toggle Tiles for Auto Features -->
            <div class="tile-grid-3">
              <div class="tile" id="tile-auto">
                <div class="tile-head">
                  <div>
                    <div class="tile-name">Auto Adaptive</div>
                    <div class="tile-pin">Pulse &amp; Soak</div>
                  </div>
                </div>
                <div class="tile-icon" aria-hidden="true">
                  <svg class="ico" style="width:28px;height:28px" viewBox="0 0 24 24"><path d="M12 2.7 17.7 8.3a8 8 0 1 1-11.4 0z"/></svg>
                </div>
                <div class="tile-foot">
                  <button type="button" class="switch" role="switch" id="sw-auto" aria-checked="false" aria-label="Toggle automatic adaptive irrigation" onclick="toggleAuto()"></button>
                  <span class="tile-sub" id="lbl-auto">OFF</span>
                </div>
              </div>

              <div class="tile" id="tile-bz-opt">
                <div class="tile-head">
                  <div>
                    <div class="tile-name">Pump Buzzer</div>
                    <div class="tile-pin">GPIO32 Alert</div>
                  </div>
                </div>
                <div class="tile-icon" aria-hidden="true">
                  <svg class="ico" style="width:28px;height:28px" viewBox="0 0 24 24"><path d="M18 8a6 6 0 0 0-12 0c0 7-3 9-3 9h18s-3-2-3-9"/><path d="M13.73 21a2 2 0 0 1-3.46 0"/></svg>
                </div>
                <div class="tile-foot">
                  <button type="button" class="switch" role="switch" id="sw-bz-opt" aria-checked="true" aria-label="Toggle buzzer during watering" onclick="toggleOpt('bz')"></button>
                  <span class="tile-sub" id="lbl-bz-opt">ON</span>
                </div>
              </div>

              <div class="tile" id="tile-flow-opt">
                <div class="tile-head">
                  <div>
                    <div class="tile-name">No-Flow Guard</div>
                    <div class="tile-pin">YF-S201</div>
                  </div>
                </div>
                <div class="tile-icon" aria-hidden="true">
                  <svg class="ico" style="width:28px;height:28px" viewBox="0 0 24 24"><path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z"/></svg>
                </div>
                <div class="tile-foot">
                  <button type="button" class="switch" role="switch" id="sw-flow-opt" aria-checked="false" aria-label="Toggle no-flow safety guard" onclick="toggleOpt('flow')"></button>
                  <span class="tile-sub" id="lbl-flow-opt">OFF</span>
                </div>
              </div>
            </div>

            <!-- Compact NVS Adaptive Settings -->
            <div class="cfg-card">
              <div class="between">
                <strong style="font-size:13px">Adaptive Parameters (NVS)</strong>
                <span style="font-family:var(--mono);font-size:11px;color:var(--muted)" id="save-msg">Saved</span>
              </div>
              <div class="form-row">
                <div class="field"><label for="in-name">Plant</label><input type="text" id="in-name" maxlength="20" value="Selada"></div>
                <div class="field"><label for="in-min">M_on %</label><input type="number" id="in-min" min="0" max="100" value="45"></div>
                <div class="field"><label for="in-max">Target %</label><input type="number" id="in-max" min="0" max="100" value="60"></div>
                <div class="field"><label for="in-soak">Soak s</label><input type="number" id="in-soak" min="3" max="300" value="15"></div>
                <div class="field"><label for="in-duty">Duty %</label><input type="number" id="in-duty" min="45" max="100" value="100"></div>
              </div>
              <div class="between">
                <div class="row">
                  <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=reset_k')">Reset K̂</button>
                  <button type="button" class="btn btn-sm" id="btn-soil-en" onclick="toggleSoilEn()">Sensor: ON</button>
                </div>
                <button type="button" class="btn btn-sm btn-sky" onclick="saveConfig()">Save &amp; Apply</button>
              </div>
            </div>
          </div>

          <!-- Right Column: Plant Presets + Big Clean Readout (mirrors Rooms + Temp) -->
          <div style="display:flex;flex-direction:column;gap:14px">
            <div>
              <h2 class="sec-title">Plant Presets</h2>
              <div class="pill-grid">
                <button type="button" class="pill-btn active" data-preset="Selada" onclick="applyPreset('Selada',45,60,15)">Selada</button>
                <button type="button" class="pill-btn" data-preset="Cabai" onclick="applyPreset('Cabai',40,58,20)">Cabai</button>
                <button type="button" class="pill-btn" data-preset="Tomat" onclick="applyPreset('Tomat',45,65,20)">Tomat</button>
                <button type="button" class="pill-btn" data-preset="Kangkung" onclick="applyPreset('Kangkung',55,75,12)">Kangkung</button>
                <button type="button" class="pill-btn" data-preset="Mint" onclick="applyPreset('Mint',50,70,15)">Mint</button>
                <button type="button" class="pill-btn" data-preset="Sukulen" onclick="applyPreset('Sukulen',20,35,25)">Sukulen</button>
              </div>
            </div>

            <div class="cfg-card" style="gap:8px">
              <div class="between">
                <strong style="font-size:13px">Flow &amp; Session</strong>
                <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=reset_vol')">Reset Vol</button>
              </div>
              <div class="kv-pair">
                <div class="kv"><small>Water Flow</small><strong id="a-flow">0.00 L/m</strong></div>
                <div class="kv"><small>Total Volume</small><strong id="a-vol">0.000 L</strong></div>
              </div>
            </div>

            <div class="ambient">
              <div class="ambient-left">
                <span id="amb-state">Standby</span>
                <small id="amb-sub">Next pulse: 3.0s · β=0.85</small>
              </div>
              <div class="ambient-right">
                <svg class="ico" style="width:28px;height:28px;color:var(--sky-2)" viewBox="0 0 24 24" aria-hidden="true"><path d="M12 2.7 17.7 8.3a8 8 0 1 1-11.4 0z"/></svg>
                <div class="ambient-val"><span id="amb-k" style="font-size:30px;color:var(--ink);margin:0">1.00</span><span>pp/s</span></div>
              </div>
            </div>
          </div>
        </section>
      </main>

      <!-- =============================================================== -->
      <!-- TAB 2: MANUAL (ALL MANUAL HARDWARE COMPONENT TESTS)             -->
      <!-- =============================================================== -->
      <main class="tabpanel" id="panel-manual" role="tabpanel" aria-labelledby="tab-manual" hidden>

        <div class="manual-banner" id="manual-banner">
          <div>
            <strong id="m-banner-title">Manual Bench Test Ready</strong>
            <div style="font-size:12px;color:var(--muted)" id="m-banner-sub">Toggle or trigger each hardware component below to test individually.</div>
          </div>
          <div class="row">
            <button type="button" class="btn btn-sm btn-sky" id="btn-enter-manual" onclick="post('/api/action?cmd=enter_manual')">Pause Auto</button>
            <button type="button" class="btn btn-sm btn-danger" onclick="post('/api/action?cmd=stop')">Stop All</button>
          </div>
        </div>

        <section class="tile-grid-2" aria-label="Manual hardware component bench">
          <!-- 1. Pump MOSFET -->
          <div class="tile" id="m-tile-pump">
            <div class="tile-head">
              <div>
                <div class="tile-name">Water Pump (MOSFET PWM)</div>
                <div class="tile-pin">GPIO14 · 1 kHz · <span id="m-pwm-lbl">0%</span></div>
              </div>
              <button type="button" class="switch" role="switch" id="sw-pump" aria-checked="false" aria-label="Toggle water pump manually" onclick="toggleManualPump()"></button>
            </div>
            <div class="slider-row">
              <input type="range" id="pwm-slider" min="0" max="100" step="5" value="0" aria-label="Manual pump PWM percentage"
                     oninput="document.getElementById('m-pwm-lbl').textContent=this.value+'%'"
                     onchange="setManualPump(this.value)">
            </div>
            <div class="preset-4">
              <button type="button" class="pill-btn" data-pwm="0" onclick="setManualPump(0)">OFF</button>
              <button type="button" class="pill-btn" data-pwm="45" onclick="setManualPump(45)">45%</button>
              <button type="button" class="pill-btn" data-pwm="70" onclick="setManualPump(70)">70%</button>
              <button type="button" class="pill-btn" data-pwm="100" onclick="setManualPump(100)">100%</button>
            </div>
          </div>

          <!-- 2. Active Buzzer -->
          <div class="tile" id="m-tile-bz">
            <div class="tile-head">
              <div>
                <div class="tile-name">Active 5V Buzzer</div>
                <div class="tile-pin">GPIO32 · NPN Driver · <span id="m-bz-lbl">OFF</span></div>
              </div>
              <button type="button" class="switch" role="switch" id="sw-bz" aria-checked="false" aria-label="Toggle buzzer hold" onclick="toggleManualBuzzer()"></button>
            </div>
            <div class="tile-icon" aria-hidden="true">
              <svg class="ico" style="width:30px;height:30px" viewBox="0 0 24 24"><polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/><path d="M15.54 8.46a5 5 0 0 1 0 7.07"/><path d="M19.07 4.93a10 10 0 0 1 0 14.14"/></svg>
            </div>
            <div class="row">
              <button type="button" class="pill-btn" style="flex:1" onclick="post('/api/buzzer?mode=beep')">Beep 0.5s</button>
              <button type="button" class="pill-btn" style="flex:1" onclick="post('/api/buzzer?mode=on')">Hold ON</button>
              <button type="button" class="pill-btn" style="flex:1" onclick="post('/api/buzzer?mode=off')">OFF</button>
            </div>
          </div>

          <!-- 3. Soil Moisture Sensor -->
          <div class="tile">
            <div class="tile-head">
              <div>
                <div class="tile-name">Soil Moisture Sensor</div>
                <div class="tile-pin">GPIO35 · ADC1 · Cal Dry 2445 / Wet 1050</div>
              </div>
              <button type="button" class="btn btn-sm btn-sky" onclick="post('/api/action?cmd=read_soil')">Read Now</button>
            </div>
            <div class="kv-pair">
              <div class="kv"><small>Moisture</small><strong id="m-soil-pct">0.0%</strong></div>
              <div class="kv"><small>Raw 12-bit ADC</small><strong id="m-soil-raw">0</strong></div>
            </div>
          </div>

          <!-- 4. Water Flow Sensor -->
          <div class="tile">
            <div class="tile-head">
              <div>
                <div class="tile-name">Water Flow Sensor (YF-S201)</div>
                <div class="tile-pin">GPIO27 · 450 pulses/L · <span id="m-flow-pls">0</span> pulses</div>
              </div>
              <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=reset_vol')">Reset</button>
            </div>
            <div class="kv-pair">
              <div class="kv"><small>Flow Rate</small><strong id="m-flow-lpm">0.00 L/m</strong></div>
              <div class="kv"><small>Total Volume</small><strong id="m-flow-vol">0.000 L</strong></div>
            </div>
          </div>

          <!-- 5. 16x2 I2C LCD -->
          <div class="tile">
            <div class="tile-head">
              <div>
                <div class="tile-name">16×2 I2C LCD Display</div>
                <div class="tile-pin" id="m-lcd-addr">GPIO21/22 · Scanning...</div>
              </div>
              <div class="row">
                <button type="button" class="btn btn-sm btn-sky" onclick="post('/api/action?cmd=test_lcd')">Test 2s</button>
                <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=rescan_lcd')">Rescan</button>
              </div>
            </div>
            <div class="lcd-box" aria-label="16 by 2 LCD live mirror"><div id="lcd-l0">Selada        0%</div><div id="lcd-l1">F:0.0L/m V:0.00 </div></div>
          </div>

          <!-- 6. Diagnostics & Recovery -->
          <div class="tile">
            <div class="tile-head">
              <div>
                <div class="tile-name">System &amp; NVS Diagnostics</div>
                <div class="tile-pin" id="m-diag-net">ESP32 Wi-Fi</div>
              </div>
              <div class="row">
                <button type="button" class="btn btn-sm" id="btn-m-reset-alarm" onclick="post('/api/action?cmd=reset_alarm')" disabled>Reset Alarm</button>
                <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=reset_k')">Reset K̂</button>
              </div>
            </div>
            <div class="kv-pair">
              <div class="kv"><small>Learned K̂</small><strong id="m-diag-k">1.00 pp/s</strong></div>
              <div class="kv"><small>Uptime</small><strong id="m-diag-up">0s</strong></div>
            </div>
          </div>
        </section>
      </main>

      <!-- =============================================================== -->
      <!-- TAB 3: SIMULATE (HUMIDITY & ADAPTIVE CONTROLLER TESTER)         -->
      <!-- =============================================================== -->
      <main class="tabpanel" id="panel-sim" role="tabpanel" aria-labelledby="tab-sim" hidden>

        <section class="sim-hero" aria-label="Humidity simulation controls">
          <!-- Left: Simulated Soil Moisture Override -->
          <div class="tile" id="sim-tile-hum">
            <div class="tile-head">
              <div>
                <div class="tile-name">Humidity Override</div>
                <div class="tile-pin" id="sim-src-lbl">Using real GPIO35 sensor</div>
              </div>
              <button type="button" class="switch" role="switch" id="sw-sim" aria-checked="false" aria-label="Enable humidity simulation" onclick="toggleSim()"></button>
            </div>
            <div class="between" style="margin:4px 0">
              <span class="tile-pin">Simulated Soil Moisture</span>
              <strong style="font-family:var(--mono);font-size:28px;line-height:1" id="sim-pct-big">40.0%</strong>
            </div>
            <div class="slider-row">
              <input type="range" id="sim-slider" min="0" max="100" step="0.5" value="40" aria-label="Simulated soil humidity percentage"
                     oninput="document.getElementById('sim-pct-big').textContent=Number(this.value).toFixed(1)+'%'"
                     onchange="setSimPct(this.value)">
            </div>
            <div class="preset-5">
              <button type="button" class="pill-btn" onclick="stepSimPct(-10)">-10%</button>
              <button type="button" class="pill-btn" onclick="stepSimPct(-5)">-5%</button>
              <button type="button" class="pill-btn" onclick="stepSimPct(2)">+2%</button>
              <button type="button" class="pill-btn" onclick="stepSimPct(4)">+4%</button>
              <button type="button" class="pill-btn" onclick="stepSimPct(10)">+10%</button>
            </div>
            <div class="preset-5">
              <button type="button" class="pill-btn" onclick="setSimPct(0)">0%</button>
              <button type="button" class="pill-btn" onclick="setSimPct(35)">35%</button>
              <button type="button" class="pill-btn" onclick="setSimPct(40)">40%</button>
              <button type="button" class="pill-btn" onclick="setSimPct(44)">44%</button>
              <button type="button" class="pill-btn" onclick="setSimPct(60)">60%</button>
            </div>
          </div>

          <!-- Right: Virtual Soil Physics & Dry-Test Safety -->
          <div class="cfg-card">
            <div class="between">
              <div>
                <strong style="font-size:13.5px">Virtual Soil Physics</strong>
                <div class="tile-pin">Auto-rise humidity during pump pulses</div>
              </div>
              <button type="button" class="switch" role="switch" id="sw-sim-auto" aria-checked="true" aria-label="Toggle virtual soil response" onclick="toggleSimOpt('autoPlant')"></button>
            </div>

            <div>
              <div class="between" style="margin-bottom:6px">
                <span class="tile-pin">Virtual Soil Gain</span>
                <strong style="font-family:var(--mono);font-size:14px" id="sim-gain-lbl">2.00 pp/s</strong>
              </div>
              <div class="slider-row">
                <input type="range" id="sim-gain-slider" min="0" max="3.5" step="0.05" value="2.0" aria-label="Virtual soil response rate"
                       oninput="document.getElementById('sim-gain-lbl').textContent=Number(this.value).toFixed(2)+' pp/s'"
                       onchange="setSimGain(this.value)">
              </div>
            </div>

            <div class="preset-4">
              <button type="button" class="pill-btn" data-sgain="2.50" onclick="applySimScenario(35,2.50,true)">Fast 2.5</button>
              <button type="button" class="pill-btn active" data-sgain="2.00" onclick="applySimScenario(40,2.00,true)">Ex 2.0</button>
              <button type="button" class="pill-btn" data-sgain="0.55" onclick="applySimScenario(35,0.55,true)">Slow 0.55</button>
              <button type="button" class="pill-btn" data-sgain="0.00" onclick="applySimScenario(0,0.00,false)">0% Fault</button>
            </div>

            <div class="between" style="padding-top:6px;border-top:1px solid var(--line)">
              <div>
                <strong style="font-size:12.5px">Dry-Test Virtual Pump</strong>
                <div class="tile-pin">Keeps physical GPIO14 pump OFF (safe without water)</div>
              </div>
              <button type="button" class="switch" role="switch" id="sw-sim-vpump" aria-checked="true" aria-label="Toggle safe virtual pump" onclick="toggleSimOpt('vPump')"></button>
            </div>
          </div>
        </section>

        <!-- Live Adaptive Telemetry & Quick Run Bar -->
        <section class="cfg-card" aria-label="Live adaptive test readout">
          <div class="between">
            <div>
              <strong style="font-size:13.5px">Live Adaptive Test Monitor</strong>
              <div class="tile-pin" id="sim-run-note">Enable Humidity Override above, pick a scenario, then click Start Auto.</div>
            </div>
            <div class="row">
              <button type="button" class="btn btn-sm btn-sky" id="btn-sim-start" onclick="post('/api/action?cmd=start_auto')">Start Auto</button>
              <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=standby')">Standby</button>
              <button type="button" class="btn btn-sm" onclick="post('/api/action?cmd=reset_k')">Reset K̂</button>
              <button type="button" class="btn btn-sm btn-danger" id="btn-sim-reset-alarm" onclick="post('/api/action?cmd=reset_alarm')" disabled>Reset Alarm</button>
            </div>
          </div>

          <div class="sim-stat-grid">
            <div class="kv"><small>Controller State</small><strong id="s-state">Standby</strong></div>
            <div class="kv"><small>Adaptive Gain K̂</small><strong id="s-khat">1.00 pp/s</strong></div>
            <div class="kv"><small>Last Observed g</small><strong id="s-lastg">--</strong></div>
            <div class="kv"><small>Next Pulse / ΔM</small><strong id="s-next">3.0s · +0.0%</strong></div>
          </div>
        </section>
      </main>
    </div>
  </div>
</div>

<script>
const MAX_BUF = 40;
let activeTab = 'auto';
let formSynced = false;
let soilEnabledState = true;
let lastOkMs = Date.now();
let lastState = null;
const hist = { t: [], soil: [], flow: [] };

const STATE_MAP = {
  STANDBY: 'Standby',
  PEMANTAUAN: 'Monitoring',
  PENYIRAMAN: 'Watering',
  PERESAPAN: 'Soaking',
  GANGGUAN: 'Fault'
};

function selectTab(tab) {
  activeTab = tab;
  const isAuto = tab === 'auto', isManual = tab === 'manual', isSim = tab === 'sim';
  document.getElementById('tab-auto').setAttribute('aria-selected', String(isAuto));
  document.getElementById('tab-manual').setAttribute('aria-selected', String(isManual));
  document.getElementById('tab-sim').setAttribute('aria-selected', String(isSim));
  document.getElementById('panel-auto').hidden = !isAuto;
  document.getElementById('panel-manual').hidden = !isManual;
  document.getElementById('panel-sim').hidden = !isSim;
  document.getElementById('page-title').textContent = isAuto ? 'Auto Irrigation' : (isManual ? 'Manual Bench Test' : 'Humidity Simulator');
  document.getElementById('page-sub').textContent = isAuto
    ? 'Adaptive pulse-and-soak watering based on live soil response'
    : (isManual
        ? 'Test pump, buzzer, soil sensor, flow meter, and 16×2 LCD individually'
        : 'Override soil humidity and virtual soil gain to test adaptive watering safely');
  if (isAuto) requestAnimationFrame(drawWave);
}

function toggleSim() {
  const next = !(lastState && lastState.simEn);
  post('/api/sim?en=' + (next ? 1 : 0));
}

function setSimPct(val) {
  const v = Math.max(0, Math.min(100, Number(val) || 0));
  document.getElementById('sim-slider').value = v;
  document.getElementById('sim-pct-big').textContent = v.toFixed(1) + '%';
  post('/api/sim?en=1&pct=' + v.toFixed(1));
}

function stepSimPct(delta) {
  const cur = lastState ? Number(lastState.simEn ? lastState.soilPct : lastState.simPct) : 40;
  setSimPct(cur + delta);
}

function setSimGain(val) {
  const g = Math.max(0, Math.min(3.5, Number(val) || 0));
  document.getElementById('sim-gain-slider').value = g;
  document.getElementById('sim-gain-lbl').textContent = g.toFixed(2) + ' pp/s';
  post('/api/sim?en=1&gain=' + g.toFixed(2));
}

function toggleSimOpt(key) {
  if (!lastState) return;
  const cur = key === 'autoPlant' ? !!lastState.simAuto : !!lastState.simVPump;
  post(`/api/sim?${key}=${cur ? 0 : 1}`);
}

function applySimScenario(pct, gain, autoPlant) {
  document.getElementById('sim-slider').value = pct;
  document.getElementById('sim-pct-big').textContent = Number(pct).toFixed(1) + '%';
  document.getElementById('sim-gain-slider').value = gain;
  document.getElementById('sim-gain-lbl').textContent = Number(gain).toFixed(2) + ' pp/s';
  post(`/api/sim?en=1&pct=${pct}&gain=${gain.toFixed(2)}&autoPlant=${autoPlant ? 1 : 0}`);
}

async function post(url) {
  try {
    const r = await fetch(url, { method: 'POST' });
    const d = await r.json();
    if (d && d.status) applyState(d.status, false);
    return d;
  } catch (e) { return null; }
}

function toggleAuto() {
  if (!lastState || lastState.state === 'GANGGUAN') return;
  const isAutoActive = !lastState.manual && ['PEMANTAUAN','PENYIRAMAN','PERESAPAN'].includes(lastState.state);
  post('/api/action?cmd=' + (isAutoActive ? 'standby' : 'start_auto'));
}

function toggleOpt(which) {
  if (!lastState) return;
  const bz = which === 'bz' ? !lastState.bzOnPump : lastState.bzOnPump;
  const fl = which === 'flow' ? !lastState.flowProt : lastState.flowProt;
  post(`/api/options?bzOnPump=${bz ? 1 : 0}&flowProt=${fl ? 1 : 0}`);
}

function toggleSoilEn() {
  soilEnabledState = !soilEnabledState;
  document.getElementById('btn-soil-en').textContent = 'Sensor: ' + (soilEnabledState ? 'ON' : 'OFF');
  saveConfig();
}

function applyPreset(name, mn, mx, soak) {
  document.getElementById('in-name').value = name;
  document.getElementById('in-min').value = mn;
  document.getElementById('in-max').value = mx;
  document.getElementById('in-soak').value = soak;
  document.querySelectorAll('[data-preset]').forEach(b => b.classList.toggle('active', b.dataset.preset === name));
  saveConfig();
}

function syncForm(s) {
  document.getElementById('in-name').value = s.soilName;
  document.getElementById('in-min').value = s.soilMin;
  document.getElementById('in-max').value = s.soilMax;
  document.getElementById('in-soak').value = s.soakSec;
  document.getElementById('in-duty').value = s.fixedDuty;
  soilEnabledState = !!s.soilEn;
  document.getElementById('btn-soil-en').textContent = 'Sensor: ' + (soilEnabledState ? 'ON' : 'OFF');
  document.querySelectorAll('[data-preset]').forEach(b => b.classList.toggle('active', b.dataset.preset === s.soilName));
}

async function saveConfig() {
  const p = new URLSearchParams({
    name: document.getElementById('in-name').value.trim() || 'Selada',
    min: document.getElementById('in-min').value,
    max: document.getElementById('in-max').value,
    soak: document.getElementById('in-soak').value,
    duty: document.getElementById('in-duty').value,
    en: soilEnabledState ? '1' : '0'
  });
  const m = document.getElementById('save-msg');
  m.textContent = 'Saving...';
  const d = await post('/api/config?' + p.toString());
  if (d && d.status) syncForm(d.status);
  m.textContent = 'Saved NVS';
  setTimeout(() => { m.textContent = 'Saved'; }, 1800);
}

function setManualPump(duty) {
  const v = Number(duty) || 0;
  document.getElementById('pwm-slider').value = v;
  document.getElementById('m-pwm-lbl').textContent = v + '%';
  post('/api/pump?duty=' + v);
}

function toggleManualPump() {
  const isOn = lastState && lastState.pumpOn;
  setManualPump(isOn ? 0 : (lastState ? lastState.fixedDuty : 100));
}

function toggleManualBuzzer() {
  const isOn = lastState && lastState.buzzerOn;
  post('/api/buzzer?mode=' + (isOn ? 'off' : 'on'));
}

function renderBars() {
  const wrap = document.getElementById('flow-bars');
  const count = 7;
  const vals = [];
  for (let i = Math.max(0, hist.soil.length - count); i < hist.soil.length; i++) vals.push({ v: hist.soil[i], lbl: String(Math.round(hist.soil[i])) });
  while (vals.length < count) vals.unshift({ v: lastState ? lastState.soilPct : 0, lbl: '--' });
  wrap.innerHTML = vals.map(it => {
    const pct = Math.max(12, Math.min(100, Math.round(it.v)));
    return `<div class="bar-col"><div class="bar-fill" style="height:${pct}%"></div><span class="bar-lbl">${it.lbl}</span></div>`;
  }).join('');
}

function drawWave() {
  const cv = document.getElementById('soil-cv');
  if (!cv) return;
  const dpr = Math.min(window.devicePixelRatio || 1, 2);
  const w = cv.clientWidth || 280, h = cv.clientHeight || 78;
  if (cv.width !== Math.round(w * dpr) || cv.height !== Math.round(h * dpr)) {
    cv.width = Math.round(w * dpr); cv.height = Math.round(h * dpr);
  }
  const ctx = cv.getContext('2d');
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.clearRect(0, 0, w, h);

  const pts = hist.soil.length >= 2 ? hist.soil : [lastState ? lastState.soilPct : 40, lastState ? lastState.soilPct : 40];
  const n = pts.length;
  const padY = 12, padX = 8;
  const xAt = i => padX + (i / Math.max(1, n - 1)) * (w - padX * 2);
  const yAt = v => padY + (1 - Math.min(100, Math.max(0, v)) / 100) * (h - padY * 2);

  // Soft white fill under curve
  ctx.beginPath();
  ctx.moveTo(xAt(0), yAt(pts[0]));
  for (let i = 1; i < n; i++) {
    const px = xAt(i - 1), py = yAt(pts[i - 1]), cx = xAt(i), cy = yAt(pts[i]);
    const mx = (px + cx) / 2;
    ctx.quadraticCurveTo(px, py, mx, (py + cy) / 2);
    if (i === n - 1) ctx.quadraticCurveTo(cx, cy, cx, cy);
  }
  ctx.lineTo(xAt(n - 1), h);
  ctx.lineTo(xAt(0), h);
  ctx.closePath();
  const g = ctx.createLinearGradient(0, 0, 0, h);
  g.addColorStop(0, 'rgba(255,255,255,0.42)');
  g.addColorStop(1, 'rgba(255,255,255,0.02)');
  ctx.fillStyle = g;
  ctx.fill();

  // Crisp white wave stroke
  ctx.beginPath();
  ctx.moveTo(xAt(0), yAt(pts[0]));
  for (let i = 1; i < n; i++) {
    const px = xAt(i - 1), py = yAt(pts[i - 1]), cx = xAt(i), cy = yAt(pts[i]);
    const mx = (px + cx) / 2;
    ctx.quadraticCurveTo(px, py, mx, (py + cy) / 2);
    if (i === n - 1) ctx.quadraticCurveTo(cx, cy, cx, cy);
  }
  ctx.strokeStyle = '#ffffff';
  ctx.lineWidth = 2.4;
  ctx.lineCap = 'round';
  ctx.stroke();

  // Glowing end dot
  const lx = xAt(n - 1), ly = yAt(pts[n - 1]);
  ctx.fillStyle = 'rgba(255,255,255,0.35)';
  ctx.beginPath(); ctx.arc(lx, ly, 7, 0, Math.PI * 2); ctx.fill();
  ctx.fillStyle = '#ffffff';
  ctx.beginPath(); ctx.arc(lx, ly, 3.8, 0, Math.PI * 2); ctx.fill();
}

function applyState(s, pushSample = true) {
  lastState = s;
  lastOkMs = Date.now();
  document.getElementById('live-dot').classList.remove('stale');
  document.getElementById('live-ip').textContent = s.ip;

  const isFault = s.state === 'GANGGUAN';
  const isAutoActive = !s.manual && ['PEMANTAUAN','PENYIRAMAN','PERESAPAN'].includes(s.state);
  const label = isFault ? 'Fault' : (s.manual ? 'Manual' : (STATE_MAP[s.state] || s.state));

  const chip = document.getElementById('state-chip');
  chip.className = 'status-chip ' + (isFault ? 'err' : s.manual ? 'warn' : s.state === 'PENYIRAMAN' ? 'run' : isAutoActive ? 'ok' : '');
  document.getElementById('state-text').textContent = label + (s.remS > 0 ? ` · ${s.remS.toFixed(1)}s` : '');

  document.getElementById('fault-bar').classList.toggle('show', isFault);
  if (isFault) document.getElementById('fault-msg').textContent = s.fault;

  // Hero 1: Soil wave
  document.getElementById('h-plant').textContent = s.soilName + ' Moisture';
  document.getElementById('h-range').textContent = `Target ${s.soilMin}–${s.soilMax}% · Raw ${s.soilRaw}`;
  document.getElementById('h-soil').textContent = s.soilPct.toFixed(1);

  // Hero 2: Adaptive bars
  document.getElementById('h-ksub').textContent = s.kValid
    ? `Learned K̂ = ${s.kHat.toFixed(2)} pp/s`
    : `Initial probe · ${s.nextPulseS.toFixed(1)}s`;
  const gTxt = (typeof s.lastG === 'number' && s.lastG > 0) ? `${s.lastG.toFixed(2)} pp/s` : '--';
  document.getElementById('b-last-g').textContent = 'g: ' + gTxt;
  document.getElementById('b-dm').textContent = `ΔM: ${s.lastDeltaM >= 0 ? '+' : ''}${s.lastDeltaM.toFixed(1)}%`;
  document.getElementById('b-next-t').textContent = `Next: ${s.nextPulseS.toFixed(1)}s`;

  // Hero 3: Zone schematic
  document.getElementById('z-name').textContent = s.soilName + ' Zone';
  document.getElementById('z-cyc').textContent = `Cyc ${s.cycle}/${s.maxCycles}`;
  document.getElementById('z-status').textContent = `${label} · ${s.sessionS.toFixed(1)}s/45s`;
  document.getElementById('zd-soil').classList.toggle('on', !!s.soilEn);
  document.getElementById('zd-pump').classList.toggle('on', !!s.pumpOn);
  document.getElementById('zd-flow').classList.toggle('on', s.flowLpm > 0.01);
  document.getElementById('svg-drops').setAttribute('opacity', s.pumpOn ? '1' : '0');

  // Auto toggle tiles
  document.getElementById('tile-auto').classList.toggle('active', isAutoActive);
  document.getElementById('sw-auto').setAttribute('aria-checked', String(isAutoActive));
  document.getElementById('lbl-auto').textContent = isAutoActive ? 'ON' : 'OFF';
  document.getElementById('auto-status-line').textContent = isAutoActive
    ? `${label}${s.remS > 0 ? ' · ' + s.remS.toFixed(1) + 's left' : ''}`
    : (s.manual ? 'Paused (Manual)' : 'Standby');

  document.getElementById('tile-bz-opt').classList.toggle('active', !!s.bzOnPump);
  document.getElementById('sw-bz-opt').setAttribute('aria-checked', String(!!s.bzOnPump));
  document.getElementById('lbl-bz-opt').textContent = s.bzOnPump ? 'ON' : 'OFF';

  document.getElementById('tile-flow-opt').classList.toggle('active', !!s.flowProt);
  document.getElementById('sw-flow-opt').setAttribute('aria-checked', String(!!s.flowProt));
  document.getElementById('lbl-flow-opt').textContent = s.flowProt ? 'ON' : 'OFF';

  // Flow & ambient summary
  document.getElementById('a-flow').textContent = `${s.flowLpm.toFixed(2)} L/m`;
  document.getElementById('a-vol').textContent = `${s.volL.toFixed(3)} L`;
  document.getElementById('amb-state').textContent = `${label} · Cycle ${s.cycle}/${s.maxCycles}`;
  document.getElementById('amb-sub').textContent = `Next: ${s.nextPulseS.toFixed(1)}s · Last: ${s.lastPulseS.toFixed(1)}s`;
  document.getElementById('amb-k').textContent = s.kHat.toFixed(2);

  // Manual tab bench
  const mb = document.getElementById('manual-banner');
  mb.classList.toggle('warn', isAutoActive);
  document.getElementById('m-banner-title').textContent = isAutoActive ? 'Auto Mode Is Running' : 'Manual Bench Test Ready';
  document.getElementById('m-banner-sub').textContent = isAutoActive
    ? 'Pause Auto first (or toggle any actuator) so Auto does not override your test.'
    : 'Toggle or trigger each hardware component below to test individually.';
  document.getElementById('btn-enter-manual').hidden = !isAutoActive;

  const dutyInt = Math.round(s.dutyPct);
  document.getElementById('m-tile-pump').classList.toggle('active', !!s.pumpOn);
  document.getElementById('sw-pump').setAttribute('aria-checked', String(!!s.pumpOn));
  if (document.activeElement.id !== 'pwm-slider') {
    document.getElementById('pwm-slider').value = dutyInt;
    document.getElementById('m-pwm-lbl').textContent = dutyInt + '%';
  }
  document.querySelectorAll('[data-pwm]').forEach(b => b.classList.toggle('active', Number(b.dataset.pwm) === dutyInt));

  document.getElementById('m-tile-bz').classList.toggle('active', !!s.buzzerOn);
  document.getElementById('sw-bz').setAttribute('aria-checked', String(!!s.buzzerOn));
  document.getElementById('m-bz-lbl').textContent = s.buzzerOn ? 'ON' : 'OFF';

  document.getElementById('m-soil-pct').textContent = s.soilPct.toFixed(1) + '%';
  document.getElementById('m-soil-raw').textContent = s.soilRaw;
  document.getElementById('m-flow-lpm').textContent = s.flowLpm.toFixed(2) + ' L/m';
  document.getElementById('m-flow-vol').textContent = s.volL.toFixed(3) + ' L';
  document.getElementById('m-flow-pls').textContent = s.pulses;
  document.getElementById('m-lcd-addr').textContent = s.lcdOk ? `GPIO21/22 · ${s.lcdAddr} Connected` : 'GPIO21/22 · Offline';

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

  document.getElementById('m-diag-net').textContent = `${s.ip} · ${s.rssi} dBm`;
  document.getElementById('m-diag-k').textContent = `${s.kHat.toFixed(2)} pp/s`;
  document.getElementById('m-diag-up').textContent = `${s.uptimeS}s`;
  document.getElementById('btn-m-reset-alarm').disabled = !isFault;

  // Simulation tab & global badge
  const simOn = !!s.simEn;
  document.getElementById('sim-badge').hidden = !simOn;
  document.getElementById('sim-tile-hum').classList.toggle('active', simOn);
  document.getElementById('sw-sim').setAttribute('aria-checked', String(simOn));
  document.getElementById('sim-src-lbl').textContent = simOn
    ? (s.simVPump ? 'Active · Virtual Pump (GPIO14 OFF)' : 'Active · Real Pump Enabled')
    : 'Off · Using real GPIO35 sensor';
  const simDisp = simOn ? s.soilPct : (typeof s.simPct === 'number' ? s.simPct : 40);
  if (document.activeElement.id !== 'sim-slider') {
    document.getElementById('sim-slider').value = simDisp;
    document.getElementById('sim-pct-big').textContent = simDisp.toFixed(1) + '%';
  }
  document.getElementById('sw-sim-auto').setAttribute('aria-checked', String(!!s.simAuto));
  document.getElementById('sw-sim-vpump').setAttribute('aria-checked', String(!!s.simVPump));
  const simG = typeof s.simGain === 'number' ? s.simGain : 2.0;
  if (document.activeElement.id !== 'sim-gain-slider') {
    document.getElementById('sim-gain-slider').value = simG;
    document.getElementById('sim-gain-lbl').textContent = simG.toFixed(2) + ' pp/s';
  }
  document.querySelectorAll('[data-sgain]').forEach(b => {
    b.classList.toggle('active', Math.abs(Number(b.dataset.sgain) - simG) < 0.03);
  });
  document.getElementById('s-state').textContent = `${label}${s.remS > 0 ? ' · ' + s.remS.toFixed(1) + 's' : ''} (C${s.cycle}/${s.maxCycles})`;
  document.getElementById('s-khat').textContent = `${s.kHat.toFixed(2)} pp/s`;
  document.getElementById('s-lastg').textContent = gTxt;
  document.getElementById('s-next').textContent = `${s.nextPulseS.toFixed(1)}s · ${s.lastDeltaM >= 0 ? '+' : ''}${s.lastDeltaM.toFixed(1)}%`;
  document.getElementById('btn-sim-start').disabled = isFault;
  document.getElementById('btn-sim-reset-alarm').disabled = !isFault;
  document.getElementById('sim-run-note').textContent = simOn
    ? (s.pumpOn ? `Virtual pulse running (${Math.round(s.dutyPct)}%) · Session ${s.sessionS.toFixed(1)}s / 45s` : `Simulation active · Session ${s.sessionS.toFixed(1)}s / 45s`)
    : 'Enable Humidity Override above, pick a scenario, then click Start Auto.';

  if (!formSynced) { formSynced = true; syncForm(s); }

  if (pushSample) {
    const ts = new Date().toTimeString().slice(0, 8);
    hist.t.push(ts); hist.soil.push(s.soilPct); hist.flow.push(s.flowLpm);
    if (hist.t.length > MAX_BUF) { hist.t.shift(); hist.soil.shift(); hist.flow.shift(); }
    document.getElementById('w-start').textContent = hist.t[0].slice(3, 8);
    document.getElementById('w-end').textContent = hist.t[hist.t.length - 1].slice(3, 8);
    if (activeTab === 'auto') { drawWave(); renderBars(); }
  }
}

window.addEventListener('resize', () => { if (activeTab === 'auto') drawWave(); });

async function poll() {
  if (document.hidden) return;
  try {
    const r = await fetch('/api/status', { cache: 'no-store' });
    const s = await r.json();
    applyState(s, true);
  } catch (e) {
    if (Date.now() - lastOkMs > 2500) {
      document.getElementById('live-dot').classList.add('stale');
      document.getElementById('live-ip').textContent = 'Offline';
    }
  }
}

poll();
setInterval(poll, 500);
</script>
</body>
</html>
)rawliteral";
