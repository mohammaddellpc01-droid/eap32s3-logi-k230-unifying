#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <SPI.h>
#include "ludevice.h"

// ESP32-S3 SPI pins (CE=4, CSN=5, SCK=12, MISO=13, MOSI=11)
static const uint8_t PIN_CE   = 4;
static const uint8_t PIN_CSN  = 5;
static const int8_t  PIN_SCK  = 12;
static const int8_t  PIN_MISO = 13;
static const int8_t  PIN_MOSI = 11;

// Initial 2.4 GHz Wi-Fi AP channel (changeable live from the phone UI)
static int currentWifiChannel = 1;

// Standard USB HID Modifier bitmasks
enum HidMod : uint8_t {
  MOD_NONE   = 0x00,
  MOD_LCTRL  = 0x01,
  MOD_LSHIFT = 0x02,
  MOD_LALT   = 0x04,
  MOD_LGUI   = 0x08,
  MOD_RCTRL  = 0x10,
  MOD_RSHIFT = 0x20,
  MOD_RALT   = 0x40,
  MOD_RGUI   = 0x80
};

// USB HID Keyboard/Keypad Usage IDs
enum HidKey : uint8_t {
  KEY_NONE            = 0x00,
  KEY_A               = 0x04,
  KEY_B               = 0x05,
  KEY_C               = 0x06,
  KEY_D               = 0x07,
  KEY_E               = 0x08,
  KEY_F               = 0x09,
  KEY_G               = 0x0A,
  KEY_H               = 0x0B,
  KEY_I               = 0x0C,
  KEY_J               = 0x0D,
  KEY_K               = 0x0E,
  KEY_L               = 0x0F,
  KEY_M               = 0x10,
  KEY_N               = 0x11,
  KEY_O               = 0x12,
  KEY_P               = 0x13,
  KEY_Q               = 0x14,
  KEY_R               = 0x15,
  KEY_S               = 0x16,
  KEY_T               = 0x17,
  KEY_U               = 0x18,
  KEY_V               = 0x19,
  KEY_W               = 0x1A,
  KEY_X               = 0x1B,
  KEY_Y               = 0x1C,
  KEY_Z               = 0x1D,
  KEY_1               = 0x1E,
  KEY_2               = 0x1F,
  KEY_3               = 0x20,
  KEY_4               = 0x21,
  KEY_5               = 0x22,
  KEY_6               = 0x23,
  KEY_7               = 0x24,
  KEY_8               = 0x25,
  KEY_9               = 0x26,
  KEY_0               = 0x27,
  KEY_ENTER           = 0x28,
  KEY_ESC             = 0x29,
  KEY_BACKSPACE       = 0x2A,
  KEY_TAB             = 0x2B,
  KEY_SPACE           = 0x2C,
  KEY_MINUS           = 0x2D,
  KEY_EQUAL           = 0x2E,
  KEY_LEFTBRACE       = 0x2F,
  KEY_RIGHTBRACE      = 0x30,
  KEY_BACKSLASH       = 0x31,
  KEY_SEMICOLON       = 0x33,
  KEY_APOSTROPHE      = 0x34,
  KEY_GRAVE           = 0x35,
  KEY_COMMA           = 0x36,
  KEY_DOT             = 0x37,
  KEY_SLASH           = 0x38,
  KEY_CAPSLOCK        = 0x39,
  KEY_F1              = 0x3A,
  KEY_F2              = 0x3B,
  KEY_F3              = 0x3C,
  KEY_F4              = 0x3D,
  KEY_F5              = 0x3E,
  KEY_F6              = 0x3F,
  KEY_F7              = 0x40,
  KEY_F8              = 0x41,
  KEY_F9              = 0x42,
  KEY_F10             = 0x43,
  KEY_F11             = 0x44,
  KEY_F12             = 0x45,
  KEY_PRINTSCREEN     = 0x46,
  KEY_SCROLLLOCK      = 0x47,
  KEY_PAUSE           = 0x48,
  KEY_INSERT          = 0x49,
  KEY_HOME            = 0x4A,
  KEY_PAGEUP          = 0x4B,
  KEY_DELETE          = 0x4C,
  KEY_END             = 0x4D,
  KEY_PAGEDOWN        = 0x4E,
  KEY_RIGHT           = 0x4F,
  KEY_LEFT            = 0x50,
  KEY_DOWN            = 0x51,
  KEY_UP              = 0x52,
  KEY_NUMLOCK         = 0x53,
  KEY_KP_SLASH        = 0x54,
  KEY_KP_ASTERISK     = 0x55,
  KEY_KP_MINUS        = 0x56,
  KEY_KP_PLUS         = 0x57,
  KEY_KP_ENTER        = 0x58,
  KEY_KP_1            = 0x59,
  KEY_KP_2            = 0x5A,
  KEY_KP_3            = 0x5B,
  KEY_KP_4            = 0x5C,
  KEY_KP_5            = 0x5D,
  KEY_KP_6            = 0x5E,
  KEY_KP_7            = 0x5F,
  KEY_KP_8            = 0x60,
  KEY_KP_9            = 0x61,
  KEY_KP_0            = 0x62,
  KEY_KP_DOT          = 0x63,
  KEY_COMPOSE         = 0x65,
  KEY_POWER           = 0x66,
  KEY_KP_EQUAL        = 0x67,
  KEY_F13             = 0x68,
  KEY_F14             = 0x69,
  KEY_F15             = 0x6A,
  KEY_F16             = 0x6B,
  KEY_F17             = 0x6C,
  KEY_F18             = 0x6D,
  KEY_F19             = 0x6E,
  KEY_F20             = 0x6F,
  KEY_F21             = 0x70,
  KEY_F22             = 0x71,
  KEY_F23             = 0x72,
  KEY_F24             = 0x73
};

