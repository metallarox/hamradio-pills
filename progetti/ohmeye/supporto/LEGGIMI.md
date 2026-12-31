# Supporto per il microscopio di OhmEye, versione 1.0

Tiene un microscopio USB sopra una piazzola per le resistenze, con regolazione a cremagliera e due luci LED laterali.
Misura 124 x 134 x 184 mm, microscopio e luci compresi nella pianta.

I cinque pezzi del piatto principale sono stati stampati su X2D a fine dicembre 2026. Le quote del microscopio sono stimate da foto con un righello: misura il tuo prima di stampare.

| Quota | Valore usato | Che cosa accetta |
|---|---|---|
| Diametro del microscopio | 35 mm | la culla a V è disegnata per 28-40 mm |
| Spazio per la fascetta, tra pulsante e anello | almeno 10 mm | fascetta alta fino a 10 mm |
| Punta - piazzola | da 15 a 80 mm | scala incisa sulla colonna |
| Striscia LED | 8 mm, 50 mm per lato | sede lunga 62 mm |

## File
- `3mf/supporto_PLA.3mf` progetto Bambu Studio: base, cursore, manopola, vite e piazzola
- `3mf/luci_e_molla_PETG.3mf` progetto Bambu Studio: ponte luci e molla di attrito
- `stl/` i singoli pezzi, già orientati per la stampa
- `step/` i singoli pezzi e l'assieme, con microscopio e strisce schematici
- `sorgente/` il modello parametrico in formato Partdown

I due progetti sono per Bambu Lab X2D con ugello da 0,4 mm e non contengono G-code. Con un'altra stampante cambia il profilo o usa gli STL.

## Stampa
Strato 0,2 mm. Il progetto non richiede supporti: i vani della cremagliera si stampano come ponti da 13 mm. Se ne aggiungi dietro la colonna, pulisci bene i denti.

| Pezzo | Materiale | Pareti | Riempimento |
|---|---|---|---|
| Base con colonna | PLA | 4 | 25% |
| Cursore | PLA | 4 | 30% |
| Manopola con pignone | PLA | 5 | 40% |
| Vite di blocco | PLA | 5 | 40% |
| Piazzola | PLA nero opaco | 3 | 30% |
| Ponte luci | PETG | 3 | 20% |
| Molla di attrito | PETG | 4 | 100% |

PLA: circa 209 g e 4 h 45 min. PETG: circa 52 g e 1 h 45 min. Tempi stimati da Bambu Studio.
Stampa prima cursore, manopola e vite: se scorrono e si avvitano bene, stampa il resto.

## Da comprare
- 2 strisce LED COB da 5 V, larghe 8 mm e lunghe circa 50 mm, 4000 K, CRI 90 o più
- un cavo USB con dimmer
- una fascetta a strappo o da elettricista, alta fino a 10 mm, e una piccola per il cavo

## Montaggio
1. Incolla le strisce nelle sedi del ponte e collegale in parallelo, con i fili nel canale sotto. Isola le saldature e ferma il cavo con la fascetta piccola.
2. Infila il ponte luci sulla colonna, dall'alto, fino alla base.
3. Metti la molla nella tasca del cursore, con i due piedini verso la colonna, e la manopola nel suo foro, dal lato sinistro.
4. Infila il cursore dall'alto, girando la manopola quando i denti toccano la cremagliera.
5. Avvita la vite di blocco a destra. Appoggia il microscopio nella V e stringi la fascetta sopra il pulsante.
6. Alla prima accensione tocca il ponte dopo una decina di minuti: deve restare tiepido.
