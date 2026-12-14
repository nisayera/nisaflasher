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
.fmeta{display:block;color:var(--subtle);font-size:11.5px;margin-top:2px;cursor:pointer}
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
/* assistant */
.say{font-size:14.5px;color:var(--fg);max-width:30em;margin:0 auto}
.hintbox{margin-top:14px;text-align:left;font-size:13.5px;line-height:1.5;color:#ffd0d7;background:rgba(255,163,177,.08);
  border:1px solid rgba(255,163,177,.3);border-radius:var(--r-md);padding:11px 13px}
.steps{list-style:none;padding:6px 16px}
.steps>li{border-top:1px solid var(--hair);padding:13px 0}
.steps>li:first-child{border-top:0}
.sh{display:flex;gap:12px;align-items:center}
.sh i{flex:none;width:28px;height:28px;border-radius:50%;display:flex;align-items:center;justify-content:center;font:700 13px var(--round);font-style:normal;
  color:var(--muted);background:rgba(255,255,255,.04);box-shadow:inset 0 0 0 1px var(--hair)}
.sh b{display:block;font:600 15px/1.25 var(--round)}
.sh small{display:block;color:var(--muted);font-size:12.5px;margin-top:1px;overflow-wrap:anywhere}
.steps li.cur .sh i{color:#140d24;background:linear-gradient(180deg,#e2d6ff,#b49cff);box-shadow:0 6px 16px -6px rgba(180,156,255,.8)}
.steps li.cur .sh b{color:var(--lilac)}
.steps li.done .sh i{color:#0d2a1d;background:var(--ok);box-shadow:none;font-size:0}
.steps li.done .sh i::after{content:"✓";font-size:14px}
.sb{display:none;padding:10px 0 2px 40px;font-size:14px;color:#d8d2e8}
.steps li.cur .sb,#w2.done .sb,#w4.done .sb{display:block}
#w2.done .sb p,#w4.done .sb>p{display:none}
.sb p{margin:0 0 10px}
.sb a{color:var(--lilac)}
.sb a.btn{color:#140d24}.sb a.btn.ghost{color:var(--lilac)}
#wiring{width:100%;max-width:360px;display:block;margin:2px 0 10px}
#wiring .box{fill:rgba(255,255,255,.03);stroke:var(--mist-line)}
#wiring .bt{fill:var(--fg);font:600 13px var(--round);text-anchor:middle}
#wiring .pl{fill:var(--muted);font:11px var(--sans)}
#wiring .pd{fill:var(--lilac)}
#wiring .wr{fill:none;stroke:var(--lilac);stroke-width:2}
#wiring .wr.g{stroke:var(--subtle)}
.btn{display:inline-flex;align-items:center;justify-content:center;text-decoration:none;font:700 14px var(--round);border:0;cursor:pointer;
  border-radius:12px;padding:11px 15px;background:linear-gradient(180deg,#d9c9ff,#b49cff);color:#140d24}
.btn.ghost{background:var(--mist);color:var(--lilac);box-shadow:inset 0 0 0 1px var(--mist-line)}
.btn:disabled{opacity:.4}
.wrapr{flex-wrap:wrap}
.pick{display:grid;gap:8px;margin-bottom:4px}
.opt{display:block;text-align:left;width:100%;background:rgba(255,255,255,.03);border:1px solid var(--hair);border-radius:12px;padding:11px 12px;cursor:pointer;color:var(--fg)}
.opt span{font-weight:600;overflow-wrap:anywhere}
.opt small{display:block;color:var(--muted);font-size:12px;margin-top:2px}
.opt.on{border-color:var(--mist-line);background:var(--mist);box-shadow:inset 0 0 0 1px var(--mist-line)}
.opt.on span{color:var(--lilac)}
.check{margin:4px 0 0;padding-left:18px}
.check li{margin:5px 0}
.check li::marker{color:var(--ok)}
.gloss{margin:0;font-size:13.5px}
.gloss dt{font-weight:600;color:var(--lilac);margin-top:10px}
.gloss dt:first-child{margin-top:0}
.gloss dd{margin:2px 0 0;color:#d8d2e8}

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

<!-- ═════════ Assistent ═════════ -->
<section class="tab on" id="t-wiz">
  <div class="glass hero" id="hero">
    <div class="ring" id="ring">
      <button id="wizGo">
        <em id="pct" class="hide">0%</em>
        <b id="ringTitle">Verbindung prüfen</b>
        <span id="ringSub">Schritt 1 von 4</span>
      </button>
    </div>
    <div id="wizSay" class="say">Steck die vier Drähte an die VCU und tippe auf den Ring.</div>
    <div id="stage">Bereit</div>
    <div class="bar"><div id="prog"></div></div>
    <div id="hint" class="hintbox hide"></div>
  </div>

  <ol class="glass card steps" id="wiz">
    <li id="w1" class="cur">
      <div class="sh"><i>1</i><div><b>Anschließen</b><small id="w1s">ESP mit der VCU verbinden</small></div></div>
      <div class="sb">
        <svg id="wiring" viewBox="0 0 320 150" role="img" aria-label="Verdrahtung ESP32 zu VCU">
          <rect x="8" y="10" width="96" height="130" rx="12" class="box"/><text x="56" y="32" class="bt">ESP32</text>
          <rect x="216" y="10" width="96" height="130" rx="12" class="box"/><text x="264" y="32" class="bt">VCU</text>
          <g id="wires"></g>
        </svg>
        <p>Die VCU braucht Strom aus <b>einer</b> Quelle (Roller-Akku <i>oder</i> 3,3 V vom ESP, nie beides). Klappt „Normal“ nicht, nimm <b>Unter Reset</b>: Dann hält der ESP den Chip über nRST/C45 kurz an, bevor er sich verbindet.</p>
        <div class="seg" id="modeSeg2">
          <button data-mode="normal" class="on">Normal</button>
          <button data-mode="reset">Unter Reset</button>
        </div>
        <button class="btn ghost" id="wireBtn" type="button" style="margin-top:10px">Kabel testen</button>
        <p class="sub" style="margin:6px 0 0">Findet vertauschte Drähte oder fehlenden Reset. Nur ein Hinweis, kein sicherer Befund.</p>
      </div>
    </li>
    <li id="w2">
      <div class="sh"><i>2</i><div><b>Original sichern</b><small id="w2s">Backup ziehen und aufs Handy speichern</small></div></div>
      <div class="sb">
        <p>Liest die kompletten 128 KB aus dem Chip. Das allererste Backup eines Chips wird als <b>Erstbackup</b> aufbewahrt und nie überschrieben – damit kommst du immer zurück.</p>
        <div class="row wrapr">
          <a class="btn" id="bkDl" href="#" download>Aufs Handy speichern</a>
          <button class="btn ghost" id="bkSkip">Weiter ohne neues Backup</button>
        </div>
      </div>
    </li>
    <li id="w3">
      <div class="sh"><i>3</i><div><b>Firmware wählen</b><small id="w3s">Welche Datei soll drauf?</small></div></div>
      <div class="sb">
        <p>Eigene Firmware baust du auf <a href="https://x3fw.win" target="_blank" rel="noopener">x3fw.win</a> (Roller „ZT3 Pro“, Ziel „VCU“, „Firmware erstellen“) und lädst die Zip direkt hier hoch (der nisaflasher entpackt und prüft sie selbst) – <b>vorher</b>, solange das Handy Internet hat, denn im nisaflasher-WLAN gibt es keins. <b>Vollimage</b> = genau 128 KB, ersetzt alles. <b>Slot 0</b> = kleiner, lässt die Geräte-Daten am Anfang unangetastet.</p>
        <div id="fwPick" class="pick"></div>
        <button class="drop" id="upBtn2">Firmware hochladen<small>.zip von x3fw.win oder .bin</small></button>
      </div>
    </li>
    <li id="w4">
      <div class="sh"><i>4</i><div><b>Flashen</b><small id="w4s">Backup, schreiben, prüfen – automatisch</small></div></div>
      <div class="sb">
        <p>Tipp auf den Ring. Vor dem Schreiben zieht der ESP noch ein Sicherheits-Backup, danach vergleicht er jedes Byte. Nicht abstecken, solange der Ring läuft.</p>
        <ul class="check hide" id="after">
          <li>Drähte ab, VCU wieder einbauen und Stecker prüfen.</li>
          <li>Roller einschalten – startet er normal, passt alles.</li>
          <li>In der App Firmware-Version und Einstellungen prüfen.</li>
          <li>Probleme? Unten „Zurück auf Erstbackup“.</li>
        </ul>
      </div>
    </li>
  </ol>

  <div class="glass card" id="scCard">
    <div class="row between"><h2 style="margin:0">Dieser Roller</h2><span class="sub" id="scSub">erst Schritt 1 machen</span></div>
    <div class="row" style="margin-top:10px"><input type="text" id="scName" maxlength="32" placeholder="z. B. ZT3 Daniel" disabled><button class="btn" id="scSave" type="button" disabled>Speichern</button></div>
    <p class="sub" style="margin:8px 0 0">Der Name erscheint bei den Backups dieses Chips unter „Dateien“. Er steht nur hier im Gerät, nicht im Dateinamen.</p>
  </div>
  <div class="glass card">
    <div class="row between"><h2 style="margin:0">Zurück auf Erstbackup</h2><span class="sub" id="rsSub">kein Chip erkannt</span></div>
    <p class="sub" style="margin:8px 0 12px">Spielt den Stand zurück, den nisaflasher als erstes von genau diesem Chip gesichert hat.</p>
    <button class="act" id="restore" disabled>Erstbackup flashen<small id="rsFile">erst Schritt 1 machen</small></button>
  </div>
</section>

<!-- ═════════ Dateien ═════════ -->
<section class="tab" id="t-files">
  <div class="glass card">
    <div class="row between"><h2 style="margin:0">Speicher</h2><span class="sub" id="space">–</span></div>
    <div class="meter" style="margin-top:10px"><div id="meter" style="width:0"></div></div>
    <input type="file" id="up" accept=".bin,.zip" class="hide">
    <button class="drop" id="upBtn">Datei hochladen<small>.zip (x3fw.win) oder .bin · max. 128 KB</small></button>
    <div class="bar hide" id="upBar"><div id="upProg"></div></div>
  </div>
  <div class="glass card">
    <h2>Dateien <small>★ = Standard für den Knopf am Gehäuse</small></h2>
    <p class="sub" style="margin:-4px 0 8px">Die Zahl unter dem Namen ist die Prüfsumme (SHA-256, tippen für die ganze). Gleiche Zahl = gleiche Datei.</p>
    <ul class="files" id="fileList"><li class="sub">Lädt …</li></ul>
  </div>
</section>

<!-- ═════════ Profi ═════════ -->
<section class="tab" id="t-pro">
  <div class="glass card">
    <h2>Standard-Datei <small>auch per Knopf: 3 s halten</small></h2>
    <div id="defName" class="none">Keine – unter „Dateien“ mit ★ wählen</div>
    <button class="act primary" id="flashDef" style="margin-top:12px" disabled>Standard flashen<small>Backup · schreiben · prüfen</small></button>
  </div>
  <div class="glass card">
    <h2>Einzelaktionen</h2>
    <div class="seg" id="modeSeg">
      <button data-mode="normal" class="on">Normal</button>
      <button data-mode="reset">Unter Reset</button>
      <button data-mode="race">Power-Race</button>
    </div>
    <div class="grid" style="margin-top:10px">
      <button class="act" data-op="check">Verbindung prüfen<small>nur lesen</small></button>
      <button class="act" data-op="dump">Backup ziehen<small>128 KB als Datei</small></button>
      <button class="act" data-op="protectionCheck">Leseschutz prüfen<small>nur lesen</small></button>
      <button class="act" id="flashOther">Andere Datei flashen<small>aus der Dateiliste</small></button>
    </div>
    <p class="sub" style="margin:10px 0 0"><b>Power-Race:</b> verbindet in dem Moment, in dem die VCU Strom bekommt – für Chips, die SWD im Betrieb sperren.</p>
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
    <div class="sub" style="margin:8px 0 10px">SHU-kompatibel liest die Firmware, patcht sie und schreibt sie zurück – nur Werks-Firmware. Rescue entfernt einen Leseschutz, löscht dabei aber den ganzen Chip.</div>
    <div class="grid">
      <button class="act" data-op="compat">SHU-kompatibel<small>mit Sicherheitsprüfungen</small></button>
      <button class="act danger" id="rescue">Unlock / Rescue<small>löscht den ganzen Chip</small></button>
    </div>
  </details>
  <div class="glass card">
    <div class="row between" style="margin-bottom:10px">
      <h2 style="margin:0">Log-Datei</h2>
      <div class="row">
        <button class="ib" id="logReload" title="Neu laden">↻</button>
        <a class="ib" href="/api/log.txt?download=1" title="Herunterladen">↓</a>
      </div>
    </div>
    <pre class="log" id="logFile" style="height:40vh"></pre>
  </div>
</section>

<!-- ═════════ Einstellungen ═════════ -->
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
  <div class="glass card">
    <h2>ESP-Firmware aktualisieren <small id="verNow"></small></h2>
    <p class="sub">Neue nisaflasher-Version ohne Kabel einspielen. Nimm die Datei <b>nisaflasher-…-firmware.bin</b> von der Projektseite – <b>nicht</b> die …-merged.bin. Backups und Einstellungen bleiben erhalten. Nicht ausstecken, bis das Gerät neu gestartet ist.</p>
    <input type="file" id="otaFile" accept=".bin" class="hide">
    <button class="act" id="otaBtn" style="margin-top:10px">Update-Datei wählen<small>…-firmware.bin für dein Board</small></button>
    <div class="bar hide" id="otaBar"><div id="otaProg"></div></div>
  </div>
  <div class="glass card">
    <h2>Kurz erklärt</h2>
    <dl class="gloss">
      <dt>VCU</dt><dd>Das Steuergerät im Roller, das Tempo, Modi und Licht regelt. Darauf läuft die Firmware, die du flashst.</dd>
      <dt>SWD</dt><dd>Die Debug-Schnittstelle des Chips: SWCLK (Takt), SWDIO (Daten), GND. Darüber liest und schreibt der ESP.</dd>
      <dt>nRST / C45</dt><dd>Reset-Leitung. Damit kann der ESP den Chip anhalten, bevor seine Firmware SWD abschaltet.</dd>
      <dt>Vollimage / Slot 0</dt><dd>Vollimage = die ganzen 128 KB. Slot 0 = nur der Programmteil ab 0x1000, Geräte-Daten davor bleiben.</dd>
      <dt>Erstbackup</dt><dd>Das erste Backup eines Chips. Wird nie überschrieben – dein Rückweg.</dd>
      <dt>Prüfsumme (SHA-256)</dt><dd>Ein Fingerabdruck der Datei. Sind zwei Zahlen gleich, sind die Dateien Byte für Byte gleich.</dd>
      <dt>Rescue</dt><dd>Entfernt einen Leseschutz durch komplettes Löschen. Danach muss ein Vollimage drauf.</dd>
    </dl>
  </div>
  <button class="act primary" id="saveCfg">Speichern und neu starten</button>
</section>
</div>

<nav id="nav" class="glass">
  <button data-tab="t-wiz" class="on">Assistent</button>
  <button data-tab="t-files">Dateien</button>
  <button data-tab="t-pro">Profi</button>
  <button data-tab="t-set">Einstellungen</button>
</nav>
<div class="toast" id="toast" role="status"></div>
<script>
let lastDone=0;
let mode="normal",busy=false,files=[],def="",uid="",cfg={};
const W={connected:false,backup:"",file:"",pending:"",flashed:false,skip:false};
const $=s=>document.querySelector(s),live=$("#live"),hero=$("#hero"),ring=$("#ring");
const short=p=>(p||"").replace(/^\/fw\//,"");
const kb=n=>(n/1024).toFixed(n<10240?1:0)+" KB";
const isBackup=n=>/^(erst)?backup_/i.test(short(n));
const firstName=()=>uid?"/fw/erstbackup_"+uid+".bin":"";
function toast(m,k){const t=$("#toast");t.textContent=m;t.className="toast show "+(k||"");clearTimeout(t._t);t._t=setTimeout(()=>t.className="toast",3800);}
function addLog(l){if(live.textContent==="Noch nichts passiert.")live.textContent="";live.textContent+=l+"\n";live.scrollTop=live.scrollHeight;}
function post(url,body){return fetch(url,{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(body)}).then(r=>r.json());}
function setRing(p){ring.style.setProperty("--p",p);$("#pct").textContent=Math.round(p)+"%";$("#prog").style.width=p+"%";}
function hintFor(t){t=(t||"").toLowerCase();
  if(/no ack|verbindung fehlgeschlagen|idcode|parity|swd/.test(t))return"Keine Antwort vom Chip. Prüfe GND und die Drähte SWCLK/SWDIO, ob die VCU Strom hat (nur eine Quelle) – und versuch „Unter Reset“ mit angeschlossenem nRST/C45. Der Knopf „Kabel testen“ findet vertauschte Drähte.";
  if(/leseschutz aktiv|einziges byte|lesegeschützt|read-protected/.test(t))return"Der Chip ist lesegeschützt. Lesen geht nicht – nur Rescue (Profi → Spezial) hilft, das löscht aber alles. Danach ein Vollimage flashen.";
  if(/speicher voll|nicht genug speicher/.test(t))return"Der Speicher auf dem ESP ist voll. Unter „Dateien“ alte Backups aufs Handy speichern und löschen.";
  if(/prüfung fehlgeschlagen|schreiben fehlgeschlagen|löschen fehlgeschlagen/.test(t))return"Beim Schreiben ging etwas schief. Nicht abstecken! Verbindung prüfen und nochmal flashen – oder „Zurück auf Erstbackup“. Dein Backup ist gespeichert.";
  if(/dateigröße|vollimage muss|slot-0|passt nicht/.test(t))return"Die Datei passt nicht: Vollimage muss genau 128 KB haben, Slot 0 ist kleiner.";
  if(/arbeitsspeicher/.test(t))return"Dem ESP fehlt Arbeitsspeicher. Einmal neu starten (EN-Taste).";
  if(/128 kb|at32f415/.test(t))return"Erkannt wurde kein AT32F415 mit 128 KB (ZT3/G3/F3-VCU). Richtige Platine und richtige Pads?";
  return"Mehr Details stehen im Tab „Profi“ im Log.";}
function showHint(t){const h=$("#hint");if(!t){h.classList.add("hide");return;}h.textContent=t;h.classList.remove("hide");}

function setBusy(b){busy=b;document.querySelectorAll("button.act,.btn").forEach(x=>{if(x.id!=="abort")x.disabled=b;});
  hero.classList.toggle("busy",b);if(b){hero.classList.remove("ok","bad");showHint("");}
  $("#pct").classList.toggle("hide",!b);$("#ringTitle").classList.toggle("hide",b);
  $("#abort").classList.toggle("hide",!b);$("#sdot").className="dot "+(b?"busy":"");$("#sstate").textContent=b?"läuft":"bereit";
  if(!b){renderWiz();showDefault();}}
function setResult(r){if(busy)return;$("#sdot").className="dot "+(r===1?"ok":r===0?"bad":"");$("#sstate").textContent=r===1?"OK":r===0?"Fehler":"bereit";
  hero.classList.toggle("ok",r===1);hero.classList.toggle("bad",r===0);if(r===1||r===0)setRing(100);}
function setMode(m){mode=m;document.querySelectorAll("#modeSeg button,#modeSeg2 button").forEach(x=>x.classList.toggle("on",x.dataset.mode===m));}

// ── Tabs
function openTab(t){document.querySelectorAll("#nav button").forEach(x=>x.classList.toggle("on",x.dataset.tab===t));
  document.querySelectorAll(".tab").forEach(x=>x.classList.toggle("on",x.id===t));window.scrollTo(0,0);
  if(t==="t-files")loadFiles();if(t==="t-pro")loadLog();}
$("#nav").addEventListener("click",e=>{const b=e.target.closest("button");if(b)openTab(b.dataset.tab);});
["#modeSeg","#modeSeg2"].forEach(id=>$(id).addEventListener("click",e=>{const b=e.target.closest("button");if(b)setMode(b.dataset.mode);}));

// ── Assistent
function wizStep(){if(!W.connected)return 1;if(!W.backup&&!W.skip)return 2;if(!W.file||!files.some(f=>f.name===W.file))return 3;return 4;}
function renderWiz(){
  const st=wizStep(),haveFirst=uid&&files.some(f=>f.name===firstName());
  const key=st+"|"+W.flashed;
  if(!busy&&W.lastKey!==undefined&&W.lastKey!==key&&!W.flashed){hero.classList.remove("ok","bad");setRing(0);$("#stage").textContent="Bereit";}
  W.lastKey=key;
  for(let i=1;i<=4;i++){const li=$("#w"+i);li.classList.toggle("done",i<st||(i===4&&W.flashed));li.classList.toggle("cur",i===st&&!(i===4&&W.flashed));}
  $("#w1s").textContent=W.connected?"Verbunden"+(uid?" · Chip "+uid:""):"ESP mit der VCU verbinden";
  $("#w2s").textContent=W.backup?"Gesichert: "+short(W.backup)+(W.sha?" · SHA "+W.sha.slice(0,8):""):(W.skip?"Übersprungen – Erstbackup vorhanden":"Backup ziehen und aufs Handy speichern");
  $("#w3s").textContent=W.file?short(W.file)+" · "+kindOf(W.file):"Welche Datei soll drauf?";
  $("#w4s").textContent=W.flashed?"Geflasht und geprüft ✓":"Backup, schreiben, prüfen – automatisch";
  const dl=$("#bkDl"),bk=W.backup||(haveFirst?firstName():"");
  dl.classList.toggle("hide",!bk);if(bk){dl.href="/api/file?name="+encodeURIComponent(short(bk));dl.setAttribute("download",short(bk));dl.textContent=short(bk).startsWith("erst")?"Erstbackup aufs Handy speichern":"Backup aufs Handy speichern";}
  $("#bkSkip").classList.toggle("hide",!(haveFirst&&!W.backup&&!W.skip));
  $("#after").classList.toggle("hide",!W.flashed);
  const T={1:["Verbindung prüfen","Schritt 1 von 4","Steck die Drähte an die VCU (siehe Skizze) und tippe auf den Ring."],
    2:["Backup ziehen","Schritt 2 von 4","Verbunden. Jetzt das Original sichern – dauert ein paar Sekunden."],
    3:["Firmware wählen","unten auswählen","Gesichert. Wähle unten die Firmware, die drauf soll, oder lade sie hoch."],
    4:["Flashen",short(W.file),"Alles bereit. Tippe auf den Ring zum Flashen."]};
  let [t,sub,say]=T[st];
  if(W.flashed){t="Fertig";sub="nochmal flashen?";say="Geflasht und Byte für Byte geprüft. Jetzt die Checkliste unten abarbeiten.";}
  if(!busy){$("#ringTitle").textContent=t;$("#ringSub").textContent=sub;$("#wizGo").disabled=st===3&&!W.flashed;}
  $("#wizSay").textContent=say;
  // restore card
  const rb=$("#restore");rb.disabled=busy||!haveFirst;
  $("#rsSub").textContent=uid?"Chip "+uid:"kein Chip erkannt";
  $("#rsFile").textContent=haveFirst?short(firstName()):(uid?"noch kein Erstbackup für diesen Chip":"erst Schritt 1 machen");
  renderPick();drawWiring();}
function kindOf(n){const f=files.find(x=>x.name===n);if(!f)return"";return f.size===131072?"Vollimage":(f.size<=126976?"Slot 0":"ungültig");}
function renderPick(){const box=$("#fwPick"),list=files.filter(f=>!isBackup(f.name)&&f.size>0&&f.size<=131072);
  box.innerHTML="";if(!list.length){box.innerHTML='<div class="sub">Noch keine Firmware auf dem ESP. Lade unten eine hoch.</div>';return;}
  list.forEach(f=>{const b=document.createElement("button");b.className="opt"+(W.file===f.name?" on":"");b.type="button";
    const n=document.createElement("span");n.textContent=short(f.name);const s=document.createElement("small");s.textContent=kb(f.size)+" · "+kindOf(f.name)+(f.name===def?" · Standard":"");
    b.append(n,s);b.onclick=()=>{W.file=f.name;W.flashed=false;renderWiz();};box.appendChild(b);});}
function drawWiring(){const rows=[["SWCLK","GPIO "+(cfg.pinClk??18)],["SWDIO","GPIO "+(cfg.pinDio??19)],["nRST/C45","GPIO "+(cfg.pinRst??21)],["GND","GND"]];
  $("#wires").innerHTML=rows.map((r,i)=>{const y=58+i*22;return`<text x="96" y="${y+4}" class="pl" text-anchor="end">${r[1]}</text><circle cx="104" cy="${y}" r="3.5" class="pd"/>`+
    `<path d="M108 ${y} C160 ${y} 160 ${y} 212 ${y}" class="wr${r[0]==="GND"?" g":""}"/><circle cx="216" cy="${y}" r="3.5" class="pd"/><text x="224" y="${y+4}" class="pl">${r[0]}</text>`;}).join("");}
$("#wizGo").addEventListener("click",()=>{if(busy)return;
  if(W.flashed){W.flashed=false;renderWiz();return;}
  const st=wizStep();
  if(st===1)startOp("check","","wiz");
  else if(st===2)startOp("dump","","wiz");
  else if(st===4)flashFile(W.file,"wiz");});
$("#wireBtn").addEventListener("click",()=>startOp("wire","","wire"));
$("#bkSkip").addEventListener("click",()=>{W.skip=true;renderWiz();});
$("#upBtn2").addEventListener("click",()=>{upTarget="wiz";$("#up").value="";$("#up").click();});
$("#restore").addEventListener("click",()=>{const f=firstName();if(!f)return;
  if(!confirm("Erstbackup "+short(f)+" zurückspielen?\n\nVorher wird der jetzige Stand noch einmal gesichert."))return;startOp("flashFull",f,"restore");});

// ── Operations
function startOp(kind,file,src){if(busy)return;
  W.pending=src||"";live.textContent="";setRing(0);$("#stage").textContent="Startet …";setBusy(true);
  post("/api/op",{kind,mode,file:file||"",mcuModel:$("#mcuModel").value})
    .then(j=>{if(!j.ok){W.pending="";setBusy(false);$("#stage").textContent="Bereit";toast(j.why||"Abgelehnt","bad");showHint(hintFor(j.why));}})
    .catch(()=>{W.pending="";setBusy(false);toast("Gerät nicht erreichbar","bad");});}
function flashFile(path,src){const f=files.find(x=>x.name===path);if(!f){toast("Datei nicht gefunden","bad");return;}
  const kind=f.size===131072?"flashFull":"flashSlot0",what=kind==="flashFull"?"Vollimage":"Slot-0-Image";
  if(!confirm(short(path)+" ("+what+") auf die VCU schreiben?\n\nVorher wird automatisch ein Backup gespeichert."))return;
  if(src!=="wiz"&&src!=="restore")openTab("t-pro");startOp(kind,path,src);}
document.querySelectorAll("button.act[data-op]").forEach(b=>b.addEventListener("click",()=>{
  if(b.dataset.op==="compat"&&!confirm("SHU-kompatibel machen? Der Chip wird gelesen, gepatcht und neu geschrieben."))return;startOp(b.dataset.op);}));
$("#flashDef").addEventListener("click",()=>{if(def)flashFile(def);});
$("#flashOther").addEventListener("click",()=>{openTab("t-files");toast("Datei wählen und ϟ tippen");});
$("#rescue").addEventListener("click",()=>{
  const a=prompt("Unlock/Rescue LÖSCHT den kompletten Chip. Danach muss ein Vollimage geflasht werden.\n\nZum Bestätigen LÖSCHEN eintippen:");
  if(a==="LÖSCHEN")startOp("rescue");else if(a!==null)toast("Abgebrochen","bad");});
$("#abort").addEventListener("click",()=>fetch("/api/abort",{method:"POST"}));

function onEvent(e){
  if(e.type==="log")addLog(e.text);
  else if(e.type==="stage"){if(!busy)setBusy(true);$("#stage").textContent=e.text;$("#ringSub").textContent=e.text;addLog("» "+e.text);}
  else if(e.type==="progress"){if(!busy)setBusy(true);const p=e.total?Math.round(e.done*100/e.total):0;setRing(p);
    const n={read:"Lesen",erase:"Löschen",write:"Schreiben",verify:"Prüfen"}[e.phase]||e.phase||"";$("#stage").textContent=n+" · "+p+"%";$("#ringSub").textContent=n;}
  else if(e.type==="done"){lastDone=Date.now();const src=W.pending;W.pending="";
    if(e.ok){const m=(e.text.match(/\/fw\/\S+\.bin/)||[])[0];W.connected=true;
      if(/^Backup fertig/.test(e.text))W.backup=m||"";
      if((src==="wiz"||src==="restore")&&/geflasht/.test(e.text))W.flashed=true;}
    addLog((e.ok?"✓ ":"✗ ")+e.text);toast(e.text,e.ok?"ok":"bad");
    $("#stage").textContent=e.ok?"Fertig":"Fehler";showHint(e.ok?"":(src==="wire"?e.text:hintFor(e.text)));
    setBusy(false);setResult(e.ok?1:0);setTimeout(()=>refreshStatus().then(loadFiles),600);}}
function connectWS(){const ws=new WebSocket("ws://"+location.host+"/ws");
  ws.onopen=()=>{if(typeof refreshStatus==="function")refreshStatus();};
  ws.onmessage=m=>{try{onEvent(JSON.parse(m.data));}catch(_){}};ws.onclose=()=>setTimeout(connectWS,1500);}
// Sicherung: „fertig“ kommt vom Gerät kurz BEVOR es wieder frei ist. Ein Status-Abruf genau dazwischen meldet „busy“ –
// ohne diese Abfrage bliebe die Seite dann dauerhaft auf „läuft“ und der Ring reagierte nicht mehr.
setInterval(()=>{if(busy)refreshStatus();},1500);

function showDefault(){const d=$("#defName");d.textContent=def?short(def):"Keine – unter „Dateien“ mit ★ wählen";d.classList.toggle("none",!def);
  if(!busy)$("#flashDef").disabled=!def;}
function refreshStatus(){return fetch("/api/status").then(r=>r.json()).then(j=>{
    $("#tinfo").textContent=j.target||"kein Ziel";def=j.default||"";if(j.uid!==undefined)uid=j.uid||"";
    if(j.version)$("#verNow").textContent="läuft: v"+j.version;if(j.sha)W.sha=j.sha;
    scState(j.scooterName||"");
    if(j.busy&&!busy&&Date.now()-lastDone>2500)setBusy(true);if(!j.busy&&busy)setBusy(false);
    setResult(j.lastResult);showDefault();renderWiz();}).catch(()=>{});}

// ── Rollername
let scNames={};
function scState(name){const has=!!uid;$("#scName").disabled=!has;$("#scSave").disabled=!has;
  $("#scSub").textContent=has?"Chip "+uid:"erst Schritt 1 machen";
  if(has&&document.activeElement!==$("#scName"))$("#scName").value=name||scNames[uid]||"";}
$("#scSave").addEventListener("click",()=>{if(!uid)return;
  post("/api/scooter",{uid,name:$("#scName").value}).then(j=>{if(j.ok){toast($("#scName").value.trim()?"Name gespeichert":"Name entfernt","ok");loadFiles();}else toast(j.why||"Nicht gespeichert","bad");});});
const uidOf=n=>{const m=/_([0-9a-f]{12})\.bin$/.exec(short(n));return m?m[1]:"";};

// ── Prüfsumme + Firmware-Erkennung je Datei (auf Abruf, nacheinander)
let INFO={},infoRun=false;
function infoKey(f){return f.name+"|"+f.size;}
function decorate(){
  const by={};files.forEach(f=>{const i=INFO[infoKey(f)];if(i&&i.sha)(by[i.sha]=by[i.sha]||[]).push(short(f.name));});
  document.querySelectorAll(".fmeta").forEach(el=>{const f=files.find(x=>x.name===el.dataset.n);if(!f)return;
    const i=INFO[infoKey(f)];if(!i){el.textContent="Prüfsumme …";return;}
    let t="SHA "+i.sha.slice(0,8);if(i.ident)t+=" · "+i.ident.slice(0,60);
    const same=(by[i.sha]||[]).filter(n=>n!==short(f.name));if(same.length)t+=" · gleich wie "+same[0]+(same.length>1?" +"+(same.length-1):"");
    el.textContent=t;el.title=i.sha;el.onclick=()=>toast(i.sha);});}
function loadInfos(){if(infoRun)return;infoRun=true;
  const next=()=>{const f=files.find(x=>!INFO[infoKey(x)]);if(!f){infoRun=false;decorate();return;}
    fetch("/api/fileinfo?name="+encodeURIComponent(short(f.name))).then(r=>r.json()).then(j=>{
      if(j.busy){infoRun=false;setTimeout(loadInfos,3000);return;}
      INFO[infoKey(f)]=j;decorate();next();}).catch(()=>{infoRun=false;});};
  next();}

// ZIP3-BEGIN — x3fw/kasai zip import: unzip, MD5, NinebotTEA decrypt, sanity checks (port of x3utils unpackV3)
const Z3={
  key:[0xFE,0x80,0x1C,0xB2,0xD1,0xEF,0x41,0xA6,0xA4,0x17,0x31,0xF5,0xA0,0x68,0x24,0xF0],
  models:{xxU2:"zt3",xxG3:"g3",xGT3:"gt3",xxF3:"f3"},
  md5(d){
    const n=d.length,pl=((n+8)>>6)+1,w=new Uint32Array(pl*16);
    for(let i=0;i<n;i++)w[i>>2]|=d[i]<<((i&3)*8);
    w[n>>2]|=0x80<<((n&3)*8);w[pl*16-2]=(n*8)>>>0;w[pl*16-1]=Math.floor(n/536870912)>>>0;
    let a0=0x67452301|0,b0=0xefcdab89|0,c0=0x98badcfe|0,d0=0x10325476|0;
    const S=[7,12,17,22,5,9,14,20,4,11,16,23,6,10,15,21],K=[];
    for(let i=0;i<64;i++)K[i]=Math.floor(Math.abs(Math.sin(i+1))*4294967296)|0;
    for(let o=0;o<pl*16;o+=16){
      let A=a0,B=b0,C=c0,D=d0;
      for(let i=0;i<64;i++){
        let F,g;
        if(i<16){F=(B&C)|(~B&D);g=i;}else if(i<32){F=(D&B)|(~D&C);g=(5*i+1)%16;}
        else if(i<48){F=B^C^D;g=(3*i+5)%16;}else{F=C^(B|~D);g=(7*i)%16;}
        F=(F+A+K[i]+w[o+g])|0;A=D;D=C;C=B;
        const s=S[(i>>4)*4+(i&3)];B=(B+((F<<s)|(F>>>(32-s))))|0;
      }
      a0=(a0+A)|0;b0=(b0+B)|0;c0=(c0+C)|0;d0=(d0+D)|0;
    }
    let h="";for(const v of [a0,b0,c0,d0])for(let i=0;i<4;i++)h+=((v>>>(i*8))&255).toString(16).padStart(2,"0");
    return h;
  },
  async inflate(u8){
    const ds=new DecompressionStream("deflate-raw"),wr=ds.writable.getWriter();
    wr.write(u8);wr.close();
    return new Uint8Array(await new Response(ds.readable).arrayBuffer());
  },
  async unzip(buf){
    const u=new Uint8Array(buf),dv=new DataView(buf);let e=-1;
    for(let i=u.length-22;i>=Math.max(0,u.length-65557);i--)if(dv.getUint32(i,true)===0x06054b50){e=i;break;}
    if(e<0)throw new Error("Das ist keine gültige Zip-Datei.");
    const cnt=dv.getUint16(e+10,true);let p=dv.getUint32(e+16,true);const files={};
    for(let i=0;i<cnt;i++){
      if(p+46>u.length||dv.getUint32(p,true)!==0x02014b50)throw new Error("Zip beschädigt.");
      const flag=dv.getUint16(p+8,true),meth=dv.getUint16(p+10,true),csz=dv.getUint32(p+20,true),usz=dv.getUint32(p+24,true),
        nl=dv.getUint16(p+28,true),xl=dv.getUint16(p+30,true),cl=dv.getUint16(p+32,true),lo=dv.getUint32(p+42,true);
      const name=new TextDecoder().decode(u.subarray(p+46,p+46+nl));p+=46+nl+xl+cl;
      if(name.endsWith("/"))continue;
      if(flag&1)throw new Error("Die Zip ist passwortgeschützt.");
      if(usz>1000000||csz>1000000)throw new Error("Zip enthält zu große Dateien.");
      if(lo+30>u.length||dv.getUint32(lo,true)!==0x04034b50)throw new Error("Zip beschädigt.");
      const ds=lo+30+dv.getUint16(lo+26,true)+dv.getUint16(lo+28,true);
      if(ds+csz>u.length)throw new Error("Zip beschädigt.");
      const raw=u.subarray(ds,ds+csz);let data;
      if(meth===0)data=raw;else if(meth===8)data=await this.inflate(raw);else throw new Error("Zip-Kompression wird nicht unterstützt.");
      if(data.length!==usz)throw new Error("Zip beschädigt (Größe passt nicht).");
      files[name.split("/").pop()]=data;
    }
    return files;
  },
  tea(c){
    const n=c.length;if(!n||n%8)throw new Error("Verschlüsselte Datei hat eine ungültige Länge.");
    const dv=new DataView(c.buffer,c.byteOffset,n),out=new Uint8Array(n),ov=new DataView(out.buffer);
    let kb=this.key.slice(),lo=0,hi=0,pr=0;
    const kw=()=>[0,4,8,12].map(i=>(kb[i]|(kb[i+1]<<8)|(kb[i+2]<<16)|(kb[i+3]<<24))>>>0);
    let k=kw();
    for(let i=0;i<n;i+=8){
      if(pr===1024){kb=kb.map((b,j)=>(b+j)&255);k=kw();pr=0;}
      const c0=dv.getUint32(i,true),c1=dv.getUint32(i+4,true);let y=c0,z=c1,s=0xC6EF3720;
      for(let r=0;r<32;r++){
        z=(z-(((y<<4)+k[2])^(y+s)^((y>>>5)+k[3])))>>>0;
        y=(y-(((z<<4)+k[0])^(z+s)^((z>>>5)+k[1])))>>>0;
        s=(s-0x9E3779B9)>>>0;
      }
      ov.setUint32(i,(y^lo)>>>0,true);ov.setUint32(i+4,(z^hi)>>>0,true);lo=c0;hi=c1;pr+=8;
    }
    const body=out.subarray(0,n-4),prov=ov.getUint32(n-4,true),bv=new DataView(out.buffer,0,n-4);
    let sum=0;for(let i=0;i<n-4;i+=4)sum=(sum+bv.getUint32(i,true))>>>0;
    sum=(((sum>>>16)|(sum<<16))>>>0);sum=(~sum)>>>0;
    if(sum!==prov)throw new Error("Entschlüsselung fehlgeschlagen (Prüfsumme falsch) – Datei beschädigt oder nicht für diese Zip-Version.");
    return body;
  },
  async open(buf){
    const f=await this.unzip(buf);
    if(!f["info.json"])throw new Error("Keine Firmware-Zip (info.json fehlt).");
    let info;try{info=JSON.parse(new TextDecoder().decode(f["info.json"]));}catch(_){throw new Error("info.json nicht lesbar.");}
    const fw=info&&info.firmware;if(!fw||typeof fw!=="object")throw new Error("info.json ohne Firmware-Angaben.");
    const type=String(fw.type||"").toUpperCase();
    if(type!=="VCU")throw new Error("Diese Zip ist für "+(type||"?")+" – der nisaflasher flasht nur die VCU.");
    const boards=(Array.isArray(fw.compatible)?fw.compatible:[]).map(x=>String(x).toLowerCase());
    const model=["zt3","g3","gt3","f3"].find(m=>boards.includes(m+"_vcu_at32"));
    if(!model)throw new Error("Diese Zip ist für keine unterstützte VCU.");
    let payload;
    if(info.schemaVersion===1){
      const enc=f["FIRM.bin.enc"];
      if(fw.encryption!=="encrypted"||!enc)throw new Error("Zip enthält keine FIRM.bin.enc.");
      const want=fw.md5&&fw.md5.enc;
      if(typeof want!=="string"||this.md5(enc)!==want.toLowerCase())throw new Error("Prüfsumme der Zip stimmt nicht – Datei beschädigt. Neu herunterladen.");
      payload=this.tea(enc);
    }else if(info.schemaVersion===2){
      const bin=f["FIRM.bin"];
      if(!bin||f["FIRM.bin.enc"])throw new Error("Zip-Aufbau nicht erkannt.");
      if(typeof fw.md5!=="string"||this.md5(bin)!==fw.md5.toLowerCase())throw new Error("Prüfsumme der Zip stimmt nicht – Datei beschädigt. Neu herunterladen.");
      payload=bin;
    }else throw new Error("Diese Zip-Version wird nicht unterstützt.");
    if(payload.length<32768||payload.length>61436)throw new Error("Firmware hat eine unplausible Größe ("+payload.length+" Bytes).");
    const ban=new TextDecoder().decode(payload.subarray(0x400,0x410)),bm=/^SCOOTER_VCU_(.{4})$/.exec(ban);
    if(!bm||this.models[bm[1]]!==model)throw new Error("Die Firmware passt nicht zur Angabe in der Zip (Banner „"+ban.replace(/[^ -~]/g,"?")+"“).");
    const dv=new DataView(payload.buffer,payload.byteOffset,payload.length),sp=dv.getUint32(0,true),rv=dv.getUint32(4,true);
    if(sp<0x20000000||sp>0x20030000||!(rv&1)||rv<0x08001000||rv>=0x08010000)throw new Error("Die entschlüsselte Firmware hat keinen gültigen Startvektor.");
    return{payload,model,type};
  }
};
// ZIP3-END

// ── Files
let upTarget="";
function loadFiles(){
  return fetch("/api/files").then(r=>r.json()).then(j=>{
    files=j.files||[];def=j.default||"";showDefault();
    fetch("/api/scooters").then(r=>r.json()).then(s=>{scNames={};(s.scooters||[]).forEach(x=>{if(x.name)scNames[x.uid]=x.name;});
      document.querySelectorAll(".fscoot").forEach(el=>{el.textContent=scNames[el.dataset.u]||"";el.style.display=scNames[el.dataset.u]?"":"none";});
      scState("");}).catch(()=>{});
    if(!W.file&&def&&!isBackup(def))W.file=def;
    const used=j.total-j.free;$("#meter").style.width=(j.total?Math.round(used*100/j.total):0)+"%";
    $("#space").textContent=kb(j.free)+" frei · Platz für ca. "+Math.floor(Math.max(0,j.free-4096)/135168)+" Backups";
    const ul=$("#fileList");ul.innerHTML="";
    if(!files.length){ul.innerHTML='<li class="sub">Noch keine Dateien. Lade eine Firmware hoch oder zieh ein Backup.</li>';renderWiz();return;}
    const rank=f=>f.name===def?0:(short(f.name).startsWith("erst")?2:(isBackup(f.name)?3:1));
    files.slice().sort((a,b)=>rank(a)-rank(b)||b.name.localeCompare(a.name)).forEach(f=>{
      const li=document.createElement("li"),kind=f.size===131072?"Vollimage":(f.size<=126976?"Slot 0":"ungültig");
      li.innerHTML='<div class="fname"></div><button class="ib star" title="Als Standard">★</button>'+
        '<button class="ib" title="Flashen">ϟ</button><a class="ib" title="Herunterladen">↓</a><button class="ib del" title="Löschen">✕</button>';
      li.classList.toggle("def",f.name===def);
      const nm=document.createElement("span");nm.textContent=short(f.name);
      const sm=document.createElement("small");sm.textContent=kb(f.size)+" · "+kind;
      const tag=t=>{const x=document.createElement("span");x.className="tag";x.textContent=t;sm.append(x);};
      if(f.name===def)tag("Standard");if(short(f.name).startsWith("erst"))tag("Erstbackup");else if(isBackup(f.name))tag("Backup");
      const sc=document.createElement("span");sc.className="tag fscoot";sc.dataset.u=uidOf(f.name);sc.style.display="none";sm.append(sc);
      const fm=document.createElement("small");fm.className="fmeta";fm.dataset.n=f.name;
      li.querySelector(".fname").append(nm,sm,fm);
      const [st,fl,del]=li.querySelectorAll("button");const dl=li.querySelector("a");
      st.classList.toggle("on",f.name===def);
      st.onclick=()=>post("/api/default",{name:f.name===def?"":f.name}).then(r=>{if(!r.ok)toast(r.why||"Fehler","bad");loadFiles();});
      fl.onclick=()=>flashFile(f.name);
      dl.href="/api/file?name="+encodeURIComponent(short(f.name));dl.setAttribute("download",short(f.name));
      del.onclick=()=>{const erst=short(f.name).startsWith("erst");
        if(!confirm(short(f.name)+" wirklich löschen?"+(erst?"\n\nACHTUNG: Das ist dein Erstbackup – dein Rückweg zum Original. Vorher aufs Handy speichern!":"")))return;
        post("/api/delete",{name:f.name}).then(r=>{if(!r.ok)toast(r.why||"Fehler","bad");if(W.file===f.name)W.file="";loadFiles();});};
      ul.appendChild(li);});
    renderWiz();decorate();loadInfos();
  }).catch(()=>{});}
$("#upBtn").addEventListener("click",()=>{upTarget="";$("#up").value="";$("#up").click();});
$("#up").addEventListener("change",async()=>{
  let f=$("#up").files[0],note="";if(!f)return;
  if(/\.zip$/i.test(f.name)){
    if(f.size>2000000){toast("Zip ist zu groß für eine Firmware","bad");return;}
    try{
      const r=await Z3.open(await f.arrayBuffer());
      const base=f.name.replace(/\.zip$/i,"").replace(/[^A-Za-z0-9._-]/g,"_").replace(/^[._-]+/,"");
      f=new File([r.payload],r.model+"_vcu_"+(base.slice(-26)||"zip")+"_slot0.bin",{type:"application/octet-stream"});
      note=r.model.toUpperCase()+" VCU · Zip geprüft und entschlüsselt";
    }catch(e){toast(e.message||"Zip konnte nicht gelesen werden","bad");return;}
  }else if(/\.enc$/i.test(f.name)||/\.enc\./i.test(f.name)){
    toast("Das ist eine verschlüsselte .enc-Datei. Lade die ganze Zip hoch – der nisaflasher entpackt sie selbst.","bad");return;
  }
  if(!/^[A-Za-z0-9._-]{1,44}\.bin$/i.test(f.name)){toast("Dateiname ungültig – bitte umbenennen (nur A–Z, 0–9, . _ -)","bad");return;}
  if(f.size>131072){toast("Datei größer als 128 KB – das ist keine VCU-Firmware","bad");return;}
  const fd=new FormData();fd.append("file",f,f.name);const x=new XMLHttpRequest();x.open("POST","/api/files");
  $("#upBar").classList.remove("hide");
  x.upload.onprogress=e=>{if(e.lengthComputable)$("#upProg").style.width=Math.round(e.loaded*100/e.total)+"%";};
  x.onload=()=>{$("#upBar").classList.add("hide");let j={};try{j=JSON.parse(x.responseText);}catch(_){}
    if(j.ok){toast("Hochgeladen: "+short(j.name)+(note?" · "+note:""),"ok");if(upTarget==="wiz"){W.file=j.name;W.flashed=false;}}else toast(j.why||"Upload fehlgeschlagen","bad");
    upTarget="";loadFiles();};
  x.onerror=()=>{$("#upBar").classList.add("hide");toast("Upload fehlgeschlagen","bad");};x.send(fd);});

// ── Log
function loadLog(){fetch("/api/log.txt").then(r=>r.text()).then(t=>{const el=$("#logFile");el.textContent=t.split("\n").slice(-400).join("\n")||"Leer.";el.scrollTop=el.scrollHeight;}).catch(()=>{});}
$("#logReload").addEventListener("click",loadLog);

// ── Settings
$("#wifiSeg").addEventListener("click",e=>{const b=e.target.closest("button");if(!b)return;const m=b.dataset.wifi;
  $("#wifiSeg").querySelectorAll("button").forEach(x=>x.classList.toggle("on",x===b));
  $("#apBox").classList.toggle("hide",m!=="ap");$("#staBox").classList.toggle("hide",m!=="sta");});
const NUM=["pinClk","pinDio","pinRst","swdUs","pinBtn","pinRgb"],TXT=["apSsid","apPass","staSsid","staPass","defMode","ledRgb"];
function loadSettings(){fetch("/api/settings").then(r=>r.json()).then(j=>{cfg=j;
  NUM.forEach(k=>$("#"+k).value=j[k]);TXT.forEach(k=>$("#"+k).value=j[k]||"");if(!j.defMode)$("#defMode").value="normal";
  const m=j.wifi||"ap";$("#wifiSeg").querySelectorAll("button").forEach(x=>x.classList.toggle("on",x.dataset.wifi===m));
  $("#apBox").classList.toggle("hide",m!=="ap");$("#staBox").classList.toggle("hide",m!=="sta");
  const sel=$("#mcuModel");sel.innerHTML='<option value="">Modell – nur bei MCU-Firmware nötig</option>';
  (j.mcuModels||[]).forEach(mo=>{const o=document.createElement("option");o.value=mo;o.textContent=mo.toUpperCase();sel.appendChild(o);});
  drawWiring();}).catch(()=>{});}
$("#saveCfg").addEventListener("click",()=>{
  const b={wifi:$("#wifiSeg .on").dataset.wifi};NUM.forEach(k=>b[k]=parseInt($("#"+k).value,10));TXT.forEach(k=>b[k]=$("#"+k).value);
  if(!confirm("Einstellungen speichern und neu starten?"))return;
  post("/api/settings",b).then(j=>{if(j&&j.ok===false)toast(j.why||"Nicht gespeichert","bad");else toast("Gespeichert – startet neu …","ok");}).catch(()=>toast("Gespeichert – startet neu …","ok"));});

// ── ESP-Firmware (OTA)
$("#otaBtn").addEventListener("click",()=>{$("#otaFile").value="";$("#otaFile").click();});
$("#otaFile").addEventListener("change",()=>{
  const f=$("#otaFile").files[0];if(!f)return;
  if(/merged/i.test(f.name)){toast("Das ist die komplette Image-Datei. Nimm …-firmware.bin","bad");return;}
  if(f.size<100000||f.size>1507328){toast("Die Größe passt nicht zu einer nisaflasher-Firmware","bad");return;}
  if(!confirm("ESP-Firmware mit "+f.name+" aktualisieren?\n\nDas Gerät startet danach neu. Nicht ausstecken, solange der Balken läuft."))return;
  const fd=new FormData();fd.append("file",f,f.name);const x=new XMLHttpRequest();x.open("POST","/api/ota");
  $("#otaBar").classList.remove("hide");$("#otaProg").style.width="0";
  x.upload.onprogress=e=>{if(e.lengthComputable)$("#otaProg").style.width=Math.round(e.loaded*100/e.total)+"%";};
  x.onload=()=>{let j={};try{j=JSON.parse(x.responseText);}catch(_){}
    if(!j.ok){$("#otaBar").classList.add("hide");toast(j.why||"Update fehlgeschlagen","bad");return;}
    toast("Update eingespielt – startet neu …","ok");
    let n=0;const t=setInterval(()=>{n++;fetch("/api/status",{cache:"no-store"}).then(r=>r.json()).then(s=>{if(n>3){clearInterval(t);location.reload();}}).catch(()=>{});if(n>40){clearInterval(t);$("#otaBar").classList.add("hide");toast("Nicht erreichbar – WLAN neu verbinden und Seite neu laden","bad");}},1000);};
  x.onerror=()=>{$("#otaBar").classList.add("hide");toast("Upload abgebrochen – Gerät prüfen, ggf. neu starten","bad");};x.send(fd);});

post("/api/time",{epoch:Math.floor(Date.now()/1000)}).catch(()=>{});
connectWS();loadSettings();refreshStatus().then(loadFiles);drawWiring();
</script>

</body>
</html>)HTML";
