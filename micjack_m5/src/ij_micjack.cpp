#include "ij_micjack.h"
#include "ij_ble_kbd.h"
#include "ij_ps2_kbd.h"
#include "ij_web_assets.h"
#include "board_config.h"
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <WiFiUdp.h>
#include <WebServer.h>
#include <SPIFFS.h>
#include <Preferences.h>
#include <time.h>
#include <esp_sleep.h>
#include <esp_system.h>
#include <esp_wifi.h>

static bool mj_decode_hex(const String& hex, String& out) {
  if ((hex.length() % 2) != 0) return false;
  out = "";
  out.reserve(hex.length() / 2);
  for (size_t i = 0; i < hex.length(); i += 2) {
    auto hexval = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'a' && c <= 'f') return c - 'a' + 10;
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      return -1;
    };
    int hi = hexval(hex[i]);
    int lo = hexval(hex[i + 1]);
    if (hi < 0 || lo < 0) return false;
    out += (char)((hi << 4) | lo);
  }
  return true;
}

static const char* mj_reset_reason_str(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "POR (Power On)";
    case ESP_RST_EXT:       return "EXT (External Pin)";
    case ESP_RST_SW:        return "SW (Software)";
    case ESP_RST_PANIC:     return "PANIC (Exception)";
    case ESP_RST_INT_WDT:   return "INT_WDT (Interrupt WDT)";
    case ESP_RST_TASK_WDT:  return "TASK_WDT (Task WDT)";
    case ESP_RST_WDT:       return "WDT (Watchdog)";
    case ESP_RST_DEEPSLEEP: return "DEEPSLEEP (Wakeup)";
    case ESP_RST_BROWNOUT:  return "BROWNOUT (Low Voltage)";
    case ESP_RST_SDIO:      return "SDIO";
    default:                return "UNKNOWN";
  }
}
#if defined(IJ_SD_CS_PIN)
#include <SPI.h>
#include <SD.h>
#if IJ_HAS_LCD
#include <M5Unified.h>
#endif
#endif

extern "C" {
  void ij_push_key(unsigned char ch);
  void ij_set_disp_rot(int rot);
  int ij_get_disp_rot(void);
  const uint8_t* ij_get_vram(void);
  int ij_get_screen_w(void);
  int ij_get_screen_h(void);
  int ij_get_cursor_x(void);
  int ij_get_cursor_y(void);
  int ij_get_cursor_flg(void);
  int ij_get_screen_invert(void);
  const uint8_t* ij_get_font_rom(void);
  const uint8_t* ij_get_pcg_ram(void);
  int ij_get_pcg_start(void);
  void ij_sound_set_vol(int vol);
  int ij_sound_get_vol(void);
}

static Preferences g_mj_prefs;
static char g_mj_line[512];
static int g_mj_pos = 0;

// AP scan list (0..9)
static String g_aplist[10];

// HTTP / POST / Proxy / Delay state
static bool g_mj_posting = false;
static bool g_mj_post_ssl = false;
static String g_mj_post_url;
static String g_mj_post_body;
static String g_mj_home = "mj.micutil.com/index.txt";
static String g_mj_last_url = "mj.micutil.com/index.txt";
static String g_mj_pct = "application/x-www-form-urlencoded";
static String g_mj_proxy_host = "";
static uint16_t g_mj_proxy_port = 0;
static uint16_t g_mj_port_override = 0;
static int g_mj_spw_char = 0;
static int g_mj_spw_line = 0;

// SPIFFS / SD save capture state
static bool g_spiffs_ready = false;
static bool g_sd_ready = false;
static bool g_mj_saving = false;
static bool g_mj_save_started = false;
static bool g_mj_save_to_sd = false;
static String g_mj_save_path;
static String g_mj_save_buf;

// UDP state
static WiFiUDP g_udp;
static bool g_udp_started = false;
static uint16_t g_udp_local_port = 20001;
static String g_udp_remote_ip = "";
static uint16_t g_udp_remote_port = 20001;

// TCP client state (MJ TCP <host> <port> .. MJ TCP CLOSE)
static WiFiClient g_tcp_client;
static bool g_tcp_mode = false;

// WebServer (MJ SVR)
static WebServer* g_web_svr = nullptr;

// Web Terminal Ring Buffer
#define TERM_RX_SIZE 2048
static uint8_t g_term_rx_buf[TERM_RX_SIZE];
static volatile uint16_t g_term_rx_w = 0;

static inline void term_rx_push(uint8_t b) {
  g_term_rx_buf[g_term_rx_w] = b;
  g_term_rx_w = (g_term_rx_w + 1) % TERM_RX_SIZE;
}

// Tello drone state
static WiFiUDP g_tello_udp;
static bool g_tello_init = false;
static bool g_tello_reson = false;
static const char* kTelloIP = "192.168.10.1";
static const uint16_t kTelloPort = 8889;
static String g_tello_queue[16];
static int g_tello_q_len = 0;

static void mj_reply_raw(const char* s) {
  if (!s) return;
  while (*s) {
    char c = *s++;
    term_rx_push((uint8_t)c);
    ij_push_key((unsigned char)c);
    if (c == '\n' && g_mj_spw_line > 0) delay(g_mj_spw_line);
    else if (g_mj_spw_char > 0) delay(g_mj_spw_char);
  }
}

static void mj_reply_line(const char* s) {
  mj_reply_raw(s);
  term_rx_push('\n');
  ij_push_key('\n');
}

static void mj_reply_comment(const String& s) {
  term_rx_push('\'');
  ij_push_key('\'');
  mj_reply_raw(s.c_str());
  term_rx_push('\n');
  ij_push_key('\n');
}

static bool ensure_spiffs(void) {
  if (!g_spiffs_ready) {
    g_spiffs_ready = SPIFFS.begin(true);
  }
  return g_spiffs_ready;
}

#if defined(IJ_SD_CS_PIN)
#if defined(IJ_SD_DEDICATED_SPI)
static SPIClass g_sd_spi(HSPI);
#endif

static void sd_wait_display(void) {
#if IJ_HAS_LCD
  M5.Display.waitDisplay();
#endif
}

static bool ensure_sd(bool force_reinit = false) {
  if (force_reinit && g_sd_ready) {
    SD.end();
    g_sd_ready = false;
  }
  if (!g_sd_ready) {
    sd_wait_display();
#if defined(IJ_SD_DEDICATED_SPI)
    g_sd_spi.begin(IJ_SD_SCK_PIN, IJ_SD_MISO_PIN, IJ_SD_MOSI_PIN, IJ_SD_CS_PIN);
    g_sd_ready = SD.begin(IJ_SD_CS_PIN, g_sd_spi, 20000000);
#else
    g_sd_ready = SD.begin(IJ_SD_CS_PIN, SPI, 20000000);
#endif
    if (!g_sd_ready) {
      mj_reply_comment("ERR: SD NOT FOUND");
    }
  }
  return g_sd_ready;
}

static String resolve_sd_path(const String& rawName) {
  String n = rawName;
  n.trim();
  if (n.length() == 0) n = "0";
  if (!n.startsWith("/")) n = "/" + n;
  int slash = n.lastIndexOf('/');
  String base = (slash >= 0) ? n.substring(slash + 1) : n;
  if (base.indexOf('.') < 0) {
    n += ".txt";
  }
  return n;
}
#endif

static bool g_apl_request = false;
static bool g_apl_scanning = false;
static uint32_t g_apl_scan_start_ms = 0;
static bool g_auto_sta_pending = false;
static bool g_auto_reg_scanning = false;
static uint32_t g_auto_sta_start_ms = 0;

static void ensure_wifi_sta(void) {
  wifi_mode_t m = WiFi.getMode();
  if (m == WIFI_AP || m == WIFI_AP_STA) {
    if (m != WIFI_AP_STA) {
      WiFi.mode(WIFI_AP_STA);
      delay(100);
    }
  } else if (m != WIFI_STA) {
    WiFi.mode(WIFI_STA);
    delay(250);
  }
}

static String normalize_url(const String& raw, bool ssl) {
  String u = raw;
  u.trim();
  if (!u.startsWith("http://") && !u.startsWith("https://")) {
    u = (ssl ? "https://" : "http://") + u;
  }
  if (g_mj_port_override > 0) {
    int scheme_end = u.indexOf("://");
    int host_start = (scheme_end >= 0) ? scheme_end + 3 : 0;
    int path_start = u.indexOf('/', host_start);
    String host_part = (path_start >= 0) ? u.substring(host_start, path_start) : u.substring(host_start);
    if (host_part.indexOf(':') < 0) {
      String rest = (path_start >= 0) ? u.substring(path_start) : "";
      u = u.substring(0, host_start) + host_part + ":" + String(g_mj_port_override) + rest;
    }
  }
  return u;
}

static void mj_register_ap_auto(const String& ssid, const String& pwd) {
  if (ssid.length() == 0) return;
  if (!g_mj_prefs.begin("mj_reg", false)) return;
  int empty_slot = -1;
  for (int i = 0; i < 8; i++) {
    String s = g_mj_prefs.getString(("s" + String(i)).c_str(), "");
    if (s == ssid) {
      g_mj_prefs.putString(("p" + String(i)).c_str(), pwd);
      g_mj_prefs.end();
      return;
    }
    if (empty_slot < 0 && s.length() == 0) empty_slot = i;
  }
  int target = (empty_slot >= 0) ? empty_slot : 7;
  g_mj_prefs.putString(("s" + String(target)).c_str(), ssid);
  g_mj_prefs.putString(("p" + String(target)).c_str(), pwd);
  g_mj_prefs.end();
}

static void mj_connect_sta(const String& ssid, const String& pwd) {
  g_auto_sta_pending = false;
  g_auto_reg_scanning = false;
  if (g_mj_prefs.begin("micjack", false)) {
    g_mj_prefs.putString("ssid", ssid);
    g_mj_prefs.putString("pwd", pwd);
    g_mj_prefs.end();
  }
  ensure_wifi_sta();
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid.c_str(), pwd.c_str());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) {
    delay(100);
  }
  if (WiFi.status() == WL_CONNECTED) {
    mj_register_ap_auto(ssid, pwd);
    mj_reply_comment("CONNECTED " + WiFi.localIP().toString());
  } else {
    mj_reply_comment("ERR: CONNECT TIMEOUT");
  }
}

