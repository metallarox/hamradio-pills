"""Genera index.html (pagina del corso) dai dati dei capitoli. Esegui dalla radice del repo: python3 tools/build_site.py"""
import os, html, re
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CHAPTERS=[
 dict(id="db",num="Milestone",title="I decibel",
  intro="Il linguaggio comune di tutto il corso: pensare in logaritmico, dBm, dBu e dBµV, la catena di trasmissione e l'EIRP spiegato con la candela di IW3SMV.",
  mods=[
  dict(dir="decibel/01-pensare-in-logaritmico",pdf="DB_Pensare_Logaritmico_IV3HGA.pdf",img="db-1.jpg",short="Pensare in log",title="Il decibel: pensare in logaritmico",slides=9,meta="definizione e trucchi per i conti a mente",
   learn=['Perché in radio si usano i <b>decibel</b>', '10·log per le potenze, 20·log per le tensioni', 'Il trucco: <b>bastano il 3 e il 10</b>', 'Esempi da stazione, cosa si somma e cosa no, esercizi'],
   tags=['dB', 'logaritmi', 'conti a mente']),
  dict(dir="decibel/02-dbm-dbu-dbuv",pdf="DB_Unita_dBm_dBu_IV3HGA.pdf",img="db-2.jpg",short="dBm, dBu, dBµV",title="dBm, dBW, dBu, dBµV e tutti gli altri",slides=8,meta="le unità con riferimento",
   learn=['La lettera dopo il dB è il <b>riferimento</b>', '<b>dBm</b> e dBW; <b>dBµV</b>, <b>dBu</b> e dBV con le conversioni', 'dBc, <b>dBi e dBd</b>', 'Rumore in dBm/Hz e una tabella da banco'],
   tags=['dBm', 'dBu', 'dBµV', 'dBi', 'dBm/Hz']),
  dict(dir="decibel/03-catena-di-trasmissione",pdf="DB_Catena_Trasmissione_IV3HGA.pdf",img="db-3.jpg",short="Catena di trasmissione",title="La catena di trasmissione in decibel",slides=8,meta="dal TX al RX con le somme",
   learn=['Una catena è una somma: il <b>diagramma dei livelli</b>', "Perdite dei <b>cavi</b> e costo reale dell'SWR", 'Attenuazione di <b>spazio libero</b>', '<b>Bilancio del collegamento</b> ed esercizio su un ponte radio'],
   tags=['linea', 'perdite', 'FSPL', 'link budget']),
  dict(dir="decibel/04-eirp-antenne-candela",pdf="DB_EIRP_Antenne_Candela_IV3HGA.pdf",img="db-4.jpg",short="EIRP e la candela",title="EIRP e antenne: la candela di IW3SMV",slides=13,meta="trattazione discorsiva, poi i conti",
   learn=["Un'antenna non crea energia: la <b>candela di IW3SMV</b>", 'Specchio piano, specchio curvo, <b>parabola</b> con la candela nel fuoco', 'Dal paragone al <b>diagramma di irradiazione</b>; antenne vere', 'Fascio e guadagno, <b>EIRP ed ERP</b> con esempi'],
   tags=['EIRP', 'ERP', 'dBi', 'diagramma', 'parabola']),
  ]),
 dict(id="mm",num="Capitolo 1",title="Il multimetro",
  intro="Lo strumento di tutti i giorni, conosciuto davvero: sicurezza, tensione, corrente e shunt, ohm e diodi, funzioni secondarie, funzioni nascoste per esperti ed esempi pratici con i numeri.",
  mods=[
  dict(dir="multimetro/01-introduzione",pdf="MM_Introduzione_IV3HGA.pdf",img="mm-1.jpg",short="Introduzione",title="Il multimetro: introduzione",slides=10,meta="le basi · come leggerlo e sceglierlo",
   learn=['Che cosa misura, analogico e digitale', 'Boccole e selettore: dove va il puntale rosso', '<b>Cifre e conteggi</b>: 2000, 6000, 50 000', '<b>Risoluzione e precisione</b>: ±(% lettura + digit) con esempi', 'Valore medio e <b>true RMS</b>, autorange, come scegliere un multimetro'],
   tags=['conteggi', 'precisione', 'true RMS', 'boccole', 'autorange']),
  dict(dir="multimetro/02-sicurezza",pdf="MM_Sicurezza_IV3HGA.pdf",img="mm-2.jpg",short="Sicurezza",title="Il multimetro: sicurezza",slides=10,meta="non farsi male",
   learn=['Categorie <b>CAT</b> e sovratensioni transitorie', "L'errore più pericoloso: il puntale nella <b>boccola di corrente</b>", 'Fusibili HRC e il trucco per controllarli senza aprire', 'Puntali, metodo <b>live-dead-live</b>, tensioni fantasma e NCV', 'Le situazioni tipiche della stazione radio'],
   tags=['CAT', 'fusibili HRC', 'live-dead-live', 'LoZ', 'stazione radio']),
  dict(dir="multimetro/03-tensione",pdf="MM_Tensione_IV3HGA.pdf",img="mm-3.jpg",short="Tensione",title="Misurare la tensione",slides=10,meta="impedenza d'ingresso, true RMS, ripple",
   learn=['Il collegamento in parallelo e lo strumento flottante', "<b>Impedenza d'ingresso</b> ed effetto di carico, con numeri", 'Tensioni fantasma e <b>LoZ</b>', 'Valore medio contro <b>true RMS</b>: errori su quadra, triangolare, impulsi', 'Fattore di cresta, banda AC e il <b>ripple</b> letto con il multimetro'],
   tags=['10 MΩ', 'effetto di carico', 'LoZ', 'true RMS', 'ripple']),
  dict(dir="multimetro/04-corrente-e-shunt",pdf="MM_Corrente_Shunt_IV3HGA.pdf",img="mm-4.jpg",short="Corrente e shunt",title="Misurare la corrente e gli shunt",slides=11,meta="burden, shunt, corrente letta in tensione",
   learn=['Il collegamento in serie e lo <b>shunt interno</b>', '<b>Burden voltage</b>: quando la misura cambia il circuito', '<b>Leggere una corrente in modalità tensione</b> su una resistenza nota', 'Shunt esterni, cavi e piste usati come shunt, pinze amperometriche', 'Il multimetro come nanoamperometro e le correnti di sleep'],
   tags=['shunt', 'burden', 'I = V/R', 'pinze', 'nA']),
  dict(dir="multimetro/05-resistenza-continuita-diodi",pdf="MM_Resistenza_Diodi_IV3HGA.pdf",img="mm-5.jpg",short="Ohm e diodi",title="Resistenza, continuità e prova diodi",slides=11,meta="ohm, 4 fili, diodi, transistor e MOSFET",
   learn=['Come misura gli ohm, <b>REL</b> e misura a <b>4 fili</b>', 'Misure in circuito e resistenze alte', '<b>Continuità</b>: coassiali e antenne (il corto che è normale)', '<b>Prova diodi</b>: Si, Schottky, germanio, LED', 'Provare <b>transistor</b> e <b>MOSFET</b>, e altri componenti'],
   tags=['REL', '4 fili', 'continuità', 'prova diodi', 'BJT', 'MOSFET']),
  dict(dir="multimetro/06-capacita-frequenza-hfe-temperatura",pdf="MM_Capacita_Frequenza_hFE_Temperatura_IV3HGA.pdf",img="mm-6.jpg",short="Capacità, Hz, hFE, °C",title="Capacità, frequenza, hFE e temperatura",slides=9,meta="le funzioni secondarie, con usi pratici",
   learn=['Come misura la <b>capacità</b> e i suoi limiti (ESR!)', 'Trucco: la <b>lunghezza di un coassiale</b> dalla sua capacità', 'Frequenza e duty cycle: controllare un <b>CTCSS</b>', '<b>hFE</b> allo zoccolo e in condizioni reali', 'Temperatura con termocoppia e altre funzioni'],
   tags=['capacità', 'coassiale', 'CTCSS', 'hFE', 'termocoppia']),
  dict(dir="multimetro/07-funzioni-nascoste-e-trucchi",pdf="MM_Funzioni_Nascoste_Trucchi_IV3HGA.pdf",img="mm-7.jpg",short="Funzioni nascoste",title="Funzioni nascoste e trucchi da esperti",slides=11,meta="tips and tricks per esperti",
   learn=['<b>REL</b>, <b>MIN/MAX/AVG</b>, peak, hold, bargraph e logging', '<b>Resistenza interna</b> di batterie e alimentatori', '<b>Caduta di tensione sotto carico</b> su cavi e connettori', 'Controllare un <b>fusibile in circuito</b>', 'La <b>sonda RF a diodo</b> e altri trucchi da stazione'],
   tags=['MIN/MAX', 'R interna', 'caduta di tensione', 'sonda RF', 'ground loop']),
  dict(dir="multimetro/08-esempi-pratici-ed-errori",pdf="MM_Esempi_Errori_IV3HGA.pdf",img="mm-8.jpg",short="Esempi ed errori",title="Esempi pratici ed errori di misura",slides=10,meta="quanto fidarsi di una misura",
   learn=['Da dove vengono gli errori e come combinarli', 'Quattro <b>esempi numerici</b>: tensione, corrente di riposo, milliohm, AC', 'Errori subdoli: termocoppie parassite, batteria, RF', '<b>Ricerca guasti</b> in stazione: tre casi', 'Manutenzione dello strumento e prontuario finale'],
   tags=['incertezza', 'esempi', 'ricerca guasti', 'manutenzione']),
  ]),
 dict(id="osc",num="Capitolo 2",title="L'oscilloscopio",
  intro="Lo strumento da cui partire: come funziona, come usarlo senza farsi male né romperlo, le sonde, le misure classiche, gli errori da evitare e i trucchi da banco.",
  mods=[
  dict(dir="oscilloscopio/01-come-funziona",pdf="OSC_Come_Funziona_IV3HGA.pdf",img="osc-1.jpg",short="Come funziona",title="L'oscilloscopio: come funziona",slides=10,meta="le basi · analogico e digitale",
   learn=["Analogico e digitale, lo <b>schema a blocchi</b> di un DSO","<b>Banda</b> e tempo di salita: t<sub>s</sub> ≈ 0,35 / banda","<b>Campionamento</b>, aliasing e il legame tra memoria e sample rate","Il <b>trigger</b> e i modi di acquisizione (peak detect, average, persistenza)","Le specifiche che contano"],
   tags=["DSO","banda","sample rate","aliasing","trigger","memoria"]),
  dict(dir="oscilloscopio/02-sicurezza-e-protezione",pdf="OSC_Sicurezza_Protezione_IV3HGA.pdf",img="osc-2.jpg",short="Sicurezza",title="Oscilloscopio: sicurezza e protezione",slides=9,meta="non farsi male · non romperlo",
   learn=["La <b>clip di massa è collegata a terra</b>: il cortocircuito sulla rete","Perché non si toglie <b>mai</b> la terra, e cosa usare invece","Limiti degli ingressi a 1 MΩ e a 50 Ω, categorie CAT, derating delle sonde","Oscilloscopio e <b>trasmettitori</b>: tensioni su 50 Ω e attenuatori","Tensioni nascoste, condensatori carichi e regole d'oro"],
   tags=["massa a terra","sonda differenziale","CAT","50 Ω","alta tensione"]),
  dict(dir="oscilloscopio/03-sonde-e-impostazioni",pdf="OSC_Sonde_Impostazioni_IV3HGA.pdf",img="osc-3.jpg",short="Sonde e impostazioni",title="Sonde e impostazioni",slides=10,meta="la sonda giusta, impostata bene",
   learn=["La sonda passiva <b>10×</b> e la <b>compensazione</b>","Quanto la sonda <b>carica</b> il circuito: 159 Ω a 100 MHz","La <b>massa corta</b> e le oscillazioni finte del cavetto","Sonde attive, differenziali, di corrente e per alta tensione","Impostare verticale, base dei tempi e trigger con un metodo"],
   tags=["sonda 10×","compensazione","carico","molla di massa","trigger"]),
  dict(dir="oscilloscopio/04-misure-classiche",pdf="OSC_Misure_Classiche_IV3HGA.pdf",img="osc-4.jpg",short="Misure classiche",title="Le misure con l'oscilloscopio",slides=10,meta="come farle bene e quanto fidarsi",
   learn=["<b>Cursori</b> e misure automatiche: quando fidarsi","Ampiezza, frequenza, periodo e duty cycle","<b>Tempo di salita</b> e correzione per lo strumento","<b>Fase</b> tra due segnali e modalità <b>XY</b> (Lissajous)","Modulazione AM con <b>inviluppo e trapezio</b>, FFT, correnti e potenza"],
   tags=["cursori","rise time","fase","XY","trapezio AM","FFT"]),
  dict(dir="oscilloscopio/05-come-non-usarlo",pdf="OSC_Come_Non_Usarlo_IV3HGA.pdf",img="osc-5.jpg",short="Come non usarlo",title="Come NON usare l'oscilloscopio",slides=10,meta="nove errori classici e come evitarli",
   learn=["Immagini ingannevoli: <b>aliasing</b> e banda insufficiente","Fattore sonda sbagliato e sonde scompensate","<b>Masse</b> nel punto sbagliato e due masse su punti diversi","Accoppiamento <b>AC</b> dove serve DC; 1 MΩ al posto di 50 Ω","Autoset e misure automatiche alla cieca; lo strumento sbagliato"],
   tags=["errori","aliasing","masse","AC/DC","50 Ω","autoset"]),
  dict(dir="oscilloscopio/06-misure-inconsuete-e-trucchi",pdf="OSC_Misure_Inconsuete_Trucchi_IV3HGA.pdf",img="osc-6.jpg",short="Inconsuete e trucchi",title="Misure inconsuete e trucchi",slides=11,meta="tips and tricks da banco",
   learn=["Il <b>ripple</b> dei condensatori di filtro in accoppiamento AC, ESR e invecchiamento","Misure differenziali <b>A − B</b> e corrente di spunto con trigger single","<b>Prova componenti</b> in modalità XY","<b>TDR</b> con generatore, T e oscilloscopio","PTT, burst TDMA, inviluppo CW e altri trucchi (line trigger, sonda-spira)"],
   tags=["ripple","ESR","A − B","XY tester","TDR","key click"])]),
 dict(id="lcr",num="Capitolo 3",title="Misurare i componenti",
  intro="L'LCR meter: come misura impedenza, L, C, D, Q ed ESR, perché frequenza e livello contano; e il prova componenti FNIRSI LCR-P1 confrontato con un LCR meter HP.",
  mods=[
  dict(dir="misura-componenti/01-lcr-meter",pdf="LCR_1_Come_funziona_IV3HGA.pdf",img="lcr-1.jpg",short="LCR meter",title="L'LCR meter: come funziona e cosa fa",slides=23,meta="impedenza, serie/parallelo, D, Q, ESR",
   learn=['Reattanze, fasori e misura <b>vettoriale</b> V/I con demodulazione sincrona', 'Un esempio passo per passo; modello <b>serie o parallelo</b>, D, Q ed ESR', 'Autorisonanza, livello, <b>DC bias</b> e come scegliere frequenza e modello', 'Collegamenti a <b>4 terminali</b>, compensazione, esempi con i numeri ed errori comuni'],
   tags=['LCR', 'ESR', 'D/Q', 'Kelvin', 'DC bias']),
  dict(dir="misura-componenti/02-prova-componenti-vs-hp",pdf="LCR_2_Prova_componenti_vs_HP_IV3HGA.pdf",img="lcr-2.jpg",short="Prova componenti vs HP",title="Il prova componenti: FNIRSI LCR-P1 e un LCR meter HP",slides=24,meta="tre pin contro il laboratorio",
   learn=['Storia, schema a blocchi e <b>tre pin</b> con 680 Ω, 470 kΩ e un ADC', 'Resistenze, diodi, <b>hFE</b> calcolato passo per passo, MOSFET e zener', 'Condensatori, <b>ESR</b> e induttori misurati coi tempi; da dove vengono gli errori', 'L\'<b>HP 4263B</b>: come si usa, confronto componente per componente, flusso di riparazione'],
   tags=['LCR-P1', 'transistor tester', 'HP 4263B', 'ESR', 'hFE']),
  ]),
 dict(id="vna",num="Capitolo 4",title="Il VNA (analizzatore di reti vettoriale)",
  intro="Dallo strumento alle applicazioni: come funziona, come si usa e si calibra, la carta di Smith e le misure più particolari.",
  mods=[
  dict(dir="vna/01-vna-come-funziona",pdf="VNA_Come_Funziona_IV3HGA.pdf",img="vna-1.jpg",short="Come funziona un VNA",title="Come funziona un VNA",slides=15,meta="le basi · consigliato come punto di partenza",
   learn=["Cosa sono le onde incidenti e riflesse e i <b>parametri S</b>","Com'è fatto dentro: sorgente, ponte o accoppiatore, ricevitori R/A/B, LO e DSP","Perché la <b>direttività</b> limita quello che puoi misurare","Il modello d'errore a 3 e 12 termini e come la <b>calibrazione SOL</b> lo cancella","SOLT, TRL, port extension, buone pratiche e specifiche che contano"],
   tags=["parametri S","IF bandwidth","direttività","calibrazione","T/R vs 2 porte"]),
  dict(dir="vna/02-vna-misure-di-base",pdf="VNA_Misure_di_Base_IV3HGA.pdf",img="vna-2.jpg",short="Misure di base",title="Misure di base con il VNA",slides=13,meta="pratica sul banco · uso, calibrazione e misure corrette",
   learn=["Preparare cavi e connettori e <b>proteggere lo strumento</b> (statica, potenze, DC)","Impostare lo sweep: punti, IF bandwidth, potenza, media","<b>Calibrare</b> al piano giusto e <b>verificare</b> che la calibrazione sia buona","Misurare un'<b>antenna</b>, un <b>filtro</b>, un <b>cavo</b> (perdita, VF, Z0), un amplificatore e un componente","Gli errori più comuni e una checklist da usare prima di ogni misura"],
   tags=["calibrazione","verifica","antenne","filtri","cavi coassiali","amplificatori"]),
  dict(dir="vna/03-carta-di-smith",pdf="Carta_di_Smith_IV3HGA.pdf",img="vna-3.jpg",short="La carta di Smith",title="La carta di Smith",slides=13,meta="6 esempi radioamatoriali",
   learn=["Leggere impedenze, |Γ| e SWR a colpo d'occhio","Muoversi sulla carta con L e C in serie e in parallelo, e lungo le linee","Capire se un <b>dipolo</b> è troppo lungo o troppo corto","Progettare una <b>rete a L</b> e uno <b>stub</b> di adattamento","Perché un cavo con perdite \"migliora\" l'SWR, il λ/4 e cosa fa davvero l'accordatore"],
   tags=["SWR","dipolo 40 m","rete a L","stub 145 MHz","stacking","ATU"]),
  dict(dir="vna/04-quarzo-vna",pdf="Quarzo_VNA_IV3HGA.pdf",img="vna-4.jpg",short="Misurare un quarzo",title="Misurare un quarzo con il VNA",slides=10,meta="un'applicazione completa, passo per passo",
   learn=["Il modello equivalente <b>Butterworth–Van Dyke</b>: fs, fp, Rm, Lm, Cm, C0","Misura con il quarzo <b>in serie (S21)</b> e verso massa <b>(S11)</b>","Estrazione dei parametri dai punti di fase a <b>±45°</b> e calcolo del Q","Pi-network da 12,5 Ω, parassiti del fixture e frequenza con capacità di carico"],
   tags=["quarzi","modello BVD","Q a vuoto","S21 e S11","IEC 60444"]),
  dict(dir="vna/05-vna-misure-inconsuete",pdf="VNA_Misure_Inconsuete_IV3HGA.pdf",img="vna-5.jpg",short="Misure inconsuete",title="Misure inconsuete con il VNA",slides=15,meta="12 misure oltre SWR e filtri",
   learn=["<b>Ferriti</b> sconosciute, SRF/ESR dei componenti, choke in modo comune","<b>Shunt-through</b> per i milliohm e group delay di risonatori e cavità","<b>TDR</b> per trovare guasti nei cavi, εr e tan δ di un PCB, umidità dei materiali","Grid-dip moderno e NFC, accoppiamento k, isolamento tra antenne, schermatura, time-gating"],
   tags=["ferriti","TDR","choke","PCB εr","grid-dip","time-gating"])]),
 dict(id="sa",num="Capitolo 5",title="L'analizzatore di spettro",
  intro="Come funziona, come usarlo senza romperlo, le misure classiche fatte bene, carichi con prelievo, accoppiatori e ponti, e i trucchi che non trovi nei manuali.",
  mods=[
  dict(dir="analizzatore-di-spettro/01-come-funziona",pdf="SA_Come_Funziona_IV3HGA.pdf",img="sa-1.jpg",short="Come funziona",title="Come funziona l'analizzatore di spettro",slides=13,meta="le basi · supereterodina, RBW, rivelatori",
   learn=["Unità di misura: dBm, dBµV, dBc, dBm/Hz e livelli S9","L'architettura <b>supereterodina a scansione</b> e le frequenze immagine","<b>RBW</b> e VBW: risoluzione, rumore e tempo di sweep","Rivelatori, attenuatore d'ingresso e <b>livello al mixer</b> ottimale","Rumore di fondo, rumore di fase, dinamica, FFT/real-time e tracking generator"],
   tags=["supereterodina","RBW","VBW","rivelatori","DANL","dinamica"]),
  dict(dir="analizzatore-di-spettro/02-uso-corretto-e-impostazioni",pdf="SA_Uso_Corretto_IV3HGA.pdf",img="sa-2.jpg",short="Uso corretto e protezioni",title="Usare bene l'analizzatore: protezioni e impostazioni",slides=12,meta="non rompere lo strumento · impostare le misure",
   learn=["Perché gli analizzatori si rompono: <b>DC</b>, sovraccarichi, <b>spike</b>, statica","Leggere l'etichetta dell'ingresso e costruire la <b>catena di protezione</b>","Misurare un <b>trasmettitore</b> in sicurezza: budget di potenza e campionatori","Reference level, offset, RBW/VBW, tracce e marker scelti per l'obiettivo","Controllare la salute dello strumento e una checklist finale"],
   tags=["DC block","limitatore","attenuatori","reference offset","marker","checklist"]),
  dict(dir="analizzatore-di-spettro/03-misure-classiche",pdf="SA_Misure_Classiche_IV3HGA.pdf",img="sa-3.jpg",short="Misure classiche",title="Le misure classiche con l'analizzatore",slides=12,meta="9 misure spiegate passo per passo",
   learn=["Potenza e frequenza di una portante, <b>armoniche</b> e spurie di un TX","<b>Intermodulazione</b> a due toni e calcolo del TOI","Profondità <b>AM</b> dalle bande laterali e deviazione <b>FM</b> con il nullo di Bessel","Potenza di canale, OBW e ACP; <b>zero span</b> per i burst TDMA","Tracking generator per filtri e duplexer, rumore di fase in dBc/Hz"],
   tags=["armoniche","IM3 / TOI","AM","FM Bessel","zero span","rumore di fase"]),
  dict(dir="analizzatore-di-spettro/04-prelievi-accoppiatori-ponti",pdf="SA_Prelievi_Accoppiatori_Ponti_IV3HGA.pdf",img="sa-4.jpg",short="Prelievi, accoppiatori, ponti",title="Carico con prelievo, accoppiatore e ponte",slides=14,meta="misure sul trasmettitore e di adattamento",
   learn=["Il <b>carico con prelievo</b>: budget di potenza, durata e SWR del carico","Perché un prelievo capacitivo <b>sovrastima le armoniche</b> e come calibrarlo","L'<b>accoppiatore direzionale</b>: spettro in servizio, return loss sotto potenza, segnali dall'antenna","Il <b>ponte riflettometrico</b> con tracking generator: return loss, direttività e distanza delle discontinuità","Test a due toni su un TX SSB e cosa si vede: splatter, key click, ALC, autooscillazioni"],
   tags=["carico fittizio","prelievo","accoppiatore","direttività","ponte RL","two-tone"]),
  dict(dir="analizzatore-di-spettro/05-misure-inconsuete-e-trucchi",pdf="SA_Misure_Inconsuete_Trucchi_IV3HGA.pdf",img="sa-5.jpg",short="Inconsuete e trucchi",title="Misure inconsuete e trucchi",slides=13,meta="tips and tricks da banco",
   learn=["Capire se una riga è <b>vera</b>: test dell'attenuazione e altri tre controlli","Misurare vicino al rumore e la <b>cifra di rumore</b> con il metodo Y-factor","<b>Sonde near-field</b> per la caccia al QRM e misure di campo in dBµV/m","Ascoltare i segnali, <b>slope detection</b> della FM e il trucco della RBW","Più dinamica con notch e filtri, riferimento a 10 MHz e altri trucchi"],
   tags=["righe false","Y-factor","near-field","QRM","slope detection","dBµV/m"])]),
 dict(id="gen",num="Capitolo 6",title="Il generatore di segnali RF",
  intro="Il compagno dell'analizzatore: come funziona, livelli e attenuatori, modulazioni, purezza spettrale e i test di sensibilità, selettività e dinamica dei ricevitori.",
  mods=[
  dict(dir="generatore-rf/01-come-funziona",pdf="GEN_Come_Funziona_IV3HGA.pdf",img="gen-1.jpg",short="Come funziona",title="Il generatore RF: come funziona",slides=9,meta="le basi · architettura e specifiche",
   learn=["A cosa serve: il compagno dell'analizzatore", '<b>Architettura</b>: riferimento, PLL/DDS, modulatore, ALC, attenuatore', 'Il <b>riferimento a 10 MHz</b> e la precisione in frequenza', 'Protezione dalla potenza inversa, tipi di generatori e specifiche'],
   tags=['PLL', 'DDS', 'OCXO', 'ALC', 'attenuatore']),
  dict(dir="generatore-rf/02-livelli-e-attenuatori",pdf="GEN_Livelli_Attenuatori_IV3HGA.pdf",img="gen-2.jpg",short="Livelli e attenuatori",title="Livelli e attenuatori",slides=9,meta="dBm, µV, EMF e PD",
   learn=['Tabella <b>dBm, µV e dBµV</b> su 50 Ω', '<b>EMF e PD</b>: il fattore 2 nei datasheet', 'Attenuatori a π e T con le resistenze calcolate', 'Perdite, combinatori, <b>leakage</b> e livelli tipici dei test'],
   tags=['dBm', 'µV', 'EMF/PD', 'attenuatori', 'leakage']),
  dict(dir="generatore-rf/03-modulazioni",pdf="GEN_Modulazioni_IV3HGA.pdf",img="gen-3.jpg",short="Modulazioni",title="Le modulazioni del generatore",slides=8,meta="AM, FM, impulsi, esterna",
   learn=['Le <b>convenzioni dei test</b>: 1 kHz, 3 kHz di deviazione, 30 % AM', '<b>AM</b>: profondità, bande laterali, picchi', '<b>FM</b> e ΦM: deviazione e verifica con il nullo di Bessel', 'Impulsi, modulazione esterna e segnali per test speciali'],
   tags=['AM', 'FM', 'ΦM', 'impulsi', 'CTCSS']),
  dict(dir="generatore-rf/04-purezza-spettrale",pdf="GEN_Purezza_Spettrale_IV3HGA.pdf",img="gen-4.jpg",short="Purezza spettrale",title="La purezza spettrale",slides=9,meta="armoniche, spurie, rumore di fase",
   learn=['Perché il generatore deve essere <b>10 dB migliore</b> del ricevitore', '<b>Armoniche</b> e <b>spurie</b>: quando sono innocue e quando no', '<b>Rumore di fase</b>: quanto ne finisce nel canale del ricevitore', 'Come verificare e migliorare il tuo generatore'],
   tags=['armoniche', 'spurie', 'rumore di fase', 'filtri']),
  dict(dir="generatore-rf/05-sensibilita-sinad-mds",pdf="GEN_Sensibilita_SINAD_MDS_IV3HGA.pdf",img="gen-5.jpg",short="Sensibilità",title="Test di sensibilità: SINAD e MDS",slides=10,meta="passo per passo, con esempi",
   learn=['Che cosa vuol dire <b>sensibilità</b> e perché serve la condizione', '<b>SINAD 12 dB</b> in FM: setup, procedura ed esempio a 145 MHz', 'S/N 10 dB in <b>AM e SSB</b>', '<b>MDS</b> e cifra di rumore; errori tipici'],
   tags=['SINAD', '12 dB', 'S/N', 'MDS', 'NF']),
  dict(dir="generatore-rf/06-selettivita-e-dinamica",pdf="GEN_Selettivita_Dinamica_IV3HGA.pdf",img="gen-6.jpg",short="Selettività e dinamica",title="Selettività e dinamica del ricevitore",slides=9,meta="con due generatori",
   learn=['Il <b>setup con due generatori</b> e combinatore', '<b>Canale adiacente</b> in FM', '<b>Blocking</b> e <b>reciprocal mixing</b>', 'Intermodulazione: <b>DR3 e IP3</b> con esempio; frequenza immagine'],
   tags=['canale adiacente', 'blocking', 'reciprocal mixing', 'DR3', 'IP3']),
  dict(dir="generatore-rf/07-usi-pratici-e-trucchi",pdf="GEN_Usi_Pratici_Trucchi_IV3HGA.pdf",img="gen-7.jpg",short="Usi pratici",title="Usi pratici e trucchi",slides=9,meta="sul banco e in stazione",
   learn=["Tarare l'<b>S-meter</b> con la convenzione IARU", 'Allineare filtri e IF; <b>iniezione di segnale</b> per la ricerca guasti', '<b>Proteggere il generatore</b> nelle prove sui ricetrasmettitori', 'Generatore e analizzatore insieme, altri trucchi ed errori da evitare'],
   tags=['S-meter', 'allineamento', 'iniezione', 'protezione']),
  ]),
 dict(id="wm",num="Capitolo 7",title="Il wattmetro RF",
  intro="Come funziona e quali tipi esistono, il Bird 43 con le sue testine, bolometri e termistori, come preservarlo, i problemi di misura e la matematica della potenza.",
  mods=[
  dict(dir="wattmetro-rf/01-come-funziona",pdf="WM_Come_Funziona_IV3HGA.pdf",img="wm-1.jpg",short="Come funziona",title="Il wattmetro RF: come funziona",slides=10,meta="le basi · tipi di wattmetri e di sensori",
   learn=["Che cosa vuol dire misurare la <b>potenza</b> in RF: P = V²/R, dBm e tensioni","Wattmetri <b>passanti</b> (direzionali) e <b>terminali</b> (sensore + carico)","Sensori a <b>diodo</b>, termocoppia, <b>termistore</b>, <b>bolometro</b> e calorimetro a confronto","Potenza media, di picco e <b>PEP</b>, e le specifiche da leggere"],
   tags=["passante","terminale","diodo","termocoppia","termistore","PEP"]),
  dict(dir="wattmetro-rf/02-bird-43-e-testine",pdf="WM_Bird43_Testine_IV3HGA.pdf",img="wm-2.jpg",short="Il Bird 43",title="Il Bird 43 e le sue testine",slides=9,meta="esempio pratico · misure passo per passo",
   learn=["Come funziona un wattmetro passante con <b>testina</b> rotante","Le testine: <b>lettera = banda</b>, numero = fondo scala","Misurare potenza <b>diretta</b>, <b>riflessa</b>, SWR e potenza netta","Perché la precisione è in % del <b>fondo scala</b>; esempio a 145 MHz","Modulazioni, lettura di picco ed errori tipici"],
   tags=["Bird 43","testine","diretta/riflessa","SWR","fondo scala"]),
  dict(dir="wattmetro-rf/03-bolometri-e-termistori",pdf="WM_Bolometri_Termistori_IV3HGA.pdf",img="wm-3.jpg",short="Bolometri e termistori",title="Bolometri e termistori",slides=11,meta="sostituzione DC e misure di precisione",
   learn=["Il principio: la RF scalda, la <b>continua</b> la sostituisce","Il <b>ponte autobilanciato</b> e la formula con un esempio numerico","Compensazione, azzeramento e un classico: l'HP 432A","<b>Cal factor</b> e incertezza di <b>disadattamento</b>","Il bolometro (barretter) e perché oggi è raro"],
   tags=["termistore","bolometro","sostituzione DC","cal factor","HP 432A"]),
  dict(dir="wattmetro-rf/04-preservare-il-wattmetro",pdf="WM_Preservare_IV3HGA.pdf",img="wm-4.jpg",short="Preservarlo",title="Preservare il wattmetro",slides=9,meta="non romperlo · non farlo leggere sbagliato",
   learn=["Limiti di <b>potenza e tensione</b> dei wattmetri passanti","Come trattare <b>testine</b> e strumento a lancetta, trasporto e conservazione","<b>Sensori terminali</b>: attenuatori, DC, statica, connettori","Misurare un TX senza danni e <b>verifiche periodiche</b>"],
   tags=["protezione","testine","sensori","statica","verifiche"]),
  dict(dir="wattmetro-rf/05-misure-inconsuete-e-problemi",pdf="WM_Misure_Inconsuete_Problemi_IV3HGA.pdf",img="wm-5.jpg",short="Inconsuete e problemi",title="Misure inconsuete e problemi di misura",slides=11,meta="quando il wattmetro sbaglia · cosa misurare oltre ai watt",
   learn=["<b>Armoniche</b>, <b>modulazione</b> (media e PEP) e segnali a <b>burst</b> TDMA","Disadattamento, direttività, cavi e adattatori","Perdita di un cavo con uno o due wattmetri e <b>calorimetria</b>","Efficienza di un finale e <b>SWR vero all'antenna</b> dalla stazione"],
   tags=["PEP","TDMA","perdita cavi","calorimetria","efficienza"]),
  dict(dir="wattmetro-rf/06-potenza-segnale-spettro-bessel",pdf="Potenza_Segnale_Spettro_Bessel_IV3HGA.pdf",img="wm-6.jpg",short="Potenza e Bessel",title="Potenza del segnale e potenza dello spettro",slides=14,meta="approfondimento matematico con esempi concreti",
   learn=["Il teorema di <b>Parseval</b>: il ponte tra wattmetro e analizzatore","<b>AM</b>: portante, bande laterali, media e PEP con i numeri","<b>SSB</b> a due toni: PEP = 2 × media","<b>FM</b> e funzioni di <b>Bessel</b>: la potenza si ridistribuisce, non cambia","Regola di Carson, densità spettrale e RBW, somme in dB, fattore di cresta"],
   tags=["Parseval","AM","SSB","FM","Bessel","Carson","PAPR"])]),
 dict(id="mod",num="Capitolo 8",title="Le modulazioni",
  intro="Dalle basi ai sistemi: CW, AM, SSB (USB e LSB), FM e PM; la FM in profondità e l'intermodulazione; modulazioni numeriche, costellazioni e diagramma ad occhio; DMR, TETRA e gli altri.",
  mods=[
  dict(dir="modulazioni/01-analogiche",pdf="MOD_Analogiche_IV3HGA.pdf",img="mod-1.jpg",short="Analogiche",title="Le modulazioni analogiche",slides=10,meta="CW, AM, SSB, FM, PM",
   learn=["Che cos'è una modulazione: ampiezza, frequenza, fase", '<b>CW</b> e i key click', '<b>AM</b>, DSB e <b>SSB</b>: USB e LSB, generazione e ricezione', '<b>FM</b> e modulazione di fase; confronto'],
   tags=['CW', 'AM', 'SSB', 'USB/LSB', 'FM', 'PM']),
  dict(dir="modulazioni/02-fm-approfondita",pdf="MOD_FM_Approfondita_IV3HGA.pdf",img="mod-2.jpg",short="FM in profondità",title="La FM in profondità",slides=10,meta="deviazione, banda, potenza, preenfasi",
   learn=['Deviazione, indice β e righe di <b>Bessel</b>', 'Banda di <b>Carson</b> e canalizzazione', 'Potenza costante, <b>preenfasi</b> e deenfasi', 'Soglia, guadagno FM, effetto cattura, CTCSS'],
   tags=['FM', 'deviazione', 'Bessel', 'Carson', 'preenfasi']),
  dict(dir="modulazioni/03-intermodulazione",pdf="MOD_Intermodulazione_IV3HGA.pdf",img="mod-3.jpg",short="Intermodulazione",title="L'intermodulazione",slides=9,meta="prodotti, IP3, siti, PIM",
   learn=['Non linearità e <b>ordine</b> dei prodotti', 'Perché il <b>3° ordine</b> cade in banda: esempio 145,600 / 145,725', 'Pendenza 3 dB/dB e <b>IP3</b>; il test dell\'attenuatore', 'Ricevitore, trasmettitore, siti condivisi e <b>PIM</b>'],
   tags=['IMD', 'IP3', '2f1−f2', 'PIM', 'cavità']),
  dict(dir="modulazioni/04-numeriche-costellazione-occhio",pdf="MOD_Numeriche_Costellazione_Occhio_IV3HGA.pdf",img="mod-4.jpg",short="Numeriche",title="Le modulazioni numeriche",slides=11,meta="costellazioni e diagramma ad occhio",
   learn=['Perché il numerico; bit, simboli e baud', 'ASK, FSK, PSK e il <b>piano I/Q</b>', '<b>Costellazioni</b>: BPSK, QPSK, 8PSK, 16/64QAM, con il rumore', 'Coseno rialzato, <b>diagramma ad occhio</b>, Shannon'],
   tags=['QPSK', 'QAM', 'costellazione', 'occhio', 'I/Q']),
  dict(dir="modulazioni/05-dmr-tetra-sistemi",pdf="MOD_DMR_TETRA_Sistemi_IV3HGA.pdf",img="mod-5.jpg",short="DMR e TETRA",title="Sistemi numerici: DMR, TETRA e gli altri",slides=10,meta="dalla teoria ai sistemi veri",
   learn=['<b>DMR</b>: 4FSK e TDMA a 2 slot, dentro un burst', '<b>TETRA</b>: π/4-DQPSK, 4 slot e servizi', 'D-STAR, C4FM e gli altri', 'Vantaggi e limiti del digitale nella pratica'],
   tags=['DMR', 'TETRA', '4FSK', 'π/4-DQPSK', 'D-STAR']),
  ]),
 dict(id="ft8",num="Capitolo 9",title="FT8",
  intro="Il modo digitale per segnali deboli: cicli di 15 secondi, 8-GFSK, sincronismo Costas, correzione d'errore LDPC e perché si decodifica sotto il rumore.",
  mods=[
  dict(dir="ft8/01-come-funziona",pdf="FT8_Come_Funziona_IV3HGA.pdf",img="ft8-1.jpg",short="Come funziona",title="FT8: come funziona",slides=11,meta="modulazione, codifica, vantaggi",
   learn=["Cicli di 15 s e precisione dell'orologio", '<b>8-GFSK</b>: 8 toni da 6,25 Hz, 50 Hz di banda', 'Sincronismo <b>Costas</b>, CRC e <b>LDPC</b>', 'Il waterfall, perché funziona a −21 dB e un QSO tipico'],
   tags=['FT8', '8-GFSK', 'Costas', 'LDPC', 'waterfall']),
  ]),
 dict(id="acc",num="Capitolo 10",title="L'accesso multiplo",
  intro="Come tanti utenti condividono lo spettro: FDMA, TDMA, CDMA, OFDMA, duplex FDD e TDD, accesso casuale.",
  mods=[
  dict(dir="accesso-multiplo/01-fdma-tdma-cdma",pdf="ACC_FDMA_TDMA_CDMA_IV3HGA.pdf",img="acc-1.jpg",short="FDMA, TDMA, CDMA",title="Accesso multiplo: FDMA, TDMA, CDMA",slides=10,meta="dividere frequenza, tempo, codice",
   learn=['Quattro modi di dividere lo spettro', '<b>FDMA</b> e <b>TDMA</b> con esempi reali', '<b>CDMA</b>: spreading, guadagno di processo, vicino-lontano', 'Duplex <b>FDD e TDD</b>, ALOHA e CSMA'],
   tags=['FDMA', 'TDMA', 'CDMA', 'OFDMA', 'FDD/TDD']),
  ]),
 dict(id="tel",num="Capitolo 11",title="La telefonia cellulare",
  intro="Come funzionano davvero GSM e WCDMA: modulazioni, trame, codici, equalizzatori, RAKE e controllo di potenza.",
  mods=[
  dict(dir="telefonia/01-gsm",pdf="TEL_GSM_IV3HGA.pdf",img="tel-1.jpg",short="GSM",title="La telefonia cellulare: il GSM",slides=9,meta="FDMA+TDMA, GMSK, Viterbi",
   learn=['Celle e riuso delle frequenze', '8 slot per portante e modulazione <b>GMSK</b>', 'Il <b>burst</b> e la training sequence', 'Dalla voce ai bit, <b>equalizzatore di Viterbi</b>, timing advance'],
   tags=['GSM', 'GMSK', 'TDMA', 'burst', 'timing advance']),
  dict(dir="telefonia/02-wcdma",pdf="TEL_WCDMA_IV3HGA.pdf",img="tel-2.jpg",short="WCDMA",title="La telefonia cellulare: WCDMA (UMTS)",slides=8,meta="CDMA a banda larga",
   learn=['Chip rate, portanti da 5 MHz, trama da 10 ms', 'Codici <b>OVSF</b> e di scrambling', '<b>Guadagno di processo</b> e ricevitore <b>RAKE</b>', 'Controllo di potenza, soft handover e confronto con LTE'],
   tags=['WCDMA', 'UMTS', 'OVSF', 'RAKE', 'LTE']),
  ]),
 dict(id="rum",num="Capitolo 12",title="Il rumore",
  intro="Che cos'è il rumore e quali sono i suoi tipi, da dove viene, quanto ne arriva dall'antenna, la cifra di rumore e la formula di Friis; quando è dannoso e quando lo usiamo come strumento.",
  mods=[
  dict(dir="rumore/01-cos-e-e-tipi",pdf="Rumore_1_Cos_e_IV3HGA.pdf",img="rum-1.jpg",short="Cos'è e i tipi",title="Il rumore: cos'è e da dove viene",slides=11,meta="kTB, tipi, rumore esterno",
   learn=['Rumore termico, <b>−174 dBm/Hz</b> e tensione di Johnson', 'Shot, 1/f, valanga, fase, quantizzazione', 'Bianco e rosa, <b>gaussiano e impulsivo</b>', 'Il rumore esterno secondo <b>ITU-R P.372</b> e l\'S-meter'],
   tags=['kTB', 'Johnson', '1/f', 'ITU-R P.372', 'QRM']),
  dict(dir="rumore/02-cifra-di-rumore-danno-e-uso",pdf="Rumore_2_Cifra_di_rumore_IV3HGA.pdf",img="rum-2.jpg",short="Danno e uso",title="Il rumore: quando fa male e quando ci serve",slides=12,meta="NF, Friis, fattore Y, dither",
   learn=['<b>Cifra di rumore</b>, temperatura e MDS', '<b>Friis</b> e il preamplificatore sul palo', 'Perché in HF il ricevitore non conta', 'Usi utili: <b>fattore Y</b>, spazzata con rumore, Sole, dither'],
   tags=['NF', 'Friis', 'preamp', 'fattore Y', 'dither']),
  ]),
 dict(id="cm",num="Capitolo 13",title="Le correnti di modo comune",
  intro="Queste sconosciute che sono spesso metà dei nostri problemi: cosa sono, da dove nascono, come si misurano e si bloccano, le masse, gli anelli a 50 Hz e il falso mito della calza collegata da un solo lato.",
  mods=[
  dict(dir="modo-comune/01-cosa-sono",pdf="Modo_comune_1_Cosa_sono_IV3HGA.pdf",img="cm-1.jpg",short="Cosa sono",title="Le correnti di modo comune: cosa sono",slides=9,meta="tre correnti, cause, sintomi",
   learn=['Modo <b>differenziale</b> e modo <b>comune</b>', 'Le <b>tre correnti</b> del coassiale', 'Il dipolo in coassiale e la lunghezza del cavo', 'Sintomi in TX e in RX, <b>sonda di corrente</b>'],
   tags=['modo comune', 'coassiale', 'RF in stazione', 'sonda']),
  dict(dir="modo-comune/02-rimedi-e-falsi-miti",pdf="Modo_comune_2_Rimedi_e_miti_IV3HGA.pdf",img="cm-2.jpg",short="Rimedi e miti",title="Le correnti di modo comune: rimedi e falsi miti",slides=11,meta="choke, masse, la calza",
   learn=['<b>Choke</b> e ferriti: resistivo è meglio', 'Dove metterli e come <b>misurarli</b> col VNA', 'Masse e <b>anelli a 50 Hz</b>', 'Il <b>mito della calza</b> da un solo lato e le norme EMC'],
   tags=['choke', 'ferrite', 'massa', 'ground loop', 'IEC 61000-5-2']),
  ]),
 dict(id="vit",num="Bonus",title="L'algoritmo di Viterbi",
  intro="Come un ricevitore ricostruisce i bit giusti anche quando ne arrivano di sbagliati, spiegato in modo semplice con un esempio passo per passo.",
  mods=[
  dict(dir="bonus-viterbi/01-algoritmo-di-viterbi",pdf="BONUS_Viterbi_IV3HGA.pdf",img="vit-1.jpg",short="Viterbi",title="Bonus: l'algoritmo di Viterbi",slides=9,meta="ricostruire il segnale, in modo semplice",
   learn=['Codifica <b>convoluzionale</b> e stati', 'Il <b>traliccio</b> e la distanza di Hamming', 'Add-compare-select ed <b>esempio passo per passo</b> con un errore corretto', 'Decisioni morbide e dove si usa'],
   tags=['Viterbi', 'trellis', 'convoluzionale', 'FEC']),
  ]),
]
SECTIONS=[
 dict(id="sez-basi",ids=["db"],kicker="Per tutti",title="Le basi comuni",intro="Il linguaggio che useremo in tutto il corso, in elettronica come in radiofrequenza: i decibel."),
 dict(id="sez-elettronica",ids=["mm","osc","lcr"],kicker="Sezione 1",title="Elettronica",intro="Gli strumenti di tutti i giorni sul banco: misurare tensioni, correnti, forme d'onda e componenti in sicurezza, e capire cosa ci stanno dicendo davvero."),
 dict(id="sez-rf",ids=["vna","sa","gen","wm","mod","ft8","acc","tel","rum","cm","vit"],kicker="Sezione 2",title="Radiofrequenza",intro="Gli strumenti RF, i segnali e i sistemi radio, il rumore e i disturbi: dalla misura sull'antenna fino a come funzionano FT8 e la telefonia cellulare."),
]
_byid={c["id"]:c for c in CHAPTERS}
assert sorted(i for x in SECTIONS for i in x["ids"])==sorted(_byid), "capitoli non assegnati a una sezione"
CHAPTERS=[_byid[i] for x in SECTIONS for i in x["ids"]]
import shutil, hashlib
shutil.copy(os.path.join(ROOT,"tools/site.css"),os.path.join(ROOT,"assets/site.css"))
nmod=sum(len(c["mods"]) for c in CHAPTERS); nsl=sum(m["slides"] for c in CHAPTERS for m in c["mods"])
def mod_html(c,i,m):
    href=f'{m["dir"]}/{m["pdf"]}'
    return f'''<article class="mod" id="{c["id"]}{i}">
      <a class="shot" href="{href}"><img src="assets/{m["img"]}" alt="Anteprima: {html.escape(m["title"])}" loading="lazy"></a>
      <div><div class="num">{c["num"]} · Modulo {i}</div><h3>{m["title"]}</h3><div class="meta">{m["slides"]} slide · {m["meta"]}</div>
        <ul>{"".join(f"<li>{x}</li>" for x in m["learn"])}</ul>
        <div class="tags">{"".join(f"<span>{t}</span>" for t in m["tags"])}</div>
        <div class="btns"><a class="btn primary" href="{href}" download>⬇ Scarica PDF</a><a class="btn ghost" href="{href}" target="_blank" rel="noopener">Apri nel browser</a></div></div>
    </article>'''
