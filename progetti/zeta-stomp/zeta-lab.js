/* Zeta Stomp: pedaliera virtuale (stessa logica del firmware) e laboratorio di distorsione. IV3HGA */
(function(){
const FX=["Overdrive","Distortion","Chorus","Reverb","Delay","Wah on/off","Noise Gate","EQ"];
const PS=["Clean","Crunch","Lead","Rhythm","Solo","Ambient","Metal","Custom"];
const KN=["Gain","Tone","Wet/Dry","Level","Bass","Mid","Treble","Rate","Depth","Feedback"];
const EP=[["Drive","Tone","Level"],["Drive","Tone","Level"],["Rate","Depth","Mix"],["Size","Decay","Mix"],["Time","Feedback","Mix"],["Range","Q"],["Threshold","Release"],["Low","Mid","High"]];
const TOL=3,DEAD=2;
function pedal(root){
  const $=s=>root.querySelector(s);
  let bank=0,focus=-1,last=["--",0],log=[];
  const masks=[0b1010,1,0b110,0,0b10010,0b11100,0b1000010,0],on=Array(8).fill(false);
  const dyn=Array(8).fill(true),ult=Array(8).fill(true);
  let menu="",idx=0,txt=1,gb=1,led=60,ea=0,idle=0,boot;
  const bv=PS.map(()=>KN.map(()=>64)),ev=PS.map(()=>FX.map(()=>KN.map(()=>64)));
  // valori di esempio, per vedere subito l'aggancio
  ev[0][1]=[90,70,80,64,64,64,64,64,64,64];ev[0][2]=[45,75,50,64,64,64,64,64,64,64];ev[0][3]=[40,55,30,64,64,64,64,64,64,64];ev[2][1]=[110,85,92,64,64,64,64,64,64,64];ev[2][2]=[30,60,45,64,64,64,64,64,64,64];
  const pos=[64,30,100,64,50,64,80,20,64,90],sent=pos.slice(),eng=Array(10).fill(false);
  const h=n=>n.toString(16).toUpperCase().padStart(2,"0");
  const push=(b,t)=>{log.unshift([b.map(h).join(" "),t]);log.length=Math.min(log.length,60)};
  const cc=(n,v,t)=>push([0xB0,n,v],"CC "+n+" = "+v+(t?" · "+t:""));
  const pc=n=>push([0xC0,n],"Program Change "+n+" · "+PS[n]);
  const mask=()=>{masks[bank]=on.reduce((m,o,i)=>m|(o?1<<i:0),0)};
  const active=x=>on.findIndex((o,i)=>o&&i!==x);
  const pn=(e,p)=>EP[e][p]||"-";
  function enterFocus(e){focus=e;eng.fill(false);if(e>=0)for(let p=0;p<10;p++)cc(40+e*10+p,ev[bank][e][p],FX[e]+" "+pn(e,p))}
  function enterBank(b){bank=b;eng.fill(false);
    for(let i=0;i<8;i++){on[i]=!!(masks[b]>>i&1);cc(20+i,on[i]?127:0,FX[i])}
    for(let p=0;p<10;p++)cc(p+1,bv[b][p],KN[p]);
    if(dyn[b])enterFocus(active(-1));else focus=-1}
  function press(i){
    if(i>=8){cc(0,gb,"Bank Select");pc(i-8);enterBank(i-8)}
    else{on[i]=!on[i];
      if(dyn[bank]){
        if(on[i]){if(!ult[bank])for(let j=0;j<8;j++)if(j!==i&&on[j]){on[j]=false;cc(20+j,0,FX[j])}enterFocus(i)}
        else if(focus===i)enterFocus(active(i))}
      cc(20+i,on[i]?127:0,FX[i]);mask()}
    draw()}
  const target=p=>dyn[bank]?(focus<0?null:ev[bank][focus][p]):bv[bank][p];
  function turn(p,v){v=Math.max(0,Math.min(127,Math.round(v)));
    const st=v>pos[p]?1:-1;
    while(pos[p]!==v){pos[p]+=st;const t=target(p);if(t===null)continue;
      if(!eng[p]){if(Math.abs(pos[p]-t)<=TOL)eng[p]=true;else continue}
      if(Math.abs(pos[p]-sent[p])>=DEAD){sent[p]=pos[p];
        const n=dyn[bank]?40+focus*10+p:p+1,l=dyn[bank]?pn(focus,p):KN[p];
        cc(n,pos[p],l);last=[l,pos[p]];if(dyn[bank])ev[bank][focus][p]=pos[p];else bv[bank][p]=pos[p]}}
    draw()}
  const ks=$(".zs-knobs"),sw=$(".zs-sw");
  const K=KN.map((n,p)=>{const d=document.createElement("div");d.className="zs-k";
    d.innerHTML=`<svg viewBox="0 0 64 64" role="slider" tabindex="0" aria-label="Manopola ${n}" aria-valuemin="0" aria-valuemax="127"><circle class="ring" cx="32" cy="32" r="28"/><circle class="tgt" cx="32" cy="4" r="4"/><g class="rot"><circle cx="32" cy="32" r="20" fill="#15181d"/><circle cx="32" cy="32" r="13" fill="#f4f6f8"/><path d="M32 32V17" stroke="#15181d" stroke-width="3.5" stroke-linecap="round"/></g></svg><b></b><small></small>`;
    ks.append(d);const s=d.firstChild;let y0,v0;
    s.addEventListener("pointerdown",e=>{y0=e.clientY-e.clientX;v0=pos[p];s.setPointerCapture(e.pointerId);s.focus({preventScroll:true});e.preventDefault()});
    s.addEventListener("pointermove",e=>{if(s.hasPointerCapture(e.pointerId))turn(p,v0-(e.clientY-e.clientX-y0)*.8)});
    s.addEventListener("keydown",e=>{const q={ArrowUp:2,ArrowRight:2,ArrowDown:-2,ArrowLeft:-2,PageUp:12,PageDown:-12}[e.key];if(q){turn(p,pos[p]+q);e.preventDefault()}});
    return d});
  const S=[];[8,9,10,11,12,13,14,15,0,1,2,3,4,5,6,7].forEach(i=>{const b=document.createElement("button");b.type="button";b.className="zs-f";
    b.innerHTML=`<i></i><u></u><span>${i>7?PS[i-8]:FX[i].replace(" on/off","")}</span>`;b.addEventListener("click",()=>press(i));sw.append(b);S[i]=b});
  // Encoder e menu: stesse voci e stesse regole di updateEncoderAndMenu() nel firmware.
  const MV=["Modo manopole","Priorita","Ripristina sessione","Cancella preset","Reset totale","Dim. testo","Banco Guitarix","Luminosita LED","Spegni Raspberry"];
  const lim=(v,a,b)=>Math.max(a,Math.min(b,v));
  const snap=()=>({dyn:dyn.slice(),ult:ult.slice(),m:masks.slice(),bank});
  function wake(){clearTimeout(idle);if(menu)idle=setTimeout(()=>{menu="";draw()},15000)}
  function step(n){ea+=n*18;if(menu==="list")idx=(idx+n+MV.length*9)%MV.length;else if(menu==="bank")gb=lim(gb+n,0,31);else if(menu==="led")led=lim(led+n,0,120);wake();draw()}
  function longp(){menu="";wake();draw()}
  function click(){
    if(!menu){menu="list";idx=0}
    else if(menu==="list")[
      ()=>{dyn[bank]=!dyn[bank];eng.fill(false);if(dyn[bank])enterFocus(active(-1));else focus=-1},
      ()=>{ult[bank]=!ult[bank]},
      ()=>{dyn.splice(0,8,...boot.dyn);ult.splice(0,8,...boot.ult);masks[boot.bank]=boot.m[boot.bank];enterBank(boot.bank)},
      ()=>{bv[bank].fill(64);eng.fill(false)},
      ()=>{menu="reset"},()=>{txt=3-txt},()=>{menu="bank"},()=>{menu="led"},()=>{menu="off"}][idx]();
    else{
      if(menu==="reset"){bv.forEach(a=>a.fill(64));ev.forEach(b=>b.forEach(a=>a.fill(64)));dyn.fill(true);ult.fill(true);masks.fill(0);on.fill(false);eng.fill(false);focus=-1;bank=0}
      if(menu==="off")cc(13,127,"Spegni Raspberry");
      menu="list"}
    wake();draw()}
  function menuHtml(){
    const q=(c,...l)=>l.map(x=>`<span class="${c}">${x}</span>`).join("");let b="";
    if(menu==="bank"||menu==="led")b=q("g",menu==="bank"?"Banco Guitarix: "+gb:"Luminosita LED: "+led)+q("c","Ruota = cambia","Click = conferma");
    else if(menu==="reset"||menu==="off")b=q("r",menu==="reset"?"Confermi RESET TOTALE?":"Spegnere la Raspberry Pi?","Click = conferma","Pressione lunga = annulla");
    else{const vis=txt===1?9:6,o=lim(idx-(vis>>1),0,MV.length-vis),v=["["+(dyn[bank]?"DIN":"FIS")+"]","["+(ult[bank]?"ULT":"SNG")+"]","","","","["+txt+"x]","["+gb+"]","["+led+"]",""];
      for(let i=o;i<o+vis;i++)b+=q(i===idx?"g":"",(i===idx?"&gt; ":"&nbsp; ")+MV[i]+(v[i]?" "+v[i]:""));
      if(txt===1)b+=q("c","Ruota=scorri Click=scegli","Pressione lunga=esci");else b=`<em>${idx+1}/9</em>`+b}
    return `<div class="zs-mn t${txt}"><b>MENU</b>${b}</div>`}
  const enc=$(".zs-enc svg");let ey=0,moved=false,lt=0,held=false;
  const down=()=>{held=false;clearTimeout(lt);lt=setTimeout(()=>{held=true;if(menu)longp()},800)},up=()=>{clearTimeout(lt);if(!held)click()};
  enc.addEventListener("pointerdown",e=>{ey=e.clientY-e.clientX;moved=false;enc.setPointerCapture(e.pointerId);enc.focus({preventScroll:true});down();e.preventDefault()});
  enc.addEventListener("pointermove",e=>{if(!enc.hasPointerCapture(e.pointerId))return;const n=Math.trunc((ey-(e.clientY-e.clientX))/14);if(n){moved=true;clearTimeout(lt);ey-=n*14;step(n)}});
  enc.addEventListener("pointerup",()=>{if(moved)clearTimeout(lt);else up()});enc.addEventListener("pointercancel",()=>clearTimeout(lt));
  enc.addEventListener("wheel",e=>{if(menu){step(e.deltaY>0?1:-1);e.preventDefault()}},{passive:false});
  enc.addEventListener("keydown",e=>{const n={ArrowDown:1,ArrowRight:1,ArrowUp:-1,ArrowLeft:-1}[e.key];if(n){step(n);e.preventDefault()}else if(e.key==="Enter"||e.key===" "){if(!e.repeat)click();e.preventDefault()}else if(e.key==="Escape"&&menu)longp()});
  $(".e-m").addEventListener("click",()=>step(-1));$(".e-p").addEventListener("click",()=>step(1));
  const ok=$(".e-ok");ok.addEventListener("pointerdown",down);ok.addEventListener("pointerup",up);ok.addEventListener("pointerleave",()=>clearTimeout(lt));ok.addEventListener("click",e=>{if(e.detail===0)click()});ok.addEventListener("contextmenu",e=>e.preventDefault());
  function draw(){
    const ang=v=>-135+v/127*270;
    K.forEach((d,p)=>{const t=target(p),s=d.firstChild,name=dyn[bank]?(focus<0?"":pn(focus,p)):KN[p],off=t===null||name==="-";
      d.className="zs-k"+(off?" off":eng[p]?" ok":" wait");
      s.querySelector(".rot").style.transform=`rotate(${ang(pos[p])}deg)`;
      const g=s.querySelector(".tgt");g.style.transform=`rotate(${ang(t===null?0:t)}deg)`;
      s.setAttribute("aria-valuenow",pos[p]);s.setAttribute("aria-valuetext",(name||"libera")+" "+pos[p]+(off?"":eng[p]?", agganciata":", da agganciare a "+t));
      d.children[1].textContent=name&&name!=="-"?name:"–";
      d.children[2].textContent=off?"libera":eng[p]?pos[p]:pos[p]+" → "+t});
    S.forEach((b,i)=>{const a=i>7?i-8===bank:on[i];b.classList.toggle("on",a);b.setAttribute("aria-pressed",a)});
    const l=on.map((o,i)=>o?FX[i]:0).filter(Boolean);
    $(".zs-lcd").innerHTML=menu?menuHtml():`<b>Preset: ${PS[bank]}</b><span>Banco: CUSTOM</span><span>Effetti attivi:</span>`+(l.length?l.map(x=>`<span>${x}</span>`).join(""):'<span class="r">(nessuno)</span>')+`<span class="cy">${last[0]}: ${last[1]}</span>`;
    enc.querySelector(".rot").style.transform=`rotate(${ea}deg)`;root.style.setProperty("--led",led/120);$(".zs-enc small").textContent=menu?"Tieni premuto per uscire":"Premi per il menu";
    $(".zs-own").textContent=dyn[bank]?(focus<0?"Nessun effetto acceso: le manopole non fanno niente.":"Le manopole comandano: "+FX[focus].replace(" on/off","")+"."):"Le manopole comandano i parametri fissi del preset "+PS[bank]+".";
    $(".zs-log").innerHTML=log.slice(0,8).map(x=>`<div><b>${x[0]}</b> ${x[1]}</div>`).join("")}
  boot=snap();enterBank(0);draw()}

function dist(root){
  const $=s=>root.querySelector(s),N=1024,H=12;
  function run(){
    const g=+$(".d-g").value,b=+$(".d-b").value,cs=getComputedStyle(root),c=n=>cs.getPropertyValue(n).trim();
    const f=x=>Math.tanh(g*x+b)-Math.tanh(b),y=[];let mx=0,dc=0;
    for(let i=0;i<N;i++){y[i]=f(Math.sin(2*Math.PI*i/N));dc+=y[i]/N}
    for(let i=0;i<N;i++){y[i]-=dc;mx=Math.max(mx,Math.abs(y[i]))}
    const A=[];for(let k=1;k<=H;k++){let r=0,m=0;for(let i=0;i<N;i++){const w=2*Math.PI*k*i/N;r+=y[i]*Math.cos(w);m+=y[i]*Math.sin(w)}A.push(Math.hypot(r,m)*2/N)}
    let tot=0;for(let i=0;i<N;i++)tot+=y[i]*y[i]*2/N;
    const thd=Math.sqrt(Math.max(0,tot-A[0]*A[0]))/A[0]*100;
    let s=`<path d="M20 110H500" stroke="${c('--line')}" stroke-width="1.5"/>`;
    const X=i=>20+i/N*480,Y=v=>110-v*88;let a="",d="";
    for(let i=0;i<=N;i+=8){a+=(i?"L":"M")+X(i).toFixed(1)+" "+Y(Math.sin(2*Math.PI*i/N)).toFixed(1);d+=(i?"L":"M")+X(i).toFixed(1)+" "+Y(y[i%N]/mx).toFixed(1)}
    s+=`<path d="${a}" fill="none" stroke="${c('--mute')}" stroke-width="1.5" stroke-dasharray="5 5"/>`;
    for(let k=0;k<=32;k++){const i=k*32,v=y[i%N]/mx;s+=`<path d="M${X(i)} 110V${Y(v)}" stroke="var(--zg)" stroke-width="2"/><circle cx="${X(i)}" cy="${Y(v)}" r="4" fill="var(--zg)"/>`}
    s+=`<path d="${d}" fill="none" stroke="var(--zg)" stroke-width="2" opacity=".55"/>`;$(".d-w").innerHTML=s;
    let q="";[0,-20,-40,-60].forEach(z=>{const yy=15-z*2.7;q+=`<path d="M44 ${yy}H500" stroke="${c('--line')}"/><text x="38" y="${yy+4}" text-anchor="end">${z}</text>`});
    A.forEach((v,k)=>{const db=Math.max(-60,20*Math.log10(v/A[0]+1e-9)),hh=(db+60)*2.7,x=56+k*37;q+=`<rect x="${x}" y="${177-hh}" width="22" height="${hh}" rx="3" fill="${k%2?'#e08a1e':'var(--zg)'}"/><text x="${x+11}" y="196" text-anchor="middle">${k+1}</text>`});
    $(".d-s").innerHTML=q;
    $(".d-gv").textContent=g.toFixed(1);$(".d-bv").textContent=b.toFixed(2);$(".d-t").textContent=thd.toFixed(1).replace(".",",")+" %"}
  root.querySelectorAll("input").forEach(i=>i.addEventListener("input",run));
  new MutationObserver(run).observe(document.documentElement,{attributes:true,attributeFilter:["data-theme"]});run()}
document.querySelectorAll("[data-zs=pedal]").forEach(pedal);document.querySelectorAll("[data-zs=dist]").forEach(dist);
})();
