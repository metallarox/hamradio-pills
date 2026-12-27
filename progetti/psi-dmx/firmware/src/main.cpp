// PSI DMX - nodo Art-Net / DMX512 a due universi per WT32-ETH01
// creato da Elia Parussini, IV3HGA
#include <Arduino.h>
#include <ETH.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Update.h>
#include <WebServer.h>
#include <driver/uart.h>
#include <esp_task_wdt.h>
#include <lwip/sockets.h>
#include "artnet.h"
#include "page.h"

#define VERSIONE "1.0.0"
static const uint16_t VERSIONE_NUM = 0x0100;

// ---- pin della scheda rev 0.6
static const int PIN_TX[2] = {17, 4}, PIN_DE[2] = {33, 32}, PIN_LED[2] = {2, 12};
static const int PIN_LED_NET = 14, PIN_TASTO = 15;
static const uart_port_t PORTA[2] = {UART_NUM_1, UART_NUM_2};

// ---- impostazioni
struct Config {
  char nome[18]; char host[32]; char password[33];
  bool dhcp; uint32_t ip, mask, gw;
  bool attivo[2]; uint16_t universo[2];
  uint8_t fps; uint8_t perdita; uint16_t attesa;            // perdita: 0 tiene l'ultimo valore, 1 spegne
} cfg;
static Preferences prefs;

static void predefinite() {
  memset(&cfg, 0, sizeof cfg);
  strcpy(cfg.nome, "PSI DMX"); strcpy(cfg.host, "psidmx");
  cfg.dhcp = true;
  cfg.ip = (uint32_t)IPAddress(2, 0, 0, 10); cfg.mask = (uint32_t)IPAddress(255, 0, 0, 0); cfg.gw = 0;
  cfg.attivo[0] = cfg.attivo[1] = true; cfg.universo[0] = 0; cfg.universo[1] = 1;
  cfg.fps = 40; cfg.perdita = 0; cfg.attesa = 3;
}
static void carica() {
  predefinite();
  prefs.begin("psidmx", false);
  if (prefs.getBytesLength("cfg1") == sizeof cfg) prefs.getBytes("cfg1", &cfg, sizeof cfg);
}
static void salva() { prefs.putBytes("cfg1", &cfg, sizeof cfg); }

// ---- dati DMX
struct Universo {
  uint8_t dati[512], prova[512];
  uint32_t ultimo;            // millis dell'ultimo pacchetto
  uint32_t provaFino;         // la prova dalla pagina web scade da sola
  uint32_t pacchetti, scartati;
  uint32_t sorgente;          // IP di chi comanda
  uint8_t seq;
  bool visto, inProva;
} U[2];
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static volatile uint32_t frame = 0;
static volatile bool linkSu = false, haIP = false, riserva = false, ultimoArt = false;
static volatile uint32_t linkDa = 0, artMs = 0;
static bool riavvia = false; static uint32_t riavviaMs = 0;

static bool segnale(int u) { return U[u].visto && millis() - U[u].ultimo < cfg.attesa * 1000UL; }

