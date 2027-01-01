Import("env")
import os

# La libreria ESP32-BLE-MIDI include a volte per errore un file di esempio
# (main.cpp) dentro alla propria cartella "src" (dovrebbe stare in "examples"),
# che PlatformIO compila insieme al nostro causando "multiple definition of
# setup()/loop()" -- o, con alcune versioni di PlatformIO, un criptico
# "TypeError: unsupported operand type(s) for -: 'float' and 'NoneType'"
# nel momento in cui SCons prova a compilare quel file.
#
# La struttura interna della libreria e' cambiata piu' volte tra una versione
# e l'altra (es. quando ha aggiunto NimBLE-Arduino come dipendenza), quindi
# invece di puntare a un nome file fisso ("main.cpp") scansioniamo qualunque
# .cpp dentro "src" e rimuoviamo quelli che definiscono sia setup() sia
# loop(): e' la firma di uno sketch Arduino completo, mai quella di un file
# sorgente della libreria vera e propria.

lib_src_dir = os.path.join(
    env.subst("$PROJECT_LIBDEPS_DIR"),
    env.subst("$PIOENV"),
    "ESP32-BLE-MIDI", "src"
)

print(f"[fix_ble_midi_lib] Controllo cartella: {lib_src_dir}")

if not os.path.isdir(lib_src_dir):
    print("[fix_ble_midi_lib] Cartella non trovata (la libreria non e' ancora "
          "stata scaricata, o ha una struttura diversa) -- nessuna azione.")
else:
    removed_any = False
    for fname in os.listdir(lib_src_dir):
        if not fname.endswith(".cpp"):
            continue
        fpath = os.path.join(lib_src_dir, fname)
        try:
            with open(fpath, "r", encoding="utf-8", errors="ignore") as f:
                content = f.read()
        except OSError:
            continue
        if "void setup(" in content and "void loop(" in content:
            os.remove(fpath)
            removed_any = True
            print(f"[fix_ble_midi_lib] Rimosso file di esempio '{fname}' da "
                  f"ESP32-BLE-MIDI/src (evita conflitto setup()/loop())")
    if not removed_any:
        print("[fix_ble_midi_lib] Nessun file di esempio trovato da rimuovere.")