def sec_of(c): return next(x for x in SECTIONS if c["id"] in x["ids"])
def cdir(c): return c["mods"][0]["dir"].split("/")[0]
ALL=[(c,i+1,m) for c in CHAPTERS for i,m in enumerate(c["mods"])]
FOOT='<footer><div class="wrap"><div><b>Ham Radio Pills</b> · a cura di Elia, IV3HGA · 73!</div><div><a href="https://github.com/metallarox/hamradio-pills">github.com/metallarox/hamradio-pills</a></div></div></footer>'
def _v(f): return hashlib.md5(open(os.path.join(ROOT,f),"rb").read()).hexdigest()[:8]
VER={k:_v(k) for k in ["assets/site.css","assets/theme.js","assets/viewer.js"]}
BASE="https://metallarox.github.io/hamradio-pills/"
PAGES=[]
def head(title,desc,up,path=None):
    return f'''<!DOCTYPE html>
<html lang="it"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>{html.escape(title)}</title><meta name="description" content="{html.escape(desc)}"><meta property="og:title" content="{html.escape(title)}"><meta property="og:description" content="{html.escape(desc)}">
<link rel="icon" href="{up}assets/logo.png"><link rel="stylesheet" href="{up}assets/site.css?v={VER['assets/site.css']}"><script src="{up}assets/theme.js?v={VER['assets/theme.js']}"></script></head><body>'''
def topbar(up,crumbs):
    cr=" <span>›</span> ".join(f'<a href="{h}">{t}</a>' if h else f'<b>{t}</b>' for t,h in crumbs)
    return f'''<nav class="topbar"><div class="wrap"><a class="brand" href="{up}index.html"><img src="{up}assets/logo.png" alt="">Ham Radio <span>Pills</span></a><div class="crumbs">{cr}</div><div class="menu"><a href="{up}corso/index.html">Corso</a><a href="{up}progetti/index.html">Progetti</a></div></div></nav>'''
