// nisaflasher — single-page web UI (German), served from flash.
// Vanilla JS + WebSocket so it works in any phone browser (Safari included).
#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"HTML(<!doctype html>
<html lang="de">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#0d1016">
<title>nisaflasher</title>
<style>
:root{--bg:#0d1016;--card:#151a23;--card2:#1c2330;--fg:#e8edf4;--muted:#8b98ab;--line:#262f3e;
  --acc:#f5a524;--ok:#3ccf91;--bad:#ff6363;--blue:#4c8dff}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--fg);font:15px/1.45 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;
  padding:env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left)}
.wrap{max-width:720px;margin:0 auto;padding:14px 14px 90px}
header{display:flex;align-items:center;justify-content:space-between;gap:10px;margin:4px 0 12px}
h1{font-size:19px;margin:0;letter-spacing:.2px}
h1 b{color:var(--acc)}
.pills{display:flex;gap:6px;flex-wrap:wrap;justify-content:flex-end}
.pill{display:inline-flex;align-items:center;gap:6px;background:var(--card2);border:1px solid var(--line);border-radius:999px;padding:4px 10px;font-size:12px;color:var(--muted);white-space:nowrap}
.dot{width:8px;height:8px;border-radius:50%;background:var(--blue)}
.dot.ok{background:var(--ok)}.dot.bad{background:var(--bad)}.dot.busy{background:var(--acc);animation:bl .5s steps(2) infinite}
@keyframes bl{50%{opacity:0}}
.card{background:var(--card);border:1px solid var(--line);border-radius:14px;padding:14px;margin-bottom:12px}
h2{font-size:14px;margin:0 0 10px;color:var(--muted);font-weight:600;text-transform:uppercase;letter-spacing:.6px}
.seg{display:flex;background:var(--card2);border:1px solid var(--line);border-radius:10px;overflow:hidden}
.seg button{flex:1;background:transparent;border:0;color:var(--muted);padding:10px 6px;font-size:13px}
.seg button.on{background:var(--acc);color:#1a1205;font-weight:700}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px}
button.act{background:var(--card2);color:var(--fg);border:1px solid var(--line);border-radius:12px;padding:13px 11px;font-size:14px;font-weight:600;text-align:left;line-height:1.25;width:100%}
button.act small{display:block;color:var(--muted);font-weight:400;font-size:11.5px;margin-top:3px}
button.act:active{transform:scale(.98)}button.act:disabled{opacity:.4}
button.big{background:var(--acc);color:#1a1205;border-color:var(--acc);font-size:16px;padding:16px}
button.big small{color:#4a3510}
button.danger{border-color:#5a2230;background:#26121a}
label.lbl{font-size:12px;color:var(--muted);display:block;margin:10px 0 5px}
select,input[type=text],input[type=password],input[type=number]{width:100%;background:var(--card2);color:var(--fg);border:1px solid var(--line);border-radius:10px;padding:10px 12px;font-size:15px}
.bar{height:8px;background:var(--card2);border-radius:999px;overflow:hidden;margin-top:12px}
.bar>div{height:100%;width:0;background:var(--acc);transition:width .15s}
#stage{font-size:13px;color:var(--muted);margin-top:8px;min-height:18px}
pre.log{background:#080a0f;border:1px solid var(--line);border-radius:10px;padding:10px;height:230px;overflow:auto;
  font:12px/1.4 ui-monospace,Menlo,Consolas,monospace;color:#cfd8e3;white-space:pre-wrap;word-break:break-word;margin:10px 0 0}
.files{list-style:none;margin:0;padding:0}
.files li{display:flex;align-items:center;gap:8px;padding:10px 0;border-top:1px solid var(--line)}
.files li:first-child{border-top:0}
.fname{flex:1;min-width:0;font-size:14px;word-break:break-all}
.fname small{display:block;color:var(--muted);font-size:11.5px}
.ib{background:var(--card2);border:1px solid var(--line);color:var(--fg);border-radius:9px;width:38px;height:38px;font-size:16px;flex:none;text-decoration:none;display:inline-flex;align-items:center;justify-content:center}
.ib.star{color:var(--muted)}.ib.star.on{color:var(--acc);border-color:var(--acc)}
.meter{height:6px;background:var(--card2);border-radius:999px;overflow:hidden;margin:6px 0 2px}.meter>div{height:100%;background:var(--blue)}
.sub{color:var(--muted);font-size:12px}
.note{font-size:12px;color:#f3d38a;background:#2a2312;border:1px solid #4a3f1a;border-radius:10px;padding:10px;margin-top:12px}
nav{position:fixed;left:0;right:0;bottom:0;display:flex;background:#10141c;border-top:1px solid var(--line);padding-bottom:env(safe-area-inset-bottom)}
nav button{flex:1;background:none;border:0;color:var(--muted);padding:11px 0 13px;font-size:12.5px}
nav button.on{color:var(--acc);font-weight:700}
.tab{display:none}.tab.on{display:block}
.toast{position:fixed;left:50%;bottom:78px;transform:translateX(-50%);background:var(--card2);border:1px solid var(--line);border-radius:10px;padding:11px 15px;font-size:13px;max-width:92%;box-shadow:0 8px 30px #0008;opacity:0;transition:opacity .2s;pointer-events:none;z-index:5}
.toast.show{opacity:1}.toast.ok{border-color:var(--ok)}.toast.bad{border-color:var(--bad)}
.hide{display:none!important}
.row{display:flex;gap:8px;align-items:center}
</style>
</head>
<body>
<div class="wrap">
<header>
  <h1><b>nisa</b>flasher</h1>
  <div class="pills">
    <span class="pill"><span id="sdot" class="dot"></span><span id="sstate">bereit</span></span>
    <span class="pill" id="tinfo">kein Ziel</span>
  </div>
</header>

<!-- ───────── Aktionen ───────── -->
<section class="tab on" id="t-act">
  <div class="card">
    <h2>Standard-Datei</h2>
    <div id="defName" class="sub">keine gesetzt — im Tab „Dateien“ mit ★ wählen</div>
    <button class="act big" id="flashDef" style="margin-top:10px" disabled>Standard flashen<small>Backup → Datei schreiben → prüfen</small></button>
  </div>
  <div class="card">
    <h2>Verbindung</h2>
    <div class="seg" id="modeSeg">
      <button data-mode="normal" class="on">Normal</button>
      <button data-mode="reset">Unter Reset</button>
      <button data-mode="race">Power-Race</button>
    </div>
    <div class="grid" style="margin-top:10px">
      <button class="act" data-op="check">Verbindung prüfen<small>nur lesen</small></button>
      <button class="act" data-op="dump">Backup ziehen<small>128 KB → Datei auf dem ESP</small></button>
      <button class="act" data-op="protectionCheck">Leseschutz prüfen<small>nur lesen</small></button>
      <button class="act" id="flashOther">Andere Datei flashen<small>aus der Dateiliste</small></button>
    </div>
  </div>
  <div class="card">
    <h2>Fortschritt</h2>
    <div class="row" style="justify-content:space-between">
      <div id="stage">—</div>
      <button id="abort" class="act danger hide" style="width:auto;padding:7px 12px">Abbrechen</button>
    </div>
    <div class="bar"><div id="prog"></div></div>
    <pre class="log" id="live"></pre>
  </div>
  <div class="card">
    <h2>Spezial</h2>
    <div class="row"><select id="mcuModel"></select></div>
    <div class="sub" style="margin:6px 0 10px">SHU-kompatibel: liest, patcht die Firmware des Chips und schreibt sie zurück (nur Werks-Firmware).</div>
    <div class="grid">
      <button class="act" data-op="compat">SHU-kompatibel<small>mit Sicherheitsprüfungen</small></button>
      <button class="act danger" id="rescue">Unlock / Rescue<small>löscht den GANZEN Chip</small></button>
    </div>
    <div class="note">⚠ Schreibt direkt in die VCU. VCU nur aus EINER Quelle versorgen, nur 3,3-V-Logik. Vor jedem Schreiben wird automatisch ein Backup gezogen und gespeichert.</div>
  </div>
</section>

<!-- ───────── Dateien ───────── -->
<section class="tab" id="t-files">
  <div class="card">
    <h2>Speicher</h2>
    <div class="meter"><div id="meter" style="width:0"></div></div>
    <div class="sub" id="space">—</div>
    <input type="file" id="up" accept=".bin" class="hide">
    <button class="act" id="upBtn" style="margin-top:10px">Datei hochladen (.bin)<small>Name nur A–Z, 0–9, . _ - · max. 128 KB</small></button>
    <div class="bar hide" id="upBar"><div id="upProg"></div></div>
  </div>
  <div class="card">
    <h2>Dateien</h2>
    <ul class="files" id="fileList"><li class="sub">lädt…</li></ul>
  </div>
</section>

<!-- ───────── Log ───────── -->
<section class="tab" id="t-log">
  <div class="card">
    <div class="row" style="justify-content:space-between">
      <h2 style="margin:0">Log-Datei</h2>
      <div class="row">
        <button class="ib" id="logReload" title="Neu laden">↻</button>
        <a class="ib" href="/api/log.txt?download=1" title="Herunterladen">⬇</a>
      </div>
    </div>
    <pre class="log" id="logFile" style="height:60vh"></pre>
  </div>
</section>

<!-- ───────── Einstellungen ───────── -->
<section class="tab" id="t-set">
  <div class="card">
    <h2>WLAN</h2>
    <div class="seg" id="wifiSeg">
      <button data-wifi="ap" class="on">Eigener Hotspot</button>
      <button data-wifi="sta">Heim-WLAN</button>
    </div>
    <div id="apBox">
      <label class="lbl">Hotspot-Name</label><input type="text" id="apSsid">
      <label class="lbl">Hotspot-Passwort (≥ 8 Zeichen, leer = offen)</label><input type="text" id="apPass">
    </div>
    <div id="staBox" class="hide">
      <label class="lbl">WLAN-Name (SSID)</label><input type="text" id="staSsid">
      <label class="lbl">Passwort</label><input type="password" id="staPass">
      <div class="sub" style="margin-top:6px">Klappt der Beitritt nicht, startet wieder der eigene Hotspot.</div>
    </div>
  </div>
  <div class="card">
    <h2>Knopf</h2>
    <label class="lbl">Verbindungsmodus für den Knopf</label>
    <select id="defMode"><option value="normal">Normal</option><option value="reset">Unter Reset (nRST)</option></select>
    <div class="sub" style="margin-top:6px">Kurz drücken = Backup · 3 s halten, bis die LED weiß wird (einfarbige LED: dauerhaft an), dann loslassen = Standard flashen.</div>
  </div>
  <div class="card">
    <h2>Pins</h2>
    <div class="grid">
      <div><label class="lbl">SWCLK</label><input type="number" id="pinClk"></div>
      <div><label class="lbl">SWDIO</label><input type="number" id="pinDio"></div>
      <div><label class="lbl">nRST / C45 (-1 = keiner)</label><input type="number" id="pinRst"></div>
      <div><label class="lbl">SWD-Halbtakt µs</label><input type="number" id="swdUs" min="0" max="20"></div>
      <div><label class="lbl">Knopf</label><input type="number" id="pinBtn"></div>
      <div><label class="lbl">LED-Pin</label><input type="number" id="pinRgb"></div>
      <div><label class="lbl">LED-Art</label><select id="ledRgb"><option value="mono">Einfarbig (Board-LED)</option><option value="rgb">RGB (WS2812)</option></select></div>
    </div>
    <div class="sub" style="margin-top:6px">Bei „no ACK“/Parity-Fehlern den SWD-Halbtakt auf 1–3 erhöhen.</div>
  </div>
  <button class="act big" id="saveCfg">Speichern &amp; neu starten</button>
</section>
</div>

<nav id="nav">
  <button data-tab="t-act" class="on">Aktionen</button>
  <button data-tab="t-files">Dateien</button>
  <button data-tab="t-log">Log</button>
  <button data-tab="t-set">Einstellungen</button>
</nav>
<div class="toast" id="toast"></div>

<script>
let mode="normal",busy=false,files=[],def="";
const $=s=>document.querySelector(s),live=$("#live");
const short=p=>p.replace(/^\/fw\//,"");
const kb=n=>(n/1024).toFixed(n<10240?1:0)+" KB";
function toast(m,k){const t=$("#toast");t.textContent=m;t.className="toast show "+(k||"");clearTimeout(t._t);t._t=setTimeout(()=>t.className="toast",3500);}
function addLog(l){live.textContent+=l+"\n";live.scrollTop=live.scrollHeight;}
function post(url,body){return fetch(url,{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)}).then(r=>r.json());}
function setBusy(b){busy=b;document.querySelectorAll("button.act").forEach(x=>{if(x.id!=="abort")x.disabled=b;});
  if(!b)$("#flashDef").disabled=!def;
  $("#abort").classList.toggle("hide",!b);$("#sdot").className="dot "+(b?"busy":"");$("#sstate").textContent=b?"läuft…":"bereit";}
function setResult(r){if(busy)return;$("#sdot").className="dot "+(r===1?"ok":r===0?"bad":"");$("#sstate").textContent=r===1?"OK":r===0?"Fehler":"bereit";}

// Tabs
$("#nav").addEventListener("click",e=>{const b=e.target.closest("button");if(!b)return;
  document.querySelectorAll("#nav button").forEach(x=>x.classList.toggle("on",x===b));
  document.querySelectorAll(".tab").forEach(t=>t.classList.toggle("on",t.id===b.dataset.tab));
  if(b.dataset.tab==="t-files")loadFiles();if(b.dataset.tab==="t-log")loadLog();});
$("#modeSeg").addEventListener("click",e=>{const b=e.target.closest("button");if(!b)return;mode=b.dataset.mode;
  $("#modeSeg").querySelectorAll("button").forEach(x=>x.classList.toggle("on",x===b));});

// Operations
function startOp(kind,file){
  if(busy)return;
  live.textContent="";$("#prog").style.width="0";$("#stage").textContent="startet…";setBusy(true);
  post("/api/op",{kind,mode,file:file||"",mcuModel:$("#mcuModel").value})
    .then(j=>{if(!j.ok){setBusy(false);$("#stage").textContent="—";toast(j.why||"abgelehnt","bad");}})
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
  else if(e.type==="progress"){const p=e.total?Math.round(e.done*100/e.total):0;$("#prog").style.width=p+"%";
    const n={read:"Lesen",erase:"Löschen",write:"Schreiben",verify:"Prüfen"}[e.phase]||e.phase||"";$("#stage").textContent=n+" "+p+"%";if(!busy)setBusy(true);}
  else if(e.type==="done"){setBusy(false);if(e.ok)$("#prog").style.width="100%";
    addLog((e.ok?"✓ ":"✗ ")+e.text);toast(e.text,e.ok?"ok":"bad");setResult(e.ok?1:0);refreshStatus();loadFiles();}
}
function connectWS(){const ws=new WebSocket("ws://"+location.host+"/ws");
  ws.onmessage=m=>{try{onEvent(JSON.parse(m.data));}catch(_){}};ws.onclose=()=>setTimeout(connectWS,1500);}

function showDefault(){
  $("#defName").innerHTML=def?"<b>"+short(def)+"</b>":"keine gesetzt — im Tab „Dateien“ mit ★ wählen";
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
    $("#space").textContent=kb(j.free)+" frei von "+kb(j.total)+" · Platz für ca. "+Math.floor(Math.max(0,j.free-4096)/135168)+" weitere Backups";
    const ul=$("#fileList");ul.innerHTML="";
    if(!files.length){ul.innerHTML='<li class="sub">Noch keine Dateien.</li>';return;}
    files.slice().sort((a,b)=>(b.name===def)-(a.name===def)||b.name.localeCompare(a.name)).forEach(f=>{
      const li=document.createElement("li");
      const kind=f.size===131072?"Vollimage":(f.size<=126976?"Slot 0":"ungültig");
      const isB=short(f.name).startsWith("backup_");
      li.innerHTML='<div class="fname"></div><button class="ib star" title="Als Standard">★</button>'+
        '<button class="ib" title="Flashen">⚡</button><a class="ib" title="Herunterladen">⬇</a><button class="ib" title="Löschen">🗑</button>';
      li.querySelector(".fname").innerHTML="";const nm=document.createElement("span");nm.textContent=short(f.name);
      const sm=document.createElement("small");sm.textContent=kb(f.size)+" · "+kind+(isB?" · Backup":"");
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
  const sel=$("#mcuModel");sel.innerHTML='<option value="">Modell (nur für MCU-Firmware)</option>';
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
