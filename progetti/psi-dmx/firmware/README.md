# PSI DMX, firmware 1.1.0

Nodo Art-Net / DMX512 a due universi per WT32-ETH01. Lo stesso programma va sulle schede PSI DMX Mini (solo universo A), Light e Split (due uscite per universo).
Creato da Elia Parussini, IV3HGA.

## Prima installazione

Serve un adattatore seriale a **3,3 V** collegato al connettore di debug del WT32-ETH01: TXD0, RXD0, GND.
Alimenta la scheda dal suo ingresso, **senza** collegare anche i 5 V o i 3,3 V dell'adattatore.
Metti IO0 a massa, dai un impulso a EN (oppure togli e ridai alimentazione), poi:

    pip install esptool
    python -m esptool --chip esp32 --port /dev/ttyUSB0 write_flash 0x0 PSI_DMX_completo.bin

Togli IO0 da massa e riavvia. Le volte successive basta la pagina web: Sistema, Aggiornamento del firmware, file `PSI_DMX_firmware.bin`.

## Uso

- Pagina delle impostazioni: `http://psidmx.local` oppure l'indirizzo IP del nodo.
- Se non c'e' un DHCP (cavo diretto col PC), dopo 10 secondi il nodo prende 2.0.0.10, maschera 255.0.0.0. Dai al PC un indirizzo della stessa rete, per esempio 2.0.0.1.
- In QLC+: Ingressi/Uscite, ArtNet, universo 0 per l'uscita A e 1 per la B.
- Tasto: una pressione breve cambia la schermata dell'OLED, 5 secondi riportano alle impostazioni iniziali.
- Schermo OLED facoltativo: si riconosce da solo, anche se collegato dopo. Tipo e spegnimento si scelgono nella pagina Schermo.

| LED | Spento | Lampeggio lento | Acceso | Lampeggio veloce |
|---|---|---|---|---|
| NET | cavo scollegato | attende l'indirizzo IP | rete pronta | arrivano dati Art-Net |
| A, B | nessun segnale | prova dalla pagina web | riceve | |

## Compilare

Con PlatformIO: `pio run`. La pagina e' in `web/index.html` e finisce da sola in `src/page.h`.

Prove su PC: `g++ -std=c++11 -Isrc test/test_artnet.cpp -o t && ./t`. Con `test/test_schermo.cpp` si disegnano le schermate.

## Versioni

- **1.1.0**: schermo OLED, pin della scheda rev 0.7. Corretto un errore di tempo che, con "Spegni tutto", poteva dare un lampo di buio.
- **1.0.0**: prima versione, per la rev 0.6.

## Stato

Compilato e provato in un ESP32 emulato (Art-Net, uscite seriali, pagina web, aggiornamento). **Non ancora provato su un modulo vero**: restano da verificare Ethernet, schermo OLED, break e MAB con l'oscilloscopio, LED, tasto, riavvio.
La password della pagina protegge da modifiche involontarie, non da un attaccante: la pagina e' in HTTP.
