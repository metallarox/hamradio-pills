# mette web/index.html dentro src/page.h (PlatformIO lo lancia da solo prima di compilare)
import os
try:
    Import("env"); R = env["PROJECT_DIR"]
except NameError:
    R = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
h = open(os.path.join(R, "web/index.html"), encoding="utf-8").read()
assert ')PSI"' not in h
open(os.path.join(R, "src/page.h"), "w", encoding="utf-8").write('// generato da web/index.html: non modificare\n#pragma once\n#include <pgmspace.h>\nstatic const char PAGINA[] PROGMEM = R"PSI(' + h + ')PSI";\n')