// Consumer / Media usage codes for typem()
static const uint16_t MEDIA_NONE        = 0x0000;
static const uint16_t MEDIA_PLAY_PAUSE  = 0x00CD;
static const uint16_t MEDIA_STOP        = 0x00B7;
static const uint16_t MEDIA_NEXT_TRACK  = 0x00B5;
static const uint16_t MEDIA_PREV_TRACK  = 0x00B6;
static const uint16_t MEDIA_MUTE        = 0x00E2;
static const uint16_t MEDIA_VOL_UP      = 0x00E9;
static const uint16_t MEDIA_VOL_DOWN    = 0x00EA;
static const uint16_t MEDIA_BRIGHT_UP   = 0x006F;
static const uint16_t MEDIA_BRIGHT_DOWN = 0x0070;
static const uint16_t MEDIA_WWW_HOME    = 0x0223;
static const uint16_t MEDIA_EMAIL       = 0x018A;
static const uint16_t MEDIA_CALC        = 0x0192;

ludevice kespb(PIN_CE, PIN_CSN);
WebServer server(80);

volatile bool pairRequested = false;
volatile int pendingWifiChannel = 0;
bool readyToType = false;
String pendingText = "";

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Logi-Remote</title><style>
body{font-family:sans-serif;background:#111;color:#eee;padding:20px;max-width:520px;margin:auto}
button{padding:12px 16px;font-size:15px;border:none;border-radius:8px;cursor:pointer;margin:4px 0;width:100%}
.pair{background:#0078d4;color:#fff}.send{background:#107c10;color:#fff}
.key{background:#2d2d2d;color:#fff;width:auto;padding:10px 12px;margin:3px}
.accent{background:#6b2fb3;color:#fff;width:auto;padding:10px 12px;margin:3px}
.chbtn{background:#263238;color:#fff;width:auto;padding:10px 14px;margin:3px}
textarea,input{width:100%;font-size:15px;padding:10px;border-radius:8px;box-sizing:border-box;margin-bottom:8px}
textarea{height:105px}
.box{background:#1e1e1e;padding:14px;border-radius:10px;margin-bottom:14px}
.row{display:flex;flex-wrap:wrap;gap:4px}
.hint{color:#aaa;font-size:13px;margin-top:6px}
</style></head><body>
<h2>Logitech Unifying Remote</h2>
<div class="box">
  <p>1. Run <b>solaar pair</b> on your PC, then tap:</p>
  <button class="pair" onclick="fetch('/pair').then(r=>r.text()).then(t=>alert(t))">Pair with Receiver</button>
</div>
<div class="box">
  <p>2. Wi-Fi AP Channel (Current: <b id="curCh">1</b>):</p>
  <div class="row">
    <button class="chbtn" onclick="setCh(1)">Ch 1</button>
    <button class="chbtn" onclick="setCh(6)">Ch 6</button>
    <button class="chbtn" onclick="setCh(11)">Ch 11</button>
  </div>
  <div class="row" style="margin-top:6px">
    <input id="chNum" type="number" min="1" max="13" placeholder="1-13" style="width:90px;margin:0">
    <button class="chbtn" onclick="setCh(document.getElementById('chNum').value)">Set Channel</button>
  </div>
  <p class="hint">Changing Wi-Fi AP channel restarts Logi-Remote on that channel—reconnect your phone if prompted.</p>
</div>
<div class="box">
  <p>3. Type or paste text (supports {ENTER}, {TAB}, {ESC}, {BKSP}, {DEL}, {UP}, {DOWN}, {LEFT}, {RIGHT}, {F1}-{F12}, {CTRL+C}, {ALT+F4}, {WIN+R}, etc.):</p>
  <textarea id="txt" placeholder="Paste or type text here..."></textarea>
  <button class="send" onclick="sendText()">Send Keystrokes</button>
</div>
<div class="box">
  <p>4. Shortcuts, Special &amp; Media Keys:</p>
  <div class="row">
    <button class="accent" onclick="sendKey('CTRL+ALT+T')">Terminal (Ctrl+Alt+T)</button>
    <button class="accent" onclick="sendKey('ALT+F4')">Alt+F4</button>
    <button class="key" onclick="sendKey('ENTER')">Enter</button>
    <button class="key" onclick="sendKey('TAB')">Tab</button>
    <button class="key" onclick="sendKey('ESC')">Esc</button>
    <button class="key" onclick="sendKey('BKSP')">Backspace</button>
    <button class="key" onclick="sendKey('DEL')">Delete</button>
    <button class="key" onclick="sendKey('UP')">Up</button>
    <button class="key" onclick="sendKey('DOWN')">Down</button>
    <button class="key" onclick="sendKey('LEFT')">Left</button>
    <button class="key" onclick="sendKey('RIGHT')">Right</button>
    <button class="key" onclick="sendKey('WIN')">Win</button>
    <button class="key" onclick="sendKey('CTRL+ALT+DEL')">Ctrl+Alt+Del</button>
    <button class="key" onclick="sendMedia('VOL_UP')">Vol+</button>
    <button class="key" onclick="sendMedia('VOL_DOWN')">Vol-</button>
    <button class="key" onclick="sendMedia('MUTE')">Mute</button>
    <button class="key" onclick="sendMedia('PLAY_PAUSE')">Play/Pause</button>
  </div>
</div>
<script>
fetch('/wifi-channel').then(r=>r.text()).then(c=>{if(c)document.getElementById('curCh').textContent=c;});
function setCh(c){
  let n=parseInt(c,10);
  if(isNaN(n)||n<1||n>13){alert('Enter a channel from 1 to 13');return;}
  fetch('/wifi-channel?ch='+n).then(r=>r.text()).then(t=>{
    document.getElementById('curCh').textContent=n;
    alert(t);
  });
}
function sendText(){
  let t=document.getElementById('txt').value;
  fetch('/type?text='+encodeURIComponent(t)).then(r=>r.text()).then(()=>{document.getElementById('txt').value='';});
}
function sendKey(k){
  fetch('/key?name='+encodeURIComponent(k));
}
function sendMedia(m){
  fetch('/media?name='+encodeURIComponent(m));
}
</script></body></html>
)rawliteral";

bool asciiToHid(char c, uint8_t &mod, uint8_t &code) {
  mod = MOD_NONE;
  code = KEY_NONE;

  if (c >= 'a' && c <= 'z') {
    code = KEY_A + (c - 'a');
    return true;
  }
  if (c >= 'A' && c <= 'Z') {
    mod = MOD_LSHIFT;
    code = KEY_A + (c - 'A');
    return true;
  }
  if (c >= '1' && c <= '9') {
    code = KEY_1 + (c - '1');
    return true;
  }
  if (c == '0') {
    code = KEY_0;
    return true;
  }

  switch (c) {
    case ' ':  code = KEY_SPACE; return true;
    case '\n':
    case '\r': code = KEY_ENTER; return true;
    case '\t': code = KEY_TAB; return true;
    case '\b': code = KEY_BACKSPACE; return true;
    case 0x1B: code = KEY_ESC; return true;
    case 0x7F: code = KEY_DELETE; return true;

    // Unshifted punctuation
    case '-':  code = KEY_MINUS; return true;
    case '=':  code = KEY_EQUAL; return true;
    case '[':  code = KEY_LEFTBRACE; return true;
    case ']':  code = KEY_RIGHTBRACE; return true;
    case '\\': code = KEY_BACKSLASH; return true;
    case ';':  code = KEY_SEMICOLON; return true;
    case '\'': code = KEY_APOSTROPHE; return true;
    case '`':  code = KEY_GRAVE; return true;
    case ',':  code = KEY_COMMA; return true;
    case '.':  code = KEY_DOT; return true;
    case '/':  code = KEY_SLASH; return true;

    // Shifted punctuation (US layout)
    case '!':  mod = MOD_LSHIFT; code = KEY_1; return true;
    case '@':  mod = MOD_LSHIFT; code = KEY_2; return true;
    case '#':  mod = MOD_LSHIFT; code = KEY_3; return true;
    case '$':  mod = MOD_LSHIFT; code = KEY_4; return true;
    case '%':  mod = MOD_LSHIFT; code = KEY_5; return true;
    case '^':  mod = MOD_LSHIFT; code = KEY_6; return true;
    case '&':  mod = MOD_LSHIFT; code = KEY_7; return true;
    case '*':  mod = MOD_LSHIFT; code = KEY_8; return true;
    case '(':  mod = MOD_LSHIFT; code = KEY_9; return true;
    case ')':  mod = MOD_LSHIFT; code = KEY_0; return true;
    case '_':  mod = MOD_LSHIFT; code = KEY_MINUS; return true;
    case '+':  mod = MOD_LSHIFT; code = KEY_EQUAL; return true;
    case '{':  mod = MOD_LSHIFT; code = KEY_LEFTBRACE; return true;
    case '}':  mod = MOD_LSHIFT; code = KEY_RIGHTBRACE; return true;
    case '|':  mod = MOD_LSHIFT; code = KEY_BACKSLASH; return true;
    case ':':  mod = MOD_LSHIFT; code = KEY_SEMICOLON; return true;
    case '"':  mod = MOD_LSHIFT; code = KEY_APOSTROPHE; return true;
    case '~':  mod = MOD_LSHIFT; code = KEY_GRAVE; return true;
    case '<':  mod = MOD_LSHIFT; code = KEY_COMMA; return true;
    case '>':  mod = MOD_LSHIFT; code = KEY_DOT; return true;
    case '?':  mod = MOD_LSHIFT; code = KEY_SLASH; return true;

    default:
      return false;
  }
}

void pumpRadio(uint16_t ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    kespb.loop();
    server.handleClient();
    delay(2);
  }
}

void sendHidReportEncrypted(uint8_t mod, uint8_t k1, uint8_t k2 = 0, uint8_t k3 = 0, uint8_t k4 = 0, uint8_t k5 = 0, uint8_t k6 = 0) {
  kespb.typee(mod, k1, k2, k3, k4, k5, k6);
  pumpRadio(20);

  kespb.typee(0, 0, 0, 0, 0, 0, 0);
  pumpRadio(20);
}

void sendCharEncrypted(char c) {
  uint8_t mod, code;
  if (!asciiToHid(c, mod, code)) return;
  sendHidReportEncrypted(mod, code);
}

void sendMediaKey(uint16_t usage) {
  kespb.typem(usage, MEDIA_NONE);
  pumpRadio(20);

  kespb.typem(MEDIA_NONE, MEDIA_NONE);
  pumpRadio(20);
}

bool parseNamedKey(const String &rawName, uint8_t &modOut, uint8_t &keyOut) {
  String s = rawName;
  s.trim();
  s.toUpperCase();

  modOut = MOD_NONE;
  keyOut = KEY_NONE;

  int startIdx = 0;
  while (startIdx <= (int)s.length()) {
    int plusIdx = s.indexOf('+', startIdx);
    String token = (plusIdx == -1) ? s.substring(startIdx) : s.substring(startIdx, plusIdx);
    token.trim();

    if (token == "CTRL" || token == "LCTRL") modOut |= MOD_LCTRL;
    else if (token == "RCTRL") modOut |= MOD_RCTRL;
    else if (token == "SHIFT" || token == "LSHIFT") modOut |= MOD_LSHIFT;
    else if (token == "RSHIFT") modOut |= MOD_RSHIFT;
    else if (token == "ALT" || token == "LALT") modOut |= MOD_LALT;
    else if (token == "ALTGR" || token == "RALT") modOut |= MOD_RALT;
    else if (token == "WIN" || token == "GUI" || token == "SUPER" || token == "LGUI") modOut |= MOD_LGUI;
    else if (token == "RGUI") modOut |= MOD_RGUI;

    else if (token == "ENTER" || token == "RETURN") keyOut = KEY_ENTER;
    else if (token == "ESC" || token == "ESCAPE") keyOut = KEY_ESC;
    else if (token == "BKSP" || token == "BACKSPACE") keyOut = KEY_BACKSPACE;
    else if (token == "TAB") keyOut = KEY_TAB;
    else if (token == "SPACE") keyOut = KEY_SPACE;
    else if (token == "CAPSLOCK") keyOut = KEY_CAPSLOCK;
    else if (token == "NUMLOCK") keyOut = KEY_NUMLOCK;
    else if (token == "SCROLLLOCK") keyOut = KEY_SCROLLLOCK;
    else if (token == "PRINTSCREEN" || token == "PRTSC") keyOut = KEY_PRINTSCREEN;
    else if (token == "PAUSE" || token == "BREAK") keyOut = KEY_PAUSE;
    else if (token == "INS" || token == "INSERT") keyOut = KEY_INSERT;
    else if (token == "DEL" || token == "DELETE") keyOut = KEY_DELETE;
    else if (token == "HOME") keyOut = KEY_HOME;
    else if (token == "END") keyOut = KEY_END;
    else if (token == "PGUP" || token == "PAGEUP") keyOut = KEY_PAGEUP;
    else if (token == "PGDN" || token == "PAGEDOWN") keyOut = KEY_PAGEDOWN;
    else if (token == "UP") keyOut = KEY_UP;
    else if (token == "DOWN") keyOut = KEY_DOWN;
    else if (token == "LEFT") keyOut = KEY_LEFT;
    else if (token == "RIGHT") keyOut = KEY_RIGHT;
    else if (token == "MENU" || token == "COMPOSE" || token == "APP") keyOut = KEY_COMPOSE;
    else if (token == "POWER") keyOut = KEY_POWER;

    else if (token == "F1") keyOut = KEY_F1;
    else if (token == "F2") keyOut = KEY_F2;
    else if (token == "F3") keyOut = KEY_F3;
    else if (token == "F4") keyOut = KEY_F4;
    else if (token == "F5") keyOut = KEY_F5;
    else if (token == "F6") keyOut = KEY_F6;
    else if (token == "F7") keyOut = KEY_F7;
    else if (token == "F8") keyOut = KEY_F8;
    else if (token == "F9") keyOut = KEY_F9;
    else if (token == "F10") keyOut = KEY_F10;
    else if (token == "F11") keyOut = KEY_F11;
    else if (token == "F12") keyOut = KEY_F12;
    else if (token == "F13") keyOut = KEY_F13;
    else if (token == "F14") keyOut = KEY_F14;
    else if (token == "F15") keyOut = KEY_F15;
    else if (token == "F16") keyOut = KEY_F16;
    else if (token == "F17") keyOut = KEY_F17;
    else if (token == "F18") keyOut = KEY_F18;
    else if (token == "F19") keyOut = KEY_F19;
    else if (token == "F20") keyOut = KEY_F20;
    else if (token == "F21") keyOut = KEY_F21;
    else if (token == "F22") keyOut = KEY_F22;
    else if (token == "F23") keyOut = KEY_F23;
    else if (token == "F24") keyOut = KEY_F24;

    else if (token == "KP0" || token == "NUM0") keyOut = KEY_KP_0;
    else if (token == "KP1" || token == "NUM1") keyOut = KEY_KP_1;
    else if (token == "KP2" || token == "NUM2") keyOut = KEY_KP_2;
    else if (token == "KP3" || token == "NUM3") keyOut = KEY_KP_3;
    else if (token == "KP4" || token == "NUM4") keyOut = KEY_KP_4;
    else if (token == "KP5" || token == "NUM5") keyOut = KEY_KP_5;
    else if (token == "KP6" || token == "NUM6") keyOut = KEY_KP_6;
    else if (token == "KP7" || token == "NUM7") keyOut = KEY_KP_7;
    else if (token == "KP8" || token == "NUM8") keyOut = KEY_KP_8;
    else if (token == "KP9" || token == "NUM9") keyOut = KEY_KP_9;
    else if (token == "KP+" || token == "KPPLUS") keyOut = KEY_KP_PLUS;
    else if (token == "KP-" || token == "KPMINUS") keyOut = KEY_KP_MINUS;
    else if (token == "KP*" || token == "KPASTERISK") keyOut = KEY_KP_ASTERISK;
    else if (token == "KP/" || token == "KPSLASH") keyOut = KEY_KP_SLASH;
    else if (token == "KP." || token == "KPDOT") keyOut = KEY_KP_DOT;
    else if (token == "KPENTER") keyOut = KEY_KP_ENTER;
    else if (token == "KPEQUAL") keyOut = KEY_KP_EQUAL;

    else if (token.length() == 1) {
      char ch = token[0];
      if (ch >= 'A' && ch <= 'Z') {
        keyOut = KEY_A + (ch - 'A');
      } else {
        uint8_t cMod = MOD_NONE, cKey = KEY_NONE;
        if (asciiToHid(ch, cMod, cKey)) {
          modOut |= cMod;
          keyOut = cKey;
        }
      }
    }

    if (plusIdx == -1) break;
    startIdx = plusIdx + 1;
  }

  return (modOut != MOD_NONE) || (keyOut != KEY_NONE);
}

uint16_t parseMediaKey(const String &rawName) {
  String m = rawName;
  m.trim();
  m.toUpperCase();

  if (m == "PLAY_PAUSE" || m == "PLAY") return MEDIA_PLAY_PAUSE;
  if (m == "STOP") return MEDIA_STOP;
  if (m == "NEXT" || m == "NEXT_TRACK") return MEDIA_NEXT_TRACK;
  if (m == "PREV" || m == "PREV_TRACK") return MEDIA_PREV_TRACK;
  if (m == "MUTE") return MEDIA_MUTE;
  if (m == "VOL_UP" || m == "VOLUME_UP") return MEDIA_VOL_UP;
  if (m == "VOL_DOWN" || m == "VOLUME_DOWN") return MEDIA_VOL_DOWN;
  if (m == "BRIGHT_UP") return MEDIA_BRIGHT_UP;
  if (m == "BRIGHT_DOWN") return MEDIA_BRIGHT_DOWN;
  if (m == "HOME" || m == "WWW_HOME") return MEDIA_WWW_HOME;
  if (m == "EMAIL" || m == "MAIL") return MEDIA_EMAIL;
  if (m == "CALC" || m == "CALCULATOR") return MEDIA_CALC;
  return MEDIA_NONE;
}

void sendStreamWithTags(const String &input) {
  size_t i = 0;
  while (i < input.length()) {
    if (input[i] == '{') {
      int closeIdx = input.indexOf('}', i + 1);
      if (closeIdx != -1) {
        String tag = input.substring(i + 1, closeIdx);
        uint8_t m = MOD_NONE, k = KEY_NONE;
        uint16_t media = parseMediaKey(tag);
        if (media != MEDIA_NONE) {
          sendMediaKey(media);
          i = closeIdx + 1;
          continue;
        }
        if (parseNamedKey(tag, m, k)) {
          sendHidReportEncrypted(m, k);
          i = closeIdx + 1;
          continue;
        }
      }
    }

    sendCharEncrypted(input[i]);
    i++;
  }
}

void applyWifiChannel(int ch) {
  if (ch < 1 || ch > 13) return;
  currentWifiChannel = ch;
  Serial.print("Switching Logi-Remote Wi-Fi AP to channel ");
  Serial.println(currentWifiChannel);
  WiFi.softAPdisconnect(false);
  delay(50);
  WiFi.setSleep(false);
  WiFi.softAP("Logi-Remote", "12345678", currentWifiChannel);
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());
}

void runPairing() {
  Serial.println("Starting active Unifying pairing...");
  int res = kespb.pair();
  if (res) {
    readyToType = true;
    Serial.println("Pairing completed and credentials saved to EEPROM.");
  } else {
    Serial.println("Pairing did not complete; run 'solaar pair' and retry.");
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("Starting ESP32-S3 Unifying controller...");

  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, PIN_CSN);
  if (!kespb.begin()) {
    Serial.println("nRF24L01+ init failed!");
    while (1) { delay(1000); }
  }

  kespb.reconnect();
  readyToType = true;

  WiFi.setSleep(false);
  WiFi.softAP("Logi-Remote", "12345678", currentWifiChannel);
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", []() {
    server.send_P(200, "text/html", INDEX_HTML);
  });
  server.on("/wifi-channel", []() {
    if (!server.hasArg("ch")) {
      server.send(200, "text/plain", String(currentWifiChannel));
      return;
    }
    int ch = server.arg("ch").toInt();
    if (ch < 1 || ch > 13) {
      server.send(400, "text/plain", "Channel must be between 1 and 13");
      return;
    }
    pendingWifiChannel = ch;
    server.send(200, "text/plain", "Switching Wi-Fi AP to channel " + String(ch) + ". Reconnect if disconnected.");
  });
  server.on("/pair", []() {
    pairRequested = true;
    server.send(200, "text/plain", "Pairing triggered—watch Serial Monitor (115200).");
  });
  server.on("/type", []() {
    if (!server.hasArg("text")) {
      server.send(400, "text/plain", "Missing text");
      return;
    }
    pendingText += server.arg("text");
    server.send(200, "text/plain", "Queued");
  });
  server.on("/key", []() {
    if (!server.hasArg("name")) {
      server.send(400, "text/plain", "Missing name");
      return;
    }
    pendingText += "{" + server.arg("name") + "}";
    server.send(200, "text/plain", "Queued");
  });
  server.on("/media", []() {
    if (!server.hasArg("name")) {
      server.send(400, "text/plain", "Missing name");
      return;
    }
    uint16_t usage = parseMediaKey(server.arg("name"));
    if (usage == MEDIA_NONE) {
      server.send(400, "text/plain", "Unknown media key");
      return;
    }
    sendMediaKey(usage);
    server.send(200, "text/plain", "Sent");
  });
  server.begin();
}

void loop() {
  server.handleClient();
  kespb.loop();

  if (pendingWifiChannel != 0) {
    int ch = pendingWifiChannel;
    pendingWifiChannel = 0;
    applyWifiChannel(ch);
  }

  if (pairRequested) {
    pairRequested = false;
    runPairing();
  }

  if (pendingText.length() > 0) {
    String toSend = pendingText;
    pendingText = "";
    sendStreamWithTags(toSend);
  }
}