def pager(prev,nxt):
    l=f'<a class="pg prev" href="{prev[0]}"><small>← precedente</small><b>{prev[1]}</b></a>' if prev else '<span></span>'
    r=f'<a class="pg next" href="{nxt[0]}"><small>successivo →</small><b>{nxt[1]}</b></a>' if nxt else '<span></span>'
    return f'<div class="pager">{l}{r}</div>'
def mod_card(c,i,m,up):
    page=f'{up}{m["dir"]}/index.html'; pdf_=f'{up}{m["dir"]}/{m["pdf"]}'
    return f'''<article class="mod" id="m{i}">
      <a class="shot" href="{page}"><img src="{up}assets/{m["img"]}" alt="Anteprima: {html.escape(m["title"])}" loading="lazy"></a>
      <div><div class="num">{c["num"]} · Modulo {i}</div><h3><a class="plain" href="{page}">{m["title"]}</a></h3><div class="meta">{m["slides"]} slide · {m["meta"]}</div>
        <ul>{"".join(f"<li>{x}</li>" for x in m["learn"])}</ul>
        <div class="tags">{"".join(f"<span>{t}</span>" for t in m["tags"])}</div>
        <div class="btns"><a class="btn primary" href="{page}">Apri il modulo →</a><a class="btn ghost" href="{pdf_}" download>⬇ PDF</a></div></div>
    </article>'''
