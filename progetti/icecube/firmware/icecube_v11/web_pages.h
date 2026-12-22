#pragma once
#include <Arduino.h>

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="it">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">

<title>Macchina del Ghiaccio</title>

<style>
* { box-sizing: border-box; }

body {
  font-family: Arial, Helvetica, sans-serif;
  background: #101820;
  color: white;
  margin: 0;
  padding: 15px;
}

.container {
  max-width: 900px;
  margin: auto;
}

h1 {
  text-align: center;
  color: #5ddcff;
  margin-bottom: 5px;
}

.subtitle {
  text-align: center;
  color: #aaa;
  margin-bottom: 25px;
}

h2 {
  margin-top: 30px;
  border-bottom: 1px solid #555;
  padding-bottom: 8px;
}

.emergency {
  width: 100%;
  padding: 18px;
  margin: 0 0 20px 0;
  border: none;
  border-radius: 12px;
  background: #b00020;
  color: white;
  font-size: 22px;
  font-weight: bold;
  cursor: pointer;
}

.card {
  background: #1c2833;
  padding: 15px;
  margin: 10px 0;
  border-radius: 12px;
}

.card-top {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 10px;
  margin-bottom: 12px;
}

.nome {
  font-size: 16px;
  font-weight: bold;
}

.status {
  min-width: 90px;
  text-align: center;
  padding: 7px 10px;
  border-radius: 8px;
  font-weight: bold;
}

.status-off {
  background: #555;
}

.status-on {
  background: #00a650;
}

.relay-buttons {
  display: grid;
  grid-template-columns: 1fr 1fr;
  gap: 10px;
}

button {
  border: 0;
  border-radius: 8px;
  padding: 13px 15px;
  font-size: 16px;
  cursor: pointer;
}

.btn-on {
  background: #00a650;
  color: white;
}

.btn-off {
  background: #c62828;
  color: white;
}

.servoCard, .info {
  background: #1c2833;
  padding: 20px;
  border-radius: 12px;
}

.servoValue {
  font-size: 27px;
  color: #5ddcff;
  text-align: center;
  margin: 15px;
}

.slider {
  width: 100%;
}

.presetBox {
  margin-top: 25px;
  text-align: center;
  font-size: 18px;
}

input[type=number] {
  width: 85px;
  padding: 10px;
  margin: 5px;
  font-size: 18px;
  text-align: center;
  border-radius: 7px;
  border: none;
}

.servo-buttons {
  display: grid;
  grid-template-columns: 1fr;
  gap: 10px;
  margin-top: 18px;
}

.btn-servo {
  background: #008cff;
  color: white;
}

.btn-servo-alt {
  background: #6a1b9a;
  color: white;
}

.updateButton {
  display: block;
  width: 100%;
  margin-top: 15px;
  padding: 15px;
  background: #7b2cbf;
  color: white;
  text-decoration: none;
  text-align: center;
  border-radius: 10px;
  font-size: 18px;
}

.info {
  line-height: 1.8;
}