// ---- trasmissione DMX: break e MAB generati invertendo la linea TX
static void taskDmx(void *) {
  static uint8_t buf[2][513];
  for (int u = 0; u < 2; u++) {
    pinMode(PIN_DE[u], OUTPUT); digitalWrite(PIN_DE[u], LOW);
    uart_config_t c = {}; c.baud_rate = 250000; c.data_bits = UART_DATA_8_BITS; c.parity = UART_PARITY_DISABLE;
    c.stop_bits = UART_STOP_BITS_2; c.flow_ctrl = UART_HW_FLOWCTRL_DISABLE; c.source_clk = UART_SCLK_APB;
    uart_driver_install(PORTA[u], 256, 1024, 0, NULL, 0);
    uart_param_config(PORTA[u], &c);
    uart_set_pin(PORTA[u], PIN_TX[u], UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
  }
  esp_task_wdt_add(NULL);
  TickType_t t = xTaskGetTickCount();
  for (;;) {
    esp_task_wdt_reset();
    bool on[2];
    uint32_t ora = millis();
    for (int u = 0; u < 2; u++) {
      on[u] = cfg.attivo[u];
      buf[u][0] = 0;                                         // start code
      portENTER_CRITICAL(&mux);
      if (U[u].inProva && (int32_t)(U[u].provaFino - ora) <= 0) U[u].inProva = false;
      bool spento = U[u].visto && cfg.perdita == 1 && ora - U[u].ultimo > cfg.attesa * 1000UL;
      if (U[u].inProva) memcpy(buf[u] + 1, U[u].prova, 512);
      else if (spento) memset(buf[u] + 1, 0, 512);
      else memcpy(buf[u] + 1, U[u].dati, 512);
      portEXIT_CRITICAL(&mux);
      digitalWrite(PIN_DE[u], on[u]);
      if (on[u]) uart_wait_tx_done(PORTA[u], pdMS_TO_TICKS(40));
    }
    for (int u = 0; u < 2; u++) if (on[u]) uart_set_line_inverse(PORTA[u], UART_SIGNAL_TXD_INV);   // break
    delayMicroseconds(140);
    for (int u = 0; u < 2; u++) if (on[u]) uart_set_line_inverse(PORTA[u], UART_SIGNAL_INV_DISABLE); // MAB
    delayMicroseconds(16);
    for (int u = 0; u < 2; u++) if (on[u]) uart_write_bytes(PORTA[u], (const char *)buf[u], 513);
    frame = frame + 1;
    vTaskDelayUntil(&t, pdMS_TO_TICKS(1000 / cfg.fps));
  }
}

// ---- ricezione Art-Net
static void rispondi(int s, const sockaddr_in &a) {
  uint8_t b[artnet::REPLY_LEN]; char rep[64];
  IPAddress ip = ETH.localIP(); 
  for (int u = 0; u < 2; u++) {
    artnet::Info i = {};
    for (int k = 0; k < 4; k++) i.ip[k] = ip[k];
    ETH.macAddress(i.mac);
    snprintf(rep, sizeof rep, "#0001 [%04lu] uscita %c, %s", (unsigned long)(frame % 10000), 'A' + u, cfg.attivo[u] ? "attiva" : "spenta");
    i.shortName = cfg.nome; i.longName = "PSI DMX, nodo Art-Net a 2 universi - IV3HGA"; i.report = rep;
    i.universe = cfg.universo[u]; i.version = VERSIONE_NUM; i.bind = u + 1; i.active = cfg.attivo[u]; i.dhcp = cfg.dhcp && !riserva;
    size_t n = artnet::reply(b, i);
    sockaddr_in d = a; d.sin_port = htons(artnet::PORT);
    sendto(s, b, n, 0, (sockaddr *)&d, sizeof d);
  }
}
static void taskArtnet(void *) {
  static uint8_t p[600];
  esp_task_wdt_add(NULL);
  int s = -1;
  for (;;) {
    esp_task_wdt_reset();
    if (s < 0) {
      s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
      sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_port = htons(artnet::PORT); a.sin_addr.s_addr = htonl(INADDR_ANY);
      int si = 1; setsockopt(s, SOL_SOCKET, SO_BROADCAST, &si, sizeof si);
      timeval tv = {0, 200000}; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
      if (s < 0 || bind(s, (sockaddr *)&a, sizeof a) < 0) { if (s >= 0) close(s); s = -1; delay(500); continue; }
    }
    sockaddr_in da; socklen_t dl = sizeof da;
    int n = recvfrom(s, p, sizeof p, 0, (sockaddr *)&da, &dl);
    if (n <= 0) continue;
    uint16_t op = artnet::opcode(p, n);
    if (op == artnet::OP_POLL) { rispondi(s, da); continue; }
    artnet::Dmx d;
    if (op != artnet::OP_DMX || !artnet::parseDmx(p, n, d)) continue;
    uint32_t ora = millis(); artMs = ora; ultimoArt = true;
    for (int u = 0; u < 2; u++) {
      if (!cfg.attivo[u] || cfg.universo[u] != d.universe) continue;
      Universo &x = U[u];
      // comanda chi e' arrivato per primo: un secondo PC subentra solo dopo 2,5 s di silenzio
      bool vivo = x.visto && ora - x.ultimo < 2500;
      if (vivo && (x.sorgente != da.sin_addr.s_addr || artnet::stale(d.seq, x.seq))) { x.scartati++; continue; }
      portENTER_CRITICAL(&mux);
      memcpy(x.dati, d.data, d.len);
      x.seq = d.seq; x.sorgente = da.sin_addr.s_addr; x.ultimo = ora; x.visto = true; x.pacchetti++;
      portEXIT_CRITICAL(&mux);
    }
  }
}

// ---- rete
static void eventoRete(WiFiEvent_t e) {
  switch (e) {
    case ARDUINO_EVENT_ETH_START: ETH.setHostname(cfg.host); break;
    case ARDUINO_EVENT_ETH_CONNECTED: linkDa = millis(); linkSu = true; break;
    case ARDUINO_EVENT_ETH_GOT_IP: haIP = true; break;
    case ARDUINO_EVENT_ETH_DISCONNECTED: case ARDUINO_EVENT_ETH_STOP: linkSu = false; haIP = false; break;
    default: break;
  }
}
static void fisso() { ETH.config(IPAddress(cfg.ip), IPAddress(cfg.gw), IPAddress(cfg.mask)); }
static void gestisciRete() {
  // nessun DHCP (cavo diretto col PC): dopo 10 s si usa l'indirizzo di riserva
  if (cfg.dhcp && linkSu && !haIP && !riserva && millis() - linkDa > 10000) { riserva = true; fisso(); haIP = true; }
  if (cfg.dhcp && !linkSu && riserva) { riserva = false; ETH.config(IPAddress((uint32_t)0), IPAddress((uint32_t)0), IPAddress((uint32_t)0)); }
}

// ---- pagina web
static WebServer web(80);
static bool autorizza() {
  if (!cfg.password[0] || web.authenticate("admin", cfg.password)) return true;
  web.requestAuthentication(DIGEST_AUTH, "PSI DMX", "Password richiesta");
  return false;
}
// i comandi accettano solo richieste della pagina: un altro sito aperto nel browser non puo' mandarli
static bool comando() {
  if (!autorizza()) return false;
  if (web.header("X-PSI") == "1") return true;
  web.send(403, "text/plain", "Richiesta non valida"); return false;
}
static String js(const char *s) {
  String o = "\"";
  for (; *s; s++) { uint8_t c = *s; if (c == '"' || c == '\\') { o += '\\'; o += (char)c; } else if (c < 32) o += ' '; else o += (char)c; }
  return o + "\"";
}
static String ipS(uint32_t a) { return "\"" + IPAddress(a).toString() + "\""; }
static void apiStato() {
  if (!autorizza()) return;
  static uint32_t f0 = 0, t0 = 0; static float hz = 0;
  uint32_t ora = millis();
  if (ora - t0 >= 900) { hz = (frame - f0) * 1000.0f / (ora - t0); f0 = frame; t0 = ora; }
  String o; o.reserve(5200);
  o = "{\"versione\":\"" VERSIONE "\",\"acceso\":" + String(ora / 1000) + ",\"link\":" + (linkSu ? "true" : "false") + ",\"velocita\":" + String(linkSu ? ETH.linkSpeed() : 0);
  o += ",\"ip\":\"" + ETH.localIP().toString() + "\",\"mac\":\"" + ETH.macAddress() + "\",\"riserva\":" + (riserva ? "true" : "false") + ",\"hz\":" + String(hz, 1) + ",\"memoria\":" + String(ESP.getFreeHeap()) + ",\"uni\":[";
  static uint8_t c[512];
  for (int u = 0; u < 2; u++) {
    uint32_t n, sc, sr; bool pr, vi; uint32_t ul;
    portENTER_CRITICAL(&mux);
    pr = U[u].inProva; memcpy(c, pr ? U[u].prova : U[u].dati, 512); n = U[u].pacchetti; sc = U[u].scartati; sr = U[u].sorgente; vi = U[u].visto; ul = U[u].ultimo;
    portEXIT_CRITICAL(&mux);
    if (u) o += ',';
    o += "{\"attivo\":" + String(cfg.attivo[u] ? "true" : "false") + ",\"universo\":" + String(cfg.universo[u]) + ",\"segnale\":" + (segnale(u) ? "true" : "false") + ",\"prova\":" + (pr ? "true" : "false");
    o += ",\"visto\":" + String(vi ? "true" : "false") + ",\"fa\":" + String(vi ? (ora - ul) / 1000 : 0) + ",\"pacchetti\":" + String(n) + ",\"scartati\":" + String(sc) + ",\"da\":" + ipS(sr) + ",\"canali\":\"";
    static const char H[] = "0123456789abcdef"; char h[3] = {0, 0, 0};
    for (int i = 0; i < 512; i++) { h[0] = H[c[i] >> 4]; h[1] = H[c[i] & 15]; o += h; }
    o += "\"}";
  }
  o += "]}";
  web.sendHeader("Cache-Control", "no-store"); web.send(200, "application/json", o);
}
static void apiConfig() {
  if (!autorizza()) return;
  String o = "{\"nome\":" + js(cfg.nome) + ",\"host\":" + js(cfg.host) + ",\"protetta\":" + (cfg.password[0] ? "true" : "false") + ",\"dhcp\":" + (cfg.dhcp ? "true" : "false");
  o += ",\"ip\":" + ipS(cfg.ip) + ",\"mask\":" + ipS(cfg.mask) + ",\"gw\":" + ipS(cfg.gw) + ",\"attivo\":[" + (cfg.attivo[0] ? "true" : "false") + "," + (cfg.attivo[1] ? "true" : "false") + "]";
  o += ",\"universo\":[" + String(cfg.universo[0]) + "," + String(cfg.universo[1]) + "],\"fps\":" + String(cfg.fps) + ",\"perdita\":" + String(cfg.perdita) + ",\"attesa\":" + String(cfg.attesa) + "}";
  web.sendHeader("Cache-Control", "no-store"); web.send(200, "application/json", o);
}
static bool numero(const char *k, long lo, long hi, long &v) {
  String s = web.arg(k); if (!s.length()) return false;
  for (size_t i = 0; i < s.length(); i++) if (!isDigit(s[i])) return false;
  if (s.length() > 6) return false;
  v = s.toInt(); return v >= lo && v <= hi;
}
static void errore(const char *m) { web.send(400, "text/plain; charset=utf-8", m); }
static void apiUniversi() {
  if (!comando()) return;
  long a, b, f, p, t;
  if (!numero("ua", 0, 32767, a) || !numero("ub", 0, 32767, b)) return errore("L'universo va da 0 a 32767.");
  if (!numero("fps", 20, 40, f)) return errore("La frequenza va da 20 a 40 al secondo.");
  if (!numero("perdita", 0, 1, p) || !numero("attesa", 1, 60, t)) return errore("L'attesa va da 1 a 60 secondi.");
  portENTER_CRITICAL(&mux);
  long v[2] = {a, b};
  for (int u = 0; u < 2; u++) {
    if (cfg.universo[u] != v[u]) { memset(U[u].dati, 0, 512); U[u].visto = false; U[u].pacchetti = U[u].scartati = 0; U[u].seq = 0; }
    cfg.universo[u] = v[u]; cfg.attivo[u] = web.arg(u ? "b" : "a") == "1";
  }
  cfg.fps = f; cfg.perdita = p; cfg.attesa = t;
  portEXIT_CRITICAL(&mux);
  salva(); web.send(200, "text/plain", "ok");
}
static void apiRete() {
  if (!comando()) return;
  String nome = web.arg("nome"), host = web.arg("host"); nome.trim(); host.trim(); host.toLowerCase();
  if (!nome.length() || nome.length() > 17) return errore("Il nome deve avere da 1 a 17 caratteri.");
  if (!host.length() || host.length() > 24) return errore("L'indirizzo .local deve avere da 1 a 24 caratteri.");
  for (size_t i = 0; i < host.length(); i++) if (!(isalnum(host[i]) || (host[i] == '-' && i && i + 1 < host.length()))) return errore("Nell'indirizzo .local usa solo lettere, cifre e trattini.");
  IPAddress ip, mask, gw;
  if (!ip.fromString(web.arg("ip")) || !mask.fromString(web.arg("mask")) || !gw.fromString(web.arg("gw").length() ? web.arg("gw") : String("0.0.0.0"))) return errore("Un indirizzo non \xc3\xa8 scritto bene, esempio: 192.168.1.50");
  uint32_t m = ntohl((uint32_t)mask), h = ntohl((uint32_t)ip);
  if (!m || (~m & (~m + 1)) || !(h & ~m) || (h & ~m) == ~m || ip[0] == 0 || ip[0] == 127 || ip[0] >= 224) return errore("Indirizzo e maschera non vanno d'accordo.");
  strlcpy(cfg.nome, nome.c_str(), sizeof cfg.nome); strlcpy(cfg.host, host.c_str(), sizeof cfg.host);
  cfg.dhcp = web.arg("dhcp") == "1"; cfg.ip = (uint32_t)ip; cfg.mask = (uint32_t)mask; cfg.gw = (uint32_t)gw;
  salva(); web.send(200, "text/plain", "ok"); riavvia = true; riavviaMs = millis();
}
static void apiPassword() {
  if (!comando()) return;
  String p = web.arg("password");
  if (p.length() && (p.length() < 6 || p.length() > 32)) return errore("La password deve avere da 6 a 32 caratteri.");
  strlcpy(cfg.password, p.c_str(), sizeof cfg.password); salva(); web.send(200, "text/plain", "ok");
}
// prova: canali in esadecimale; dura 10 s e la pagina la rinnova finche' resta aperta
static void apiProva() {
  if (!comando()) return;
  long u; if (!numero("u", 0, 1, u)) return errore("Universo non valido.");
  String c = web.arg("canali");
  if (c.length() && c.length() != 1024) return errore("Dati non validi.");
  static uint8_t t[512];
  auto hx = [](char k) { return k <= '9' ? k - '0' : (k | 32) - 'a' + 10; };
  for (size_t i = 0; i < c.length(); i++) if (!isxdigit(c[i])) return errore("Dati non validi.");
  for (size_t i = 0; i < c.length() / 2; i++) t[i] = hx(c[2 * i]) << 4 | hx(c[2 * i + 1]);
  portENTER_CRITICAL(&mux);
  if (c.length()) { memcpy(U[u].prova, t, 512); U[u].provaFino = millis() + 10000; U[u].inProva = true; } else U[u].inProva = false;
  portEXIT_CRITICAL(&mux);
  web.send(200, "text/plain", "ok");
}
static bool otaOk = false;
static void otaDati() {
  HTTPUpload &f = web.upload();
  esp_task_wdt_reset();
  if (f.status == UPLOAD_FILE_START) {
    otaOk = (!cfg.password[0] || web.authenticate("admin", cfg.password)) && web.header("X-PSI") == "1" && Update.begin(UPDATE_SIZE_UNKNOWN);
  } else if (f.status == UPLOAD_FILE_WRITE) {
    if (otaOk && Update.write(f.buf, f.currentSize) != f.currentSize) otaOk = false;
  } else if (f.status == UPLOAD_FILE_END) {
    otaOk = Update.end(otaOk) && otaOk;
  } else { Update.abort(); otaOk = false; }
}
static void otaFine() {
  if (!comando()) return;
  if (!otaOk) return errore("Aggiornamento non riuscito: il file non \xc3\xa8 un firmware valido.");
  otaOk = false; web.send(200, "text/plain", "ok"); riavvia = true; riavviaMs = millis();
}
static void avviaWeb() {
  static const char *h[] = {"X-PSI"};
  web.collectHeaders(h, 1);
  web.on("/", HTTP_GET, [] { if (autorizza()) web.send_P(200, "text/html; charset=utf-8", PAGINA); });
  web.on("/api/stato", HTTP_GET, apiStato);
  web.on("/api/config", HTTP_GET, apiConfig);
  web.on("/api/universi", HTTP_POST, apiUniversi);
  web.on("/api/rete", HTTP_POST, apiRete);
  web.on("/api/password", HTTP_POST, apiPassword);
  web.on("/api/prova", HTTP_POST, apiProva);
  web.on("/api/riavvia", HTTP_POST, [] { if (!comando()) return; web.send(200, "text/plain", "ok"); riavvia = true; riavviaMs = millis(); });
  web.on("/api/azzera", HTTP_POST, [] { if (!comando()) return; predefinite(); salva(); web.send(200, "text/plain", "ok"); riavvia = true; riavviaMs = millis(); });
  web.on("/api/firmware", HTTP_POST, otaFine, otaDati);
  web.onNotFound([] { web.send(404, "text/plain", "Pagina inesistente"); });
  web.begin();
}

// ---- LED e tasto
static void gestisciLed() {
  static uint32_t t = 0; if (millis() - t < 50) return; t = millis();
  bool lampo = (t / 100) & 1, lento = (t / 500) & 1;
  digitalWrite(PIN_LED_NET, !linkSu ? LOW : !haIP ? lento : (ultimoArt && t - artMs < 500) ? lampo : HIGH);
  for (int u = 0; u < 2; u++) digitalWrite(PIN_LED[u], !cfg.attivo[u] ? LOW : U[u].inProva ? lento : segnale(u) ? HIGH : LOW);
}
static void gestisciTasto() {
  static uint32_t giu = 0; static bool fatto = false;
  if (digitalRead(PIN_TASTO)) { giu = 0; fatto = false; return; }
  if (!giu) giu = millis() | 1;
  if (!fatto && millis() - giu > 5000) {                     // 5 s: impostazioni iniziali
    fatto = true; predefinite(); salva();
    for (int i = 0; i < 10; i++) { digitalWrite(PIN_LED_NET, i & 1); digitalWrite(PIN_LED[0], i & 1); digitalWrite(PIN_LED[1], i & 1); delay(100); }
    ESP.restart();
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nPSI DMX " VERSIONE " - creato da Elia Parussini, IV3HGA");
  pinMode(PIN_LED_NET, OUTPUT); pinMode(PIN_LED[0], OUTPUT); pinMode(PIN_LED[1], OUTPUT); pinMode(PIN_TASTO, INPUT_PULLUP);
  carica();
  esp_task_wdt_init(15, true);
  xTaskCreatePinnedToCore(taskDmx, "dmx", 4096, NULL, 20, NULL, 1);
  WiFi.onEvent(eventoRete);
  ETH.begin(ETH_PHY_ADDR, ETH_PHY_POWER, ETH_PHY_MDC, ETH_PHY_MDIO, ETH_PHY_TYPE, ETH_CLK_MODE);
  if (!cfg.dhcp) { fisso(); haIP = true; }
  xTaskCreatePinnedToCore(taskArtnet, "artnet", 4096, NULL, 10, NULL, 0);
  if (MDNS.begin(cfg.host)) MDNS.addService("http", "tcp", 80);
  avviaWeb();
  esp_task_wdt_add(NULL);
}
void loop() {
  esp_task_wdt_reset();
  web.handleClient(); gestisciRete(); gestisciLed(); gestisciTasto();
  if (riavvia && millis() - riavviaMs > 700) ESP.restart();
  delay(2);
}
