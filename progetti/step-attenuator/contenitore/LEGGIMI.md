# Contenitore per Step Attenuator, versione 0.9

Contiene l'HP 33304, l'HP 33305 e la scheda V2.2. Misura 166 x 337 x 88 mm, piedini, manopola e connettori esclusi.

**Le quote degli attenuatori e dell'adattatore N-SMA sono provvisorie. Il contenitore non è ancora stato stampato: misura i tuoi pezzi col calibro prima di farlo.**

| Quota | Valore usato | Parametro |
|---|---|---|
| Corpo attenuatore, lunghezza x larghezza x altezza | 252 x 50 x 32 mm | `att_l`, `att_w`, `att_h` |
| Centro della SMA dal fondo | 16 mm | `axis_h` |
| Sporgenza della SMA anteriore dal corpo | 16 mm | `sma_l` |
| Foro per il corpo N | 16,2 mm | `con_d` |
| Interasse dei fori della flangia | 18,2 mm | `flange_p` |
| Presa 24 V | foro 11,2 mm | `jack_d` |

L'adattatore è N femmina / SMA maschio con flangia a 4 fori. Dalla flangia alla punta della SMA sono stati considerati 16 mm.
Davanti serve quindi una SMA femmina su tutti e due gli attenuatori. Il jumper posteriore va scelto in base ai connettori che restano dietro.

## File
- `3mf/` sei piatti per Bambu Studio, piatto da 256 x 256 mm. Il primo è a due colori
- `stl/` i singoli pezzi. La traversa va stampata due volte
- `contenitore_assieme.step` l'assieme, con attenuatori, scheda e connettori schematici
- `sorgente/` il modello parametrico in formato Partdown

## Stampa
PETG, strato 0,2 mm, 4 pareti (5 per le traverse), senza supporti. Servono circa 760 g.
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
| Altro | spugna adesiva da 2 mm sotto le traverse, 4 piedini adesivi da 12 mm |

## Montaggio
1. Metti gli inserti a caldo e unisci le due metà della base.
2. Monta display, encoder e i due interruttori sul pannello frontale.
3. Avvita gli adattatori agli attenuatori, poi le flange al pannello, senza forzare le SMA.
4. Cala il pannello nelle guide insieme agli attenuatori e blocca questi con le due traverse e la spugna.
5. Collega dietro il jumper, poi i fili delle bobine a J1-J8.
6. Monta il ripiano con la scheda e infila il pannello posteriore.
7. Porta i 24 V dalla presa all'interruttore ON/OFF e da lì a J9. Porta RF/WiFi a J11 e lascia SW1 su WiFi.

L'interruttore ON/OFF deve reggere almeno 1 A in continua a 24 V. Stacca solo i 24 V: con la USB collegata il Wemos resta acceso.
Percorso RF: IN, 33304, jumper, 33305, OUT. Massimo 2 W continui.
