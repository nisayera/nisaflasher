// nisaflasher — single-page web UI (German), served from flash.
// Vanilla JS + WebSocket so it works in any phone browser (Safari included).
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#000000">
<meta name="color-scheme" content="dark">
<title>nisaflasher</title>
<style>
@property --p{syntax:"<number>";inherits:true;initial-value:0}
:root{
  --bg:#000;--fg:#f1edfb;--muted:#9a93ad;--subtle:#6c6680;
  --lilac:#cdb8ff;--lilac-2:#b49cff;--lilac-deep:#9d86f0;--mist:rgba(205,184,255,.10);--mist-line:rgba(205,184,255,.28);
  --ok:#9be7c0;--bad:#ffa3b1;--warn:#f5d79b;
  --glass:rgba(18,14,28,.58);--glass-sunk:rgba(10,8,16,.6);--hair:rgba(255,255,255,.08);
  --r-lg:20px;--r-md:14px;--r-sm:10px;
  --round:ui-rounded,"SF Pro Rounded","Nunito","Varela Round",system-ui,sans-serif;
  --sans:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
  --mono:ui-monospace,"SF Mono",Menlo,Consolas,monospace;
  --ease:cubic-bezier(.4,0,.2,1)}
*{box-sizing:border-box}
html{background:var(--bg)}
body{background:transparent}
body{margin:0;color:var(--fg);font:15px/1.5 var(--sans);-webkit-font-smoothing:antialiased;
  padding:env(safe-area-inset-top) env(safe-area-inset-right) 0 env(safe-area-inset-left);min-height:100vh}
body::before{content:"";position:fixed;inset:-20vmax;z-index:-1;pointer-events:none;
  background:radial-gradient(40vmax 32vmax at 16% 6%,rgba(180,156,255,.48),transparent 70%),
             radial-gradient(36vmax 32vmax at 94% 58%,rgba(157,134,240,.32),transparent 70%),
             radial-gradient(30vmax 24vmax at 28% 102%,rgba(205,184,255,.14),transparent 70%)}
.wrap{max-width:680px;margin:0 auto;padding:12px 14px 104px}
button,input,select{font:inherit;color:inherit}
:focus-visible{outline:2px solid var(--lilac);outline-offset:2px}

/* glass */
.glass{position:relative;background:var(--glass);border-radius:var(--r-lg);
  -webkit-backdrop-filter:blur(22px) saturate(1.3);backdrop-filter:blur(22px) saturate(1.3);
  box-shadow:inset 0 1px 0 rgba(255,255,255,.07),0 18px 40px -22px rgba(0,0,0,.9)}
