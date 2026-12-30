# Contenitore per Step Attenuator, versione 1.0

Contiene il 33304, il 33305 e la scheda V2.2. Misura 166 x 319 x 93 mm, piedini, manopola e connettori esclusi.

**Non è ancora stato stampato.** Le quote degli attenuatori sono ricavate da foto su carta a quadretti, con circa 1 mm di incertezza: la spugna sotto e sopra ne assorbe altrettanto.

| Quota | Valore usato | Parametro |
|---|---|---|
| Corpo attenuatore, lunghezza x larghezza x altezza | 234 x 38 x 32 mm | `att_l`, `att_w`, `att_h` |
| Centro della SMA dal fondo | 9,3 mm | `axis_h` |
| Sporgenza della SMA anteriore dal corpo | 16,3 mm | `sma_l` |
| Foro per il corpo N | 16,2 mm | `con_d` |
| Interasse dei fori della flangia | 18,2 mm, **da misurare sul proprio adattatore** | `flange_p` |
| Presa 24 V | foro 11,2 mm | `jack_d` |

Dalla flangia dell'adattatore alla punta della SMA sono stati considerati 16 mm: anche questa quota va controllata prima di stampare.

## Connettori
- **Davanti:** i due attenuatori hanno la SMA **femmina** dal lato della sezione più piccola (1 dB e 10 dB). Ci va l'adattatore N femmina / SMA **maschio** con flangia a 4 fori.
- **Dietro:** tutti e due hanno la SMA **maschio**, quindi il jumper deve avere **due femmine**.
- I terminali delle bobine stanno tutti sul fianco destro, guardando dal davanti con l'etichetta in alto.

## File
- `3mf/` sei piatti per Bambu Studio, piatto da 256 x 256 mm. Il primo è a due colori
- `stl/` i singoli pezzi. La traversa va stampata due volte
- `contenitore_assieme.step` l'assieme, con attenuatori, scheda e connettori schematici
- `attenuatore_33304_33305.step` il solo attenuatore
- `sorgente/` il modello parametrico in formato Partdown

## Stampa
PETG, strato 0,2 mm, 4 pareti (5 per le traverse), senza supporti. Servono circa 770 g.
Base appoggiata sul fondo, coperchio sul lato superiore, pannelli sulla faccia con le scritte.

## Viteria
| Dove | Che cosa |
|---|---|
| Unione delle due metà della base | 3 viti M3 x 20 con dado |
| Coperchio | 8 viti M3 x 10 svasate |
| Traverse | 6 viti M3 x 12 a testa cilindrica |
| Ripiano | 4 viti M3 x 8 |
| Scheda | 4 viti M3 x 6 |
| Flange N | 8 viti M3 x 10 svasate con dado |
| Staffa del display | 2 viti autofilettanti 2,5 x 6 |
| Sedi a caldo | 22 inserti M3, foro 4 mm: 8 coperchio, 6 traverse, 4 ripiano, 4 scheda |
| Altro | spugna adesiva morbida da 3 mm sugli appoggi e sotto le traverse, che lavora schiacciata a 2 mm, 4 piedini adesivi da 12 mm |

## Montaggio
1. Metti gli inserti a caldo e unisci le due metà della base.
2. Monta display, encoder e i due interruttori sul pannello frontale.
3. Avvita gli adattatori agli attenuatori, poi le flange al pannello, senza forzare le SMA.
4. Metti la spugna sugli appoggi, cala il pannello nelle guide insieme agli attenuatori e blocca questi con le due traverse. Stringi poco: la quota la danno gli adattatori.
5. Collega dietro il jumper con le due femmine, poi i fili delle bobine a J1-J8.
6. Monta il ripiano con la scheda e infila il pannello posteriore.
7. Porta i 24 V dalla presa all'interruttore ON/OFF e da lì a J9. Porta RF/WiFi a J11 e lascia SW1 su WiFi.

L'interruttore ON/OFF deve reggere almeno 1 A in continua a 24 V. Stacca solo i 24 V: con la USB collegata il Wemos resta acceso.
Percorso RF: IN, 33304, jumper, 33305, OUT. Massimo 2 W continui.
