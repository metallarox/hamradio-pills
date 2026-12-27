// generato da web/index.html: non modificare
#pragma once
#include <pgmspace.h>
static const char PAGINA[] PROGMEM = R"PSI(<!doctype html>
<html lang="it"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>PSI DMX</title>
<link rel="icon" href="data:,">
<style>
:root{--f:#0a0d10;--c:#12181d;--c2:#1a2229;--b:#2a353e;--t:#e9eff2;--m:#9fb0ba;--p:#00eadf;--ok:#46d483;--no:#ff7a6e;--av:#ffc55a}
*{box-sizing:border-box}
body{margin:0;background:var(--f);color:var(--t);font:16px/1.5 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
header{display:flex;align-items:center;gap:14px;max-width:920px;margin:0 auto;padding:18px 16px 10px}
header svg{width:38px;height:36px;flex:none}
header b{font-size:20px;display:block;line-height:1.2}
header span{color:var(--m);font-size:14px}
nav{position:sticky;top:0;z-index:2;background:var(--f);border-bottom:1px solid var(--b)}
nav div{display:flex;max-width:920px;margin:0 auto;padding:0 8px;overflow-x:auto;scrollbar-width:none}
nav button{background:none;border:0;border-bottom:3px solid transparent;color:var(--m);font:inherit;padding:12px 13px;cursor:pointer;white-space:nowrap}
nav button[aria-selected=true]{color:var(--t);border-color:var(--p)}
main{max-width:920px;margin:0 auto;padding:20px 16px 60px}
section[hidden]{display:none}
h2{font-size:18px;margin:26px 0 10px}h2:first-child{margin-top:0}
.due{display:grid;grid-template-columns:1fr 1fr;gap:14px}
.box{background:var(--c);border:1px solid var(--b);border-radius:10px;padding:16px}
.testa{display:flex;justify-content:space-between;align-items:baseline;gap:10px;margin-bottom:10px}
.testa b{font-size:17px}
.st{font-size:14px;font-weight:600;color:var(--m)}.st.ok{color:var(--ok)}.st.no{color:var(--no)}.st.av{color:var(--av)}
dl{display:grid;grid-template-columns:auto 1fr;gap:4px 14px;margin:0;font-size:15px}dt{color:var(--m)}dd{margin:0;text-align:right;overflow-wrap:anywhere;font-variant-numeric:tabular-nums}
canvas{width:100%;height:auto;display:block;border-radius:6px;background:#070a0c;margin-top:12px;image-rendering:pixelated}#oled{margin:0 0 14px}
label{display:block;margin:0 0 14px;font-size:15px}label>span{display:block;margin-bottom:5px}
small{color:var(--m);font-size:13.5px;display:block;margin-top:5px}
input,select{width:100%;background:#0b1013;color:var(--t);border:1px solid #42515c;border-radius:7px;font:inherit;padding:9px 11px}
.ck{display:flex;align-items:center;gap:10px}.ck input,.ra input{width:20px;height:20px;accent-color:var(--p);flex:none;margin:0}.ck span,.ra span{margin:0}
.ra{display:flex;gap:10px;align-items:flex-start}.ra small{margin-top:1px}
button.k{background:var(--p);color:#03201e;border:0;border-radius:7px;font:inherit;font-weight:600;padding:10px 18px;cursor:pointer}
button.g{background:var(--c2);color:var(--t);border:1px solid #42515c;border-radius:7px;font:inherit;padding:9px 16px;cursor:pointer}
button.g.r{color:var(--no);border-color:#7a3a35}button:disabled{opacity:.5;cursor:default}
:focus-visible{outline:2px solid var(--p);outline-offset:2px}
.riga{display:flex;flex-wrap:wrap;gap:10px;align-items:center}
.nota{color:var(--m);font-size:15px;max-width:68ch;margin:0 0 14px}
#msg{position:fixed;left:50%;bottom:20px;transform:translateX(-50%);background:var(--t);color:#0a0d10;border-radius:8px;padding:11px 18px;max-width:92vw;box-shadow:0 6px 24px #000a}#msg.e{background:#ffd9d5}
#msg:empty{display:none}
.fad{display:grid;grid-template-columns:repeat(8,1fr);gap:10px}
.fad div{background:var(--c);border:1px solid var(--b);border-radius:8px;padding:8px 6px;text-align:center;font-variant-numeric:tabular-nums;font-size:14px}
.fad b{display:block;color:var(--m);font-weight:500}
.fad input{-webkit-appearance:slider-vertical;writing-mode:vertical-lr;direction:rtl;width:26px;height:130px;padding:0;margin:6px auto;display:block;accent-color:var(--p);background:none;border:0}
@media(max-width:640px){.due{grid-template-columns:1fr}.fad{grid-template-columns:repeat(4,1fr)}nav button{padding:12px 10px;font-size:15px}}
</style></head><body>
<header><svg viewBox="155 459 352 336" aria-hidden="true"><path fill="#00EADF" d="M195 499H246V582L305 642V499H357V642L416 582V499H467V600L399 670H357V715H388V755H274V715H305V670H263L195 600Z"/></svg>
<div><b id="nome">PSI DMX</b><span id="sotto">collegamento…</span></div></header>
<nav><div role="tablist">
<button role="tab" data-t="stato">Stato</button><button role="tab" data-t="universi">Universi</button><button role="tab" data-t="rete">Rete</button><button role="tab" data-t="prova">Prova</button><button role="tab" data-t="schermo">Schermo</button><button role="tab" data-t="sistema">Sistema</button></div></nav>
<main>
<section id="stato"><div class="due" id="uni"></div>
<h2>Nodo</h2><div class="box"><dl id="nodo"></dl></div></section>

<section id="universi" hidden><form id="fu"><div class="due">
<div class="box"><label class="ck"><input type="checkbox" name="a"><span><b>Uscita A attiva</b></span></label><label><span>Universo Art-Net</span><input name="ua" inputmode="numeric" required><small id="na"></small></label></div>
<div class="box"><label class="ck"><input type="checkbox" name="b"><span><b>Uscita B attiva</b></span></label><label><span>Universo Art-Net</span><input name="ub" inputmode="numeric" required><small id="nb"></small></label></div></div>
<p class="nota" style="margin-top:12px">In QLC+ il primo universo Art-Net è lo 0. Con lo stesso numero sulle due uscite, il nodo fa da splitter.</p>
<h2>Se il segnale si interrompe</h2><div class="box">
<label class="ra"><input type="radio" name="perdita" value="0"><span>Mantieni l'ultima scena<small>Le luci restano come sono finché torna il segnale.</small></span></label>
<label class="ra"><input type="radio" name="perdita" value="1"><span>Spegni tutto<small>Tutti i canali vanno a zero.</small></span></label>
<label style="max-width:260px"><span>Dopo quanti secondi</span><input name="attesa" inputmode="numeric" required></label></div>
<h2>Frequenza DMX</h2><div class="box"><label style="max-width:340px;margin:0"><select name="fps"><option value="40">40 al secondo, normale</option><option value="30">30 al secondo</option><option value="25">25 al secondo</option><option value="20">20 al secondo, per fari vecchi</option></select><small>Abbassala solo se qualche faro sfarfalla o perde colpi.</small></label></div>
<p><button class="k">Salva</button></p></form></section>

<section id="rete" hidden><form id="fr"><div class="box">
<label><span>Nome del nodo</span><input name="nome" maxlength="17" required><small>È il nome che compare nei programmi luci.</small></label>
<label><span>Indirizzo facile</span><input name="host" maxlength="24" required autocapitalize="off"><small id="mdns"></small></label></div>
<h2>Indirizzo IP</h2><div class="box">
<label class="ra"><input type="radio" name="dhcp" value="1"><span>Automatico (DHCP)<small>Se nessun router risponde entro 10 secondi, usa l'indirizzo qui sotto.</small></span></label>
<label class="ra"><input type="radio" name="dhcp" value="0"><span>Fisso<small>Usa sempre l'indirizzo qui sotto.</small></span></label>
<div class="due"><label><span>Indirizzo</span><input name="ip" inputmode="decimal" required></label><label><span>Maschera</span><input name="mask" inputmode="decimal" required></label></div>
<label style="margin:0"><span>Gateway</span><input name="gw" inputmode="decimal"><small>Di solito non serve: lascia 0.0.0.0.</small></label></div>
<p><button class="k">Salva e riavvia</button></p><p class="nota">Durante il riavvio le uscite DMX si fermano per qualche secondo: non farlo a spettacolo in corso.</p></form></section>

<section id="prova" hidden><p class="nota">Muovi i canali a mano per controllare cavi e indirizzi dei fari. Finché la prova è attiva, su quell'uscita i dati del programma luci sono ignorati.</p>
<div class="riga" style="margin-bottom:14px"><select id="pu" style="width:auto" aria-label="Uscita"><option value="0">Uscita A</option><option value="1">Uscita B</option></select>
<button class="k" id="pavvia">Avvia la prova</button><button class="g" id="p100">Tutti a 255</button><button class="g" id="p0">Tutti a zero</button></div>
<div class="riga" style="margin-bottom:14px"><button class="g" id="pmeno" aria-label="Canali precedenti">◀</button><label style="margin:0" class="ck"><span>Dal canale</span><input id="pc" value="1" inputmode="numeric" style="width:84px;height:auto"></label><button class="g" id="ppiu" aria-label="Canali successivi">▶</button><span class="st" id="pst"></span></div>
<div class="fad" id="fad"></div></section>

<section id="schermo" hidden><p class="nota" id="ost"></p>
<canvas id="oled" width="128" height="64" role="img" aria-label="Quello che mostra lo schermo OLED" style="max-width:512px;border:10px solid #05070a;border-radius:8px"></canvas>
<p><button class="g" id="ogira">Schermata successiva</button></p>
<form id="fo"><div class="box"><label style="max-width:340px"><span>Tipo di schermo</span><select name="oled"><option value="0">0,96 pollici (SSD1306)</option><option value="1">1,3 pollici (SH1106)</option></select><small>Se vedi una riga di puntini sul bordo, scegli l'altro.</small></label>
<label style="max-width:340px"><span>Spegnilo dopo</span><select name="riposo"><option value="1">1 minuto</option><option value="5">5 minuti</option><option value="15">15 minuti</option><option value="0">mai (si consuma prima)</option></select><small>Si riaccende col tasto o quando il segnale si interrompe.</small></label>
<label class="ck" style="margin:0"><input type="checkbox" name="ruota"><span>Capovolgi l'immagine</span></label></div><p><button class="k">Salva</button></p></form></section>

<section id="sistema" hidden><h2>Aggiornamento del firmware</h2><div class="box"><p class="nota">Versione installata: <b id="ver"></b>. Scegli il file <b>PSI_DMX_firmware.bin</b> e non togliere l'alimentazione finché il nodo non riparte.</p>
<form id="ff" class="riga"><input type="file" name="f" accept=".bin" required style="max-width:380px"><button class="k">Aggiorna</button></form></div>
<h2>Password</h2><div class="box"><p class="nota" id="pwn"></p><form id="fp"><label style="max-width:340px"><span>Nuova password</span><input name="password" type="password" maxlength="32" autocomplete="new-password"><small>Da 6 a 32 caratteri. Il nome utente è <b>admin</b>. Lasciala vuota per toglierla.</small></label><button class="k">Salva la password</button></form></div>
<h2>Riavvio</h2><div class="box"><div class="riga"><button class="g" id="riav">Riavvia il nodo</button><button class="g r" id="azz">Impostazioni iniziali…</button></div><small style="margin-top:12px">Le impostazioni iniziali si ripristinano anche tenendo premuto il tasto sulla scheda per 5 secondi.</small></div>
<p class="nota" style="margin-top:26px">PSI DMX, creato da Elia Parussini, IV3HGA</p></section>
</main><div id="msg" role="status"></div>
<script>
const $=(s,e=document)=>e.querySelector(s),$$=(s,e=document)=>[...e.querySelectorAll(s)];
let cfg=null,tab='',st=null,mt;
const msg=(t,e)=>{const m=$('#msg');m.textContent=t;m.className=e?'e':'';clearTimeout(mt);if(t)mt=setTimeout(()=>m.textContent='',e?7000:3500)};
async function manda(u,d){const r=await fetch('/api/'+u,{method:'POST',headers:{'X-PSI':'1'},body:new URLSearchParams(d||{})});if(!r.ok)throw Error(await r.text());}
const prova=(f)=>async e=>{e&&e.preventDefault();try{await f(e)}catch(x){msg(x.message||'Il nodo non risponde.',1)}};
const durata=s=>s<60?s+' s':s<3600?Math.floor(s/60)+' min':Math.floor(s/3600)+' h '+Math.floor(s%3600/60)+' min';
function righe(dl,r){dl.replaceChildren(...r.flatMap(([a,b])=>{const t=document.createElement('dt'),d=document.createElement('dd');t.textContent=a;d.textContent=b;return[t,d]}))}
$('#uni').innerHTML=['A','B'].map(l=>`<div class="box"><div class="testa"><b>Uscita ${l}</b><span class="st"></span></div><dl></dl><canvas width="512" height="256" role="img" aria-label="Livelli dei 512 canali dell'uscita ${l}"></canvas><small>I 512 canali, 32 per riga: più chiaro vuol dire più alto.</small></div>`).join('');
function disegna(c,h){const x=c.getContext('2d');x.clearRect(0,0,512,256);for(let i=0;i<512;i++){const v=parseInt(h.substr(i*2,2),16),X=i%32*16,Y=(i>>5)*16;x.fillStyle='#141c22';x.fillRect(X+1,Y+1,14,14);if(v){x.fillStyle=`rgba(0,234,223,${.12+.88*v/255})`;x.fillRect(X+1,Y+1,14,14)}}}
function mostra(){const s=st;$('#sotto').textContent=(s.link?s.ip:'cavo di rete scollegato')+(s.riserva?' (indirizzo di riserva)':'');
 $$('#uni>div').forEach((e,i)=>{const u=s.uni[i],q=$('.st',e);[q.textContent,q.className]=!u.attivo?['spenta','st']:u.prova?['prova in corso','st av']:u.segnale?['riceve','st ok']:u.visto?['segnale perso','st no']:['in attesa','st av'];
  righe($('dl',e),[['Universo',u.universo],['Comandata da',u.visto?u.da:'nessuno'],['Ultimo dato',u.visto?(u.fa?durata(u.fa)+' fa':'adesso'):'mai'],['Pacchetti',u.pacchetti.toLocaleString('it')],['Scartati',u.scartati.toLocaleString('it')]]);disegna($('canvas',e),u.canali)});
 righe($('#nodo'),[['Rete',s.link?s.velocita+' Mbit/s':'scollegata'],['Indirizzo IP',s.ip],['MAC',s.mac],['Trame DMX',s.hz.toLocaleString('it')+' al secondo'],['Acceso da',durata(s.acceso)],['Firmware',s.versione]]);$('#ver').textContent=s.versione}
let giro=0;async function aggiorna(){if(!document.hidden){try{const r=await fetch('/api/stato');if(!r.ok)throw 0;st=await r.json();giro=0;mostra()}catch(e){if(++giro>1)$('#sotto').textContent='il nodo non risponde, riprovo…'}}setTimeout(aggiorna,tab=='stato'?700:2500)}
const spiega=(i,e)=>{const n=+i.value;e.textContent=/^\d+$/.test(i.value)&&n<32768?`Net ${n>>8}, Sub-Net ${n>>4&15}, universo ${n&15}`:'Un numero da 0 a 32767'};
async function leggi(){cfg=await(await fetch('/api/config')).json();$('#nome').textContent=document.title=cfg.nome;
 const u=$('#fu').elements;u.a.checked=cfg.attivo[0];u.b.checked=cfg.attivo[1];u.ua.value=cfg.universo[0];u.ub.value=cfg.universo[1];u.perdita.value=cfg.perdita;u.attesa.value=cfg.attesa;u.fps.value=cfg.fps;spiega(u.ua,$('#na'));spiega(u.ub,$('#nb'));
 const r=$('#fr').elements;r.nome.value=cfg.nome;r.host.value=cfg.host;r.dhcp.value=cfg.dhcp?1:0;r.ip.value=cfg.ip;r.mask.value=cfg.mask;r.gw.value=cfg.gw;dillo();const o=$('#fo').elements;o.oled.value=cfg.oled;o.riposo.value=cfg.riposo;o.ruota.checked=cfg.ruota;
 $('#pwn').textContent=cfg.protetta?'La pagina è protetta da password.':'La pagina è aperta a chiunque sia sulla stessa rete.'}
const dillo=()=>$('#mdns').textContent=`Apri questa pagina anche da http://${$('#fr').elements.host.value||'psidmx'}.local`;
$('#fr').elements.host.oninput=dillo;$('#fu').elements.ua.oninput=e=>spiega(e.target,$('#na'));$('#fu').elements.ub.oninput=e=>spiega(e.target,$('#nb'));
$('#fu').onsubmit=prova(async e=>{const f=e.target.elements;await manda('universi',{a:+f.a.checked,b:+f.b.checked,ua:f.ua.value,ub:f.ub.value,perdita:f.perdita.value,attesa:f.attesa.value,fps:f.fps.value});await leggi();msg('Salvato, è già attivo.')});
$('#fr').onsubmit=prova(async e=>{const f=e.target.elements;await manda('rete',{nome:f.nome.value,host:f.host.value,dhcp:f.dhcp.value,ip:f.ip.value,mask:f.mask.value,gw:f.gw.value});msg('Salvato. Il nodo riparte'+(f.dhcp.value=='0'?', poi lo trovi su http://'+f.ip.value:'')+'.')});
$('#fp').onsubmit=prova(async e=>{const v=e.target.elements.password.value;await manda('password',{password:v});e.target.reset();msg(v?'Password salvata: il browser la chiederà ora.':'Password tolta.');await leggi()});
$('#ff').onsubmit=prova(async e=>{const b=$('button',e.target),d=new FormData(e.target);b.disabled=true;msg('Caricamento in corso…');try{const r=await fetch('/api/firmware',{method:'POST',headers:{'X-PSI':'1'},body:d});if(!r.ok)throw Error(await r.text());msg('Aggiornato. Il nodo riparte.')}finally{b.disabled=false}});
$('#riav').onclick=prova(async()=>{if(confirm('Riavviare il nodo? Le luci restano senza segnale per qualche secondo.')){await manda('riavvia');msg('Il nodo riparte.')}});
$('#azz').onclick=prova(async()=>{if(confirm('Tornare alle impostazioni iniziali? Universi, rete e password vanno persi.')){await manda('azzera');msg('Impostazioni ripristinate. Il nodo riparte.')}});
// schermo
async function schermo(){try{const s=await(await fetch('/api/schermo')).json(),c=$('#oled').getContext('2d'),d=c.createImageData(128,64);for(let i=0;i<1024;i++){const v=parseInt(s.punti.substr(i*2,2),16),x=i%128;for(let k=0;k<8;k++){const y=(i>>7)*8+k,p=(y*128+x)*4,on=v>>k&1;d.data[p]=on?210:7;d.data[p+1]=on?244:10;d.data[p+2]=on?255:12;d.data[p+3]=255}}c.putImageData(d,0,0);$('#ost').textContent=s.collegato?`Schermo collegato (${s.indirizzo})${s.acceso?'':', ora a riposo'}. Qui sotto vedi quello che mostra.`:'Nessuno schermo trovato. Qui sotto vedi quello che mostrerebbe.'}catch(e){}}
setInterval(()=>{if(tab=='schermo'&&!document.hidden)schermo()},700);
$('#ogira').onclick=prova(async()=>{await manda('pagina');setTimeout(schermo,300)});
$('#fo').onsubmit=prova(async e=>{const f=e.target.elements;await manda('schermo',{oled:f.oled.value,riposo:f.riposo.value,ruota:+f.ruota.checked});await leggi();msg('Salvato, è già attivo.')});
// prova dei canali
let val=new Uint8Array(512),attiva=false,base=0,sporco=false;const pu=$('#pu');
$('#fad').innerHTML=Array(16).fill('<div><b></b><input type="range" min="0" max="255" value="0" aria-orientation="vertical"><span></span></div>').join('');const F=$$('#fad>div');
function fader(){base=Math.max(0,Math.min(496,base));$('#pc').value=base+1;F.forEach((e,i)=>{$('b',e).textContent=base+i+1;const r=$('input',e);r.value=val[base+i];r.disabled=!attiva;r.setAttribute('aria-label','Canale '+(base+i+1));$('span',e).textContent=val[base+i]});$('#pavvia').textContent=attiva?'Ferma la prova':'Avvia la prova';$('#p100').disabled=$('#p0').disabled=!attiva;$('#pst').textContent=attiva?'prova in corso':'';$('#pst').className='st av'}
F.forEach((e,i)=>$('input',e).oninput=x=>{val[base+i]=x.target.value;$('span',e).textContent=x.target.value;sporco=true});
const esa=()=>[...val].map(v=>v.toString(16).padStart(2,'0')).join('');
const invia=()=>manda('prova',{u:pu.value,canali:esa()});
async function ferma(){if(attiva){attiva=false;fader();await manda('prova',{u:pu.value,canali:''})}}
$('#pavvia').onclick=prova(async()=>{if(attiva)return ferma();val.fill(0);if(st)for(let i=0;i<512;i++)val[i]=parseInt(st.uni[pu.value].canali.substr(i*2,2),16);attiva=true;fader();await invia()});
let vecchia='0';pu.onchange=prova(async()=>{const n=pu.value;pu.value=vecchia;await ferma();pu.value=vecchia=n});
$('#p100').onclick=()=>{val.fill(255);sporco=true;fader()};$('#p0').onclick=()=>{val.fill(0);sporco=true;fader()};
$('#pmeno').onclick=()=>{base-=16;fader()};$('#ppiu').onclick=()=>{base+=16;fader()};$('#pc').onchange=e=>{base=(parseInt(e.target.value)||1)-1;fader()};
let ult=0,occ=false;setInterval(async()=>{if(!attiva||occ||!(sporco||Date.now()-ult>3000))return;occ=true;sporco=false;ult=Date.now();try{await invia()}catch(e){}occ=false},120);
addEventListener('pagehide',()=>{if(attiva)fetch('/api/prova',{method:'POST',keepalive:true,headers:{'X-PSI':'1'},body:new URLSearchParams({u:pu.value,canali:''})})});
function vai(t){if(!$('#'+t+'[id]')||!$(`[data-t="${t}"]`))t='stato';if(tab=='prova'&&t!='prova')ferma().catch(()=>{});tab=t;$$('main>section').forEach(s=>s.hidden=s.id!=t);$$('nav button').forEach(b=>b.setAttribute('aria-selected',b.dataset.t==t));if(t=='schermo')schermo();history.replaceState(0,'','#/'+t);scrollTo(0,0)}
$$('nav button').forEach(b=>b.onclick=()=>vai(b.dataset.t));vai(location.hash.slice(2)||'stato');fader();leggi().catch(()=>msg('Il nodo non risponde.',1));aggiorna();
</script></body></html>
)PSI";