def W(path,txt):
    rel=os.path.relpath(path,ROOT).replace(os.sep,"/"); url=BASE+(rel[:-len("index.html")] if rel.endswith("index.html") else rel)
    PAGES.append(url)
    txt=txt.replace('</head>',f'<link rel="canonical" href="{url}"><meta property="og:url" content="{url}"><meta property="og:type" content="website"><meta property="og:site_name" content="Ham Radio Pills · IV3HGA"><meta property="og:image" content="{BASE}assets/logo.png"></head>',1)
    os.makedirs(os.path.dirname(path),exist_ok=True); open(path,"w").write(txt)
# --- pagine dei capitoli
for k,c in enumerate(CHAPTERS):
    x=sec_of(c); up="../"; n=len(c["mods"])
    steps="".join(f'<a class="step" href="{m["dir"].split("/",1)[1]}/index.html"><small>Modulo {i+1}</small><div>{m["short"]}</div></a>' for i,m in enumerate(c["mods"]))
    cards="".join(mod_card(c,i+1,m,up) for i,m in enumerate(c["mods"]))
    pv=CHAPTERS[k-1] if k>0 else None; nx=CHAPTERS[k+1] if k+1<len(CHAPTERS) else None
    pg=pager((f'{up}{cdir(pv)}/index.html',f'{pv["num"]} · {pv["title"]}') if pv else None,(f'{up}{cdir(nx)}/index.html',f'{nx["num"]} · {nx["title"]}') if nx else None)
    W(os.path.join(ROOT,cdir(c),"index.html"),head(f'{c["num"]} · {c["title"]} · Ham Radio Pills',c["intro"],up)+topbar(up,[("Home",f"{up}index.html"),("Corso",f"{up}corso/index.html"),(x["title"],f'{up}corso/index.html#{x["id"]}'),(c["title"],None)])+f'''
<header class="chero"><div class="wrap"><span class="kicker">{x["kicker"]} · {x["title"]}</span><div class="chap-head"><span class="chap-num">{c["num"]}</span><h1>{c["title"]}</h1></div>
<p class="lead">{c["intro"]}</p><div class="cstats">{n} {"modulo" if n==1 else "moduli"} · {sum(m["slides"] for m in c["mods"])} slide</div></div></header>
<section class="chapter"><div class="wrap"><div class="path p{n}">{steps}</div>{cards}{pg}</div></section>
{FOOT}</body></html>''')
# --- pagine dei moduli
def slide_text(m):
    f=os.path.join(ROOT,"tools","slides",m["dir"].replace("/","__")+".html")
    if not os.path.exists(f): return ""
    return f'''<section class="sltext" id="testo"><h2>Le slide in testo</h2>
<p class="vnote">Il contenuto delle slide, estratto dal PDF: per leggerlo senza aprire la presentazione, cercarci dentro o tradurlo. Gli schemi e i grafici sono solo nelle slide.</p>
<div class="slgrid">{open(f).read()}</div></section>
'''
def mdesc(c,m):
    d=f'{m["title"]}: {m["meta"]}. '+"; ".join(re.sub("<[^>]+>","",x) for x in m["learn"])
    return d if len(d)<=158 else d[:155].rsplit(" ",1)[0]+"…"
