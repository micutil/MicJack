#include "ij_ble_kbd.h"
#include <Preferences.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEClient.h>
#include <BLERemoteService.h>
#include <BLERemoteCharacteristic.h>
#include <BLESecurity.h>
#include <esp_arduino_version.h>

extern "C" {
  void ij_push_key(unsigned char ch);
}

static Preferences g_bt_prefs;
static bool g_ble_inited = false;
static bool g_bt_connected = false;
static bool g_bt_auto_reconnect = false;
static String g_saved_addr = "";
static uint8_t g_saved_type = 0; // BLE_ADDR_TYPE_PUBLIC=0, RANDOM=1
static String g_connected_name = "";
static bool g_jis_mode = false; // false=US, true=JIS

static BLEClient* g_pClient = nullptr;

// Scan results cache (max 12)
static const int kMaxScan = 12;
static String g_scan_addrs[kMaxScan];
static uint8_t g_scan_types[kMaxScan];
static String g_scan_names[kMaxScan];
static bool g_scan_is_hid[kMaxScan];
static int g_scan_count = 0;

// Previous 6-key HID state & simple key repeat
static uint8_t g_prev_keys[6] = {0};
static uint8_t g_repeat_ij_key = 0;
static uint32_t g_repeat_next_ms = 0;
static uint32_t g_last_reconn_ms = 0;

// Ring buffer for keys received from BLE task/callback -> pushed safely
static volatile uint8_t g_ble_q[64];
static volatile int g_ble_q_head = 0;
static volatile int g_ble_q_tail = 0;

static void reply_comment(const String& s) {
  ij_push_key('\'');
  for (size_t i = 0; i < s.length(); i++) {
    ij_push_key((unsigned char)s[i]);
  }
  ij_push_key('\n');
}

static void queue_ij_key(uint8_t ch) {
  int next = (g_ble_q_head + 1) % 64;
  if (next != g_ble_q_tail) {
    g_ble_q[g_ble_q_head] = ch;
    g_ble_q_head = next;
  }
}

// Convert USB HID Usage ID + modifier to IchigoJam key code
static uint8_t hid_to_ij_key(uint8_t mod, uint8_t usage) {
  bool shift = (mod & 0x22) != 0; // LShift (0x02) or RShift (0x20)
  bool ctrl  = (mod & 0x11) != 0; // LCtrl (0x01) or RCtrl (0x10)

  if (usage >= 0x04 && usage <= 0x1D) {
    char base = 'a' + (usage - 0x04);
    if (ctrl) {
      if (base == 'c') return 27; // Ctrl+C -> ESC / STOP
      return (uint8_t)(base - 'a' + 1);
    }
    return (uint8_t)(shift ? (base - 'a' + 'A') : base);
  }
  if (usage >= 0x1E && usage <= 0x27) {
    static const char* kNumNormal = "1234567890";
    static const char* kNumShiftUS  = "!@#$%^&*()";
    static const char* kNumShiftJIS = "!\"#$%&'()\0";
    int idx = usage - 0x1E;
    if (shift) {
      return g_jis_mode ? (uint8_t)kNumShiftJIS[idx] : (uint8_t)kNumShiftUS[idx];
    }
    return (uint8_t)kNumNormal[idx];
  }
  if (g_jis_mode) {
    switch (usage) {
      case 0x2D: return shift ? '=' : '-';
      case 0x2E: return shift ? '~' : '^';
      case 0x2F: return shift ? '`' : '@';
      case 0x30: return shift ? '{' : '[';
      case 0x31:
      case 0x32: return shift ? '}' : ']';
      case 0x33: return shift ? '+' : ';';
      case 0x34: return shift ? '*' : ':';
      case 0x35: return 0; // Hankaku/Zenkaku
      case 0x87: return shift ? '_' : '\\'; // Ro (\_)
      case 0x89: return shift ? '|' : '\\'; // Yen (\|)
      default: break;
    }
  }
  switch (usage) {
    case 0x28: return '\n'; // Enter
    case 0x29: return 27;   // ESC
    case 0x2A: return 0x08; // Backspace
    case 0x2B: return '\t'; // Tab
    case 0x2C: return ' ';  // Space
    case 0x2D: return shift ? '_' : '-';
    case 0x2E: return shift ? '+' : '=';
    case 0x2F: return shift ? '{' : '[';
    case 0x30: return shift ? '}' : ']';
    case 0x31: return shift ? '|' : '\\';
    case 0x32: return shift ? '~' : '#';
    case 0x33: return shift ? ':' : ';';
    case 0x34: return shift ? '"' : '\'';
    case 0x35: return shift ? '~' : '`';
    case 0x36: return shift ? '<' : ',';
    case 0x37: return shift ? '>' : '.';
    case 0x38: return shift ? '?' : '/';
    case 0x4F: return 29;   // Right
    case 0x50: return 28;   // Left
    case 0x51: return 31;   // Down
    case 0x52: return 30;   // Up
    case 0x4C: return 0x7F; // Delete
    // Keypad
    case 0x54: return '/';
    case 0x55: return '*';
    case 0x56: return '-';
    case 0x57: return '+';
    case 0x58: return '\n';
    case 0x59: return '1';
    case 0x5A: return '2';
    case 0x5B: return '3';
    case 0x5C: return '4';
    case 0x5D: return '5';
    case 0x5E: return '6';
    case 0x5F: return '7';
    case 0x60: return '8';
    case 0x61: return '9';
    case 0x62: return '0';
    case 0x63: return '.';
    default: return 0;
  }
}