button:disabled, input:disabled { opacity:.45; cursor:not-allowed; }
.quickGrid {display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px;}
.quickBtn {background:#126b95;color:white;font-weight:bold;min-height:84px;line-height:1.35;}
.quickBtn small {display:block;font-weight:normal;margin-top:6px;color:#d1f3ff;}
.quickBtn.selected {outline:2px solid #5ddcff;background:#087448;}
.dispenseBtn {width:100%;margin-top:14px;padding:24px 12px;font-size:22px;font-weight:bold;
 background:#087448;color:white;touch-action:none;user-select:none;-webkit-user-select:none;-webkit-touch-callout:none;}
.dispenseBtn.held {background:#036d9b;box-shadow:inset 0 0 0 3px #8ae5ff;}
#waterBtn {background:#126b95;}
#waterBtn.held {background:#035477;}
#quickState,#dispenseStatus,#waterStatus {margin:10px 0;line-height:1.4;color:#b8d5e0;}
#quickMessage {color:#ffd18a;min-height:1.2em;line-height:1.4;}
@media(max-width:480px){.quickGrid{gap:6px}.quickBtn{font-size:14px;padding:12px 6px}}
@media (min-width: 700px) {
  .servo-buttons {
    grid-template-columns: 1fr 1fr 1fr;
  }
}
</style>
</head>

<body>
<div class="container">

<h1>🧊 Macchina del Ghiaccio</h1>
<div class="subtitle">ESP32 Control Panel</div>

<button class="emergency" onclick="stopAll()">ARRESTO TUTTO</button>

<div class="card">
  <div class="quickGrid">
    <button class="quickBtn" data-seconds="60" onclick="quickStart(60)" disabled>Ghiaccio piccolo<small>1 minuto</small></button>
    <button class="quickBtn" data-seconds="180" onclick="quickStart(180)" disabled>Ghiaccio medio<small>3 minuti</small></button>
    <button class="quickBtn" data-seconds="300" onclick="quickStart(300)" disabled>Ghiaccio grande<small>5 minuti</small></button>
  </div>
  <div id="quickState" role="status">Connessione...</div>
  <button class="dispenseBtn" id="dispenseBtn" type="button" disabled>EROGA GHIACCIO</button>
  <p id="dispenseStatus" role="status">Tieni premuto per erogare; rilascia per l’assestamento configurato.</p>
  <button class="dispenseBtn" id="waterBtn" type="button" disabled>EROGA ACQUA</button>
  <p id="waterStatus" role="status">Tieni premuto per erogare acqua.</p>
  <p id="quickMessage" role="status"></p>
</div>

<a class="updateButton" style="background:#087448;margin-bottom:18px" href="/auto">CICLO AUTOMATICO</a>
<p id="autoNotice" style="color:#ffd18a"></p>
<h2>Controllo relè</h2>
<div id="relays"></div>

<h2>Vaschetta ghiaccio</h2>

<div class="servoCard">

<div class="servoValue">
Posizione servo:
<span id="servoValue">0</span>°
</div>

<input
  type="range"
  min="0"
  max="150"
  value="0"
  id="servoSlider"
  class="slider"
  oninput="servoMove(this.value)"
>

<div class="presetBox">
Posizione impostata:
<input
  type="number"
  id="preset"
  min="0"
  max="150"
  value="90"
  onchange="setPreset()"
>
°
</div>

<div class="servo-buttons">
  <button class="btn-servo" onclick="servo120()">VAI A 120°</button>
  <button class="btn-servo" onclick="servoZero()">VAI A 0°</button>
  <button class="btn-servo" onclick="servoPresetMove()">VAI A POSIZIONE</button>
  <button class="btn-servo-alt" onclick="toggleVaschetta()">0° ↔ POSIZIONE</button>
</div>

</div>

<h2>Sistema</h2>

<div class="info">
Wi-Fi: <b>LA_TUA_RETE</b><br>
Nome locale: <a href="http://icecube.local" style="color:#5ddcff">icecube.local</a><br>
IP ESP32: <span id="ip">-</span><br>
Segnale Wi-Fi: <span id="rssi">-</span> dBm
</div>

<a class="updateButton" href="/update">⚙️ AGGIORNA FIRMWARE</a>

</div>

<script>
const relayNames = [
  "R1 - POMPA ACQUA GHIACCIO",
  "R2 - VENTOLA",
  "R3 - AUX (NON VERIFICATO)",
  "R4 - POMPA ACQUA BICCHIERE",
  "R5 - DIREZIONE VITE SCARICO",
  "R6 - VITE SCARICO GHIACCIO",
  "R7 - VALVOLA INVERSIONE TERMICA",
  "R8 - COMPRESSORE"
];

// Ordine di visualizzazione: R8 -> R1
const displayOrder = [7, 6, 5, 4, 3, 2, 1, 0];

function createRelays() {
  let html = "";

  displayOrder.forEach(i => {
    html += `
    <div class="card">
      <div class="card-top">
        <div class="nome">${relayNames[i]}</div>
        <div id="status${i}" class="status status-off">${i === 4 ? "AVANTI" : "SPENTO"}</div>
      </div>

      <div class="relay-buttons">
        <button class="btn-on" onclick="setRelay(${i},1)">${i === 4 ? "INDIETRO" : "ON"}</button>
        <button class="btn-off" onclick="setRelay(${i},0)">${i === 4 ? "AVANTI" : "OFF"}</button>
      </div>
    </div>
    `;
  });

  document.getElementById("relays").innerHTML = html;
}

function setRelay(relay, state) {
  fetch(`/relay?id=${relay}&state=${state}`)
    .then(async response => { if (!response.ok) alert(await response.text()); })
    .then(() => getStatus());
}

function updateRelayStatus(relay, state) {
  const el = document.getElementById("status" + relay);
  if (!el) return;

  if (relay === 4) {
    el.textContent = state ? "INDIETRO" : "AVANTI";
    el.className = "status " + (state ? "status-on" : "status-off");
    return;
  }

  if (state) {
    el.innerHTML = "ACCESO";
    el.className = "status status-on";
  } else {
    el.innerHTML = "SPENTO";
    el.className = "status status-off";
  }
}

const mainPhases=["Carico acqua","Congelamento","Apertura","Sghiaccio","Chiusura"];
const dispensePhases=["Pronto","Attesa motore fermo","Preparazione avanti","Erogazione","Pausa per inversione","Preparazione indietro","Ritorno erogazione","Arresto vite","Scarico: pausa iniziale","Scarico: preparazione indietro","Livellamento: indietro","Scarico: pausa inversione","Scarico: preparazione avanti","Livellamento: avanti","Scarico automatico in attesa","Erogazione: pausa inversione","Erogazione: preparazione avanti","Erogazione: assestamento avanti"];
let lastStatus=null, quickBusy=false, stopping=false;
let press=null,waterPress=null;
const holdBtn=document.getElementById("dispenseBtn");
const waterBtn=document.getElementById("waterBtn");
const msg=document.getElementById("quickMessage");
function lockQuick(){
  const data=lastStatus;
  document.querySelectorAll(".quickBtn").forEach(el=>{
    el.disabled=!data||data.automatic||quickBusy||stopping;
    el.classList.toggle("selected",!!data&&data.automatic&&Number(el.dataset.seconds)===data.freeze);
  });
  const available=data&&data.dispenseReady&&!stopping;
  holdBtn.disabled=!available||(!press&&(data.dispense!==0||data.relays[5]));
  waterBtn.disabled=!available||(!waterPress&&(data.waterActive||data.relays[3]));
}
async function postMain(path,params){
  // Nessun retry automatico: comandi macchina non ripetibili.
  const controller=new AbortController();
  const timeout=setTimeout(()=>controller.abort(),900);
  try{
    const r=await fetch(path,{method:"POST",body:new URLSearchParams(params),cache:"no-store",signal:controller.signal});
    const message=await r.text();
    if(!r.ok)throw Error(message);
    return message;
  }finally{clearTimeout(timeout);}
}
async function quickStart(seconds){
  if(quickBusy||stopping||!lastStatus||lastStatus.automatic)return;
  quickBusy=true;lockQuick();
  try{msg.textContent=await postMain("/auto/quick",{seconds,epoch:lastStatus.dispenseEpoch});}
  catch(e){msg.textContent="Avvio non confermato: "+e.message;}
  finally{quickBusy=false;getStatus();}
}
function requestDispense(p,action){
  return postMain("/dispense",{action,token:p.token,epoch:p.epoch});
}
function finishLocal(p){
  if(p.timer)clearInterval(p.timer);
  if(press===p){press=null;holdBtn.classList.remove("held");lockQuick();}
}
async function finishPress(p){
  if(p.finishing)return;
  p.finishing=true;
  try{
    await requestDispense(p,p.cancelled?"cancel":"release");
  }catch(e){msg.textContent="Rilascio non confermato; interviene il timeout erogatore.";}
  finally{finishLocal(p);getStatus();}
}
function endPress(cancelled=false){
  const p=press;
  if(!p)return;
  p.ended=true;p.cancelled=p.cancelled||cancelled;
  holdBtn.classList.remove("held");
  if(p.timer)clearInterval(p.timer);
  // Se START e' ancora in volo, invia il rilascio dopo la sua risposta.
  if(p.started)finishPress(p);
}
async function beginPress(kind,pointerId){
  if(press||holdBtn.disabled||!lastStatus||stopping)return;
  const p={token:Math.floor(Math.random()*99999999)+1,epoch:lastStatus.dispenseEpoch,
           kind,pointerId,started:false,ended:false,cancelled:false,finishing:false,inFlight:false,timer:null};
  press=p;holdBtn.classList.add("held");
  try{
    await requestDispense(p,"start");
    p.started=true;
    if(p.ended){await finishPress(p);return;}
    p.timer=setInterval(async ()=>{
      if(p.ended||p.inFlight)return;
      p.inFlight=true;
      try{await requestDispense(p,"hold");}
      catch(e){
        msg.textContent="Collegamento erogatore interrotto; arresto automatico.";
        endPress(true);
      }finally{p.inFlight=false;}
    },250);
  }catch(e){
    msg.textContent="Erogazione non confermata: "+e.message;
    // Se START e' arrivato ma si e' persa la risposta, tenta la cancellazione.
    p.cancelled=true;p.ended=true;await finishPress(p);
  }
  getStatus();
}
holdBtn.addEventListener("pointerdown",e=>{
  if(e.button!==0||!e.isPrimary||holdBtn.disabled||press)return;
  e.preventDefault();holdBtn.setPointerCapture(e.pointerId);beginPress("pointer",e.pointerId);
});
holdBtn.addEventListener("pointerup",e=>{
  if(press&&press.kind==="pointer"&&press.pointerId===e.pointerId){e.preventDefault();endPress(false);}
});
holdBtn.addEventListener("pointercancel",()=>endPress(true));
holdBtn.addEventListener("lostpointercapture",()=>{if(press&&!press.ended)endPress(true);});
holdBtn.addEventListener("contextmenu",e=>e.preventDefault());
holdBtn.addEventListener("keydown",e=>{
  if(e.key===" "||e.key==="Enter"){e.preventDefault();if(!e.repeat)beginPress("key",null);}
});
holdBtn.addEventListener("keyup",e=>{
  if(e.key===" "||e.key==="Enter"){e.preventDefault();if(press&&press.kind==="key")endPress(false);}
});
window.addEventListener("blur",()=>endPress(true));
window.addEventListener("pagehide",()=>endPress(true));
document.addEventListener("visibilitychange",()=>{if(document.hidden)endPress(true);});
function requestWater(p,action){
  return postMain("/water",{action,token:p.token,epoch:p.epoch});
}
function finishWaterLocal(p){
  if(p.timer)clearInterval(p.timer);
  if(waterPress===p){waterPress=null;waterBtn.classList.remove("held");lockQuick();}
}
async function finishWaterPress(p){
  if(p.finishing)return;
  p.finishing=true;
  try{
    await requestWater(p,p.cancelled?"cancel":"release");
  }catch(e){msg.textContent="Rilascio acqua non confermato; interviene il timeout pompa.";}
  finally{finishWaterLocal(p);getStatus();}
}
function endWaterPress(cancelled=false){
  const p=waterPress;
  if(!p)return;
  p.ended=true;p.cancelled=p.cancelled||cancelled;
  waterBtn.classList.remove("held");
  if(p.timer)clearInterval(p.timer);
  // Se START e' ancora in volo, invia il rilascio dopo la sua risposta.
  if(p.started)finishWaterPress(p);
}
async function beginWaterPress(kind,pointerId){
  if(waterPress||waterBtn.disabled||!lastStatus||stopping)return;
  const p={token:Math.floor(Math.random()*99999999)+1,epoch:lastStatus.dispenseEpoch,
           kind,pointerId,started:false,ended:false,cancelled:false,finishing:false,inFlight:false,timer:null};
  waterPress=p;waterBtn.classList.add("held");
  try{
    await requestWater(p,"start");
    p.started=true;
    if(p.ended){await finishWaterPress(p);return;}
    p.timer=setInterval(async ()=>{
      if(p.ended||p.inFlight)return;
      p.inFlight=true;
      try{await requestWater(p,"hold");}
      catch(e){
        msg.textContent="Collegamento acqua interrotto; arresto automatico.";
        endWaterPress(true);
      }finally{p.inFlight=false;}
    },250);
  }catch(e){
    msg.textContent="Erogazione acqua non confermata: "+e.message;
    // Se START e' arrivato ma si e' persa la risposta, tenta la cancellazione.
    p.cancelled=true;p.ended=true;await finishWaterPress(p);
  }
  getStatus();
}
waterBtn.addEventListener("pointerdown",e=>{
  if(e.button!==0||waterBtn.disabled||waterPress)return;
  e.preventDefault();waterBtn.setPointerCapture(e.pointerId);beginWaterPress("pointer",e.pointerId);
});
waterBtn.addEventListener("pointerup",e=>{
  if(waterPress&&waterPress.kind==="pointer"&&waterPress.pointerId===e.pointerId){e.preventDefault();endWaterPress(false);}
});
waterBtn.addEventListener("pointercancel",()=>endWaterPress(true));
waterBtn.addEventListener("lostpointercapture",()=>{if(waterPress&&!waterPress.ended)endWaterPress(true);});
waterBtn.addEventListener("contextmenu",e=>e.preventDefault());
waterBtn.addEventListener("keydown",e=>{
  if(e.key===" "||e.key==="Enter"){e.preventDefault();if(!e.repeat)beginWaterPress("key",null);}
});
waterBtn.addEventListener("keyup",e=>{
  if(e.key===" "||e.key==="Enter"){e.preventDefault();if(waterPress&&waterPress.kind==="key")endWaterPress(false);}
});
waterBtn.addEventListener("blur",()=>{if(waterPress&&waterPress.kind==="key")endWaterPress(true);});
window.addEventListener("blur",()=>endWaterPress(true));
window.addEventListener("pagehide",()=>endWaterPress(true));
document.addEventListener("visibilitychange",()=>{if(document.hidden)endWaterPress(true);});
function stopAll() {
  stopping=true;endPress(true);endWaterPress(true);clearTimeout(servoTimeout);lockQuick();
  fetch("/stopall",{cache:"no-store"})
    .then(async r=>{if(!r.ok)throw Error(await r.text());msg.textContent="Arresto confermato.";})
    .catch(e=>{msg.textContent="Arresto non confermato: "+e.message;})
    .finally(()=>{stopping=false;getStatus();});
}

let servoTimeout;

function servoMove(value) {
  document.getElementById("servoValue").innerHTML = value;

  clearTimeout(servoTimeout);

  servoTimeout = setTimeout(() => {
    fetch("/servo?angle=" + value);
  }, 100);
}

function setPreset() {
  let value = parseInt(document.getElementById("preset").value);

  if (isNaN(value)) value = 0;
  if (value < 0) value = 0;
  if (value > 150) value = 150;

  document.getElementById("preset").value = value;

  fetch("/preset?angle=" + value);
}

function servo120() {
  clearTimeout(servoTimeout);
  fetch("/servo?angle=120").then(r => r.text()).then(angle => {
    document.getElementById("servoSlider").value = angle;
    document.getElementById("servoValue").textContent = angle;
  });
}

function servoZero() {
  clearTimeout(servoTimeout);
  fetch("/servo?angle=0")
    .then(response => response.text())
    .then(angle => {
      document.getElementById("servoSlider").value = angle;
      document.getElementById("servoValue").innerHTML = angle;
    });
}

function servoPresetMove() {
  clearTimeout(servoTimeout);
  let preset = parseInt(document.getElementById("preset").value);

  if (isNaN(preset)) preset = 0;
  if (preset < 0) preset = 0;
  if (preset > 150) preset = 150;

  fetch("/preset?angle=" + preset)
    .then(() => fetch("/servo?angle=" + preset))
    .then(response => response.text())
    .then(angle => {
      document.getElementById("servoSlider").value = angle;
      document.getElementById("servoValue").innerHTML = angle;
    });
}

function toggleVaschetta() {
  clearTimeout(servoTimeout);
  let preset = parseInt(document.getElementById("preset").value);

  if (isNaN(preset)) preset = 0;
  if (preset < 0) preset = 0;
  if (preset > 150) preset = 150;

  fetch("/preset?angle=" + preset)
    .then(() => fetch("/vaschetta"))
    .then(response => response.text())
    .then(angle => {
      document.getElementById("servoSlider").value = angle;
      document.getElementById("servoValue").innerHTML = angle;
    });
}

function getStatus() {
  fetch("/status",{cache:"no-store"})
    .then(response => response.json())
    .then(data => {
      lastStatus=data;
      const phase=data.phase===-5?"Avvicinamento overshoot":data.phase===-4?"Permanenza overshoot":data.phase===-2?"Attesa compressore":data.phase===-1?"Preparazione":mainPhases[data.phase]||"Fermo";
      document.getElementById("quickState").textContent=data.automatic?
        phase+" · "+Math.floor(data.remaining/60)+":"+String(data.remaining%60).padStart(2,"0")+" · Congelamento "+Math.round(data.freeze/60*100)/100+" min":"Produzione ferma";
      document.getElementById("dispenseStatus").textContent=!data.dispenseReady?"Erogatore non disponibile":data.dispense===0?"Tieni premuto per erogare; rilascia per l’assestamento configurato.":dispensePhases[data.dispense];
      if(press&&press.epoch!==data.dispenseEpoch)endPress(true);
      if(waterPress&&waterPress.epoch!==data.dispenseEpoch)endWaterPress(true);
      document.getElementById("waterStatus").textContent=!data.dispenseReady?"Erogazione acqua non disponibile":data.waterActive?"Erogazione acqua in corso":data.relays[3]?"Pompa R4 accesa manualmente":"Tieni premuto per erogare; rilascia per fermare.";
      lockQuick();
      document.getElementById("autoNotice").textContent = data.automatic ? "Ciclo automatico in corso: comandi manuali bloccati." : "";
      document.querySelectorAll(".relay-buttons button,.servo-buttons button,#servoSlider,#preset").forEach(el => el.disabled = !!data.automatic);
      if(data.waterActive || waterPress) {
        const el=document.getElementById("status3");
        if(el)el.closest(".card").querySelectorAll("button").forEach(b=>b.disabled=true);
      }
      if(data.dispense!==0 || press) {
        [4,5].forEach(i=>{
          const el=document.getElementById("status"+i);
          if(el)el.closest(".card").querySelectorAll("button").forEach(b=>b.disabled=true);
        });
      }
      for (let i = 0; i < 8; i++) {
        updateRelayStatus(i, data.relays[i]);
      }

      document.getElementById("servoSlider").value = data.servo;
      document.getElementById("servoValue").innerHTML = data.servo;
      if (document.activeElement !== document.getElementById("preset")) document.getElementById("preset").value = data.preset;
      document.getElementById("ip").innerHTML = data.ip;
      document.getElementById("rssi").innerHTML = data.rssi;
    }).catch(()=>{
      lastStatus=null;endPress(true);endWaterPress(true);lockQuick();
      document.getElementById("waterStatus").textContent="Connessione persa: stato non verificabile";
      document.getElementById("quickState").textContent="Connessione persa: stato non verificabile";
    });
}

createRelays();
getStatus();
setInterval(getStatus, 2000);
</script>

</body>
</html>
)rawliteral";

const char update_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="it">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Aggiornamento ESP32</title>

<style>
body {
  background: #101820;
  color: white;
  font-family: Arial;
  padding: 20px;
}

.container {
  max-width: 600px;
  margin: auto;
  background: #1c2833;
  padding: 25px;
  border-radius: 15px;
}

h1 {
  color: #5ddcff;
  text-align: center;
}

.warning {
  background: #503600;
  color: #ffd166;
  padding: 15px;
  border-radius: 10px;
  margin: 20px 0;
}

input[type=file] {
  width: 100%;
  padding: 15px;
  background: #253746;
  color: white;
  border-radius: 8px;
}

input[type=submit] {
  width: 100%;
  padding: 15px;
  margin-top: 20px;
  background: #7b2cbf;
  color: white;
  border: none;
  border-radius: 10px;
  font-size: 18px;
  cursor: pointer;
}

.back {
  display: block;
  margin-top: 20px;
  text-align: center;
  color: #5ddcff;
}

#progressContainer {
  width: 100%;
  background: #333;
  border-radius: 10px;
  margin-top: 20px;
  display: none;
}

#progress {
  width: 0%;
  height: 25px;
  background: #00b050;
  border-radius: 10px;
  text-align: center;
  line-height: 25px;
}
</style>
</head>

<body>
<div class="container">

<h1>Aggiornamento Firmware</h1>

<div class="warning">
⚠️ Durante l'aggiornamento il ciclo viene arrestato e tutti i relè vengono spenti. Il servo mantiene la posizione fino al riavvio.<br><br>
Non togliere alimentazione all'ESP32 durante il caricamento.
</div>

<form id="uploadForm">
<input
 type="file"
 id="firmware"
 name="firmware"
 accept=".bin"
 required>

<input
 type="submit"
 value="AGGIORNA FIRMWARE">
</form>

<div id="progressContainer">
<div id="progress">0%</div>
</div>

<div id="message"></div>

<a class="back" href="/">← Torna alla macchina</a>

</div>

<script>
document.getElementById("uploadForm").addEventListener("submit", function(e) {
  e.preventDefault();

  const fileInput = document.getElementById("firmware");

  if (fileInput.files.length === 0) {
    alert("Seleziona un file .bin");
    return;
  }

  const formData = new FormData();
  formData.append("firmware", fileInput.files[0]);

  const xhr = new XMLHttpRequest();

  document.getElementById("progressContainer").style.display = "block";

  xhr.upload.addEventListener("progress", function(event) {
    if (event.lengthComputable) {
      const percent = Math.round(event.loaded / event.total * 100);
      const progress = document.getElementById("progress");

      progress.style.width = percent + "%";
      progress.innerHTML = percent + "%";
    }
  });

  xhr.onload = function() {
    document.getElementById("message").innerHTML = "<br>" + xhr.responseText;
  };

  xhr.open("POST", "/update", true);
  xhr.send(formData);
});
</script>

</body>
</html>
)rawliteral";