.glass::before{content:"";position:absolute;inset:0;border-radius:inherit;padding:1px;pointer-events:none;
  background:linear-gradient(150deg,rgba(225,212,255,.62),rgba(205,184,255,.14) 26%,rgba(255,255,255,.03) 55%,rgba(205,184,255,.32));
  -webkit-mask:linear-gradient(#000 0 0) content-box,linear-gradient(#000 0 0);-webkit-mask-composite:xor;mask-composite:exclude}
.card{padding:16px;margin-bottom:12px}
h2{font:600 15px/1.3 var(--round);margin:0 0 12px;color:var(--fg);letter-spacing:.1px}
h2 small{font:400 12.5px var(--sans);color:var(--muted);margin-left:6px}
.sub{color:var(--muted);font-size:12.5px}

/* header */
header{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:8px 2px 14px}
.brand{font:700 22px/1 var(--round);letter-spacing:-.2px;color:var(--fg)}
.brand i{font-style:normal;color:var(--lilac)}
.pills{display:flex;gap:6px;flex-wrap:wrap;justify-content:flex-end}
.pill{display:inline-flex;align-items:center;gap:7px;background:var(--glass-sunk);border:1px solid var(--hair);border-radius:999px;
  padding:5px 11px;font-size:12px;color:var(--muted);white-space:nowrap}
.dot{width:7px;height:7px;border-radius:50%;background:var(--lilac);box-shadow:0 0 10px var(--lilac)}
.dot.ok{background:var(--ok);box-shadow:0 0 10px var(--ok)}.dot.bad{background:var(--bad);box-shadow:0 0 10px var(--bad)}
.dot.busy{background:var(--warn);box-shadow:0 0 10px var(--warn);animation:bl .5s steps(2) infinite}
@keyframes bl{50%{opacity:.15}}

/* hero ring */
.hero{padding:22px 16px 18px;margin-bottom:12px;text-align:center}
.ring{--p:0;--c:var(--lilac);position:relative;width:min(64vw,232px);aspect-ratio:1;margin:2px auto 14px;border-radius:50%;
  background:conic-gradient(var(--c) calc(var(--p)*1%),rgba(205,184,255,.10) 0);transition:--p .2s}
.ring::after{content:"";position:absolute;inset:-18px;border-radius:50%;z-index:-1;
  background:radial-gradient(closest-side,color-mix(in srgb,var(--c) 28%,transparent),transparent);opacity:.55;transition:opacity .4s}
.ring:has(button:not(:disabled)){background:conic-gradient(var(--c) calc(var(--p)*1%),rgba(205,184,255,.32) 0)}
.ring:has(button:not(:disabled))::after{opacity:.8}
.hero.ok .ring{--c:var(--ok)}.hero.bad .ring{--c:var(--bad)}.hero.busy .ring::after{opacity:.9}
.ring>button{position:absolute;inset:9px;border-radius:50%;border:0;cursor:pointer;
  background:radial-gradient(120% 120% at 30% 20%,#1d1630,#0a0712 70%);
  box-shadow:inset 0 1px 0 rgba(255,255,255,.08),inset 0 -20px 40px -20px rgba(157,134,240,.35);
  display:flex;flex-direction:column;align-items:center;justify-content:center;gap:6px;padding:20px;transition:transform .15s var(--ease)}
.ring>button:active{transform:scale(.97)}
.ring>button:disabled{cursor:default}
.ring b{font:700 21px/1.15 var(--round);color:var(--fg)}
.ring>button:not(:disabled) b{color:var(--lilac)}
.ring span{font-size:12px;color:var(--muted);line-height:1.35}
.ring em{font:600 30px/1 var(--round);font-style:normal;color:var(--fg);font-variant-numeric:tabular-nums}
#defName{font-size:14.5px;color:var(--fg);overflow-wrap:anywhere;font-weight:600}
#defName.none{font-weight:400}
#defName.none{color:var(--muted)}
#stage{font-size:13px;color:var(--muted);margin-top:6px;min-height:18px}
.hero .bar{position:absolute;width:1px;height:1px;overflow:hidden;clip:rect(0 0 0 0)}
.bar{height:4px;background:rgba(205,184,255,.1);border-radius:99px;overflow:hidden;margin-top:12px}
.bar>div{height:100%;width:0;background:linear-gradient(90deg,var(--lilac-deep),var(--lilac));transition:width .15s}

/* controls */
.seg{display:flex;background:var(--glass-sunk);border:1px solid var(--hair);border-radius:12px;padding:3px;gap:3px}
.seg button{flex:1;background:transparent;border:0;color:var(--muted);padding:9px 4px;font-size:13px;border-radius:9px;cursor:pointer}
.seg button.on{background:var(--mist);color:var(--lilac);box-shadow:inset 0 0 0 1px var(--mist-line)}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:8px}
button.act{background:rgba(255,255,255,.03);border:1px solid var(--hair);border-radius:var(--r-md);padding:13px 12px;
  font-size:14px;font-weight:600;text-align:left;line-height:1.25;width:100%;cursor:pointer;transition:background .15s,border-color .15s}
button.act small{display:block;color:var(--muted);font-weight:400;font-size:12px;margin-top:3px}
button.act:hover:not(:disabled){background:var(--mist);border-color:var(--mist-line)}
button.act:active{transform:scale(.985)}
button.act:disabled{opacity:.38;cursor:default}
button.primary{background:linear-gradient(180deg,#d9c9ff,#b49cff);color:#140d24;border:0;text-align:center;font:700 16px var(--round);
  padding:15px;box-shadow:inset 0 1px 0 rgba(255,255,255,.5),0 14px 30px -14px rgba(180,156,255,.8)}
button.primary small{color:#3d2f63}
button.danger{border-color:rgba(255,163,177,.25);color:var(--bad)}
button.danger small{color:rgba(255,163,177,.7)}
button.danger:hover:not(:disabled){background:rgba(255,163,177,.08);border-color:rgba(255,163,177,.4)}
label.lbl{font-size:12.5px;color:var(--muted);display:block;margin:12px 0 6px}
select,input[type=text],input[type=password],input[type=number]{width:100%;background:var(--glass-sunk);border:1px solid var(--hair);
  border-radius:var(--r-sm);padding:11px 12px;font-size:15px;outline:none}
select:focus,input:focus{border-color:var(--mist-line);box-shadow:0 0 0 3px rgba(205,184,255,.12)}
pre.log{background:rgba(0,0,0,.55);border:1px solid var(--hair);border-radius:var(--r-md);padding:11px;height:160px;overflow:auto;
  font:12px/1.5 var(--mono);color:#d9d2ee;white-space:pre-wrap;word-break:break-word;margin:0}
.row{display:flex;gap:8px;align-items:center}
.between{justify-content:space-between}
.note{font-size:12.5px;color:var(--warn);background:rgba(245,215,155,.06);border:1px solid rgba(245,215,155,.2);border-radius:var(--r-md);padding:10px 12px;margin-top:12px}
details.card>summary{list-style:none;cursor:pointer;display:flex;justify-content:space-between;align-items:center}
details.card>summary::-webkit-details-marker{display:none}
details.card>summary h2{margin:0}
details.card>summary::after{content:"";width:8px;height:8px;border-right:1.5px solid var(--muted);border-bottom:1.5px solid var(--muted);transform:rotate(45deg);transition:transform .2s}
details.card[open]>summary::after{transform:rotate(-135deg)}
details.card[open]>summary{margin-bottom:12px}

/* files */
.meter{height:6px;background:rgba(205,184,255,.1);border-radius:99px;overflow:hidden;margin:2px 0 8px}
.meter>div{height:100%;background:linear-gradient(90deg,var(--lilac-deep),var(--lilac))}
.files{list-style:none;margin:0;padding:0}
.files li{display:flex;align-items:center;gap:6px;padding:11px 0;border-top:1px solid var(--hair)}
.files li:first-child{border-top:0}
.files li.def .fname span{color:var(--lilac)}
.fname{flex:1;min-width:0;font-size:14px;word-break:break-all}
.fname small{display:block;color:var(--muted);font-size:12px;margin-top:2px}
.tag{display:inline-block;font-size:11px;padding:1px 7px;border-radius:99px;background:var(--mist);color:var(--lilac);margin-left:4px;vertical-align:1px}
.ib{background:rgba(255,255,255,.03);border:1px solid var(--hair);border-radius:11px;width:38px;height:38px;font-size:15px;flex:none;
  text-decoration:none;display:inline-flex;align-items:center;justify-content:center;cursor:pointer;color:var(--fg)}
.ib:hover{border-color:var(--mist-line);background:var(--mist)}
.ib.star{color:var(--subtle)}.ib.star.on{color:var(--lilac);border-color:var(--mist-line);background:var(--mist)}
.ib.del:hover{color:var(--bad);border-color:rgba(255,163,177,.4);background:rgba(255,163,177,.08)}
.drop{display:block;border:1.5px dashed var(--mist-line);border-radius:var(--r-md);padding:16px;text-align:center;cursor:pointer;color:var(--lilac);
  background:rgba(205,184,255,.04);font-weight:600;width:100%;margin-top:12px}
.drop small{display:block;color:var(--muted);font-weight:400;font-size:12px;margin-top:3px}

/* nav + toast */
nav.glass{position:fixed;left:50%;transform:translateX(-50%);bottom:calc(10px + env(safe-area-inset-bottom));width:min(560px,calc(100% - 20px));
  display:flex;padding:5px;gap:4px;border-radius:18px;z-index:4}
nav button{flex:1;background:none;border:0;color:var(--muted);padding:10px 0;font-size:12.5px;border-radius:13px;cursor:pointer}
nav button.on{color:var(--lilac);background:var(--mist);font-weight:600}
.tab{display:none}.tab.on{display:block;animation:in .22s var(--ease)}
@keyframes in{from{opacity:0;transform:translateY(4px)}}
.toast{position:fixed;left:50%;bottom:calc(84px + env(safe-area-inset-bottom));transform:translate(-50%,8px);max-width:92%;
  background:rgba(22,17,34,.92);-webkit-backdrop-filter:blur(16px);backdrop-filter:blur(16px);border:1px solid var(--mist-line);
  border-radius:14px;padding:11px 15px;font-size:13.5px;box-shadow:0 18px 40px -12px #000;opacity:0;transition:opacity .2s,transform .2s;pointer-events:none;z-index:5}
.toast.show{opacity:1;transform:translate(-50%,0)}.toast.ok{border-color:rgba(155,231,192,.5)}.toast.bad{border-color:rgba(255,163,177,.55)}
.hide{display:none!important}
@media (min-width:720px){.wrap{padding-top:24px}.hero{padding:30px}}
@media (prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}
</style>
</head>
<body>
<div class="wrap">
<header>
  <div class="brand">nisa<i>flasher</i></div>
  <div class="pills">
    <span class="pill"><span id="sdot" class="dot"></span><span id="sstate">bereit</span></span>
    <span class="pill" id="tinfo">kein Ziel</span>
  </div>
</header>

<section class="tab on" id="t-act">
  <div class="glass hero" id="hero">
    <div class="ring" id="ring">
      <button id="flashDef" disabled>
        <em id="pct" class="hide">0%</em>
        <b id="ringTitle">Standard flashen</b>
        <span id="ringSub">Backup · schreiben · prüfen</span>
      </button>
    </div>
    <div id="defName" class="none">Keine Standard-Datei – unter „Dateien“ mit ★ wählen</div>
    <div id="stage">Bereit</div>
    <div class="bar"><div id="prog"></div></div>
  </div>

  <div class="glass card">
    <h2>Verbindung</h2>
    <div class="seg" id="modeSeg">
      <button data-mode="normal" class="on">Normal</button>
      <button data-mode="reset">Unter Reset</button>
      <button data-mode="race">Power-Race</button>
    </div>
    <div class="grid" style="margin-top:10px">
      <button class="act" data-op="check">Verbindung prüfen<small>nur lesen</small></button>
      <button class="act" data-op="dump">Backup ziehen<small>128 KB als Datei speichern</small></button>
      <button class="act" data-op="protectionCheck">Leseschutz prüfen<small>nur lesen</small></button>
      <button class="act" id="flashOther">Andere Datei flashen<small>aus der Dateiliste</small></button>
    </div>
  </div>

  <div class="glass card">
    <div class="row between" style="margin-bottom:10px">
      <h2 style="margin:0">Live-Log</h2>
      <button id="abort" class="act danger hide" style="width:auto;padding:7px 13px">Abbrechen</button>
    </div>
    <pre class="log" id="live">Noch nichts passiert.</pre>
  </div>

  <details class="glass card">
    <summary><h2>Spezial <small>SHU-Patch, Rescue</small></h2></summary>
    <select id="mcuModel"></select>
    <div class="sub" style="margin:8px 0 10px">SHU-kompatibel liest die Firmware, patcht sie und schreibt sie zurück – nur Werks-Firmware.</div>
    <div class="grid">
      <button class="act" data-op="compat">SHU-kompatibel<small>mit Sicherheitsprüfungen</small></button>
      <button class="act danger" id="rescue">Unlock / Rescue<small>löscht den ganzen Chip</small></button>
    </div>
    <div class="note">Schreibt direkt in die VCU. Nur eine Stromquelle, nur 3,3 V. Vor jedem Schreiben wird automatisch ein Backup gespeichert.</div>
  </details>
</section>

<section class="tab" id="t-files">
  <div class="glass card">
    <div class="row between"><h2 style="margin:0">Speicher</h2><span class="sub" id="space">–</span></div>
    <div class="meter" style="margin-top:10px"><div id="meter" style="width:0"></div></div>
    <input type="file" id="up" accept=".bin" class="hide">
    <button class="drop" id="upBtn">Datei hochladen<small>.bin · nur A–Z, 0–9, . _ - · max. 128 KB</small></button>
    <div class="bar hide" id="upBar"><div id="upProg"></div></div>
  </div>
  <div class="glass card">
    <h2>Dateien</h2>
    <ul class="files" id="fileList"><li class="sub">Lädt …</li></ul>
  </div>
</section>

<section class="tab" id="t-log">
  <div class="glass card">
    <div class="row between" style="margin-bottom:10px">
      <h2 style="margin:0">Log-Datei</h2>
      <div class="row">
        <button class="ib" id="logReload" title="Neu laden">↻</button>
        <a class="ib" href="/api/log.txt?download=1" title="Herunterladen">↓</a>
      </div>
    </div>
    <pre class="log" id="logFile" style="height:62vh"></pre>
  </div>
</section>

<section class="tab" id="t-set">
  <div class="glass card">
    <h2>WLAN</h2>
    <div class="seg" id="wifiSeg">
      <button data-wifi="ap" class="on">Eigener Hotspot</button>
      <button data-wifi="sta">Heim-WLAN</button>
    </div>
    <div id="apBox">
      <label class="lbl">Hotspot-Name</label><input type="text" id="apSsid">
      <label class="lbl">Passwort (leer = offen, sonst mind. 8 Zeichen)</label><input type="text" id="apPass">
    </div>
    <div id="staBox" class="hide">
      <label class="lbl">WLAN-Name</label><input type="text" id="staSsid">
      <label class="lbl">Passwort</label><input type="password" id="staPass">
      <div class="sub" style="margin-top:6px">Klappt der Beitritt nicht, startet wieder der eigene Hotspot.</div>
    </div>
  </div>
  <div class="glass card">
    <h2>Knopf &amp; LED</h2>
    <label class="lbl" style="margin-top:0">Verbindungsmodus für den Knopf</label>
    <select id="defMode"><option value="normal">Normal</option><option value="reset">Unter Reset (nRST)</option></select>
    <div class="sub" style="margin-top:8px">Kurz drücken: Backup. 3 s halten, bis die LED dauerhaft leuchtet (RGB: weiß), dann loslassen: Standard flashen.</div>
  </div>
  <div class="glass card">
    <h2>Pins</h2>
    <div class="grid">
      <div><label class="lbl">SWCLK</label><input type="number" id="pinClk"></div>
      <div><label class="lbl">SWDIO</label><input type="number" id="pinDio"></div>
      <div><label class="lbl">nRST / C45 (-1 = keiner)</label><input type="number" id="pinRst"></div>
      <div><label class="lbl">SWD-Halbtakt µs</label><input type="number" id="swdUs" min="0" max="20"></div>
      <div><label class="lbl">Knopf</label><input type="number" id="pinBtn"></div>
      <div><label class="lbl">LED-Pin</label><input type="number" id="pinRgb"></div>
    </div>
    <label class="lbl">LED-Art</label>
    <select id="ledRgb"><option value="mono">Einfarbig (Board-LED, Blinkmuster)</option><option value="rgb">RGB (WS2812)</option></select>
    <div class="sub" style="margin-top:8px">Bei „no ACK“ oder Parity-Fehlern den SWD-Halbtakt auf 1–3 erhöhen.</div>
  </div>
  <button class="act primary" id="saveCfg">Speichern und neu starten</button>
</section>
</div>

<nav id="nav" class="glass">
  <button data-tab="t-act" class="on">Flashen</button>
  <button data-tab="t-files">Dateien</button>
  <button data-tab="t-log">Log</button>
  <button data-tab="t-set">Einstellungen</button>
</nav>
<div class="toast" id="toast" role="status"></div>
<script>
let mode="normal",busy=false,files=[],def="";
const $=s=>document.querySelector(s),live=$("#live");
const short=p=>p.replace(/^\/fw\//,"");
const kb=n=>(n/1024).toFixed(n<10240?1:0)+" KB";
function toast(m,k){const t=$("#toast");t.textContent=m;t.className="toast show "+(k||"");clearTimeout(t._t);t._t=setTimeout(()=>t.className="toast",3500);}
function addLog(l){live.textContent+=l+"\n";live.scrollTop=live.scrollHeight;}
function post(url,body){return fetch(url,{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)}).then(r=>r.json());}
const hero=$("#hero"),ring=$("#ring");
function setRing(p){ring.style.setProperty("--p",p);$("#pct").textContent=Math.round(p)+"%";$("#prog").style.width=p+"%";}
function setBusy(b){busy=b;document.querySelectorAll("button.act").forEach(x=>{if(x.id!=="abort")x.disabled=b;});
  $("#flashDef").disabled=b||!def;
  hero.classList.toggle("busy",b);if(b)hero.classList.remove("ok","bad");
  $("#pct").classList.toggle("hide",!b);$("#ringSub").textContent=b?"läuft …":"Backup · schreiben · prüfen";
  $("#ringTitle").textContent=b?"":"Standard flashen";$("#ringTitle").classList.toggle("hide",b);
  $("#abort").classList.toggle("hide",!b);$("#sdot").className="dot "+(b?"busy":"");$("#sstate").textContent=b?"läuft":"bereit";}
function setResult(r){if(busy)return;$("#sdot").className="dot "+(r===1?"ok":r===0?"bad":"");$("#sstate").textContent=r===1?"OK":r===0?"Fehler":"bereit";
  hero.classList.toggle("ok",r===1);hero.classList.toggle("bad",r===0);if(r===1||r===0)setRing(100);}

// Tabs
$("#nav").addEventListener("click",e=>{const b=e.target.closest("button");if(!b)return;
  document.querySelectorAll("#nav button").forEach(x=>x.classList.toggle("on",x===b));
  document.querySelectorAll(".tab").forEach(t=>t.classList.toggle("on",t.id===b.dataset.tab));
  window.scrollTo(0,0);if(b.dataset.tab==="t-files")loadFiles();if(b.dataset.tab==="t-log")loadLog();});
$("#modeSeg").addEventListener("click",e=>{const b=e.target.closest("button");if(!b)return;mode=b.dataset.mode;
  $("#modeSeg").querySelectorAll("button").forEach(x=>x.classList.toggle("on",x===b));});

// Operations
function startOp(kind,file){
  if(busy)return;
  live.textContent="";setRing(0);$("#stage").textContent="Startet …";setBusy(true);
  post("/api/op",{kind,mode,file:file||"",mcuModel:$("#mcuModel").value})
    .then(j=>{if(!j.ok){setBusy(false);$("#stage").textContent="Bereit";toast(j.why||"abgelehnt","bad");}})
    .catch(()=>{setBusy(false);toast("Anfrage fehlgeschlagen","bad");});
}
function flashFile(path){
  const f=files.find(x=>x.name===path);if(!f){toast("Datei nicht gefunden","bad");return;}
  const kind=f.size===131072?"flashFull":"flashSlot0";
  const what=kind==="flashFull"?"Vollimage":"Slot-0-Image";
  if(!confirm(short(path)+" ("+what+") auf die VCU schreiben?\n\nVorher wird automatisch ein Backup gezogen und gespeichert."))return;
  document.querySelector('#nav button[data-tab="t-act"]').click();
  startOp(kind,path);
}
document.querySelectorAll("button.act[data-op]").forEach(b=>b.addEventListener("click",()=>{
  if(b.dataset.op==="compat"&&!confirm("SHU-kompatibel machen? Der Chip wird gelesen, gepatcht und neu geschrieben."))return;
  startOp(b.dataset.op);}));
$("#flashDef").addEventListener("click",()=>{if(def)flashFile(def);});
$("#flashOther").addEventListener("click",()=>{document.querySelector('#nav button[data-tab="t-files"]').click();toast("Datei wählen und ⚡ tippen");});
$("#rescue").addEventListener("click",()=>{
  const a=prompt("Unlock/Rescue LÖSCHT den kompletten Chip (Mass-Erase). Danach muss ein Vollimage geflasht werden.\n\nZum Bestätigen LÖSCHEN eintippen:");
  if(a==="LÖSCHEN")startOp("rescue");else if(a!==null)toast("Abgebrochen","bad");});
$("#abort").addEventListener("click",()=>fetch("/api/abort",{method:"POST"}));

function onEvent(e){
  if(e.type==="log")addLog(e.text);
  else if(e.type==="stage"){$("#stage").textContent=e.text;addLog("» "+e.text);if(!busy)setBusy(true);}
  else if(e.type==="progress"){if(!busy)setBusy(true);const p=e.total?Math.round(e.done*100/e.total):0;setRing(p);
    const n={read:"Lesen",erase:"Löschen",write:"Schreiben",verify:"Prüfen"}[e.phase]||e.phase||"";$("#stage").textContent=n+" · "+p+"%";$("#ringSub").textContent=n;}
  else if(e.type==="done"){setBusy(false);addLog((e.ok?"✓ ":"✗ ")+e.text);toast(e.text,e.ok?"ok":"bad");
    $("#stage").textContent=e.ok?"Fertig – geprüft":"Fehler – siehe Log";setResult(e.ok?1:0);refreshStatus();loadFiles();}
}
function connectWS(){const ws=new WebSocket("ws://"+location.host+"/ws");
  ws.onmessage=m=>{try{onEvent(JSON.parse(m.data));}catch(_){}};ws.onclose=()=>setTimeout(connectWS,1500);}

function showDefault(){
  const d=$("#defName");d.textContent=def?short(def):"Keine Standard-Datei – unter „Dateien“ mit ★ wählen";d.classList.toggle("none",!def);
  if(!busy)$("#flashDef").disabled=!def;
}
function refreshStatus(){
  fetch("/api/status").then(r=>r.json()).then(j=>{
    $("#tinfo").textContent=j.target||"kein Ziel";def=j.default||"";showDefault();
    if(j.busy&&!busy)setBusy(true);if(!j.busy&&busy)setBusy(false);
    setResult(j.lastResult);
  }).catch(()=>{});
}

// Files
function loadFiles(){
  return fetch("/api/files").then(r=>r.json()).then(j=>{
    files=j.files||[];def=j.default||"";showDefault();
    const used=j.total-j.free;$("#meter").style.width=(j.total?Math.round(used*100/j.total):0)+"%";
    $("#space").textContent=kb(j.free)+" frei · Platz für ca. "+Math.floor(Math.max(0,j.free-4096)/135168)+" Backups";
    const ul=$("#fileList");ul.innerHTML="";
    if(!files.length){ul.innerHTML='<li class="sub">Noch keine Dateien. Lade eine Firmware hoch oder zieh ein Backup.</li>';return;}
    files.slice().sort((a,b)=>(b.name===def)-(a.name===def)||b.name.localeCompare(a.name)).forEach(f=>{
      const li=document.createElement("li");
      const kind=f.size===131072?"Vollimage":(f.size<=126976?"Slot 0":"ungültig");
      const isB=short(f.name).startsWith("backup_");
      li.innerHTML='<div class="fname"></div><button class="ib star" title="Als Standard">★</button>'+
        '<button class="ib" title="Flashen">ϟ</button><a class="ib" title="Herunterladen">↓</a><button class="ib del" title="Löschen">✕</button>';
      li.classList.toggle("def",f.name===def);
      li.querySelector(".fname").innerHTML="";const nm=document.createElement("span");nm.textContent=short(f.name);
      const sm=document.createElement("small");sm.textContent=kb(f.size)+" · "+kind;
      if(f.name===def){const t=document.createElement("span");t.className="tag";t.textContent="Standard";sm.append(t);}
      if(isB){const t=document.createElement("span");t.className="tag";t.textContent="Backup";sm.append(t);}
      li.querySelector(".fname").append(nm,sm);
      const [st,fl,del]=li.querySelectorAll("button");const dl=li.querySelector("a");
      st.classList.toggle("on",f.name===def);
      st.onclick=()=>post("/api/default",{name:f.name===def?"":f.name}).then(r=>{if(!r.ok)toast(r.why||"Fehler","bad");loadFiles();});
      fl.onclick=()=>flashFile(f.name);
      dl.href="/api/file?name="+encodeURIComponent(short(f.name));dl.setAttribute("download",short(f.name));
      del.onclick=()=>{if(!confirm(short(f.name)+" wirklich löschen?"))return;
        post("/api/delete",{name:f.name}).then(r=>{if(!r.ok)toast(r.why||"Fehler","bad");loadFiles();});};
      ul.appendChild(li);
    });
  }).catch(()=>{});
}
$("#upBtn").addEventListener("click",()=>{$("#up").value="";$("#up").click();});
$("#up").addEventListener("change",()=>{
  const f=$("#up").files[0];if(!f)return;
  if(!/^[A-Za-z0-9._-]{1,44}\.bin$/i.test(f.name)){toast("Dateiname ungültig — bitte vorher umbenennen (nur A–Z, 0–9, . _ -)","bad");return;}
  if(f.size>131072){toast("Datei größer als 128 KB","bad");return;}
  const fd=new FormData();fd.append("file",f,f.name);
  const x=new XMLHttpRequest();x.open("POST","/api/files");
  $("#upBar").classList.remove("hide");
  x.upload.onprogress=e=>{if(e.lengthComputable)$("#upProg").style.width=Math.round(e.loaded*100/e.total)+"%";};
  x.onload=()=>{$("#upBar").classList.add("hide");let j={};try{j=JSON.parse(x.responseText);}catch(_){}
    if(j.ok)toast("Hochgeladen: "+short(j.name),"ok");else toast(j.why||"Upload fehlgeschlagen","bad");loadFiles();};
  x.onerror=()=>{$("#upBar").classList.add("hide");toast("Upload fehlgeschlagen","bad");};
  x.send(fd);
});

// Log
function loadLog(){fetch("/api/log.txt").then(r=>r.text()).then(t=>{const l=t.split("\n");const el=$("#logFile");
  el.textContent=l.slice(-400).join("\n");el.scrollTop=el.scrollHeight;}).catch(()=>{});}
$("#logReload").addEventListener("click",loadLog);

// Settings
$("#wifiSeg").addEventListener("click",e=>{const b=e.target.closest("button");if(!b)return;const m=b.dataset.wifi;
  $("#wifiSeg").querySelectorAll("button").forEach(x=>x.classList.toggle("on",x===b));
  $("#apBox").classList.toggle("hide",m!=="ap");$("#staBox").classList.toggle("hide",m!=="sta");});
const NUM=["pinClk","pinDio","pinRst","swdUs","pinBtn","pinRgb"],TXT=["apSsid","apPass","staSsid","staPass","defMode","ledRgb"];
function loadSettings(){fetch("/api/settings").then(r=>r.json()).then(j=>{
  NUM.forEach(k=>$("#"+k).value=j[k]);TXT.forEach(k=>$("#"+k).value=j[k]||"");if(!j.defMode)$("#defMode").value="normal";
  const m=j.wifi||"ap";$("#wifiSeg").querySelectorAll("button").forEach(x=>x.classList.toggle("on",x.dataset.wifi===m));
  $("#apBox").classList.toggle("hide",m!=="ap");$("#staBox").classList.toggle("hide",m!=="sta");
  const sel=$("#mcuModel");sel.innerHTML='<option value="">Modell – nur bei MCU-Firmware nötig</option>';
  (j.mcuModels||[]).forEach(mo=>{const o=document.createElement("option");o.value=mo;o.textContent=mo.toUpperCase();sel.appendChild(o);});
}).catch(()=>{});}
$("#saveCfg").addEventListener("click",()=>{
  const b={wifi:$("#wifiSeg .on").dataset.wifi};NUM.forEach(k=>b[k]=parseInt($("#"+k).value,10));TXT.forEach(k=>b[k]=$("#"+k).value);
  if(!confirm("Einstellungen speichern und neu starten?"))return;
  post("/api/settings",b).then(j=>{if(j&&j.ok===false)toast(j.why||"Nicht gespeichert","bad");else toast("Gespeichert — startet neu…","ok");}).catch(()=>toast("Gespeichert — startet neu…","ok"));});

post("/api/time",{epoch:Math.floor(Date.now()/1000)}).catch(()=>{});
connectWS();refreshStatus();loadSettings();loadFiles();
</script>
</body>
</html>)HTML";
