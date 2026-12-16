// AT28C64B ROM writer for Arduino Nano + 2x 74HC595
// A0=DS A1=ST_CP A2=SH_CP A3=/CE A4=/OE A5=/WE  (all PORTC)
// D2-D9 = I/O0-I/O7  (D2-D7=PD2-7, D8-D9=PB0-1)

#define DS    0x01
#define ST    0x02
#define SH    0x04
#define N_CE  0x08
#define N_OE  0x10
#define N_WE  0x20

#define PAGE_SIZE 64
#define TIMEOUT_MS 20

static uint8_t ctrl = N_CE | N_OE | N_WE;  // 全て非アクティブ

static inline void setCtrl(bool ce, bool oe, bool we) {  // true = アクティブ(Low)
  ctrl = (ce ? 0 : N_CE) | (oe ? 0 : N_OE) | (we ? 0 : N_WE);
  PORTC = ctrl;
}

static inline void dataOutput() { DDRD |= 0xFC; DDRB |= 0x03; }
static inline void dataInput()  { DDRD &= 0x03; DDRB &= ~0x03; PORTD &= 0x03; PORTB &= ~0x03; }
static inline void dataWrite(uint8_t d) {
  PORTD = (PORTD & 0x03) | ((d & 0x3F) << 2);
  PORTB = (PORTB & ~0x03) | (d >> 6);
}
static inline uint8_t dataRead() {
  return ((PIND >> 2) & 0x3F) | ((PINB & 0x03) << 6);
}

// 16bit MSBファースト。u2(上位)が先に流れ、最終的にu1.Q0=A0, u2.Q0=A8になる
static void setAddr(uint16_t a) {
  for (int8_t i = 15; i >= 0; i--) {
    uint8_t b = (a >> i) & 1;
    PORTC = ctrl | b;
    PORTC = ctrl | b | SH;
  }
  PORTC = ctrl | ST;
  PORTC = ctrl;
  delayMicroseconds(2);
}

static uint8_t readByte(uint16_t a) {
  setAddr(a);
  setCtrl(true, true, false);
  delayMicroseconds(1);
  uint8_t d = dataRead();
  setCtrl(false, false, false);
  return d;
}

// ページ内(同一ページ)の n バイトを書き込み。成功で true
static bool writePage(uint16_t addr, const uint8_t *buf, uint8_t n) {
  dataOutput();
  for (uint8_t i = 0; i < n; i++) {
    setAddr(addr + i);
    dataWrite(buf[i]);
    delayMicroseconds(20);
    setCtrl(true, false, false);   // /CE low
    delayMicroseconds(2);
    setCtrl(true, false, true);    // /WE low
    delayMicroseconds(2);
    setCtrl(true, false, false);   // /WE high
    delayMicroseconds(2);
    setCtrl(false, false, false);  // /CE high
  }
  // データポーリング: 最後に書いたバイトのI/O7が一致すれば完了
  dataInput();
  uint8_t last = buf[n - 1];
  setAddr(addr + n - 1);
  unsigned long t = millis();
  bool ok = false;
  while (millis() - t < TIMEOUT_MS) {
    setCtrl(true, true, false);
    delayMicroseconds(1);
    uint8_t d = dataRead();
    setCtrl(false, false, false);
    if ((d & 0x80) == (last & 0x80)) { ok = true; break; }
  }
  return ok;
}

void setup() {
  DDRC = 0x3F;
  PORTC = N_CE | N_OE | N_WE;
  dataInput();
  Serial.begin(115200);
  Serial.println(F("READY"));
}

// コマンド:
//   R <addr hex> <len hex>\n   -> 16バイトごとに1行のhexで返す。最後に "DONE"
//   W <addr hex> <len hex>\n + 生バイナリlen個 (len<=64, ページ境界を跨がない) -> "OK" / "ERR"
void loop() {
  if (!Serial.available()) return;
  char line[32];
  uint8_t n = Serial.readBytesUntil('\n', line, sizeof(line) - 1);
  line[n] = 0;
  char cmd; unsigned int a, l;
  if (sscanf(line, "%c %x %x", &cmd, &a, &l) != 3) return;

  if (cmd == 'T') {
    static uint8_t before[32];
    uint16_t base = (a >= 16) ? a - 16 : 0;
    for (uint8_t i = 0; i < 32; i++) before[i] = readByte(base + i);
    uint8_t d = l;
    bool ok = writePage(a, &d, 1);
    Serial.print(F("ok=")); Serial.println(ok);
    delay(50);
    for (uint8_t i = 0; i < 32; i++) {
      uint8_t n2 = readByte(base + i);
      if (n2 != before[i]) {
        Serial.print(base + i, HEX); Serial.print(F(": "));
        Serial.print(before[i], HEX); Serial.print(F("->"));
        Serial.println(n2, HEX);
      }
    }
    Serial.println(F("DONE"));
    return;
  }
  if (cmd == 'R') {
    for (unsigned int i = 0; i < l; i++) {
      uint8_t d = readByte(a + i);
      if (d < 16) Serial.print('0');
      Serial.print(d, HEX);
      Serial.print(((i & 15) == 15 || i == l - 1) ? '\n' : ' ');
    }
    Serial.println(F("DONE"));
  } else if (cmd == 'W') {
    static uint8_t buf[PAGE_SIZE];
    if (l == 0 || l > PAGE_SIZE || (a % PAGE_SIZE) + l > PAGE_SIZE) {
      Serial.println(F("ERR range")); return;
    }
    if (Serial.readBytes(buf, l) != l) { Serial.println(F("ERR rx")); return; }
    Serial.println(writePage(a, buf, l) ? F("OK") : F("ERR write"));
  }
}