static void hid_notify_cb(BLERemoteCharacteristic* pChar, uint8_t* pData, size_t len, bool isNotify) {
  (void)pChar;
  (void)isNotify;
  if (!pData || len < 3) return;

  // Standard Boot Keyboard report: 8 bytes [mod, reserved(0), k0..k5]
  // Some BLE keyboards omit reserved byte and start keys at pData[1] even when len>=8.
  uint8_t mod = pData[0];
  int key_start = (len >= 8 && pData[1] == 0) ? 2 : 1;
  int key_count = (int)len - key_start;
  if (key_count > 6) key_count = 6;

  uint8_t cur_keys[6] = {0};
  for (int i = 0; i < key_count; i++) {
    cur_keys[i] = pData[key_start + i];
  }

  uint8_t last_new = 0;
  for (int i = 0; i < 6; i++) {
    uint8_t k = cur_keys[i];
    if (k == 0 || k == 1) continue; // 0=none, 1=rollover error
    bool was_down = false;
    for (int j = 0; j < 6; j++) {
      if (g_prev_keys[j] == k) {
        was_down = true;
        break;
      }
    }
    if (!was_down) {
      uint8_t ij = hid_to_ij_key(mod, k);
      if (ij != 0) {
        queue_ij_key(ij);
        last_new = ij;
      }
    }
  }

  memcpy(g_prev_keys, cur_keys, 6);
  if (last_new != 0) {
    g_repeat_ij_key = last_new;
    g_repeat_next_ms = millis() + 500;
  } else {
    bool any_down = false;
    for (int i = 0; i < 6; i++) {
      if (cur_keys[i] >= 4) { any_down = true; break; }
    }
    if (!any_down) {
      g_repeat_ij_key = 0;
    }
  }
}

class IJBLEClientCallbacks : public BLEClientCallbacks {
  void onConnect(BLEClient* pclient) override {
    (void)pclient;
    g_bt_connected = true;
  }
  void onDisconnect(BLEClient* pclient) override {
    (void)pclient;
    g_bt_connected = false;
    memset(g_prev_keys, 0, sizeof(g_prev_keys));
    g_repeat_ij_key = 0;
  }
};

static bool g_ble_scan_req = false;

static bool ensure_ble_init(void) {
  if (g_ble_inited) return true;
  uint32_t free_heap = ESP.getFreeHeap();
  uint32_t max_alloc = ESP.getMaxAllocHeap();
  if (free_heap < 65000 || max_alloc < 32000) {
    reply_comment("ERR: BLE LOW MEM (free=" + String(free_heap) + " max=" + String(max_alloc) + ")");
    return false;
  }
  BLEDevice::init("IchigoJam-M5");
  if (!btStarted() || !BLEDevice::getInitialized()) {
    reply_comment("ERR: BLE INIT FAIL (free=" + String(ESP.getFreeHeap()) + ")");
    return false;
  }
  BLEDevice::setEncryptionLevel(ESP_BLE_SEC_ENCRYPT);
  BLESecurity* pSec = new BLESecurity();
  if (pSec) {
    pSec->setAuthenticationMode(ESP_LE_AUTH_BOND);
    pSec->setCapability(ESP_IO_CAP_NONE);
    pSec->setInitEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
  }
  g_ble_inited = true;
  return true;
}