for k,(c,i,m) in enumerate(ALL):
    x=sec_of(c); up="../../"; ch=f'{up}{cdir(c)}/index.html'
    pv=ALL[k-1] if k>0 else None; nx=ALL[k+1] if k+1<len(ALL) else None
    lk=lambda t:(f'{up}{t[2]["dir"]}/index.html',t[2]["title"])
    pg=pager(lk(pv) if pv else None,lk(nx) if nx else None)
    others="".join(f'<a class="{"on" if j+1==i else ""}" href="{up}{mm["dir"]}/index.html"><small>Modulo {j+1}</small>{mm["short"]}</a>' for j,mm in enumerate(c["mods"]))
    W(os.path.join(ROOT,m["dir"],"index.html"),head(f'{m["title"]} · Ham Radio Pills',mdesc(c,m),up)+topbar(up,[("Home",f"{up}index.html"),("Corso",f"{up}corso/index.html"),(c["title"],ch),(m["short"],None)])+f'''
<header class="chero"><div class="wrap"><span class="kicker">{c["num"]} · {c["title"]} · Modulo {i} di {len(c["mods"])}</span><h1>{m["title"]}</h1>
<p class="lead">{m["slides"]} slide · {m["meta"]}</p>
<div class="btns"><a class="btn primary" href="{m["pdf"]}" download>⬇ Scarica PDF</a><a class="btn ghost" href="{m["pdf"]}" target="_blank" rel="noopener">Apri a schermo intero</a></div></div></header>
<section class="modpage"><div class="wrap"><div class="slider" data-pdf="{m["pdf"]}"><div class="stage"><canvas></canvas></div>
<div class="sctl"><button class="prev" aria-label="Slide precedente">‹</button><span class="cnt">caricamento…</span><button class="next" aria-label="Slide successiva">›</button><button class="tone slidetone" aria-label="Slide chiare o scure" title="Slide chiare o scure">◐ slide</button><button class="fs" aria-label="Schermo intero">⛶</button></div></div>
<p class="vnote">Sfoglia con le frecce, la tastiera o con uno swipe. Per stampare o salvare usa <a href="{m["pdf"]}" target="_blank" rel="noopener">Apri a schermo intero</a> o Scarica PDF.</p>
<script type="module" src="{up}assets/viewer.js?v={VER['assets/viewer.js']}"></script>
<div style="height:44px"></div><div class="mgrid2"><div>
<h2>Cosa imparerai</h2><ul class="learn">{"".join(f"<li>{t}</li>" for t in m["learn"])}</ul>
<div class="tags">{"".join(f"<span>{t}</span>" for t in m["tags"])}</div></div>
<aside class="siblings"><h4>Nel capitolo</h4>{others}<a class="back" href="{ch}">← Torna al capitolo</a></aside></div>
{slide_text(m)}
{pg}</div></section>
{FOOT}</body></html>''')
# --- homepage
# --- progetti
PROJECTS=[
 dict(id="hydra",cat="lab",dir="progetti/fluke-hydra-monitor",title="Fluke Hydra Monitor",img="prj-hydra.jpg",
  meta="Python · ESP8266 · RS-232 · stampa 3D",repo="https://github.com/metallarox/fluke_hydra_monitor",
  intro="Un'interfaccia moderna per l'acquisitore Fluke Hydra 2620A / 2625A: lettura in grande, strumento analogico a bobina mobile, grafico, acquisizione su più canali e CSV. Con un ESP8266 diventa anche una pagina web, raggiungibile dal telefono, montata sul retro dello strumento con un supporto stampato in 3D.",
  tags=["Fluke Hydra","RS-232","Python","ESP8266","stampa 3D","FreeCAD"],body="tools/progetti/fluke-hydra-monitor.html"),
 dict(id="eload",cat="lab",dir="progetti/eload-60v",title="eload-60v · carico elettronico a 4 canali",img="prj-eload.jpg",
  meta="KiCad · ESP8266 · 60 V 20 A 300 W",repo="https://github.com/metallarox/eload-60v",
  intro="Un carico elettronico da banco open hardware: quattro canali a corrente costante da 5 A, fino a 60 V e 300 W, misura a 20 bit su ogni canale, protezioni in hardware indipendenti dal firmware e controllo WiFi con un ESP8266. Con il modello 3D della scheda e due approfondimenti animati sull'anello di corrente e sul calore.",
  tags=["carico elettronico","KiCad","MOSFET lineari","anello di controllo","ESP8266","SOA"],body="tools/progetti/eload-60v.html"),
 dict(id="scatolator",cat="sw",dir="progetti/scatolator",title="Scatolator · scatole a incastro per il laser",img="prj-scatolator.jpg",
  meta="Python · DXF/SVG · FreeCAD · Windows e Linux",repo="https://github.com/metallarox/scatolator",
  intro="Un programma per generare scatole con incastri a dita da tagliare al laser: misure, spessore e kerf, fori, finestre e scritte trascinati con il mouse, anteprima in 3D ed esportazione DXF o SVG per LightBurn. Con una macro per FreeCAD e un approfondimento animato su come si calcolano i denti.",
  tags=["taglio laser","finger joint","Python","DXF","SVG","FreeCAD","LightBurn"],body="tools/progetti/scatolator.html"),
 dict(id="scraptor",cat="sw",dir="progetti/scraptor",title="Scraptor · dallo sfrido all'SVG con una foto",img="prj-scraptor.jpg",
  meta="Python · OpenCV · ArUco · SVG",repo="https://github.com/metallarox/hamradio-pills/tree/main/progetti/scraptor",
  intro="Un programma che ricava da una foto il contorno in scala 1:1 di uno sfrido da tagliare al laser, fori compresi, e lo salva in SVG per il nesting in LightBurn. Con il telefono al banco oppure con una webcam USB sul laser, e un approfondimento su come si misura da una foto.",
  tags=["taglio laser","Python","OpenCV","ArUco","SVG","nesting","LightBurn"],body="tools/progetti/scraptor.html"),
 dict(id="ohmeye",cat="sw",dir="progetti/ohmeye",title="OhmEye · le resistenze lette al microscopio",img="prj-ohmeye.jpg",
  meta="Python · OpenCV · PySide6 · microscopio USB · stampa 3D",repo="https://github.com/metallarox/hamradio-pills/tree/main/progetti/ohmeye",
  intro="Un programma che legge il valore delle resistenze dalle bande colorate con un microscopio USB: trova il corpo, riconosce i colori e mostra valore, tolleranza e alternative. Impara le tinte del tuo microscopio da poche resistenze note, con un approfondimento su come si passa dal colore al numero e il supporto da stampare in 3D.",
  tags=["resistenze","codice colori","Python","OpenCV","microscopio USB","stampa 3D","laboratorio"],body="tools/progetti/ohmeye.html"),
 dict(id="gpxtracker",cat="sw",dir="progetti/gpx-live-tracker",title="GPX Live Tracker · la corsa in diretta",img="prj-gpxtracker.jpg",
  meta="Python · GPS NMEA · Leaflet · Windows e Linux",repo="https://github.com/metallarox/gpx-live-tracker",
  intro="Un programma che segue una gara dal vivo con un GPS USB: aggancia la posizione alla traccia GPX e pubblica sulla rete locale una pagina per gli spettatori, da aprire col telefono con un QR code, con tempo, km fatti e mancanti e arrivo stimato. Se il GPS si perde la posizione prosegue alla media misurata, e un approfondimento spiega come si passa dal punto GPS al chilometro.",
  tags=["GPS","NMEA","GPX","u-blox","Leaflet","corsa podistica","live tracking","Wi-Fi","speed test"],body="tools/progetti/gpx-live-tracker.html"),
 dict(id="icecube",cat="casa",dir="progetti/icecube",title="IceCube · macchina del ghiaccio con ESP32",img="prj-icecube.jpg",
  meta="ESP32 · 8 relè · servo · web e OTA",repo="https://github.com/metallarox/hamradio-pills/tree/main/progetti/icecube",
  intro="Una macchina del ghiaccio guasta rimessa al lavoro con una scheda ESP32 a 8 relè e un servo: ciclo automatico, erogazione di ghiaccio e acqua dal telefono e aggiornamenti via Wi-Fi. Con gli schemi, il ciclo animato e tre approfondimenti: comandi via rete, FreeRTOS e servo senza feedback.",
  tags=["ESP32","relè","servo","macchina a stati","FreeRTOS","OTA","riparazione"],body="tools/progetti/icecube.html"),
 dict(id="psidmxmini",cat="lab",dir="progetti/psi-dmx-mini",title="PSI DMX Mini · nodo Art-Net da hobby",img="prj-psidmx-mini.jpg",
  meta="KiCad · ESP32 · USB-C · foro passante · stampa 3D",repo="https://github.com/metallarox/hamradio-pills/tree/main/progetti/psi-dmx-mini",
  intro="Il più semplice dei PSI DMX: un cavo di rete, una XLR e un caricatore da telefono. Una scheda da 74 × 64 mm quasi tutta a foro passante, con il WT32-ETH01 e un modulo MAX485 su zoccolo. Con lo schema e le piste in KiCad e la scatola da girare in 3D.",
  tags=["Art-Net","DMX512","QLC+","ESP32","WT32-ETH01","MAX485","USB-C","KiCad","stampa 3D"],body="tools/progetti/psi-dmx-mini.html"),
 dict(id="psidmx",cat="lab",dir="progetti/psi-dmx",title="PSI DMX Light · nodo Art-Net a due universi",img="prj-psidmx.jpg",
  meta="KiCad · ESP32 · Ethernet · RS-485 isolato · stampa 3D",repo="https://github.com/metallarox/hamradio-pills/tree/main/progetti/psi-dmx",
  intro="Un nodo da Art-Net a DMX512 per comandare le luci da QLC+ negli eventi dal vivo: ESP32 con Ethernet, due universi su XLR a 3 poli. La stessa scheda si costruisce con i componenti singoli e le uscite isolate, oppure con i moduli già fatti MAX485 e LM2596. Con lo schema e le piste in KiCad, la scheda e la scatola da girare in 3D e il firmware, che si imposta da una pagina web da provare qui dal vivo; schermo OLED facoltativo.",
  tags=["Art-Net","DMX512","QLC+","ESP32","WT32-ETH01","RS-485","MAX485","LM2596","OLED","KiCad","stampa 3D"],body="tools/progetti/psi-dmx.html"),
 dict(id="psidmxsplit",cat="lab",dir="progetti/psi-dmx-split",title="PSI DMX Split · due universi su quattro uscite",img="prj-psidmx-split.jpg",
  meta="KiCad · ESP32 · Ethernet · splitter DMX · stampa 3D",repo="https://github.com/metallarox/hamradio-pills/tree/main/progetti/psi-dmx-split",
  intro="La versione da palco di PSI DMX: due universi, ognuno su due uscite XLR separate, come un nodo Art-Net con lo splitter già dentro. Con gli ADM2587E ogni uscita è isolata anche dalle altre. Con lo schema e le piste in KiCad, la scheda e la scatola da girare in 3D.",
  tags=["Art-Net","DMX512","splitter","QLC+","ESP32","WT32-ETH01","RS-485","MAX485","OLED","KiCad","stampa 3D"],body="tools/progetti/psi-dmx-split.html"),
 dict(id="stepatt",cat="lab",dir="progetti/step-attenuator",title="Step Attenuator · 121 dB con una manopola",img="prj-stepatt.jpg",
  meta="KiCad · ESP8266 · ponti H · Python",repo="https://github.com/metallarox/hamradio-pills/tree/main/progetti/step-attenuator",
  intro="Una scheda per comandare gli attenuatori programmabili HP 33304 e 33305, da 0 a 121 dB: manopola con conferma, schermo OLED, pagina web e programma per PC, con il WiFi che si spegne per le misure. Con lo schema e le piste in KiCad, il contenitore da stampare in 3D e un simulatore in cui gira il firmware vero.",
  tags=["attenuatore","HP 33304","HP 33305","DRV8871","74HC595","ESP8266","Wemos","OLED","KiCad","Python","stampa 3D"],body="tools/progetti/step-attenuator.html"),
 dict(id="zetastomp",cat="musica",dir="progetti/zeta-stomp",title="Zeta Stomp · pedaliera MIDI per chitarra",img="prj-zetastomp.jpg",
  meta="ESP32-S3 · MIDI · guitarix · KiCad · stampa 3D · laser",repo="https://github.com/metallarox/hamradio-pills/tree/main/progetti/zeta-stomp",
  intro="Un progetto di IW3SMV: una pedaliera per comandare gli effetti di guitarix su un Raspberry Pi, con 16 pulsanti, 10 manopole che seguono l'effetto acceso, display e memoria FRAM, con MIDI via USB, Bluetooth e DIN. Con una pedaliera virtuale da provare, il firmware, le schede in KiCad, i contenitori in stampa 3D e a taglio laser da girare in 3D, e un approfondimento animato su come nasce la distorsione.",
  tags=["IW3SMV","chitarra","MIDI","guitarix","Raspberry Pi","ESP32-S3","T-Display S3","BLE","FRAM","WS2812","KiCad","stampa 3D","taglio laser","distorsione"],body="tools/progetti/zeta-stomp.html"),
]
PRJ_CATS=[("lab","Strumenti e laboratorio","Strumenti da banco e hardware: schede, schemi, modelli 3D e le misure."),
          ("sw","Software e utility","Programmi e piccoli strumenti software per il laboratorio e per il banco, da scaricare e usare."),
          ("casa","Riparazioni e automazione","Apparecchi guasti rimessi in funzione con un'elettronica nuova."),
          ("musica","Musica","Elettronica e software per suonare.")]