static void mj_reply_http_body(String body) {
  body.replace("\r\n", "\n");
  if (body.startsWith("OK\n")) {
    body = body.substring(3);
  }
  if (body.endsWith("\nOK\n")) {
    body = body.substring(0, body.length() - 3);
  } else if (body.endsWith("\nOK")) {
    body = body.substring(0, body.length() - 2);
  }
  mj_reply_raw(body.c_str());
  if (!body.endsWith("\n")) ij_push_key('\n');
}

static void mj_http_get(const String& raw_url, bool ssl) {
  if (WiFi.status() != WL_CONNECTED) {
    mj_reply_comment("ERR: WiFi not connected");
    return;
  }
  g_mj_last_url = raw_url;
  g_mj_last_url.trim();
  String url = normalize_url(raw_url, ssl);
  HTTPClient http;
  http.setTimeout(10000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setUserAgent("MixJuice/1.0");
  bool ok = false;
  if (ssl) {
    WiFiClientSecure client;
    client.setInsecure();
    ok = http.begin(client, url);
    if (ok) {
      int code = http.GET();
      if (code > 0) {
        mj_reply_http_body(http.getString());
      } else {
        mj_reply_comment("ERR: HTTP " + String(code) + " (H:" + String(ESP.getFreeHeap()) + ")");
      }
      http.end();
    }
  } else {
    WiFiClient client;
    ok = http.begin(client, url);
    if (ok) {
      int code = http.GET();
      if (code > 0) {
        mj_reply_http_body(http.getString());
      } else {
        mj_reply_comment("ERR: HTTP " + String(code) + " (H:" + String(ESP.getFreeHeap()) + ")");
      }
      http.end();
    }
  }
  if (!ok) {
    mj_reply_comment("ERR: begin failed");
  }
}

static void mj_http_post(const String& raw_url, const String& body, bool ssl) {
  if (WiFi.status() != WL_CONNECTED) {
    mj_reply_comment("ERR: WiFi not connected");
    return;
  }
  String url = normalize_url(raw_url, ssl);
  HTTPClient http;
  http.setTimeout(10000);
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setUserAgent("MixJuice/1.0");
  bool ok = false;
  if (ssl) {
    WiFiClientSecure client;
    client.setInsecure();
    ok = http.begin(client, url);
    if (ok) {
      http.addHeader("Content-Type", g_mj_pct);
      int code = http.POST(body);
      if (code > 0) {
        String res = http.getString();
        mj_reply_raw(res.c_str());
        if (!res.endsWith("\n")) ij_push_key('\n');
      } else {
        mj_reply_comment("ERR: HTTP " + String(code));
      }
      http.end();
    }
  } else {
    WiFiClient client;
    ok = http.begin(client, url);
    if (ok) {
      http.addHeader("Content-Type", g_mj_pct);
      int code = http.POST(body);
      if (code > 0) {
        String res = http.getString();
        mj_reply_raw(res.c_str());
        if (!res.endsWith("\n")) ij_push_key('\n');
      } else {
        mj_reply_comment("ERR: HTTP " + String(code));
      }
      http.end();
    }
  }
  if (!ok) {
    mj_reply_comment("ERR: begin failed");
  }
}

static void tello_send(const String& cmd, bool show_res) {
  if (!g_tello_init) {
    g_tello_udp.begin(kTelloPort);
    g_tello_init = true;
  }
  g_tello_udp.beginPacket(kTelloIP, kTelloPort);
  g_tello_udp.print(cmd);
  g_tello_udp.endPacket();

  if (show_res || g_tello_reson) {
    uint32_t t0 = millis();
    while (millis() - t0 < 1500) {
      int pkt = g_tello_udp.parsePacket();
      if (pkt > 0) {
        String res = g_tello_udp.readString();
        res.trim();
        mj_reply_comment("TJ: " + res);
        return;
      }
      delay(10);
    }
    mj_reply_comment("TJ: TIMEOUT");
  }
}

static String translate_fp_cmd(const String& raw) {
  String s = raw;
  s.trim();
  String u = s;
  u.toUpperCase();
  if (u == "TO") return "takeoff";
  if (u == "LD") return "land";
  if (u == "EM") return "emergency";
  if (u.startsWith("U ")) return "up " + s.substring(2);
  if (u.startsWith("D ")) return "down " + s.substring(2);
  if (u.startsWith("F ")) return "forward " + s.substring(2);
  if (u.startsWith("B ")) return "back " + s.substring(2);
  if (u.startsWith("L ")) return "left " + s.substring(2);
  if (u.startsWith("R ")) return "right " + s.substring(2);
  if (u.startsWith("TR ")) return "cw " + s.substring(3);
  if (u.startsWith("TL ")) return "ccw " + s.substring(3);
  if (u.startsWith("FL ")) return "flip " + s.substring(3);
  return s;
}

static void mj_handle_tello(const String& arg, const String& argU) {
  if (argU == "INIT" || argU == "START") {
    g_tello_udp.begin(kTelloPort);
    g_tello_init = true;
    tello_send("command", true);
  } else if (argU == "CLOSE") {
    g_tello_udp.stop();
    g_tello_init = false;
    mj_reply_comment("TJ CLOSED");
  } else if (argU == "RESON") {
    g_tello_reson = true;
    mj_reply_comment("TJ RESON");
  } else if (argU == "RESOFF") {
    g_tello_reson = false;
    mj_reply_comment("TJ RESOFF");
  } else if (argU == "STATE") {
    WiFiUDP st_udp;
    st_udp.begin(8890);
    uint32_t t0 = millis();
    bool got = false;
    while (millis() - t0 < 1500) {
      int pkt = st_udp.parsePacket();
      if (pkt > 0) {
        String s = st_udp.readString();
        s.trim();
        mj_reply_comment(s);
        got = true;
        break;
      }
      delay(10);
    }
    st_udp.stop();
    if (!got) mj_reply_comment("TJ STATE TIMEOUT");
  } else if (argU == "QCLR") {
    g_tello_q_len = 0;
    mj_reply_comment("TJ QCLR");
  } else if (argU == "QRUN") {
    for (int i = 0; i < g_tello_q_len; i++) {
      tello_send(g_tello_queue[i], true);
      delay(50);
    }
    g_tello_q_len = 0;
  } else if (argU.startsWith("Q")) {
    if (g_tello_q_len < 16) {
      g_tello_queue[g_tello_q_len++] = translate_fp_cmd(arg.substring(1));
    }
  } else if (argU.startsWith("S ")) {
    tello_send(translate_fp_cmd(arg.substring(2)), true);
  } else {
    tello_send(translate_fp_cmd(arg), false);
  }
}

static const char kWebKbdHtml[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="ja"><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>IchigoJam-M5 Web Keyboard</title>
<style>
*{box-sizing:border-box;}
html,body{margin:0;padding:0;height:100%;overflow:hidden;background:#111827;color:#f9fafb;font-family:-apple-system,BlinkMacSystemFont,sans-serif;}
#app{display:flex;flex-direction:column;height:100dvh;padding:8px;gap:6px;}
.hdr{display:flex;justify-content:space-between;align-items:center;flex:none;}
h2{margin:0;font-size:14px;color:#60a5fa;}
.scrw{flex:1;min-height:60px;display:flex;align-items:center;justify-content:center;background:#000;border:1px solid #374151;border-radius:8px;overflow:hidden;}
canvas#scrCvs{width:100%;height:100%;object-fit:contain;image-rendering:pixelated;image-rendering:crisp-edges;}
pre#scr{width:100%;height:100%;background:#000;color:#4ade80;padding:6px;font-family:ui-monospace,Menlo,monospace;font-size:11px;line-height:1.08;overflow:auto;margin:0;display:none;}
.ctl{flex:none;display:flex;flex-direction:column;gap:6px;}
.row{display:flex;gap:5px;flex-wrap:nowrap;}
input#cmd{flex:1;min-width:120px;font-size:16px;padding:8px 10px;border-radius:8px;border:1px solid #4b5563;background:#1f2937;color:#fff;font-family:ui-monospace,Menlo,monospace;}
button{font-size:14px;padding:8px 10px;border:none;border-radius:8px;background:#374151;color:#fff;font-weight:600;touch-action:manipulation;}
button:active{background:#4b5563;}
button.pri{background:#2563eb;}
button.esc{background:#dc2626;}
button.run{background:#059669;}
.sym button{flex:1;padding:8px 4px;}
</style></head><body>
<div id="app">
  <div class="hdr">
    <h2>IchigoJam-M5 Web</h2>
    <div style="display:flex;gap:5px;">
      <button id="viewBtn" type="button" onclick="toggleView()">DOT</button>
      <button id="modeBtn" type="button" class="run" onclick="toggleLive()">Live:ON</button>
      <button type="button" class="pri" onclick="location.href='/ijkbl.html'">IchigoJam KB</button>
      <button type="button" onclick="document.getElementById('cmd').blur()">KB Close</button>
    </div>
  </div>
  <div class="scrw" onclick="cmdEl.blur()">
    <canvas id="scrCvs" width="256" height="192"></canvas>
    <pre id="scr">Loading...</pre>
  </div>
  <div class="ctl">
    <form class="row" onsubmit="sendLine();return false;">
      <input id="cmd" type="text" placeholder='Type here (Live)...' autocapitalize="off" autocorrect="off" autocomplete="off" spellcheck="false">
      <button class="pri" type="submit">↵</button>
    </form>
    <div class="row sym">
      <button class="run" onclick="sendStr('RUN\n')">RUN</button>
      <button onclick="sendStr('LIST\n')">LIST</button>
      <button onclick="sendStr('CLS\n')">CLS</button>
      <button class="esc" onclick="sendKey(27)">ESC</button>
      <button onclick="sendKey(8)">BS</button>
    </div>
    <div class="row sym">
      <button onclick="sendKey(28)">←</button>
      <button onclick="sendKey(30)">↑</button>
      <button onclick="sendKey(31)">↓</button>
      <button onclick="sendKey(29)">→</button>
      <button onclick="ins('&quot;')">"</button>
      <button onclick="ins(':')">:</button>
      <button onclick="ins('?')">?</button>
      <button onclick="sendKey(10)">↵</button>
    </div>
  </div>
</div>
<script>
const app=document.getElementById('app');
const cmdEl=document.getElementById('cmd');
let liveMode=true;
function fitVP(){
  if(window.visualViewport){
    app.style.height=window.visualViewport.height+'px';
    window.scrollTo(0,0);
  }
}
if(window.visualViewport){
  window.visualViewport.addEventListener('resize',fitVP);
  window.visualViewport.addEventListener('scroll',fitVP);
  fitVP();
}
function norm(s){return s.replace(/[\u201c\u201d]/g,'"').replace(/[\u2018\u2019]/g,"'").replace(/[\uffe5\\]/g,'\\');}
function toggleLive(){
  liveMode=!liveMode;
  const b=document.getElementById('modeBtn');
  b.textContent=liveMode?'Live:ON':'Line';
  b.className=liveMode?'run':'';
  cmdEl.placeholder=liveMode?'Type here (Live)...':'10 ?"HELLO":RUN';
  cmdEl.focus();
}
function ins(c){
  if(liveMode){sendStr(c);return;}
  cmdEl.value+=c;cmdEl.focus();
}
function handleNavKey(e){
  if(e.key==='Backspace'){e.preventDefault();sendKey(8);return true;}
  if(e.key==='Enter'){e.preventDefault();sendKey(10);return true;}
  if(e.key==='Escape'){e.preventDefault();sendKey(27);return true;}
  if(e.key==='Tab'){e.preventDefault();sendKey(9);return true;}
  if(e.key==='ArrowLeft'){e.preventDefault();sendKey(28);return true;}
  if(e.key==='ArrowRight'){e.preventDefault();sendKey(29);return true;}
  if(e.key==='ArrowUp'){e.preventDefault();sendKey(30);return true;}
  if(e.key==='ArrowDown'){e.preventDefault();sendKey(31);return true;}
  return false;
}
document.addEventListener('keydown',function(e){
  if(!liveMode||document.activeElement===cmdEl)return;
  if(e.metaKey||e.altKey)return;
  if(e.ctrlKey){
    if(e.key==='c'||e.key==='C'){e.preventDefault();sendKey(27);}
    return;
  }
  if(handleNavKey(e))return;
  if(e.key&&e.key.length===1){
    e.preventDefault();
    sendStr(norm(e.key));
  }
});
cmdEl.addEventListener('keydown',function(e){
  if(!liveMode)return;
  if(e.key==='Backspace'&&cmdEl.value===''){e.preventDefault();sendKey(8);return;}
  if(e.isComposing)return;
  if(e.ctrlKey&&(e.key==='c'||e.key==='C')){e.preventDefault();sendKey(27);return;}
  handleNavKey(e);
});
cmdEl.addEventListener('input',function(e){
  if(!liveMode||e.isComposing)return;
  const t=norm(cmdEl.value);
  if(t.length>0){cmdEl.value='';sendStr(t);}
});
cmdEl.addEventListener('compositionend',function(){
  if(!liveMode)return;
  const t=norm(cmdEl.value);
  if(t.length>0){cmdEl.value='';sendStr(t);}
});
async function sendLine(){
  if(liveMode){await sendKey(10);return;}
  const t=norm(cmdEl.value);
  cmdEl.value='';
  await fetch('/cmd?t='+encodeURIComponent(t));
  setTimeout(loadScr,120);
}
async function sendStr(s){
  await fetch('/cmd?t='+encodeURIComponent(s)+'&raw=1');
  setTimeout(loadScr,120);
}
async function sendKey(k){
  await fetch('/key?c='+k);
  setTimeout(loadScr,120);
}
let dotMode=true;
let fontRom=null;
const cvs=document.getElementById('scrCvs');
const ctx=cvs.getContext('2d');
const preEl=document.getElementById('scr');
function toggleView(){
  dotMode=!dotMode;
  document.getElementById('viewBtn').textContent=dotMode?'DOT':'TXT';
  cvs.style.display=dotMode?'block':'none';
  preEl.style.display=dotMode?'none':'block';
  loadScr();
}
async function ensureFont(){
  if(fontRom)return true;
  try{
    const r=await fetch('/font.bin');
    if(!r.ok)return false;
    fontRom=new Uint8Array(await r.arrayBuffer());
    return fontRom.length>=2048;
  }catch(e){return false;}
}
async function loadScr(){
  try{
    if(dotMode && await ensureFont()){
      const r=await fetch('/frame.bin');
      if(!r.ok)return;
      const b=new Uint8Array(await r.arrayBuffer());
      if(b.length<8)return;
      const sw=b[0],sh=b[1],cx=b[2],cy=b[3],flg=b[4],pcgS=b[5],pcgC=b[6];
      const W=sw*8,H=sh*8;
      if(cvs.width!==W||cvs.height!==H){cvs.width=W;cvs.height=H;}
      const img=ctx.createImageData(W,H);
      const d=img.data;
      const inv=(flg&2)!==0;
      const blk=(flg&1)!==0 && (((Date.now()/400)|0)%2===0);
      const pcgOff=8+sw*sh;
      for(let y=0;y<sh;y++){
        for(let x=0;x<sw;x++){
          const ch=b[8+y*sw+x];
          const cur=blk && x===cx && y===cy;
          const isPcg=(ch>=pcgS && (ch-pcgS)<pcgC);
          const gOff=isPcg?(pcgOff+(ch-pcgS)*8):(ch*8);
          const gSrc=isPcg?b:fontRom;
          for(let row=0;row<8;row++){
            const bits=gSrc[gOff+row];
            const py=y*8+row;
            for(let col=0;col<8;col++){
              const on=(((bits&(0x80>>col))!==0) !== inv) !== cur;
              const p=(py*W+x*8+col)*4;
              const v=on?255:0;
              d[p]=v;d[p+1]=v;d[p+2]=v;d[p+3]=255;
            }
          }
        }
      }
      ctx.putImageData(img,0,0);
      return;
    }
    const r=await fetch('/screen');
    if(r.ok){
      preEl.textContent=await r.text();
      preEl.scrollTop=preEl.scrollHeight;
    }
  }catch(e){}
}
loadScr();
setInterval(loadScr,250);
</script></body></html>)rawliteral";

static bool g_svr_started_ap = false;
static bool g_softap_active = false;
static bool g_mdns_started = false;

static void mj_start_mdns(void) {
  if (g_mdns_started) {
    MDNS.end();
    g_mdns_started = false;
  }
  if (MDNS.begin("micjack")) {
    MDNS.addService("http", "tcp", 80);
    g_mdns_started = true;
  }
}

static void mj_start_web_server(bool silent = false) {
  if (WiFi.status() != WL_CONNECTED) {
    g_auto_sta_pending = false;
    g_auto_reg_scanning = false;
    if (WiFi.getMode() != WIFI_AP_STA) {
      WiFi.mode(WIFI_AP_STA);
      delay(200);
    }
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false);
    delay(100);
    if (!g_softap_active || WiFi.softAPSSID().length() == 0) {
      g_softap_active = WiFi.softAP("IchigoJam-M5");
    }
    g_svr_started_ap = true;
    delay(150);
  } else {
    g_svr_started_ap = false;
  }
  if (!g_web_svr) {
    g_web_svr = new WebServer(80);
    g_web_svr->on("/", []() {
      if (g_web_svr->args() > 0) {
        String q = g_web_svr->argName(0);
        if (g_web_svr->arg(0).length() > 0) {
          q += "=" + g_web_svr->arg(0);
        }
        mj_reply_line(q.c_str());
        g_web_svr->send(200, "text/plain", "OK: " + q);
      } else {
        g_web_svr->send_P(200, "text/html", (const char*)kIndexHtml, kIndexHtmlLen);
      }
    });
    g_web_svr->on("/index.html", []() {
      g_web_svr->send_P(200, "text/html", (const char*)kIndexHtml, kIndexHtmlLen);
    });
    g_web_svr->on("/term", []() {
      g_web_svr->send_P(200, "text/html", (const char*)kTermHtml, kTermHtmlLen);
    });
    g_web_svr->on("/term.html", []() {
      g_web_svr->send_P(200, "text/html", (const char*)kTermHtml, kTermHtmlLen);
    });
    g_web_svr->on("/keyboard.html", []() {
      g_web_svr->send_P(200, "text/html", (const char*)kKeyboardHtml, kKeyboardHtmlLen);
    });
    g_web_svr->on("/term/poll", []() {
      uint16_t r = 0;
      if (g_web_svr->hasArg("r")) r = (uint16_t)(g_web_svr->arg("r").toInt() % TERM_RX_SIZE);
      uint16_t w = g_term_rx_w;
      uint16_t avail = (w + TERM_RX_SIZE - r) % TERM_RX_SIZE;
      if (avail > 512) avail = 512;
      String hexOut;
      hexOut.reserve(avail * 2);
      const char hx[] = "0123456789ABCDEF";
      uint16_t pos = r;
      for (uint16_t i = 0; i < avail; i++) {
        uint8_t b = g_term_rx_buf[pos];
        hexOut += hx[b >> 4];
        hexOut += hx[b & 0x0F];
        pos = (pos + 1) % TERM_RX_SIZE;
      }
      static uint8_t s_term_hb = 0;
      s_term_hb++;
      String json = "{\"ok\":1,\"w\":" + String(pos) + ",\"hb\":" + String(s_term_hb) + ",\"hex\":\"" + hexOut + "\"}";
      g_web_svr->sendHeader("Cache-Control", "no-store");
      g_web_svr->send(200, "application/json", json);
    });
    g_web_svr->on("/term/send", []() {
      String h = g_web_svr->arg("h");
      int n = h.length();
      for (int i = 0; i + 1 < n; i += 2) {
        auto hv = [](char c) -> int {
          if (c >= '0' && c <= '9') return c - '0';
          if (c >= 'a' && c <= 'f') return c - 'a' + 10;
          if (c >= 'A' && c <= 'F') return c - 'A' + 10;
          return -1;
        };
        int v1 = hv(h[i]), v2 = hv(h[i + 1]);
        if (v1 >= 0 && v2 >= 0) {
          uint8_t b = (uint8_t)((v1 << 4) | v2);
          Serial1.write(b);
          if (b == '\n' || b == '\r') {
            unsigned long t0 = millis();
            while (millis() - t0 < 15) {
              while (Serial1.available()) ij_micjack_feed_byte((uint8_t)Serial1.read());
              delay(1);
            }
          } else {
            delayMicroseconds(200);
          }
        }
      }
      g_web_svr->sendHeader("Cache-Control", "no-store");
      g_web_svr->send(200, "application/json", "{\"ok\":1}");
    });
    g_web_svr->on("/term/files", []() {
      ensure_spiffs();
      if (g_web_svr->hasArg("get")) {
        String name = g_web_svr->arg("get");
        name.replace("..", "");
        name.replace("\\", "/");
        if (!name.startsWith("/")) name = "/" + name;
        if (!SPIFFS.exists(name)) {
          g_web_svr->send(404, "text/plain", "Not Found");
          return;
        }
        File f = SPIFFS.open(name, "r");
        g_web_svr->streamFile(f, "text/plain");
        f.close();
        return;
      }
      String json = "{\"ok\":1,\"files\":[";
      bool first = true;
      File root = SPIFFS.open("/");
      if (root && root.isDirectory()) {
        File entry = root.openNextFile();
        while (entry) {
          if (!entry.isDirectory()) {
            String nm = String(entry.name());
            int slash = nm.lastIndexOf('/');
            if (slash >= 0) nm = nm.substring(slash + 1);
            if (!first) json += ",";
            json += "\"" + nm + "\"";
            first = false;
          }
          entry = root.openNextFile();
        }
      }
      json += "]}";
      g_web_svr->sendHeader("Cache-Control", "no-store");
      g_web_svr->send(200, "application/json", json);
    });
    g_web_svr->on("/ijkbl.html", []() {
      g_web_svr->send_P(200, "text/html", (const char*)kIjkblHtml, kIjkblHtmlLen);
    });
    g_web_svr->on("/Ichigojam-for-Display-1.4.ttf", []() {
      g_web_svr->sendHeader("Cache-Control", "public, max-age=86400");
      g_web_svr->send_P(200, "font/ttf", (const char*)kIJFontTtf, kIJFontTtfLen);
    });
    g_web_svr->on("/cmd", []() {
      String t = g_web_svr->hasArg("t") ? g_web_svr->arg("t") : "";
      if (g_web_svr->hasArg("raw")) {
        mj_reply_raw(t.c_str());
      } else {
        mj_reply_line(t.c_str());
      }
      g_web_svr->send(200, "text/plain", "OK");
    });
    g_web_svr->on("/key", []() {
      if (g_web_svr->hasArg("c")) {
        int code = g_web_svr->arg("c").toInt();
        if (code >= 0 && code <= 255) ij_push_key((unsigned char)code);
      }
      g_web_svr->send(200, "text/plain", "OK");
    });
    g_web_svr->on("/font.bin", []() {
      g_web_svr->sendHeader("Cache-Control", "public, max-age=86400");
      g_web_svr->send_P(200, "application/octet-stream", (const char*)kFontBin, kFontBinLen);
    });
    g_web_svr->on("/frame.bin", []() {
      const uint8_t* v = ij_get_vram();
      int sw = ij_get_screen_w();
      int sh = ij_get_screen_h();
      if (!v || sw <= 0 || sw > 32 || sh <= 0 || sh > 24) {
        g_web_svr->send(200, "application/octet-stream", "");
        return;
      }
      int cx = ij_get_cursor_x();
      int cy = ij_get_cursor_y();
      uint8_t flags = (ij_get_cursor_flg() ? 1 : 0) | (ij_get_screen_invert() ? 2 : 0);
      int pcg_start = ij_get_pcg_start();
      if (pcg_start < 0) pcg_start = 0;
      if (pcg_start > 256) pcg_start = 256;
      int pcg_cnt = 256 - pcg_start;
      if (pcg_cnt > 64) pcg_cnt = 64;
      uint8_t buf[8 + 32 * 24 + 64 * 8];
      buf[0] = (uint8_t)sw;
      buf[1] = (uint8_t)sh;
      buf[2] = (cx >= 0 && cx < 255) ? (uint8_t)cx : 255;
      buf[3] = (cy >= 0 && cy < 255) ? (uint8_t)cy : 255;
      buf[4] = flags;
      buf[5] = (uint8_t)pcg_start;
      buf[6] = (uint8_t)pcg_cnt;
      buf[7] = 0;
      int vram_bytes = sw * sh;
      memcpy(&buf[8], v, (size_t)vram_bytes);
      const uint8_t* pcg = ij_get_pcg_ram();
      if (pcg && pcg_cnt > 0) {
        memcpy(&buf[8 + vram_bytes], pcg, (size_t)(pcg_cnt * 8));
      } else if (pcg_cnt > 0) {
        memset(&buf[8 + vram_bytes], 0, (size_t)(pcg_cnt * 8));
      }
      g_web_svr->send_P(200, "application/octet-stream", (const char*)buf, (size_t)(8 + vram_bytes + pcg_cnt * 8));
    });
    g_web_svr->on("/screen", []() {
      const uint8_t* v = ij_get_vram();
      int sw = ij_get_screen_w();
      int sh = ij_get_screen_h();
      if (!v || sw <= 0 || sw > 32 || sh <= 0 || sh > 24) {
        g_web_svr->send(200, "text/plain", "");
        return;
      }
      String out;
      out.reserve((sw + 1) * sh);
      for (int y = 0; y < sh; y++) {
        for (int x = 0; x < sw; x++) {
          uint8_t ch = v[y * sw + x];
          out += (ch >= 0x20 && ch <= 0x7E) ? (char)ch : ((ch == 0 || ch == ' ') ? ' ' : '.');
        }
        out += '\n';
      }
      g_web_svr->send(200, "text/plain; charset=utf-8", out);
    });
    g_web_svr->onNotFound([]() {
      String u = g_web_svr->uri();
      if (u.startsWith("/ijcmd/")) {
        String cmd = u.substring(7);
        cmd.replace("%20", " ");
        cmd.replace("%3Cbr%20/%3E", "\n");
        cmd.replace("%3Cbr%3E", "\n");
        mj_reply_line(cmd.c_str());
        g_web_svr->send(200, "text/plain", "OK");
        return;
      }
      if (u.startsWith("/ijkey/") || u.startsWith("/ijctr/")) {
        int keyval = u.substring(7).toInt();
        if (keyval < 0) keyval = 63;
        else if (keyval > 255) keyval -= 256;
        ij_push_key((unsigned char)(keyval & 0xFF));
        g_web_svr->send(200, "text/plain", "OK");
        return;
      }
      if (u.startsWith("/?")) u = u.substring(2);
      g_web_svr->send(200, "text/plain", "MicJack-M5");
    });
  }
  g_web_svr->begin();
  mj_start_mdns();
  if (!silent) {
    IPAddress ip = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP() : WiFi.softAPIP();
    mj_reply_comment("SVR STARTED " + ip.toString() + " (http://micjack.local/)");
  }
}

static void mj_handle_command(const String& cmd_raw) {
  String cmd = cmd_raw;
  cmd.trim();

  // Finish SPIFFS LIST capture for MJ SAVE
  if (g_mj_saving) {
    if (!g_mj_save_started) {
      if (cmd.equalsIgnoreCase("LIST")) {
        g_mj_save_started = true;
      }
      return;
    }
    if (cmd == "OK") {
      bool to_sd = g_mj_save_to_sd;
      g_mj_saving = false;
      g_mj_save_started = false;
      g_mj_save_to_sd = false;
      if (to_sd) {
#if defined(IJ_SD_CS_PIN)
        if (ensure_sd()) {
          sd_wait_display();
          File f = SD.open(g_mj_save_path.c_str(), FILE_WRITE);
          if (f) {
            f.print(g_mj_save_buf);
            int sz = g_mj_save_buf.length();
            f.close();
            mj_reply_comment("SD SAVED " + g_mj_save_path + " (" + String(sz) + "B)");
          } else {
            mj_reply_comment("ERR: SD SAVE FAIL");
          }
        }
#else
        mj_reply_comment("ERR: NO SD ON THIS BOARD");
#endif
      } else if (ensure_spiffs()) {
        SPIFFS.mkdir("/files");
        File f = SPIFFS.open(g_mj_save_path.c_str(), "w");
        if (f) {
          f.print(g_mj_save_buf);
          int sz = g_mj_save_buf.length();
          f.close();
          mj_reply_comment("SAVED " + String(sz) + "B");
        } else {
          mj_reply_comment("ERR: SAVE FAIL");
        }
      }
      g_mj_save_buf = "";
      return;
    }
    if (cmd.length() > 0) {
      g_mj_save_buf += cmd_raw + "\n";
    }
    return;
  }

  if (g_mj_posting) {
    if (cmd.equalsIgnoreCase("MJ POST END") || cmd.equalsIgnoreCase("MJ POSTS END")) {
      g_mj_posting = false;
      mj_http_post(g_mj_post_url, g_mj_post_body, g_mj_post_ssl);
      g_mj_post_body = "";
      return;
    }
    if (cmd.equalsIgnoreCase("MJ POST CANCEL") || cmd.equalsIgnoreCase("MJ POSTS CANCEL") ||
        cmd.equalsIgnoreCase("MJ POST STOP") || cmd.equalsIgnoreCase("MJ POSTS STOP") ||
        cmd.equalsIgnoreCase("MJ POST ESC") || cmd.equalsIgnoreCase("MJ POSTS ESC")) {
      g_mj_posting = false;
      g_mj_post_body = "";
      mj_reply_comment("POST CANCELED");
      return;
    }
    if (g_mj_post_body.length() > 0) g_mj_post_body += "\n";
    g_mj_post_body += cmd_raw;
    return;
  }

  String upper = cmd;
  upper.toUpperCase();

  bool is_mj = upper.startsWith("MJ ");
  bool is_tj = upper.startsWith("TJ ");
  bool is_fp = upper.startsWith("FP ");
  bool is_bj = (upper == "BJ" || upper.startsWith("BJ "));
  if (is_bj) {
    String sub = (cmd.length() > 3) ? cmd.substring(3) : "";
    ij_ble_kbd_handle_cmd(sub);
    return;
  }
  if (!is_mj && !is_tj && !is_fp) return;

  String arg = cmd.substring(3);
  arg.trim();
  String argU = arg;
  argU.toUpperCase();

  // TJ / FP commands (except Wi-Fi aliases APC/APD/APL/APS/RGA/RGC/RGL/RGD)
  if (is_tj || is_fp) {
    if (!(argU == "APS" || argU == "APD" || argU == "APL" || argU == "APC" ||
          argU.startsWith("APC ") || argU == "RGL" ||
          argU.startsWith("RGA ") || argU.startsWith("RGC ") || argU.startsWith("RGD "))) {
      mj_handle_tello(arg, argU);
      return;
    }
  }

  if (argU == "MJVER") {
    mj_reply_comment("MicJack-M5 1.4");
  } else if (argU == "VER") {
    mj_reply_comment("1.4.0");
  } else if (argU == "APS S") {
    if (WiFi.status() == WL_CONNECTED) {
      mj_reply_comment(WiFi.SSID());
    } else {
      mj_reply_comment("");
    }
  } else if (argU == "APS" || argU == "APC") {
    if (WiFi.status() == WL_CONNECTED) {
      mj_reply_comment("1 (" + WiFi.localIP().toString() + ")");
    } else if (argU == "APC") {
      if (g_mj_prefs.begin("micjack", true)) {
        String s = g_mj_prefs.getString("ssid", "");
        String p = g_mj_prefs.getString("pwd", "");
        g_mj_prefs.end();
        if (s.length() > 0) {
          mj_connect_sta(s, p);
          return;
        }
      }
      mj_reply_comment("0");
    } else {
      mj_reply_comment("0");
    }
  } else if (argU == "LIP") {
    mj_reply_comment(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "0.0.0.0");
  } else if (argU == "MAC" || argU == "MACADDR") {
    mj_reply_comment("MAC Address: " + WiFi.macAddress());
  } else if (argU == "SSID") {
    if (g_mj_prefs.begin("micjack", true)) {
      String s = g_mj_prefs.getString("ssid", "");
      g_mj_prefs.end();
      mj_reply_comment(s);
    }
  } else if (argU.startsWith("SSID ")) {
    String s = arg.substring(5);
    s.trim();
    if (g_mj_prefs.begin("micjack", false)) {
      g_mj_prefs.putString("ssid", s);
      g_mj_prefs.end();
    }
    mj_reply_comment("SSID: " + s);
  } else if (argU == "PWD") {
    if (g_mj_prefs.begin("micjack", true)) {
      String p = g_mj_prefs.getString("pwd", "");
      g_mj_prefs.end();
      mj_reply_comment(p);
    }
  } else if (argU.startsWith("PWD ")) {
    String p = arg.substring(4);
    p.trim();
    if (g_mj_prefs.begin("micjack", false)) {
      g_mj_prefs.putString("pwd", p);
      g_mj_prefs.end();
    }
    mj_reply_comment("PWD SET");
  } else if (argU == "SOFTAP") {
    mj_reply_comment("AP:" + WiFi.softAPSSID() + " IP:" + WiFi.softAPIP().toString());
  } else if (argU.startsWith("SOFTAP ")) {
    String rest = arg.substring(7);
    rest.trim();
    int sp = rest.indexOf(' ');
    String ap_ssid = (sp >= 0) ? rest.substring(0, sp) : rest;
    String ap_pass = (sp >= 0) ? rest.substring(sp + 1) : "";
    ap_ssid.trim();
    ap_pass.trim();
    WiFi.mode(WIFI_AP_STA);
    bool ok = (ap_pass.length() >= 8)
      ? WiFi.softAP(ap_ssid.c_str(), ap_pass.c_str())
      : WiFi.softAP(ap_ssid.c_str());
    if (ok) {
      g_softap_active = true;
      mj_reply_comment("AP:" + ap_ssid + " IP:" + WiFi.softAPIP().toString());
    } else {
      mj_reply_comment("ERR: SOFTAP FAIL");
    }
  } else if (argU.startsWith("RGA ")) {
    String rest = arg.substring(4);
    rest.trim();
    int sp1 = rest.indexOf(' ');
    int sp2 = (sp1 >= 0) ? rest.indexOf(' ', sp1 + 1) : -1;
    if (sp1 > 0) {
      int slot = rest.substring(0, sp1).toInt();
      if (slot >= 0 && slot < 8) {
        String s = (sp2 > sp1) ? rest.substring(sp1 + 1, sp2) : rest.substring(sp1 + 1);
        String p = (sp2 > sp1) ? rest.substring(sp2 + 1) : "";
        s.trim();
        p.trim();
        if (g_mj_prefs.begin("mj_reg", false)) {
          g_mj_prefs.putString(("s" + String(slot)).c_str(), s);
          g_mj_prefs.putString(("p" + String(slot)).c_str(), p);
          g_mj_prefs.end();
        }
        mj_reply_comment("RGA " + String(slot) + ":" + s);
      }
    }
  } else if (argU.startsWith("RGC ")) {
    int slot = arg.substring(4).toInt();
    if (slot >= 0 && slot < 8 && g_mj_prefs.begin("mj_reg", true)) {
      String s = g_mj_prefs.getString(("s" + String(slot)).c_str(), "");
      String p = g_mj_prefs.getString(("p" + String(slot)).c_str(), "");
      g_mj_prefs.end();
      if (s.length() > 0) mj_connect_sta(s, p);
      else mj_reply_comment("ERR: EMPTY SLOT");
    }
  } else if (argU == "RGL") {
    if (g_mj_prefs.begin("mj_reg", true)) {
      for (int i = 0; i < 8; i++) {
        String s = g_mj_prefs.getString(("s" + String(i)).c_str(), "");
        if (s.length() > 0) mj_reply_comment(String(i) + ":" + s);
      }
      g_mj_prefs.end();
    }
  } else if (argU.startsWith("RGD ")) {
    int slot = arg.substring(4).toInt();
    if (slot >= 0 && slot < 8 && g_mj_prefs.begin("mj_reg", false)) {
      g_mj_prefs.remove(("s" + String(slot)).c_str());
      g_mj_prefs.remove(("p" + String(slot)).c_str());
      g_mj_prefs.end();
      mj_reply_comment("RGD " + String(slot));
    }
  } else if (argU == "APD") {
    WiFi.disconnect(false);
    mj_reply_comment("DISCONNECTED");
  } else if (argU == "APL") {
    g_apl_request = true;
  } else if (argU.startsWith("APC ")) {
    String rest = arg.substring(4);
    rest.trim();
    String ssid = "";
    String pwd = "";
    bool in_pwd = false;
    for (size_t i = 0; i < rest.length(); i++) {
      char c = rest[i];
      if (!in_pwd && c == '\\' && i + 1 < rest.length() && (rest[i + 1] == ' ' || rest[i + 1] == '\\')) {
        ssid += rest[++i];
      } else if (!in_pwd && c == ' ') {
        in_pwd = true;
      } else if (!in_pwd) {
        ssid += c;
      } else {
        if (c == '\\' && i + 1 < rest.length() && (rest[i + 1] == ' ' || rest[i + 1] == '\\')) {
          pwd += rest[++i];
        } else {
          pwd += c;
        }
      }
    }
    ssid.trim();
    pwd.trim();
    if (ssid.length() == 1 && ssid[0] >= '0' && ssid[0] <= '9') {
      int apn = ssid[0] - '0';
      if (g_aplist[apn].length() > 0) ssid = g_aplist[apn];
    }
    mj_connect_sta(ssid, pwd);
  } else if (argU.startsWith("APCHEX ")) {
    String rest = arg.substring(7);
    rest.trim();
    int sp = rest.indexOf(' ');
    String hex_ssid = (sp > 0) ? rest.substring(0, sp) : rest;
    String hex_pwd = (sp > 0) ? rest.substring(sp + 1) : "";
    hex_ssid.trim();
    hex_pwd.trim();
    String ssid = "";
    String pwd = "";
    if (hex_ssid.length() == 0 || !mj_decode_hex(hex_ssid, ssid) ||
        (hex_pwd.length() > 0 && !mj_decode_hex(hex_pwd, pwd))) {
      mj_reply_comment("ERR: INVALID HEX");
    } else {
      mj_connect_sta(ssid, pwd);
    }
  } else if (argU == "GETHOME") {
    mj_http_get(g_mj_home, false);
  } else if (argU.startsWith("GETHOME ")) {
    g_mj_home = arg.substring(8);
    g_mj_home.trim();
    if (g_mj_prefs.begin("micjack", false)) {
      g_mj_prefs.putString("home", g_mj_home);
      g_mj_prefs.end();
    }
    mj_reply_comment("HOME: " + g_mj_home);
  } else if (argU == "GETSHOME") {
    mj_http_get(g_mj_home, true);
  } else if (argU.startsWith("GETSHOME ")) {
    g_mj_home = arg.substring(9);
    g_mj_home.trim();
    if (g_mj_prefs.begin("micjack", false)) {
      g_mj_prefs.putString("home", g_mj_home);
      g_mj_prefs.end();
    }
    mj_reply_comment("HOME: " + g_mj_home);
  } else if (argU == "GETLAST") {
    mj_http_get(g_mj_last_url, false);
  } else if (argU == "GETSLAST") {
    mj_http_get(g_mj_last_url, true);
  } else if (argU == "PROXY") {
    g_mj_proxy_host = "";
    g_mj_proxy_port = 0;
    mj_reply_comment("PROXY CLEARED");
  } else if (argU.startsWith("PROXY ")) {
    String p = arg.substring(6);
    p.trim();
    int col = p.indexOf(':');
    if (col >= 0) {
      g_mj_proxy_host = p.substring(0, col);
      g_mj_proxy_port = (uint16_t)p.substring(col + 1).toInt();
    } else {
      g_mj_proxy_host = p;
      g_mj_proxy_port = 80;
    }
    mj_reply_comment("PROXY: " + g_mj_proxy_host + ":" + String(g_mj_proxy_port));
  } else if (argU == "PORT") {
    mj_reply_comment(String(g_mj_port_override));
  } else if (argU.startsWith("PORT ")) {
    g_mj_port_override = (uint16_t)arg.substring(5).toInt();
    mj_reply_comment("PORT: " + String(g_mj_port_override));
  } else if (argU == "PCT") {
    g_mj_pct = "application/x-www-form-urlencoded";
    mj_reply_comment("PCT RESET");
  } else if (argU.startsWith("PCT ")) {
    String ct = arg.substring(4);
    ct.trim();
    g_mj_pct = ct.length() > 0 ? ct : "application/x-www-form-urlencoded";
    mj_reply_comment("PCT: " + g_mj_pct);
  } else if (argU == "SPW") {
    g_mj_spw_char = 0;
    g_mj_spw_line = 0;
    mj_reply_comment("SPW 0 0");
  } else if (argU.startsWith("SPW ")) {
    String rest = arg.substring(4);
    rest.trim();
    int sp = rest.indexOf(' ');
    if (sp >= 0) {
      g_mj_spw_char = rest.substring(0, sp).toInt();
      g_mj_spw_line = rest.substring(sp + 1).toInt();
    } else {
      g_mj_spw_char = rest.toInt();
      g_mj_spw_line = g_mj_spw_char;
    }
    mj_reply_comment("SPW " + String(g_mj_spw_char) + " " + String(g_mj_spw_line));
  } else if (argU.startsWith("GETS ")) {
    mj_http_get(arg.substring(5), true);
  } else if (argU.startsWith("GET ")) {
    mj_http_get(arg.substring(4), false);
  } else if (argU.startsWith("GKP ")) {
    String id = arg.substring(4);
    id.trim();
    mj_http_get("kidspod.club/mj/" + id, true);
  } else if (argU == "GSP") {
    mj_http_get("https://micutil.github.io/MicJack/samples/index.txt", true);
  } else if (argU.startsWith("GSP ")) {
    String name = arg.substring(4);
    name.trim();
    name.toLowerCase();
    if (!name.endsWith(".bas") && !name.endsWith(".txt")) name += ".bas";
    mj_http_get("https://micutil.github.io/MicJack/samples/" + name, true);
  } else if (argU.startsWith("PKP ")) {
    String id = arg.substring(4);
    id.trim();
    g_mj_post_url = "kidspod.club/mj/" + id;
    g_mj_post_body = "";
    g_mj_post_ssl = true;
    g_mj_posting = true;
    mj_reply_line("LIST");
  } else if (argU.startsWith("POSTS START ")) {
    g_mj_post_url = arg.substring(12);
    g_mj_post_body = "";
    g_mj_post_ssl = true;
    g_mj_posting = true;
  } else if (argU.startsWith("POST START ")) {
    g_mj_post_url = arg.substring(11);
    g_mj_post_body = "";
    g_mj_post_ssl = false;
    g_mj_posting = true;
  } else if (argU == "SVR" || argU == "SERVER") {
    mj_start_web_server();
  } else if (argU == "SVR STOP" || argU == "SERVER STOP") {
    if (g_web_svr) {
      g_web_svr->stop();
    }
    if (g_mdns_started) {
      MDNS.end();
      g_mdns_started = false;
    }
    if (g_svr_started_ap) {
      WiFi.softAPdisconnect(true);
      g_svr_started_ap = false;
      g_softap_active = false;
    }
    mj_reply_comment("SVR STOP");
  } else if (argU == "VOL" || argU.startsWith("VOL ")) {
    if (argU == "VOL") {
      mj_reply_comment("VOL " + String(ij_sound_get_vol()));
    } else {
      int v = arg.substring(4).toInt();
      ij_sound_set_vol(v);
      mj_reply_comment("VOL " + String(ij_sound_get_vol()));
    }
  } else if (argU == "UDP START" || argU.startsWith("UDP START ")) {
    uint16_t lp = 20001;
    if (argU.length() > 10) lp = (uint16_t)arg.substring(10).toInt();
    if (lp == 0) lp = 20001;
    g_udp_local_port = lp;
    g_udp.begin(g_udp_local_port);
    g_udp_started = true;
    mj_reply_comment("UDP START " + String(g_udp_local_port));
  } else if (argU == "TCP CLOSE") {
    g_tcp_client.stop();
    g_tcp_mode = false;
    mj_reply_comment("TCP CLOSED");
  } else if (argU.startsWith("TCP ")) {
    if (WiFi.status() != WL_CONNECTED) {
      mj_reply_comment("ERR: WIFI NOT CONNECTED");
    } else {
      String rest = arg.substring(4);
      rest.trim();
      int sp = rest.indexOf(' ');
      if (sp <= 0) {
        mj_reply_comment("ERR: TCP <HOST> <PORT>");
      } else {
        String host = rest.substring(0, sp);
        uint16_t port = (uint16_t)rest.substring(sp + 1).toInt();
        host.trim();
        g_tcp_client.stop();
        if (port > 0 && g_tcp_client.connect(host.c_str(), port)) {
          g_tcp_mode = true;
          mj_reply_comment("TCP CONNECTED");
        } else {
          g_tcp_mode = false;
          mj_reply_comment("ERR: TCP CONNECT FAIL");
        }
      }
    }
  } else if (argU == "SLEEP" || argU.startsWith("SLEEP ")) {
    int sec = (argU.length() > 6) ? arg.substring(6).toInt() : 0;
    if (sec < 0) sec = 0;
    if (sec > 4000) sec = 4000;
    mj_reply_comment("SLEEP " + String(sec) + "s");
    delay(50);
    if (sec > 0) {
      esp_sleep_enable_timer_wakeup((uint64_t)sec * 1000000ULL);
    }
    esp_deep_sleep_start();
  } else if (argU == "UDP STOP") {
    g_udp.stop();
    g_udp_started = false;
    mj_reply_comment("UDP STOP");
  } else if (argU.startsWith("UDP MSG ")) {
    String msg = arg.substring(8);
    if (WiFi.status() == WL_CONNECTED && g_udp_remote_ip.length() > 0) {
      if (!g_udp_started) { g_udp.begin(g_udp_local_port); g_udp_started = true; }
      g_udp.beginPacket(g_udp_remote_ip.c_str(), g_udp_remote_port);
      g_udp.print(msg);
      g_udp.endPacket();
      mj_reply_comment("UDP OK");
    } else {
      mj_reply_comment("ERR: UDP NO TARGET");
    }
  } else if (argU.startsWith("UDP ")) {
    if (WiFi.status() != WL_CONNECTED) {
      mj_reply_comment("ERR: WiFi not connected");
      return;
    }
    String rest = arg.substring(4);
    rest.trim();
    int sp1 = rest.indexOf(' ');
    int sp2 = (sp1 >= 0) ? rest.indexOf(' ', sp1 + 1) : -1;
    if (sp1 > 0 && sp2 > sp1 && rest.indexOf('.') >= 0) {
      g_udp_remote_ip = rest.substring(0, sp1);
      g_udp_remote_port = (uint16_t)rest.substring(sp1 + 1, sp2).toInt();
      String msg = rest.substring(sp2 + 1);
      if (!g_udp_started) { g_udp.begin(g_udp_local_port); g_udp_started = true; }
      if (g_udp.beginPacket(g_udp_remote_ip.c_str(), g_udp_remote_port)) {
        g_udp.print(msg);
        g_udp.endPacket();
        mj_reply_comment("UDP OK");
      } else {
        mj_reply_comment("ERR: UDP FAIL");
      }
    } else if (g_udp_remote_ip.length() > 0) {
      if (!g_udp_started) { g_udp.begin(g_udp_local_port); g_udp_started = true; }
      g_udp.beginPacket(g_udp_remote_ip.c_str(), g_udp_remote_port);
      g_udp.print(rest);
      g_udp.endPacket();
      mj_reply_comment("UDP OK");
    }
  } else if (argU == "SAVE" || argU.startsWith("SAVE ") || (argU.startsWith("SAVE") && isDigit(argU[4]))) {
    String name = (argU.length() > 4) ? arg.substring(4) : "0";
    name.trim();
    if (name.length() == 0) name = "0";
    g_mj_save_path = "/files/" + name + ".txt";
    g_mj_save_buf = "";
    g_mj_save_started = false;
    g_mj_saving = true;
    mj_reply_line("LIST");
  } else if (argU == "LOAD" || argU.startsWith("LOAD ") || (argU.startsWith("LOAD") && isDigit(argU[4]))) {
    String name = (argU.length() > 4) ? arg.substring(4) : "0";
    name.trim();
    if (name.length() == 0) name = "0";
    if (ensure_spiffs()) {
      File f = SPIFFS.open(("/files/" + name + ".txt").c_str(), "r");
      if (f) {
        mj_reply_line("NEW");
        String content = f.readString();
        f.close();
        mj_reply_raw(content.c_str());
        if (!content.endsWith("\n")) ij_push_key('\n');
      } else {
        mj_reply_comment("ERR: NOT FOUND");
      }
    }
  } else if (argU == "DELETE" || argU.startsWith("DELETE ") || (argU.startsWith("DELETE") && isDigit(argU[6]))) {
    String name = (argU.length() > 6) ? arg.substring(6) : "0";
    name.trim();
    if (name.length() == 0) name = "0";
    if (ensure_spiffs()) {
      bool ok = SPIFFS.remove(("/files/" + name + ".txt").c_str());
      mj_reply_comment(ok ? ("DELETED " + name) : "ERR: NOT FOUND");
    }
  } else if (argU == "FILES" || argU.startsWith("FILES")) {
    int a = 0, b = 32;
    String rest = (argU.length() > 5) ? arg.substring(5) : "";
    rest.trim();
    if (rest.length() > 0) {
      int comma = rest.indexOf(',');
      if (comma >= 0) {
        a = rest.substring(0, comma).toInt();
        b = rest.substring(comma + 1).toInt();
      } else {
        a = 0;
        b = rest.toInt();
      }
    }
    if (ensure_spiffs()) {
      for (int i = a; i <= b; i++) {
        String p = "/files/" + String(i) + ".txt";
        if (SPIFFS.exists(p.c_str())) {
          File f = SPIFFS.open(p.c_str(), "r");
          String first = "";
          if (f) {
            first = f.readStringUntil('\n');
            first.trim();
            f.close();
          }
          mj_reply_comment(String(i) + " " + first);
        }
      }
    }
  } else if (argU == "DIR" || argU.startsWith("DIR")) {
    String dir = (argU.length() > 3) ? arg.substring(3) : "/";
    dir.trim();
    if (dir.length() == 0) dir = "/";
    if (ensure_spiffs()) {
      File root = SPIFFS.open(dir.c_str(), "r");
      if (root && root.isDirectory()) {
        File f = root.openNextFile();
        while (f) {
          mj_reply_comment(String(f.name()) + " (" + String(f.size()) + "B)");
          f.close();
          f = root.openNextFile();
        }
        root.close();
      }
    }
  } else if (argU == "SDINIT") {
#if defined(IJ_SD_CS_PIN)
    if (ensure_sd(true)) {
      uint64_t mb = SD.cardSize() / (1024ULL * 1024ULL);
      mj_reply_comment("SD OK (" + String((uint32_t)mb) + "MB)");
    }
#else
    mj_reply_comment("ERR: NO SD ON THIS BOARD");
#endif
  } else if (argU == "SDSAVE" || argU.startsWith("SDSAVE ") || (argU.startsWith("SDSAVE") && isDigit(argU[6]))) {
#if defined(IJ_SD_CS_PIN)
    if (ensure_sd()) {
      String name = (argU.length() > 6) ? arg.substring(6) : "0";
      g_mj_save_path = resolve_sd_path(name);
      g_mj_save_buf = "";
      g_mj_save_started = false;
      g_mj_save_to_sd = true;
      g_mj_saving = true;
      mj_reply_line("LIST");
    }
#else
    mj_reply_comment("ERR: NO SD ON THIS BOARD");
#endif
  } else if (argU == "SDLOAD" || argU.startsWith("SDLOAD ") || (argU.startsWith("SDLOAD") && isDigit(argU[6]))) {
#if defined(IJ_SD_CS_PIN)
    if (ensure_sd()) {
      String name = (argU.length() > 6) ? arg.substring(6) : "0";
      String path = resolve_sd_path(name);
      sd_wait_display();
      File f = SD.open(path.c_str(), FILE_READ);
      if (!f && !name.startsWith("/")) {
        String alt = "/files" + path;
        f = SD.open(alt.c_str(), FILE_READ);
      }
      if (f && !f.isDirectory()) {
        mj_reply_line("NEW");
        String content = f.readString();
        f.close();
        mj_reply_raw(content.c_str());
        if (!content.endsWith("\n")) ij_push_key('\n');
      } else {
        if (f) f.close();
        mj_reply_comment("ERR: SD NOT FOUND");
      }
    }
#else
    mj_reply_comment("ERR: NO SD ON THIS BOARD");
#endif
  } else if (argU == "SDDEL" || argU.startsWith("SDDEL ") || (argU.startsWith("SDDEL") && isDigit(argU[5])) ||
             argU == "SDDELETE" || argU.startsWith("SDDELETE ") || (argU.startsWith("SDDELETE") && isDigit(argU[8]))) {
#if defined(IJ_SD_CS_PIN)
    if (ensure_sd()) {
      int off = argU.startsWith("SDDELETE") ? 8 : 5;
      String name = (argU.length() > off) ? arg.substring(off) : "0";
      String path = resolve_sd_path(name);
      sd_wait_display();
      bool ok = SD.remove(path.c_str());
      mj_reply_comment(ok ? ("SD DELETED " + path) : "ERR: SD NOT FOUND");
    }
#else
    mj_reply_comment("ERR: NO SD ON THIS BOARD");
#endif
  } else if (argU == "SDDIR" || argU.startsWith("SDDIR") || argU == "SDFILES" || argU.startsWith("SDFILES")) {
#if defined(IJ_SD_CS_PIN)
    if (ensure_sd()) {
      int off = argU.startsWith("SDFILES") ? 7 : 5;
      String dir = (argU.length() > off) ? arg.substring(off) : "/";
      dir.trim();
      if (dir.length() == 0) dir = "/";
      if (!dir.startsWith("/")) dir = "/" + dir;
      sd_wait_display();
      File root = SD.open(dir.c_str());
      if (root && root.isDirectory()) {
        File f = root.openNextFile();
        while (f) {
          if (f.isDirectory()) {
            mj_reply_comment(String(f.name()) + "/");
          } else {
            mj_reply_comment(String(f.name()) + " (" + String(f.size()) + "B)");
          }
          f.close();
          f = root.openNextFile();
        }
        root.close();
      } else {
        if (root) root.close();
        mj_reply_comment("ERR: SD DIR NOT FOUND");
      }
    }
#else
    mj_reply_comment("ERR: NO SD ON THIS BOARD");
#endif
  } else if (argU.startsWith("SDWRITE ")) {
#if defined(IJ_SD_CS_PIN)
    if (ensure_sd()) {
      String rest = arg.substring(8);
      rest.trim();
      int sp = rest.indexOf(' ');
      String name = (sp >= 0) ? rest.substring(0, sp) : rest;
      String txt = (sp >= 0) ? rest.substring(sp + 1) : "";
      String path = resolve_sd_path(name);
      sd_wait_display();
      File f = SD.open(path.c_str(), FILE_APPEND);
      if (f) {
        f.println(txt);
        f.close();
        mj_reply_comment("SD WROTE " + path);
      } else {
        mj_reply_comment("ERR: SD WRITE FAIL");
      }
    }
#else
    mj_reply_comment("ERR: NO SD ON THIS BOARD");
#endif
  } else if (argU == "SDREAD" || argU.startsWith("SDREAD ")) {
#if defined(IJ_SD_CS_PIN)
    if (ensure_sd()) {
      String name = (argU.length() > 7) ? arg.substring(7) : "0";
      String path = resolve_sd_path(name);
      sd_wait_display();
      File f = SD.open(path.c_str(), FILE_READ);
      if (f && !f.isDirectory()) {
        while (f.available()) {
          String line = f.readStringUntil('\n');
          line.replace("\r", "");
          mj_reply_comment(line);
        }
        f.close();
      } else {
        if (f) f.close();
        mj_reply_comment("ERR: SD NOT FOUND");
      }
    }
#else
    mj_reply_comment("ERR: NO SD ON THIS BOARD");
#endif
  } else if (argU == "SETRTC" || argU.startsWith("SETRTC ")) {
    if (WiFi.status() != WL_CONNECTED) {
      mj_reply_comment("ERR: WiFi not connected");
      return;
    }
    String srv = (argU.length() > 7) ? arg.substring(7) : "ntp.jst.mfeed.ad.jp";
    srv.trim();
    configTime(9 * 3600, 0, srv.c_str(), "pool.ntp.org");
    struct tm ti;
    if (getLocalTime(&ti, 5000)) {
      mj_reply_comment("RTC SYNC OK");
    } else {
      mj_reply_comment("ERR: NTP TIMEOUT");
    }
  } else if (argU == "GETRTC" || argU.startsWith("GETRTC ") || argU == "NTP") {
    struct tm ti;
    if (!getLocalTime(&ti, 200)) {
      if (WiFi.status() == WL_CONNECTED) {
        configTime(9 * 3600, 0, "ntp.jst.mfeed.ad.jp", "pool.ntp.org");
        if (!getLocalTime(&ti, 5000)) {
          mj_reply_comment("ERR: NTP TIMEOUT");
          return;
        }
      } else {
        mj_reply_comment("ERR: TIME NOT SET");
        return;
      }
    }
    int mode = 0;
    if (argU.startsWith("GETRTC ")) mode = arg.substring(7).toInt();
    char buf[32];
    switch (mode) {
      case 1: snprintf(buf, sizeof(buf), "%04d", ti.tm_year + 1900); break;
      case 2: snprintf(buf, sizeof(buf), "%02d", ti.tm_mon + 1); break;
      case 3: snprintf(buf, sizeof(buf), "%02d", ti.tm_mday); break;
      case 4: snprintf(buf, sizeof(buf), "%02d", ti.tm_hour); break;
      case 5: snprintf(buf, sizeof(buf), "%02d", ti.tm_min); break;
      case 6: snprintf(buf, sizeof(buf), "%02d", ti.tm_sec); break;
      case 7: snprintf(buf, sizeof(buf), "%d", ti.tm_wday); break;
      case 8: strftime(buf, sizeof(buf), "%Y/%m/%d", &ti); break;
      case 9: strftime(buf, sizeof(buf), "%H:%M:%S", &ti); break;
      default: strftime(buf, sizeof(buf), "%Y/%m/%d %H:%M:%S", &ti); break;
    }
    mj_reply_comment(String(buf));
  } else if (argU == "ROT" || argU.startsWith("ROT ")) {
    if (argU == "ROT") {
      int r = ij_get_disp_rot();
      mj_reply_comment("ROT " + String(r < 0 ? 0 : r * 90));
    } else {
      int r = arg.substring(4).toInt();
      ij_set_disp_rot(r);
      mj_reply_comment("ROT OK");
    }
  } else if (argU == "BTS") {
    ij_ble_kbd_handle_cmd("SCAN");
  } else if (argU == "BTC" || argU.startsWith("BTC ")) {
    String rest = (arg.length() > 4) ? arg.substring(4) : "";
    ij_ble_kbd_handle_cmd("CONN " + rest);
  } else if (argU == "BTD") {
    ij_ble_kbd_handle_cmd("DISC");
  } else if (argU == "BTF") {
    ij_ble_kbd_handle_cmd("FORGET");
  } else if (argU == "BTL") {
    ij_ble_kbd_handle_cmd("STAT");
  } else if (argU == "KBD") {
    ij_ps2_set_mode(true);
    if (g_mj_prefs.begin("micjack", false)) {
      g_mj_prefs.putBool("kbd_mode", true);
      g_mj_prefs.end();
    }
    mj_reply_comment("Keyboard Mode");
  } else if (argU == "UART") {
    ij_ps2_set_mode(false);
    if (g_mj_prefs.begin("micjack", false)) {
      g_mj_prefs.putBool("kbd_mode", false);
      g_mj_prefs.end();
    }
    mj_reply_comment("UART Mode");
  } else if (argU == "IJKBD") {
    ij_ps2_set_mode(true);
    if (g_mj_prefs.begin("micjack", false)) {
      g_mj_prefs.putBool("kbd_mode", true);
      g_mj_prefs.end();
    }
    mj_reply_comment("Keyboard Mode");
    mj_reply_raw("RESET\n");
  } else if (argU == "CONF") {
    bool conn = (WiFi.status() == WL_CONNECTED);
    String ip = conn ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
    String ssid = conn ? WiFi.SSID() : WiFi.softAPSSID();
    mj_reply_comment(String("BOARD: ") + IJ_BOARD_NAME + " (MicJack 1.4.0)");
    mj_reply_comment(String("WIFI: ") + (conn ? "CONNECTED" : "OFF/AP") + " SSID=" + ssid + " IP=" + ip);
    mj_reply_comment(String("MODE: ") + (ij_ps2_get_mode() ? "KBD(PS2)" : "UART") + " BLE=" + (ij_ble_kbd_is_connected() ? "CONNECTED" : "OFF"));
    char pbuf[96];
    snprintf(pbuf, sizeof(pbuf), "PINS: TX=%d RX=%d I2C=%d/%d KBD=%d/%d LED_IN=%d",
             IJ_UART_TX, IJ_UART_RX, IJ_I2C_SDA, IJ_I2C_SCL, IJ_KB_CLK, IJ_KB_DATA, IJ_LED_IN_PIN);
    mj_reply_comment(String(pbuf));
  } else if (argU == "RESET") {
    mj_reply_comment(String("RESET: ") + mj_reset_reason_str(esp_reset_reason()));
  } else {
    mj_reply_comment("ERR: UNKNOWN MJ CMD");
  }
}

void ij_micjack_init(void) {
  bool kbd_mode = false;
  if (g_mj_prefs.begin("micjack", true)) {
    String home = g_mj_prefs.getString("home", "");
    if (home.length() > 0) g_mj_home = home;
    String ssid = g_mj_prefs.getString("ssid", "");
    String pwd = g_mj_prefs.getString("pwd", "");
    kbd_mode = g_mj_prefs.getBool("kbd_mode", false);
    g_mj_prefs.end();
    if (ssid.length() > 0) {
      WiFi.mode(WIFI_STA);
      WiFi.setSleep(false);
      WiFi.setAutoReconnect(true);
      WiFi.begin(ssid.c_str(), pwd.c_str());
      g_auto_sta_pending = true;
      g_auto_sta_start_ms = millis();
    } else {
      WiFi.mode(WIFI_STA);
      WiFi.setSleep(false);
      WiFi.setAutoReconnect(false);
    }
  }
  ij_ps2_init(IJ_KB_CLK, IJ_KB_DATA);
  ij_ps2_set_mode(kbd_mode);
  ij_ble_kbd_init();
}

void ij_micjack_loop(void) {
  ij_ps2_poll();
  ij_ble_kbd_loop();
  if (g_auto_sta_pending) {
    if (WiFi.status() == WL_CONNECTED) {
      g_auto_sta_pending = false;
    } else if (millis() - g_auto_sta_start_ms >= 8000) {
      g_auto_sta_pending = false;
      WiFi.setAutoReconnect(false);
      WiFi.disconnect(false);
      delay(80);
      bool has_reg = false;
      if (g_mj_prefs.begin("mj_reg", true)) {
        for (int i = 0; i < 8; i++) {
          if (g_mj_prefs.getString(("s" + String(i)).c_str(), "").length() > 0) {
            has_reg = true;
            break;
          }
        }
        g_mj_prefs.end();
      }
      if (has_reg && !g_apl_scanning) {
        WiFi.scanDelete();
        if (WiFi.scanNetworks(true) != WIFI_SCAN_FAILED) {
          g_auto_reg_scanning = true;
          g_auto_sta_start_ms = millis();
        }
      }
    }
  }
  if (g_auto_reg_scanning) {
    int n = WiFi.scanComplete();
    if (n >= 0) {
      g_auto_reg_scanning = false;
      String best_s = "", best_p = "";
      int best_rssi = -999;
      if (g_mj_prefs.begin("mj_reg", true)) {
        for (int slot = 0; slot < 8; slot++) {
          String rs = g_mj_prefs.getString(("s" + String(slot)).c_str(), "");
          if (rs.length() == 0) continue;
          for (int i = 0; i < n; i++) {
            if (WiFi.SSID(i) == rs && WiFi.RSSI(i) > best_rssi) {
              best_rssi = WiFi.RSSI(i);
              best_s = rs;
              best_p = g_mj_prefs.getString(("p" + String(slot)).c_str(), "");
            }
          }
        }
        g_mj_prefs.end();
      }
      WiFi.scanDelete();
      if (best_s.length() > 0) {
        if (g_mj_prefs.begin("micjack", false)) {
          g_mj_prefs.putString("ssid", best_s);
          g_mj_prefs.putString("pwd", best_p);
          g_mj_prefs.end();
        }
        WiFi.setAutoReconnect(true);
        WiFi.begin(best_s.c_str(), best_p.c_str());
      }
    } else if (n == WIFI_SCAN_FAILED || (millis() - g_auto_sta_start_ms > 10000)) {
      g_auto_reg_scanning = false;
      WiFi.scanDelete();
    }
  }
  if (g_apl_request && !g_apl_scanning) {
    g_apl_request = false;
    ensure_wifi_sta();
    if (WiFi.status() != WL_CONNECTED) {
      WiFi.disconnect(false);
      uint32_t wt = millis();
      while (millis() - wt < 500) {
        wl_status_t st = WiFi.status();
        if (st == WL_DISCONNECTED || st == WL_IDLE_STATUS || st == WL_NO_SSID_AVAIL) break;
        delay(20);
      }
    }
    WiFi.scanDelete();
    g_apl_scanning = true;
    g_apl_scan_start_ms = millis();
    int r = WiFi.scanNetworks(true);
    if (r == WIFI_SCAN_FAILED) {
      delay(300);
      r = WiFi.scanNetworks(true);
    }
    if (r == WIFI_SCAN_FAILED) {
      wifi_scan_config_t cfg = {};
      cfg.scan_type = WIFI_SCAN_TYPE_ACTIVE;
      cfg.scan_time.active.min = 100;
      cfg.scan_time.active.max = 300;
      esp_err_t err = esp_wifi_scan_start(&cfg, false);
      g_apl_scanning = false;
      mj_reply_comment(String("NO AP (-2 ") + esp_err_to_name(err) + " m=" + String((int)WiFi.getMode()) + " s=" + String((int)WiFi.status()) + ")");
    }
  }
  if (g_apl_scanning) {
    int n = WiFi.scanComplete();
    if (n >= 0) {
      g_apl_scanning = false;
      if (n == 0) {
        mj_reply_comment("NO AP (0)");
      } else {
        for (int i = 0; i < 10; i++) g_aplist[i] = "";
        for (int i = 0; i < n && i < 16; i++) {
          String s = WiFi.SSID(i);
          if (i < 10) {
            g_aplist[i] = s;
            mj_reply_comment(String(i) + ":" + s + " (" + String(WiFi.RSSI(i)) + "dBm)");
          } else {
            mj_reply_comment(s + " (" + String(WiFi.RSSI(i)) + "dBm)");
          }
        }
      }
      WiFi.scanDelete();
    } else if (n == WIFI_SCAN_FAILED || (millis() - g_apl_scan_start_ms > 12000)) {
      g_apl_scanning = false;
      WiFi.scanDelete();
      mj_reply_comment("NO AP (" + String(n) + ")");
    }
  }
  if (g_web_svr) {
    g_web_svr->handleClient();
  }
  if (g_udp_started) {
    int pkt = g_udp.parsePacket();
    if (pkt > 0) {
      String msg = g_udp.readString();
      mj_reply_raw(msg.c_str());
      if (!msg.endsWith("\n")) ij_push_key('\n');
    }
  }
  if (g_tcp_mode) {
    if (g_tcp_client.available()) {
      String msg = "";
      while (g_tcp_client.available() && msg.length() < 256) {
        char c = (char)g_tcp_client.read();
        if (c != '\r') msg += c;
      }
      if (msg.length() > 0) mj_reply_raw(msg.c_str());
    }
    if (!g_tcp_client.connected()) {
      g_tcp_client.stop();
      g_tcp_mode = false;
      mj_reply_comment("TCP CLOSED");
    }
  }
}

void ij_micjack_start_web_ap(void) {
  mj_start_web_server(true);
}

void ij_micjack_get_qr_info(bool* is_ap, char* ap_ssid, int ssid_len, char* url, int url_len) {
  bool ap = (WiFi.status() != WL_CONNECTED);
  if (is_ap) *is_ap = ap;
  if (ap_ssid && ssid_len > 0) {
    String s = WiFi.softAPSSID();
    if (s.length() == 0) s = "IchigoJam-M5";
    snprintf(ap_ssid, ssid_len, "%s", s.c_str());
  }
  if (url && url_len > 0) {
    IPAddress ip = ap ? WiFi.softAPIP() : WiFi.localIP();
    snprintf(url, url_len, "http://%s/", ip.toString().c_str());
  }
}

void ij_micjack_feed_byte(uint8_t b) {
  term_rx_push(b);
  if (b == '\r' || b == '\n') {
    if (g_mj_pos > 0) {
      g_mj_line[g_mj_pos] = '\0';
      g_mj_pos = 0;
      if (g_mj_saving || g_mj_posting ||
          strncasecmp(g_mj_line, "MJ ", 3) == 0 ||
          strncasecmp(g_mj_line, "TJ ", 3) == 0 ||
          strncasecmp(g_mj_line, "FP ", 3) == 0 ||
          strcasecmp(g_mj_line, "BJ") == 0 ||
          strncasecmp(g_mj_line, "BJ ", 3) == 0) {
        mj_handle_command(String(g_mj_line));
      } else if (g_tcp_mode && g_tcp_client.connected()) {
        g_tcp_client.println(g_mj_line);
      }
    }
    return;
  }
  if (b >= 0x20 && g_mj_pos < (int)sizeof(g_mj_line) - 1) {
    g_mj_line[g_mj_pos++] = (char)b;
  } else if (b < 0x20) {
    g_mj_pos = 0;
  }
}