static bool ble_connect_addr(const String& addrStr, uint8_t addrType, bool silent) {
  if (!ensure_ble_init()) return false;
  if (g_pClient && g_pClient->isConnected()) {
    g_pClient->disconnect();
    delay(100);
  }
  if (!g_pClient) {
    g_pClient = BLEDevice::createClient();
    if (!g_pClient) {
      if (!silent) reply_comment("ERR: BLE CLIENT FAIL");
      return false;
    }
    g_pClient->setClientCallbacks(new IJBLEClientCallbacks());
  }

  BLEAddress addr(addrStr.c_str());
  bool ok = g_pClient->connect(addr, (esp_ble_addr_type_t)addrType);
  if (!ok && addrType == 0) {
    // Fallback to RANDOM address type for manual MAC input
    ok = g_pClient->connect(addr, BLE_ADDR_TYPE_RANDOM);
    if (ok) addrType = (uint8_t)BLE_ADDR_TYPE_RANDOM;
  }
  if (!ok) {
    if (!silent) reply_comment("ERR: BT CONNECT FAILED");
    return false;
  }

  BLERemoteService* pHidSvc = g_pClient->getService(BLEUUID((uint16_t)0x1812));
  if (!pHidSvc) {
    g_pClient->disconnect();
    if (!silent) reply_comment("ERR: NO HID SERVICE (0x1812)");
    return false;
  }

  int subscribed = 0;
  auto* pMap = pHidSvc->getCharacteristics();
  if (pMap) {
    for (auto& kv : *pMap) {
      BLERemoteCharacteristic* pChr = kv.second;
      if (!pChr) continue;
      if (pChr->canNotify()) {
        pChr->registerForNotify(hid_notify_cb);
        BLERemoteDescriptor* pCCCD = pChr->getDescriptor(BLEUUID((uint16_t)0x2902));
        if (pCCCD) {
          uint8_t on[2] = {0x01, 0x00};
          pCCCD->writeValue(on, 2, true);
        }
        subscribed++;
      }
    }
  }

  if (subscribed == 0) {
    g_pClient->disconnect();
    if (!silent) reply_comment("ERR: NO HID REPORT CHAR");
    return false;
  }

  g_bt_connected = true;
  g_saved_addr = addrStr;
  g_saved_type = addrType;
  g_bt_auto_reconnect = true;
  if (g_bt_prefs.begin("ij_bt", false)) {
    g_bt_prefs.putString("addr", g_saved_addr);
    g_bt_prefs.putUChar("type", g_saved_type);
    g_bt_prefs.end();
  }
  if (!silent) reply_comment("BT CONNECTED: " + addrStr);
  return true;
}

static void ble_do_scan(void) {
  if (!ensure_ble_init()) return;
  reply_comment("BT SCANNING (4s)...");
  BLEScan* pScan = BLEDevice::getScan();
  if (!pScan) {
    reply_comment("ERR: BLE SCAN NULL");
    return;
  }
  pScan->setActiveScan(true);
  pScan->setInterval(160);
  pScan->setWindow(80);
#if defined(ESP_ARDUINO_VERSION) && (ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0))
  BLEScanResults* pRes = pScan->start(4, false);
  BLEScanResults& res = *pRes;
#else
  BLEScanResults res = pScan->start(4, false);
#endif

  g_scan_count = 0;
  int total = res.getCount();
  for (int i = 0; i < total && g_scan_count < kMaxScan; i++) {
    BLEAdvertisedDevice dev = res.getDevice(i);
    bool is_hid = dev.haveServiceUUID() && dev.isAdvertisingService(BLEUUID((uint16_t)0x1812));
    String name = dev.haveName() ? String(dev.getName().c_str()) : String("");
    if (!is_hid && name.length() == 0) continue; // Skip unnamed non-HID beacons
    g_scan_addrs[g_scan_count] = String(dev.getAddress().toString().c_str());
    g_scan_types[g_scan_count] = (uint8_t)dev.getAddressType();
    g_scan_names[g_scan_count] = (name.length() > 0) ? name : String("(HID)");
    g_scan_is_hid[g_scan_count] = is_hid;
    String tag = is_hid ? "[HID] " : "";
    reply_comment(String(g_scan_count) + ": " + tag + g_scan_names[g_scan_count] + " (" + g_scan_addrs[g_scan_count] + ")");
    g_scan_count++;
  }
  pScan->clearResults();
  if (g_scan_count == 0) {
    reply_comment("NO BLE KEYBOARD FOUND");
  } else {
    reply_comment("USE: ?\"BJ CONN 0\"");
  }
}

void ij_ble_kbd_init(void) {
  if (g_bt_prefs.begin("ij_bt", true)) {
    g_saved_addr = g_bt_prefs.getString("addr", "");
    g_saved_type = g_bt_prefs.getUChar("type", 0);
    g_jis_mode = g_bt_prefs.getBool("jis", false);
    g_bt_prefs.end();
  }
  if (g_saved_addr.length() > 0) {
    g_bt_auto_reconnect = true;
    g_last_reconn_ms = millis();
  }
}