PRJ_INTRO="Strumenti da laboratorio e software di IV3HGA: progetti completi, con schemi, codice e file da scaricare."
DEEP=[dict(of="icecube",dir="progetti/icecube/freertos",title="FreeRTOS sull'ESP32: due cose insieme",short="FreeRTOS",body="tools/progetti/icecube_freertos.html",
  intro="Chi spegne la pompa se il programma è occupato? Task, priorità, mutex e interrupt spiegati su un caso vero, la macchina del ghiaccio IceCube, con una simulazione da provare.",
  tags=["FreeRTOS","ESP32","task","priorità","mutex","interrupt"])]
def prj_card(pr,up):
    return f'''<article class="mod"><a class="shot" href="{up}{pr["dir"]}/index.html"><img src="{up}assets/{pr["img"]}" alt="{html.escape(pr["title"])}" loading="lazy"></a>
<div><div class="num">Progetto</div><h3><a class="plain" href="{up}{pr["dir"]}/index.html">{pr["title"]}</a></h3><div class="meta">{pr["meta"]}</div><p>{pr["intro"]}</p>
<div class="tags">{"".join(f"<span>{t}</span>" for t in pr["tags"])}</div>
<div class="btns"><a class="btn primary" href="{up}{pr["dir"]}/index.html">Apri il progetto →</a><a class="btn ghost" href="{pr["repo"]}" target="_blank" rel="noopener">GitHub</a>{"".join(f'<a class="btn ghost" href="{up}{d["dir"]}/index.html">Approfondimento: {d["short"]}</a>' for d in DEEP if d["of"]==pr["id"])}</div></div></article>'''
W(os.path.join(ROOT,"progetti","index.html"),head("Progetti · Ham Radio Pills",PRJ_INTRO,"../")+topbar("../",[("Home","../index.html"),("Progetti",None)])+f'''
<header class="chero"><div class="wrap"><span class="kicker">Ham Radio Pills</span><h1>Progetti</h1><p class="lead">{PRJ_INTRO}</p><div class="cstats">{len(PROJECTS)} {"progetto" if len(PROJECTS)==1 else "progetti"}</div></div></header>
{"".join(f'''<section class="chapter prjgroup" id="{k}"><div class="wrap"><span class="kicker">Progetti</span><h2>{t}</h2><p class="sub">{d}</p>{"".join(prj_card(pr,"../") for pr in PROJECTS if pr["cat"]==k)}</div></section>''' for k,t,d in PRJ_CATS)}<div style="height:50px"></div>
{FOOT}</body></html>''')
for k,pr in enumerate(PROJECTS):
    up="../../"; body=open(os.path.join(ROOT,pr["body"])).read()
    pv=PROJECTS[k-1] if k>0 else None; nx=PROJECTS[k+1] if k+1<len(PROJECTS) else None
    pg=pager((f'{up}{pv["dir"]}/index.html',pv["title"]) if pv else None,(f'{up}{nx["dir"]}/index.html',nx["title"]) if nx else None) if (pv or nx) else ""
    W(os.path.join(ROOT,pr["dir"],"index.html"),head(f'{pr["title"]} · Progetti · Ham Radio Pills',pr["intro"],up)+topbar(up,[("Home",f"{up}index.html"),("Progetti",f"{up}progetti/index.html"),(pr["title"],None)])+f'''
<header class="chero"><div class="wrap"><span class="kicker">Progetti · {pr["meta"]}</span><h1>{pr["title"]}</h1><p class="lead">{pr["intro"]}</p>
<div class="tags dark">{"".join(f"<span>{t}</span>" for t in pr["tags"])}</div></div></header>
{body}<script type="importmap">{{"imports":{{"three":"https://cdn.jsdelivr.net/npm/three@0.160.0/build/three.module.js"}}}}</script><script type="module" src="{up}assets/viewer3d.js?v={_v('assets/viewer3d.js')}"></script><script src="{up}assets/needle-lab.js?v={_v('assets/needle-lab.js')}" defer></script><script src="{up}assets/eload-lab.js?v={_v('assets/eload-lab.js')}" defer></script><script src="{up}assets/box-lab.js?v={_v('assets/box-lab.js')}" defer></script><div class="wrap">{pg}<div style="height:30px"></div></div>
{FOOT}</body></html>''')
# --- approfondimenti: pagine figlie di un progetto
for d in DEEP:
    up="../../../"; pr=next(p for p in PROJECTS if p["id"]==d["of"]); name=pr["title"].split(" · ")[0]
    W(os.path.join(ROOT,d["dir"],"index.html"),head(f'{d["title"]} · Ham Radio Pills',d["intro"],up)+topbar(up,[("Home",f"{up}index.html"),("Progetti",f"{up}progetti/index.html"),(name,"../index.html"),(d["short"],None)])+f'''
<header class="chero"><div class="wrap"><span class="kicker">Approfondimento · {name}</span><h1>{d["title"]}</h1><p class="lead">{d["intro"]}</p>
<div class="tags dark">{"".join(f"<span>{t}</span>" for t in d["tags"])}</div></div></header>
{open(os.path.join(ROOT,d["body"])).read()}<div class="wrap"><div style="height:30px"></div></div>
{FOOT}</body></html>''')
LATEST=[("Approfondimento",d["title"],d["intro"],f'{d["dir"]}/index.html') for d in DEEP[::-1][:1]]+[("Progetto",pr["title"],pr["intro"],f'{pr["dir"]}/index.html') for pr in PROJECTS[::-1][:2]]
sect="".join(f'''<div class="secblock" id="{x["id"]}"><span class="kicker">{x["kicker"]}</span><h2>{x["title"]}</h2><p class="sub">{x["intro"]}</p><div class="toc">'''+"".join(f'<a href="../{cdir(c)}/index.html"><small>{c["num"]} · {len(c["mods"])} {"modulo" if len(c["mods"])==1 else "moduli"}</small><h3>{c["title"]}</h3><p>{c["intro"]}</p><span class="go">Vai al capitolo →</span></a>' for c in (_byid[i] for i in x["ids"]))+'</div></div>' for x in SECTIONS)
COURSE_INTRO="Un corso in pillole di elettronica e radiofrequenza per il laboratorio e la stazione: il multimetro e l'oscilloscopio, l'LCR meter, il VNA e la carta di Smith, l'analizzatore di spettro, il generatore e il wattmetro RF, e poi decibel, modulazioni, FT8, accesso multiplo, telefonia, rumore e correnti di modo comune."
W(os.path.join(ROOT,"corso","index.html"),head("Il corso · Ham Radio Pills",COURSE_INTRO,"../")+topbar("../",[("Home","../index.html"),("Corso",None)])+f'''
<header class="chero"><div class="wrap"><span class="kicker">Ham Radio Pills</span><h1>Il corso</h1><p class="lead">{COURSE_INTRO}</p>
<div class="cstats">{len(CHAPTERS)} capitoli · {nmod} moduli · {nsl} slide · PDF gratuiti</div>
<div class="btns" style="margin-top:20px"><a class="btn primary" href="../{cdir(CHAPTERS[0])}/index.html">Inizia dal primo capitolo →</a></div></div></header>
<section id="capitoli"><div class="wrap">
<p class="sub" style="margin-top:40px">Il corso è diviso in due sezioni, elettronica e radiofrequenza, precedute dai decibel che servono a entrambe. Ogni capitolo ha la sua pagina, e ogni modulo la sua: si possono leggere anche da soli.</p>
<div class="toc jump three">{"".join(f'<a href="#{x["id"]}"><small>{x["kicker"]}</small><h3>{x["title"]}</h3><p>{len(x["ids"])} {"capitolo" if len(x["ids"])==1 else "capitoli"}</p></a>' for x in SECTIONS)}</div>
{sect}</div></section>
<section class="info"><div class="wrap"><h2>Come seguire il corso</h2>
<p class="sub">Non serve un laboratorio: bastano strumenti economici e la voglia di provare sul banco quello che leggi.</p>
<div class="grid3">
<div class="card"><h4>📡 Cosa serve</h4><p>Un buon multimetro true RMS, un oscilloscopio con sonde 10×, un VNA anche economico (NanoVNA, LiteVNA o simili) con kit SOL, un analizzatore di spettro (anche un tinySA), un generatore RF, un wattmetro passante, un carico fittizio, attenuatori, un DC block e qualche cavo.</p></div>
<div class="card"><h4>🧭 Come procedere</h4><p>Leggi un modulo, poi rifai la misura sul banco. Ogni presentazione ha formule pronte, esempi numerici e checklist finali.</p></div>
<div class="card"><h4>🧪 Esempi e sorgenti</h4><p>Grafici ed esempi vengono da simulazioni verificate. Gli script Python che generano slide e grafici sono nel repository: modificali per i tuoi casi.</p></div>
</div></div></section>
{FOOT}</body></html>''')
# --- homepage
nprj=len(PROJECTS)
page=head("Ham Radio Pills · elettronica e radiofrequenza · IV3HGA","Ham Radio Pills di IV3HGA: un corso gratuito di elettronica e radiofrequenza per radioamatori e una raccolta di progetti di laboratorio.","")+f'''
<header class="hero"><div class="wrap"><div>
  <span class="kicker">Elettronica e radiofrequenza · IV3HGA</span>
  <h1>Ham Radio <span>Pills</span></h1>
  <p class="lead">Pillole di elettronica e radiofrequenza per il laboratorio e la stazione: un corso con presentazioni gratuite e una raccolta di progetti, con il codice e i file per rifarli.</p>
  <div class="btns"><a class="btn primary" href="corso/index.html">Il corso →</a><a class="btn ghost" href="progetti/index.html">I progetti →</a></div>
  <div class="stats"><div><b>{len(CHAPTERS)}</b>capitoli</div><div><b>{nmod}</b>moduli</div><div><b>{nsl}</b>slide</div><div><b>{nprj}</b>{"progetto" if nprj==1 else "progetti"}</div></div>
</div><img src="assets/logo.png" alt="Logo IV3HGA"></div></header>
<section class="mission"><div class="wrap"><div class="mgrid">
<figure class="author"><img src="assets/iv3hga-traliccio.jpg" alt="Elia, IV3HGA, al lavoro su un traliccio"><figcaption>Elia · IV3HGA, al lavoro in quota</figcaption></figure>
<div>
<h2>Lo scopo</h2>
<p>Questo sito vuole spiegare qualche concetto che ci può tornare utile nelle nostre attività di laboratorio e in stazione. La trattazione è <b>pratica e non troppo accademica</b>: si parte da quello che vediamo sul banco, con qualche pillola di teoria qua e là, quando serve a capire davvero cosa succede.</p>
<blockquote>La matematica, per quanto possa apparire ostica, è il linguaggio universale che unisce ogni disciplina, permettendoci di descrivere, comprendere e interpretare il mondo attraverso un'unica forma di espressione, capace di superare ogni confine.</blockquote></div>
</div></div></section>
<section id="sezioni"><div class="wrap"><h2>Da dove vuoi partire?</h2>
<div class="doors">
<a class="door" href="corso/index.html"><div class="door-img"><img src="assets/{CHAPTERS[min(3,len(CHAPTERS)-1)]["mods"][0]["img"]}" alt=""></div><div class="door-body"><span class="kicker">Sezione · {nmod} moduli</span><h3>Il corso</h3><p>{COURSE_INTRO}</p>
<div class="minitoc">{"".join(f'<span><b>{x["title"]}</b> · {len(x["ids"])} {"capitolo" if len(x["ids"])==1 else "capitoli"}</span>' for x in SECTIONS)}</div><span class="go">Apri il corso →</span></div></a>
<a class="door" href="progetti/index.html"><div class="door-img"><img src="assets/{PROJECTS[0]["img"]}" alt=""></div><div class="door-body"><span class="kicker">Sezione · {nprj} {"progetto" if nprj==1 else "progetti"}</span><h3>Progetti</h3><p>{PRJ_INTRO}</p>
<div class="minitoc">{"".join(f'<span><b>{pr["title"]}</b> · {pr["meta"]}</span>' for pr in PROJECTS)}</div><span class="go">Apri i progetti →</span></div></a>
</div>
<h3 class="tochead">Le ultime aggiunte</h3>
<div class="toc three">{"".join(f'<a href="{l}"><small>{k}</small><h3>{t}</h3><p>{d}</p></a>' for k,t,d,l in LATEST)}</div>
</div></section>
{FOOT}</body></html>'''
W(os.path.join(ROOT,"index.html"),page)
import datetime as _dt
_d=_dt.date.today().isoformat()
open(os.path.join(ROOT,"sitemap.xml"),"w").write('<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">\n'+"".join(f"  <url><loc>{u}</loc><lastmod>{_d}</lastmod></url>\n" for u in sorted(set(PAGES)))+'</urlset>\n')
open(os.path.join(ROOT,"robots.txt"),"w").write(f"User-agent: *\nAllow: /\nSitemap: {BASE}sitemap.xml\n")
# README
rows=""
for c in CHAPTERS:
    x=sec_of(c)
    if c["id"]==x["ids"][0]: rows+=f"\n## {x['kicker']} · {x['title']}\n\n{x['intro']}\n"
    rows+=f"\n### {c['num']} · {c['title']}\n\n| Modulo | Presentazione | Slide |\n|---|---|---|\n"
    for i,m in enumerate(c["mods"]):
        rows+=f"| {i+1} | [{m['title']}]({m['dir']}/{m['pdf']}) | {m['slides']} |\n"
