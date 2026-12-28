#pragma once
static const char PAGE[] PROGMEM = R"HTML(<!doctype html><html lang="it"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Step Attenuator IV3HGA</title><style>
:root{--b:#f3f4f1;--c:#fff;--t:#1b211f;--m:#66706c;--l:#d5dad6;--a:#0b6b57;--w:#a83a12}
@media(prefers-color-scheme:dark){:root{--b:#131716;--c:#1c2220;--t:#e8edea;--m:#96a19c;--l:#333c38;--a:#4cc3a5;--w:#f08a5d}}
*{box-sizing:border-box}body{margin:0;background:var(--b);color:var(--t);font:16px/1.45 system-ui,sans-serif}
main{max-width:520px;margin:auto;padding:18px 16px 40px}h1{font-size:17px;margin:0;font-weight:600}
.top{display:flex;justify-content:space-between;align-items:baseline;gap:12px}.m{color:var(--m);font-size:14px}
.v{font:600 88px/1 ui-monospace,Menlo,Consolas,monospace;text-align:center;margin:26px 0 4px;font-variant-numeric:tabular-nums}.v small{font-size:28px;margin-left:8px;color:var(--m)}
.n{text-align:center;min-height:24px;color:var(--a);font-weight:600}
.s{display:grid;grid-template-columns:repeat(8,1fr);gap:5px;margin:18px 0}.s span{text-align:center;padding:7px 0;border:1px solid var(--l);border-radius:5px;font:13px ui-monospace,monospace;color:var(--m)}
.s .on{background:var(--a);border-color:var(--a);color:var(--b)}
input[type=range]{width:100%;height:36px;accent-color:var(--a)}.r{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin:8px 0}
button{font:inherit;padding:12px 6px;border:1px solid var(--l);border-radius:7px;background:var(--c);color:var(--t);cursor:pointer}button:focus-visible,input:focus-visible{outline:2px solid var(--a);outline-offset:2px}
button.p{width:100%;background:var(--a);border-color:var(--a);color:var(--b);font-weight:600;margin-top:6px}button:disabled{opacity:.45;cursor:default}
#z{border:2px solid var(--w);border-radius:8px;padding:14px;margin:14px 0}#z b{color:var(--w)}#z .r{grid-template-columns:1fr 1fr;margin-bottom:0}
#e{color:var(--w);min-height:24px;margin:8px 0}details{border-top:1px solid var(--l);margin-top:18px;padding-top:12px}summary{cursor:pointer;font-weight:600}
label{display:block;margin:12px 0 4px;font-size:14px}.f{width:100%;font:inherit;padding:10px;border:1px solid var(--l);border-radius:6px;background:var(--c);color:var(--t)}
.i{display:grid;grid-template-columns:repeat(4,1fr);gap:6px}.i label{margin:0;display:flex;gap:6px;align-items:center}[hidden]{display:none!important}
</style></head><body><main><div class="top"><h1>Step Attenuator</h1><span class="m" id="vin"></span></div>
<div class="v"><span id="cur">--</span><small>dB</small></div><div class="n" id="new"></div><div class="s" id="sec"></div>
<input type="range" min="0" max="121" value="121" id="rng" aria-label="Attenuazione in dB">
<div class="r"><button data-d="-10">-10</button><button data-d="-1">-1</button><button data-d="1">+1</button><button data-d="10">+10</button></div>
<div class="r" id="pre"></div><button class="p" id="go" disabled>Conferma</button>
<div id="z" hidden><b>Portare l'attenuatore a 0 dB?</b><div>Il segnale passa senza attenuazione.</div><div class="r"><button id="zn">Annulla</button><button id="zy">Imposta 0 dB</button></div></div>
<div id="e" role="status"></div>
<details><summary>Impostazioni</summary><form id="cfg"><label for="pu">Durata impulso (ms, 20-100)</label><input class="f" id="pu" type="number" min="20" max="100">
<label>Polarità invertita</label><div class="i" id="inv"></div><button class="p">Salva</button></form>
<form id="wf"><label for="ss">Rete WiFi (vuoto = solo access point)</label><input class="f" id="ss" maxlength="32" autocomplete="off"><label for="pw">Password</label><input class="f" id="pw" type="password" maxlength="63" autocomplete="off"><button class="p">Salva e collega</button></form></details>
<p class="m">Creato da Elia Parussini, IV3HGA</p></main><script>
const $=i=>document.getElementById(i),N=['1','2','4A','4B','10','20','40A','40B'];let cur=null,sel=null,init=false;
N.forEach((n,i)=>{let s=document.createElement('span');s.textContent=n;$('sec').append(s);let l=document.createElement('label');l.innerHTML='<input type="checkbox">'+n;$('inv').append(l)});
[0,10,20,30,40,60,80,121].forEach(v=>{let b=document.createElement('button');b.textContent=v;b.onclick=()=>pick(v);$('pre').append(b)});
function draw(){$('cur').textContent=cur===null?'--':cur;$('rng').value=sel;let d=sel!==cur;$('new').textContent=d?'Nuovo valore: '+sel+' dB':'';$('go').disabled=!d}
function pick(v){sel=Math.max(0,Math.min(121,v));$('z').hidden=true;draw()}
function show(s){let had=sel!==null&&sel!==cur;cur=s.known?s.att:null;if(!had||sel===null)sel=s.att;
[...$('sec').children].forEach((e,i)=>e.className=s.known&&(s.mask>>i&1)?'on':'');$('vin').textContent=s.vin.toFixed(1)+' V'+(s.vok?'':' - alimentazione non valida');
if(!init){init=true;$('pu').value=s.pulse;$('ss').value=s.ssid;[...$('inv').querySelectorAll('input')].forEach((e,i)=>e.checked=s.inv>>i&1)}draw()}
async function post(u,o){$('e').textContent='';try{let r=await fetch(u,{method:'POST',headers:{'X-StepAtt':'1','Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(o)});let j=await r.json();if(!r.ok)throw Error(j.error);return j}catch(x){$('e').textContent=x.message||'Nessuna risposta dalla scheda'}}
async function set(v,c){let j=await post('/api/set',{att:v,confirm:c?1:0});if(j){sel=j.att;cur=j.att;show(j)}}
$('rng').oninput=e=>pick(+e.target.value);document.querySelectorAll('[data-d]').forEach(b=>b.onclick=()=>pick((sel??121)+ +b.dataset.d));
$('go').onclick=()=>{if(sel===0){$('z').hidden=false;$('zn').focus()}else set(sel,0)};$('zn').onclick=()=>pick(cur??121);$('zy').onclick=()=>{$('z').hidden=true;set(0,1)};
$('cfg').onsubmit=async e=>{e.preventDefault();let m=0;[...$('inv').querySelectorAll('input')].forEach((x,i)=>m|=x.checked<<i);if(await post('/api/config',{pulse:$('pu').value,inv:m}))$('e').textContent='Salvato'};
$('wf').onsubmit=async e=>{e.preventDefault();if(await post('/api/wifi',{ssid:$('ss').value,pass:$('pw').value}))$('e').textContent='Salvato: la scheda cambia rete, ricollegati'};
async function poll(){try{show(await(await fetch('/api/state')).json());if($('e').textContent.startsWith('Scheda'))$('e').textContent=''}catch(x){$('e').textContent='Scheda non raggiungibile'}setTimeout(poll,1500)}poll();
</script></body></html>)HTML";
