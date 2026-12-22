#pragma once
#include <Arduino.h>

const char auto_html[] PROGMEM = R"ICEAUTO(
<!DOCTYPE html>
<html lang="it">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>IceCube · Ciclo automatico</title>
<style>
*{box-sizing:border-box}body{margin:0;padding:16px;background:#101820;color:#f2f5f8;font:16px Arial,sans-serif}
main{max-width:900px;margin:auto}a{color:#5ddcff}nav{display:flex;justify-content:space-between;align-items:center;margin-bottom:22px}
h1{color:#5ddcff;margin:0 0 8px}h2{font-size:20px;margin-top:0}p{line-height:1.45;margin:8px 0}
.panel{background:#1c2833;border-radius:12px;padding:18px;margin:14px 0}.summary{display:grid;grid-template-columns:repeat(auto-fit,minmax(170px,1fr));gap:12px}
.metric{background:#15202b;padding:12px;border-radius:8px}.metric small{display:block;color:#a8b8c5;margin-bottom:5px}.metric strong{font-size:22px;color:#5ddcff}
#phase{font-size:21px}.phase-grid{display:grid;gap:8px}.step{display:grid;grid-template-columns:1fr 100px;align-items:center;gap:8px;background:#15202b;padding:12px;border-radius:9px;border:2px solid transparent}
.step.active{border-color:#5ddcff;background:#19394a}.step b{display:block}.step small{display:block;margin-top:5px;color:#b1bfca}
input,select{width:100%;padding:10px;font:inherit;border:1px solid #536478;color:white;background:#101820;border-radius:7px}
label{display:block;color:#dbe5ed;margin:10px 0 5px}button{border:0;border-radius:9px;padding:14px;font:bold 16px Arial;cursor:pointer;color:#fff;width:100%}
button:disabled,input:disabled,select:disabled{opacity:.5;cursor:not-allowed}.start{background:#008f57}.save{background:#1477b8}.stop{background:#b00020;margin-top:10px}
.buttons{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:16px}.note{font-size:14px;color:#ffd18a}
#message{min-height:23px;margin-top:12px;color:#b8e3f7}.outputs{display:flex;flex-wrap:wrap;gap:8px;margin-top:14px}.out{padding:9px;border-radius:6px;background:#364553;font-size:14px}.out.on{background:#087448}
@media(max-width:550px){body{padding:10px}.panel{padding:13px}.buttons{grid-template-columns:1fr}.step{grid-template-columns:1fr 85px}}
</style>
</head>
<body><main>
<nav><a href="/">← Controllo manuale</a><a href="/update">Firmware</a></nav>
<h1>Ciclo automatico</h1>
<p>Produzione e scarico a ciclo continuo</p>
<button class="stop" id="stop" onclick="stopCycle()">ARRESTA CICLO / TUTTI I RELÈ</button>
<section class="panel">
  <h2>Stato macchina</h2>
  <div class="summary">
    <div class="metric"><small>Fase attuale</small><strong id="phase">Connessione…</strong></div>
    <div class="metric"><small>Tempo residuo</small><strong id="remaining">–</strong></div>
    <div class="metric"><small>Cicli conclusi</small><strong id="cycles">–</strong></div>
    <div class="metric"><small>Comandi overshoot</small><strong id="overshootCount">–</strong></div>
    <div class="metric"><small>Erogazioni concluse</small><strong id="dispenseCount">–</strong></div>
    <div class="metric"><small>Angolo comandato</small><strong id="angle">–</strong></div>
  </div>
  <div class="outputs" id="outputs"></div>
  <p id="connection" role="status"></p>
</section>
<form id="settings">
<section class="panel">
  <h2>Sequenza e tempi (secondi)</h2>
  <div class="phase-grid" id="steps"></div>
  <p class="note">I tempi iniziali sono 15 s di carico, 60 s di congelamento e 10 s di sghiaccio. Le attese di apertura e chiusura sono regolabili. Il tempo del servo è un'attesa, non una conferma di posizione.</p>
</section>
<section class="panel">
  <h2>Parametri macchina</h2>
  <div class="summary">
    <div><label for="highAngle">Angolo congelamento (°)</label><input id="highAngle" name="highAngle" type="number" min="0" max="150" step="1" required></div>
    <div><label for="lowAngle">Angolo apertura (°)</label><input id="lowAngle" name="lowAngle" type="number" min="0" max="150" step="1" required></div>
    <div><label for="overshootAngle">Angolo overshoot chiusura (°)</label><input id="overshootAngle" name="overshootAngle" type="number" min="0" max="150" step="1" required></div>
    <div><label for="overshootMs">Permanenza overshoot (ms)</label><input id="overshootMs" name="overshootMs" type="number" min="0" max="60000" step="1" required></div>
    <div><label for="minOff">Pausa minima compressore (s)</label><input id="minOff" name="minOff" type="number" min="60" max="3600" step="1" required></div>
    <div><label for="fan">Ventola R2 con compressore</label><select id="fan" name="fan"><option value="1">ON</option><option value="0">OFF</option></select></div>
  </div>
  <p class="note">Overshoot: prima del carico, ad ogni chiusura il servo raggiunge prima la posizione di congelamento, attende il tempo di chiusura, va all'angolo overshoot per la permanenza impostata (0 ms = disattivato). Infine torna alla posizione di congelamento e attende il tempo di chiusura. R7 è OFF durante la produzione e ON soltanto durante lo sghiaccio. Il compressore resta acceso. Verifica la ventilazione e i tempi con la macchina. R1 è la pompa di carico; R3 e R4 restano disattivati; R5/R6 gestiscono lo scarico.</p>
  <h2>Livellamento ghiaccio</h2>
  <div class="summary">
    <div><label for="levelReverseMs">Indietro (ms)</label><input id="levelReverseMs" name="levelReverseMs" type="number" min="0" max="60000" step="1" required></div>
    <div><label for="levelForwardMs">Avanti (ms)</label><input id="levelForwardMs" name="levelForwardMs" type="number" min="0" max="60000" step="1" required></div>
    <div><label for="levelEvery">Ogni N cicli di produzione</label><input id="levelEvery" name="levelEvery" type="number" min="0" max="1000" step="1" required></div>
  </div>
  <p class="note">0 = disabilitato. La sequenza parte durante lo sghiaccio del ciclo N, 2N, 3N… Il conteggio riparte ad ogni avvio della produzione.</p>
  <h2>Assestamento dopo erogazione</h2>
  <div class="summary">
    <div><label for="dispenseReverseMs">Indietro al rilascio (ms)</label><input id="dispenseReverseMs" name="dispenseReverseMs" type="number" min="0" max="60000" step="1" required></div>
    <div><label for="dispenseForwardMs">Avanti dopo ritorno (ms)</label><input id="dispenseForwardMs" name="dispenseForwardMs" type="number" min="0" max="60000" step="1" required></div>
    <div><label for="dispenseEvery">Ogni N erogazioni concluse</label><input id="dispenseEvery" name="dispenseEvery" type="number" min="0" max="1000" step="1" required></div>
  </div>
  <p class="note">Durante la pressione la vite va avanti come prima. Al rilascio, ogni N erogazioni concluse, esegue indietro e l'eventuale impulso avanti. 0 esclude un movimento o disabilita l'intero assestamento se impostato nella frequenza.</p>
  <label for="startPhase">Parti dalla fase</label><select id="startPhase"></select>
  <p>La ripartenza prepara gli attuatori necessari; non recupera il tempo già trascorso né verifica il livello dell'acqua.</p>
  <div class="buttons"><button type="button" class="save" id="save" onclick="saveSettings()">SALVA PARAMETRI</button><button type="button" class="start" id="start" onclick="startCycle()">SALVA E AVVIA</button></div>
  <p id="message" role="status"></p>
</section>
</form>
</main>
<script>
const names=["Carico acqua — R1","Congelamento","Apertura vaschetta","Sghiaccio — R7","Chiusura vaschetta"];
const descriptions=["Compressore ON; pompa ON, R7 OFF","Compressore ON; pompa e R7 OFF","Servo in apertura; pompa e R7 OFF","R7 ON; livellamento vite alla frequenza impostata; compressore ON","R7 OFF; servo in chiusura, poi riparte il carico"];
const $=id=>document.getElementById(id);
let loaded=false, running=false, busy=false, online=false, stopGeneration=0;
names.forEach((name,i)=>{
  const div=document.createElement("div"); div.className="step"; div.id="step"+i;
  div.innerHTML='<div><b>'+(i+1)+'. '+name+'</b><small>'+descriptions[i]+'</small></div><input aria-label="Durata fase '+(i+1)+' in secondi" name="t'+i+'" id="t'+i+'" type="number" min="1" max="86400" step="1" required>';
  $("steps").appendChild(div);
  const option=document.createElement("option");option.value=i;option.textContent=(i+1)+". "+name;$("startPhase").appendChild(option);
});
$("settings").addEventListener("submit",e=>e.preventDefault());
function lock(){
  $("settings").querySelectorAll("input,select,button").forEach(el=>el.disabled=!online||!loaded||running||busy);
}
function report(s){$("message").textContent=s;}
async function request(path,data){
  const r=await fetch(path,{method:"POST",body:data,cache:"no-store"});
  const msg=await r.text(); if(!r.ok)throw Error(msg);return msg;
}
function loadValues(d){
  d.times.forEach((t,i)=>$("t"+i).value=t);
  ["minOff","highAngle","lowAngle","overshootAngle","overshootMs","fan","levelReverseMs","levelForwardMs","levelEvery","dispenseReverseMs","dispenseForwardMs","dispenseEvery"].forEach(k=>$(k).value=d[k]);
  loaded=true;
}
function formatTime(s){return Math.floor(s/60)+":"+String(s%60).padStart(2,"0");}
async function status(){
  try{
    const r=await fetch("/auto/status",{cache:"no-store"});
    if(!r.ok)throw Error("Stato non disponibile");
    const d=await r.json(); online=true;running=d.running;
    if(!loaded)loadValues(d);
    $("phase").textContent=d.phase===-5?"Avvicinamento overshoot":d.phase===-4?"Permanenza overshoot":d.phase===-3?"Fermo":d.phase===-2?"Attesa compressore":d.phase===-1?"Preparazione ripartenza":(d.phase+1)+". "+names[d.phase];
    $("remaining").textContent=d.running?(d.phase===-4||d.phase===-5?(d.remainingMs/1000).toFixed(2)+" s":formatTime(d.remaining)):"–";
    $("overshootCount").textContent=d.overshootCount;
    $("dispenseCount").textContent=d.dispenseCount;
    $("cycles").textContent=d.cycles;
    $("angle").textContent=d.angle+"°";
    $("connection").textContent=d.running?"Automatico attivo · comandi manuali bloccati":"Macchina in modalità manuale";
    names.forEach((_,i)=>$("step"+i).classList.toggle("active",d.running&&d.phase===i));
    $("outputs").innerHTML=[["Compressore",d.compressor],["Valvola R7",d.valveState],["Pompa R1",d.pump],["Ventola",d.fanState]].map(([n,on])=>'<span class="out '+(on?'on':'')+'">'+n+': '+(on?'ON':'OFF')+'</span>').join("");
  }catch(e){online=false;$("connection").textContent="Connessione persa: stato non verificabile.";}
  lock();
}
async function saveSettings(){
  const form=$("settings");if(!form.reportValidity())return;
  const data=new URLSearchParams(new FormData(form));
  busy=true;lock();
  try{report(await request("/auto/config",data));}
  catch(e){report(e.message);}
  finally{busy=false;await status();}
}
async function startCycle(){
  const form=$("settings");if(!form.reportValidity())return;
  if(!confirm("Avviare la macchina dalla fase selezionata? Verifica livello acqua, valvola, servo e sicurezza del circuito frigorifero."))return;
  const data=new URLSearchParams(new FormData(form));const phase=$("startPhase").value;
  const generation=stopGeneration;
  busy=true;lock();
  try{await request("/auto/config",data); if(generation!==stopGeneration)return; report(await request("/auto/start",new URLSearchParams({phase}))); if(generation!==stopGeneration)await request("/auto/stop",new URLSearchParams()); else running=true;}
  catch(e){report(e.message);}
  finally{busy=false;await status();}
}
async function stopCycle(){
  ++stopGeneration;
  try{report(await request("/auto/stop",new URLSearchParams()));}
  catch(e){report("Arresto non confermato: "+e.message);}
  finally{await status();}
}
lock();status();setInterval(status,1000);
</script>
</body></html>
)ICEAUTO";