readme=f'''<p align="center"><img src="assets/logo.png" width="180" alt="IV3HGA">&nbsp;&nbsp;<img src="assets/iv3hga-traliccio.jpg" height="180" alt="Elia, IV3HGA, al lavoro su un traliccio"></p>

# Ham Radio Pills

🌐 **Sito del corso: https://metallarox.github.io/hamradio-pills/**

Un corso in pillole di elettronica e radiofrequenza per radioamatori, a cura di **Elia, IV3HGA**: {len(CHAPTERS)} capitoli, {nmod} moduli, {nsl} slide.

Lo scopo è spiegare qualche concetto che ci può tornare utile nelle nostre attività di laboratorio, con una trattazione pratica e non troppo accademica e qualche pillola di teoria qua e là.

> La matematica, per quanto possa apparire ostica, è il linguaggio universale che unisce ogni disciplina, permettendoci di descrivere, comprendere e interpretare il mondo attraverso un'unica forma di espressione, capace di superare ogni confine.
Ogni modulo è un PDF pronto da leggere o proiettare, accompagnato dai sorgenti Python che lo generano (simulazioni, grafici e slide).
{rows}
## Sezione 3 · Progetti

{PRJ_INTRO}

{"".join(f"- **[{pr['title']}]({pr['repo']})**: {pr['intro']} Pagina: [{pr['dir']}/]({pr['dir']}/index.html)\n" for pr in PROJECTS)}
## Rigenerare un PDF

Servono Python 3 con `numpy`, `matplotlib`, `scipy`, `Pillow` e `playwright` (Chromium).

```bash
cd analizzatore-di-spettro/01-come-funziona/src   # o un'altra cartella src
python3 sims.py      # simulazioni e grafici, se presente (sim.py / sim11.py per il quarzo)
python3 build.py     # genera slides.html (e nei moduli dell'analizzatore anche il PDF)
python3 pdf.py       # stampa il PDF, nei moduli che hanno questo script
```

La pagina del corso si rigenera con `python3 tools/build_site.py`.

I grafici e gli esempi numerici derivano da simulazioni, non da misure reali.

---
73 de IV3HGA
'''
open(os.path.join(ROOT,"README.md"),"w").write(readme)
print(nmod,nsl)