void ij_ble_kbd_loop(void) {
  if (g_ble_scan_req) {
    g_ble_scan_req = false;
    ble_do_scan();
  }
  // Flush queued keys from BLE callback
  while (g_ble_q_head != g_ble_q_tail) {
    uint8_t ch = g_ble_q[g_ble_q_tail];
    g_ble_q_tail = (g_ble_q_tail + 1) % 64;
    ij_push_key(ch);
  }

  // Simple key repeat when connected
  if (g_bt_connected && g_repeat_ij_key != 0) {
    uint32_t now = millis();
    if ((int32_t)(now - g_repeat_next_ms) >= 0) {
      ij_push_key(g_repeat_ij_key);
      g_repeat_next_ms = now + 60;
    }
  }

  // Lazy auto-reconnect to saved keyboard every 8s if disconnected
  if (g_bt_auto_reconnect && !g_bt_connected && g_saved_addr.length() > 0) {
    uint32_t now = millis();
    if (now - g_last_reconn_ms >= 8000) {
      g_last_reconn_ms = now;
      ble_connect_addr(g_saved_addr, g_saved_type, true);
    }
  }
}

bool ij_ble_kbd_is_connected(void) {
  return g_bt_connected;
}

void ij_ble_kbd_handle_cmd(const String& rawSub) {
  String sub = rawSub;
  sub.trim();
  String subU = sub;
  subU.toUpperCase();

  if (subU.length() == 0 || subU == "STAT" || subU == "STATUS" || subU == "L") {
    String st = g_bt_connected ? "CONNECTED" : "DISCONNECTED";
    String saved = (g_saved_addr.length() > 0) ? g_saved_addr : "(NONE)";
    String kbd = g_jis_mode ? "JIS" : "US";
    reply_comment("BT: " + st + " KBD:" + kbd + " SAVED: " + saved);
  } else if (subU == "JIS" || subU == "JP" || subU == "KBD 1") {
    g_jis_mode = true;
    if (g_bt_prefs.begin("ij_bt", false)) {
      g_bt_prefs.putBool("jis", true);
      g_bt_prefs.end();
    }
    reply_comment("BT KBD: JIS");
  } else if (subU == "US" || subU == "EN" || subU == "KBD 0") {
    g_jis_mode = false;
    if (g_bt_prefs.begin("ij_bt", false)) {
      g_bt_prefs.putBool("jis", false);
      g_bt_prefs.end();
    }
    reply_comment("BT KBD: US");
  } else if (subU == "SCAN" || subU == "S") {
    g_ble_scan_req = true;
  } else if (subU == "DISC" || subU == "D") {
    g_bt_auto_reconnect = false;
    if (g_pClient && g_pClient->isConnected()) {
      g_pClient->disconnect();
    }
    g_bt_connected = false;
    reply_comment("BT DISCONNECTED");
  } else if (subU == "FORGET" || subU == "F" || subU == "CLR") {
    g_bt_auto_reconnect = false;
    if (g_pClient && g_pClient->isConnected()) {
      g_pClient->disconnect();
    }
    g_bt_connected = false;
    g_saved_addr = "";
    g_connected_name = "";
    if (g_bt_prefs.begin("ij_bt", false)) {
      g_bt_prefs.clear();
      g_bt_prefs.end();
    }
    reply_comment("BT PAIRING CLEARED");
  } else if (subU == "CONN" || subU.startsWith("CONN ") || subU == "C" || subU.startsWith("C ")) {
    int sp = sub.indexOf(' ');
    String target = (sp >= 0) ? sub.substring(sp + 1) : "";
    target.trim();
    if (target.length() == 0) {
      if (g_saved_addr.length() > 0) {
        ble_connect_addr(g_saved_addr, g_saved_type, false);
      } else {
        reply_comment("ERR: NO SAVED BT ADDR");
      }
      return;
    }
    if (target.indexOf(':') >= 0) {
      ble_connect_addr(target, 0, false);
    } else {
      int idx = target.toInt();
      if (idx >= 0 && idx < g_scan_count) {
        g_connected_name = g_scan_names[idx];
        ble_connect_addr(g_scan_addrs[idx], g_scan_types[idx], false);
      } else {
        reply_comment("ERR: INVALID BT INDEX");
      }
    }
  } else {
    reply_comment("ERR: UNKNOWN BJ CMD (SCAN/CONN/DISC/FORGET/STAT/JIS/US)");
  }
}
