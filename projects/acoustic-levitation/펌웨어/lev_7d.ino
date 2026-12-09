// ============================================================
// [lev_7d] 스케치 ⑦d = z / x / y 축 속도 사다리 — 상판·하판에 "같은 파일"을 올린다
// ------------------------------------------------------------
// ⑦c와 다른 점 (2026-11-10)
//   A. 속도 상한 800 -> 900 mm/s. z 실제 최고 속도는 2주기마다 1카운트 = 약 862 mm/s (구동 루프 구조상 이게 끝)
//   B. 축에 -x / -y 추가: 가운데 -> 반대쪽으로 갔다가 돌아온다 (좌우 비대칭 확인용)
//   C. 단계표 앞에 시뮬레이터용 설정 한 줄(CFG,...)을 찍는다. 시리얼 출력 전체를 복사해 뷰어에 붙여 넣으면 같은 조건이 된다
//   D. 기본 속도 목록 = 실제로 낼 수 있는 속도 8단계 (43 ~ 862 mm/s)
//   구동 루프·위상표 계산·동기 순서는 ⑦c와 한 글자도 같다
// ------------------------------------------------------------
// 바탕: ⑦a(lev_7a, 11/09 z 왕복 10회 확인). 위상표 계산·동기선·슬롯 구조는 ⑦a와 같다.
// 역할: D3 를 GND 에 연결 = 상판 / 비워 두면 = 하판
// 선:   상판 D9 4MHz -> 하판 D47 + 상판 자기 D47, 상판 D4 박자 -> 하판 D18, GND <-> GND
//       상판 D14(TX3) -> 하판 D15(RX3)  ← ⑦c 에서 새로 쓰는 선 (설정 전달)
//
// ⑦a와 다른 점
//   1. 메뉴 0번에서 축을 고른다: z(⑦a와 같은 방식) / x / y.
//   2. x·y: 경로 위의 점(0.25mm 간격)마다 위상표를 구동 전에 미리 계산해 두고,
//      구동 중에는 40kHz 한 주기가 끝날 때 "어느 표를 읽을지" 포인터만 바꾼다 (복사 없음).
//      상판·하판이 같은 일정표로 같은 주기에 표를 바꾼다. 구동 중 통신은 없다.
//   3. 상판이 Enter 직후 D14 -> 하판 D15 로 설정을 보낸다. 하판은 그걸로 자기 위상표와 일정표를 만든다.
//      설정을 못 받으면 하판은 가운데 고정 표로 돈다 (z 는 그래도 되고, x·y 는 제대로 안 된다).
//   4. 위상표를 주소 대신 포인터로 읽는다. 슬롯마다 쓰는 사이클 수는 ⑦a와 같다 (역어셈블 확인).
//   5. 속도 상한 200 -> 800 mm/s. 실제 속도는 주기 단위로 반올림되니 일정표의 v 값을 쓴다.
//      앞 단계와 실제 속도가 같아지면 단계표에 표시한다.
//   6. 상판 뒤집힘 보정: 상판 위상 계산에서 x 를 -x 로 (FLIP_X_TOP). 첫 x 시험에서 확인할 것.
//   7. 하판 박자 대기를 튼튼하게: 상판이 리셋되며 박자선이 떠도(HIGH 유지) 속지 않는다.
//
// 쓰는 순서 (⑦a와 같고 하나만 추가)
//   1) 15V 켜기 -> USB 꽂기
//   2) 상판 시리얼 모니터 열기 (115200, 줄 끝 '새 줄') -> 메뉴
//   3) 메뉴가 뜨면 하판 리셋 버튼 (하판 시리얼 모니터를 따로 열면 그게 리셋이고, 설정을 받았는지도 보인다)
//   4) 값 입력 -> 단계표 확인 -> 녹화 -> Enter
//   5) 상판이 하판에 설정을 보내고 약 2초 뒤 구동 시작 (그 순간이 t=0)
//   6) 시작 유지(H초) 동안 시료를 가운데에 올린다
//   이탈하면: 상판 리셋(시리얼 모니터 다시 열기) -> 하판 리셋 -> 4)부터
//
// !! 구동 중에는 시리얼 모니터를 다시 열지 않는다
// !! 끌 때는 USB 먼저 뽑고 15V 를 끈다
// ============================================================
#if !defined(__AVR_ATmega2560__)
#error "Mega 2560 전용. 도구 > 보드 > Arduino Mega or Mega 2560"
#endif
#include <avr/eeprom.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>

// ---------------- 위상표 (상판·하판 같게. 업로드할 때만 바뀐다) ----------------
const float   GAP_MM          = 112.8;  // 상판·하판 트랜스듀서 앞면 사이 거리 (mm)
const float   SOUND_MPS       = 345.2;  // 위상표용 음속. 실내 22.0℃ 이상 = 345.2, 20.0~21.9℃ = 343.7
const uint8_t TOP_SHIFT_SLOTS = 5;      // 상판 위상 추가: 5 = 180°
const uint8_t BOTTOM_TRIM     = 0;      // 하판 미세 보정 (4MHz 카운트, 0~9)
const bool    FLIP_X_TOP      = true;   // 상판 뒤집힘 보정: 상판 계산에서 x -> -x
const bool    FLIP_Y_TOP      = false;  // y 도 뒤집혀 있으면 true

// ---------------- 메뉴 기본값 (EEPROM 이 비어 있을 때 한 번만 쓰인다) ----------------
const float   DEF_TEMP_C   = 22.5;
const float   DEF_SPEEDS[] = { 43, 86, 173, 247, 345, 432, 575, 862 };   // 22~23℃에서 τ = 40,20,10,7,5,4,3,2 주기
const uint8_t DEF_TRIPS    = 5;
const float   DEF_D_MM     = 10.0;
const float   DEF_T_S      = 5.0;
const float   DEF_H_S      = 15.0;

// ==== PURE-BEGIN (Arduino 함수를 안 쓰는 부분. PC 시험에서 이 구간을 그대로 가져다 돌린다) ====
const uint8_t  ADJ_UP    = 10;          // z: 슬롯 하나 1카운트 늘림 -> 상판 3.6° 늦춤 (위로)
const uint8_t  ADJ_DOWN  = 8;           // z: 슬롯 하나 1카운트 줄임 -> 상판 3.6° 당김 (아래로)
const uint8_t  AX_Z = 0, AX_X = 1, AX_Y = 2;
const uint8_t  MAX_STAGES = 16;
const uint8_t  MAX_TRIPS  = 10;
const uint16_t MAX_TOTAL_TRIPS = 100;   // 한 시행의 왕복 합계 상한 (메모리)
const uint16_t MAX_SEGS   = 1 + MAX_TOTAL_TRIPS * 4 + 1;
const uint16_t PERIODS_PER_MS = 40;     // 40kHz 한 주기 = 25us
const float    V_MIN = 0.5, V_MAX = 900.0;          // mm/s (z 최고 = 2주기당 1카운트 ≈ 862)
const float    LAT_STEP_MM = 0.25;                  // x·y 경로 점 간격
const float    Z_D_MAX = 30.0, LAT_D_MAX = 10.0;    // 이동 거리 상한 (mm)
const uint8_t  NP_MAX = 41;                         // x·y 경로 점 수 상한 (10mm / 0.25mm + 1)
const uint8_t  TAB_BYTES = 70;                      // 위상표 하나 = 슬롯 10개 x 포트 7개

struct Cfg {
  uint8_t magic;
  uint8_t axis;
  int8_t  sgn;          // x·y 방향: +1 / -1 (z 는 항상 +1)
  float   tempC;
  uint8_t nSpeeds;
  float   speeds[MAX_STAGES];
  uint8_t trips;
  float   dMM, tS, hS;
};
const uint8_t CFG_MAGIC = 0x7D;   // ⑦c(0x7C) EEPROM 값은 버리고 기본값으로 시작

// 구동 루프가 읽는 구간 하나: reload 주기마다 사건 1번, 사건이 n번 나면 다음 구간.
// 사건마다: z 면 상판을 3.6° 민다(adj = 10/8), x·y 면 다음 위상표로 넘어간다(d = +70/-70 바이트).
struct Seg { uint16_t reload; uint16_t n; uint8_t adj; int8_t d; };

struct Plan {
  uint8_t  axis;
  int8_t   sgn;                            // x·y 방향 +1 / -1
  float    soundMps, perCountMM, stepMM;   // 음속, z 1카운트 길이, 사건 하나의 이동 길이
  uint16_t dSteps, tMs, hMs;
  uint8_t  startStage, firstTrips, trips, nStages, nPts;
  uint16_t tauP[MAX_STAGES];
  uint16_t nSegs;
};

float soundFromTemp(float tC) { return 331.3 + 0.606 * tC; }
float dMaxFor(uint8_t axis) { return axis == AX_Z ? Z_D_MAX : LAT_D_MAX; }

uint16_t tauPeriodsFor(float stepMM, float v) {
  float p = stepMM / v * 40000.0;
  if (p < 2) p = 2;
  if (p > 65535) p = 65535;
  return (uint16_t)(p + 0.5);
}

float speedFor(float stepMM, uint16_t tauP) { return stepMM * 40000.0 / tauP; }

uint16_t totalTrips(const Cfg &c, uint8_t start, uint8_t first) {
  return first + (uint16_t)c.trips * (uint16_t)(c.nSpeeds - start);
}

bool cfgValid(const Cfg &c) {
  if (c.magic != CFG_MAGIC) return false;
  if (c.axis > AX_Y) return false;
  if (!(c.sgn == 1 || (c.sgn == -1 && c.axis != AX_Z))) return false;
  if (!(c.tempC >= 0 && c.tempC <= 45)) return false;
  if (c.nSpeeds < 1 || c.nSpeeds > MAX_STAGES) return false;
  for (uint8_t i = 0; i < c.nSpeeds; i++) if (!(c.speeds[i] >= V_MIN && c.speeds[i] <= V_MAX)) return false;
  if (c.trips < 1 || c.trips > MAX_TRIPS) return false;
  if (!(c.dMM >= 0.1 && c.dMM <= dMaxFor(c.axis))) return false;
  if (!(c.tS >= 0.1 && c.tS <= 60)) return false;
  if (!(c.hS >= 1 && c.hS <= 60)) return false;
  return true;
}

bool argsValid(const Cfg &c, uint8_t start, uint8_t first) {
  if (!cfgValid(c)) return false;
  if (start < 1 || start > c.nSpeeds) return false;
  if (first < 1 || first > MAX_TRIPS) return false;
  return totalTrips(c, start, first) <= MAX_TOTAL_TRIPS;
}

// cfg + 시작 단계(1부터) + 시작 단계 왕복 수 -> plan 과 segs. 상판·하판이 같은 일정표를 만든다.
void buildPlan(const Cfg &c, uint8_t startStage, uint8_t firstTrips, bool isTop, Plan &p, Seg *segs) {
  p.axis       = c.axis;
  p.sgn        = c.sgn;
  p.soundMps   = soundFromTemp(c.tempC);
  p.perCountMM = p.soundMps / 40000.0 * 1000.0 / 200.0;
  p.stepMM     = (c.axis == AX_Z) ? p.perCountMM : LAT_STEP_MM;
  long v;
  v = lround(c.dMM / p.stepMM); if (v < 1) v = 1;
  if (c.axis != AX_Z && v > NP_MAX - 1) v = NP_MAX - 1;
  p.dSteps = (uint16_t)v;
  v = lround(c.tS * 1000.0); if (v < 1) v = 1; p.tMs = (uint16_t)v;
  v = lround(c.hS * 1000.0); if (v < 1) v = 1; p.hMs = (uint16_t)v;
  p.nPts = (c.axis == AX_Z) ? 1 : (uint8_t)(p.dSteps + 1);
  p.startStage = startStage; p.firstTrips = firstTrips; p.trips = c.trips; p.nStages = c.nSpeeds;
  for (uint8_t s = 0; s < c.nSpeeds; s++) p.tauP[s] = tauPeriodsFor(p.stepMM, c.speeds[s]);

  uint8_t aUp = 0, aDn = 0; int8_t dF = 0, dB = 0;
  if (c.axis == AX_Z) { if (isTop) { aUp = ADJ_UP; aDn = ADJ_DOWN; } }   // 하판은 z 에서 아무것도 안 바꾼다
  else { dF = (int8_t)TAB_BYTES; dB = -(int8_t)TAB_BYTES; }

  uint16_t k = 0;
  segs[k++] = { PERIODS_PER_MS, p.hMs, 0, 0 };               // 시작 유지 (시료 올리기)
  for (uint8_t s = startStage - 1; s < c.nSpeeds; s++) {
    uint8_t nt = (s == startStage - 1) ? firstTrips : c.trips;
    for (uint8_t i = 0; i < nt; i++) {
      segs[k++] = { p.tauP[s], p.dSteps, aUp, dF };            // 가는 쪽 (z 위 / x·y +)
      segs[k++] = { PERIODS_PER_MS, p.tMs, 0, 0 };             // T 유지
      segs[k++] = { p.tauP[s], p.dSteps, aDn, dB };            // 오는 쪽
      segs[k++] = { PERIODS_PER_MS, p.tMs, 0, 0 };             // T 유지
    }
  }
  segs[k++] = { PERIODS_PER_MS, 1000, 0, 0 };                 // 끝: 가운데에서 계속 유지 (이 구간만 반복)
  p.nSegs = k;
}

// 상판 -> 하판 설정 패킷
struct Packet { uint8_t h1, h2; Cfg cfg; uint8_t start, first; uint8_t crc; };
const uint8_t PK_H1 = 0xA5, PK_H2 = 0x7C;

uint8_t crc8(const uint8_t *p, uint16_t n) {
  uint8_t c = 0;
  while (n--) { c ^= *p++; for (uint8_t b = 0; b < 8; b++) c = (c & 0x80) ? (uint8_t)((c << 1) ^ 0x07) : (uint8_t)(c << 1); }
  return c;
}
uint16_t packetBodyLen() { return offsetof(Packet, crc) - offsetof(Packet, cfg); }
void makePacket(Packet &pk, const Cfg &c, uint8_t st, uint8_t ft) {
  memset(&pk, 0, sizeof(pk));
  pk.h1 = PK_H1; pk.h2 = PK_H2; pk.cfg = c; pk.start = st; pk.first = ft;
  pk.crc = crc8((const uint8_t *)&pk.cfg, packetBodyLen());
}
bool packetOk(const Packet &pk) {
  return pk.h1 == PK_H1 && pk.h2 == PK_H2 && pk.crc == crc8((const uint8_t *)&pk.cfg, packetBodyLen());
}
// ==== PURE-END ====

// 실제 배선 표. 인덱스 = CH00~CH48 (상판·하판 동일) — ⑥·⑦a와 같다
const uint8_t CH_PIN_TOP[49] = { 22, 24, 23, 25, 26, 28, 27, 36, 37, 35, 34, 32, 33, 31, 42, 44, 43, 45, 46, 48, 49, 11, 53, 52, 12, 13, 51, 50, A3, A4, A0, A1, A5, A6, A2, A10, A14, A13, A9, A8, A12, A11, 29, 30, 39, 40, A7, A15, 41 };
const uint8_t CH_PIN_BOT[49] = { 22, 24, 23, 25, 26, 28, 27, 36, 37, 35, 34, 32, 33, 31, 42, 44, 43, 45, 46, 48, 49, 11, 53, 52, 12, 13, 51, 50, A3, A4, A0, A1, A5, A6, A2, A10, A14, A13, A9, A8, A12, A11, 29, 30, 39, 40, A7, A15, 41 };

const uint8_t BOTTOM_START = 6;         // 하판이 박자 신호를 받은 뒤 첫 슬롯

// ==== TABLE-BEGIN (위상표 만들기. PC 시험에서 핀 함수만 흉내 내고 그대로 돌린다) ====
uint8_t tabs[NP_MAX][TAB_BYTES];         // 경로 점마다 위상표. 바이트 순서 = 슬롯 j 마다 A, C, B, F, G, K, L
uint8_t chPort[49], chMask[49];          // 채널 -> 포트 순번(0~6), 비트
uint8_t slotBuf[49];                     // 표 하나 만들 때 쓰는 채널별 시작 슬롯
float   refR = 0;                        // 기준 거리 (가운데 초점일 때 가장 먼 채널). 모든 점에서 같은 값

uint8_t portIndex(uint8_t pin) {        // OUTS 순서와 같게: A=0, C=1, B=2, F=3, G=4, K=5, L=6
  volatile uint8_t *r = portOutputRegister(digitalPinToPort(pin));
  if (r == &PORTA) return 0; if (r == &PORTC) return 1; if (r == &PORTB) return 2;
  if (r == &PORTF) return 3; if (r == &PORTG) return 4; if (r == &PORTK) return 5;
  if (r == &PORTL) return 6;
  return 0xFF;                           // 여기로 오면 배선 표 오류 (그 채널은 안 나간다)
}

void initPins(bool isTop) {
  const uint8_t *pin = isTop ? CH_PIN_TOP : CH_PIN_BOT;
  for (uint8_t c = 0; c < 49; c++) { chPort[c] = portIndex(pin[c]); chMask[c] = digitalPinToBitMask(pin[c]); }
  const float pitch = 16.5, h = GAP_MM / 2.0;
  refR = 0;
  for (uint8_t c = 0; c < 49; c++) {
    float dx = (c % 7 - 3) * pitch, dy = (c / 7 - 3) * pitch;
    float r = sqrt(dx * dx + dy * dy + h * h); if (r > refR) refR = r;
  }
}

// 초점 (fx, fy) [mm, 하판 기준 좌표] 에 맞춘 채널별 시작 슬롯. 상판은 뒤집힘 보정을 한다.
void computeSlots(bool isTop, float fx, float fy, uint8_t *slots) {
  const float pitch = 16.5, h = GAP_MM / 2.0;
  const float lambda = SOUND_MPS / 40000.0 * 1000.0;
  if (isTop) { if (FLIP_X_TOP) fx = -fx; if (FLIP_Y_TOP) fy = -fy; }
  for (uint8_t c = 0; c < 49; c++) {
    float dx = (c % 7 - 3) * pitch - fx, dy = (c / 7 - 3) * pitch - fy;
    float r = sqrt(dx * dx + dy * dy + h * h);
    long k = lround((refR - r) / lambda * 10.0);
    uint8_t s = (uint8_t)(((k % 10) + 10) % 10);
    if (isTop) s = (s + TOP_SHIFT_SLOTS) % 10;
    slots[c] = s;
  }
}

void fillTable(bool isTop, const uint8_t *slots, uint8_t *out) {
  memset(out, 0, TAB_BYTES);
  for (uint8_t j = 0; j < 10; j++) {
    uint8_t slot = isTop ? j : (j + BOTTOM_START) % 10;
    uint8_t *o = out + j * 7;
    for (uint8_t c = 0; c < 49; c++) {
      if (chPort[c] > 6) continue;
      uint8_t d = (slot + 10 - slots[c]) % 10;
      if (d < 5) o[chPort[c]] |= chMask[c];
    }
    o[6] |= _BV(2);                                    // D47(PL2) 입력 + 풀업 유지
    if (isTop && slot < 5) o[4] |= _BV(5);             // 상판 D4(PG5) 박자 신호
  }
}

void buildAllTables(bool isTop, const Plan &p) {
  for (uint8_t i = 0; i < p.nPts; i++) {
    float fx = (p.axis == AX_X) ? p.sgn * (i * LAT_STEP_MM) : 0;
    float fy = (p.axis == AX_Y) ? p.sgn * (i * LAT_STEP_MM) : 0;
    computeSlots(isTop, fx, fy, slotBuf);
    fillTable(isTop, slotBuf, tabs[i]);
  }
  computeSlots(isTop, 0, 0, slotBuf);                  // 출력용: 가운데 표의 슬롯
}
// ==== TABLE-END ====

void printSlots() {
  Serial.println(F("가운데 초점 채널별 시작 슬롯 (x36도). 줄 = J1 쪽부터, 칸 = J1·J3·J5·J7 쪽부터:"));
  for (uint8_t r = 0; r < 7; r++) {
    Serial.print(F("  "));
    for (uint8_t c = 0; c < 7; c++) { Serial.print(slotBuf[r * 7 + c]); Serial.print(' '); }
    Serial.println();
  }
}

// ---------------- 메뉴 (상판) ----------------
Seg  segs[MAX_SEGS];
Cfg  cfg;
Plan plan;
char lineBuf[100];

void loadDefaults() {
  cfg.magic = CFG_MAGIC; cfg.axis = AX_Z; cfg.sgn = 1; cfg.tempC = DEF_TEMP_C;
  cfg.nSpeeds = sizeof(DEF_SPEEDS) / sizeof(DEF_SPEEDS[0]);
  for (uint8_t i = 0; i < cfg.nSpeeds; i++) cfg.speeds[i] = DEF_SPEEDS[i];
  cfg.trips = DEF_TRIPS; cfg.dMM = DEF_D_MM; cfg.tS = DEF_T_S; cfg.hS = DEF_H_S;
}

void readLine() {
  uint8_t i = 0;
  for (;;) {
    int ch = Serial.read();
    if (ch < 0) continue;
    if (ch == '\n') break;
    if (ch == '\r') continue;
    if (i < sizeof(lineBuf) - 1) lineBuf[i++] = (char)ch;
  }
  lineBuf[i] = 0;
  Serial.println(lineBuf);
}

const char *skipSp(const char *s) { while (*s == ' ' || *s == '\t' || *s == ',') s++; return s; }

float askNum(const __FlashStringHelper *q, float def, uint8_t digits, float lo, float hi, bool integer) {
  for (;;) {
    Serial.print(q); Serial.print(F(" [")); Serial.print(def, digits); Serial.print(F("]: "));
    readLine();
    const char *s = skipSp(lineBuf);
    if (*s == 0) return def;
    char *e;
    double v = strtod(s, &e);
    if (e != s && *skipSp(e) == 0 && v >= lo && v <= hi && (!integer || v == (double)(long)v)) return v;
    Serial.print(F("  -> ")); Serial.print(lo, digits); Serial.print(F(" ~ ")); Serial.print(hi, digits);
    Serial.println(integer ? F(" 사이 정수로 다시") : F(" 사이 숫자로 다시"));
  }
}

char axisChar(uint8_t a) { return a == AX_X ? 'x' : (a == AX_Y ? 'y' : 'z'); }
void printAxis(uint8_t a, int8_t sg) { if (sg < 0) Serial.print('-'); Serial.print(axisChar(a)); }

void askAxis() {
  for (;;) {
    Serial.print(F("0. 축 z / x / -x / y / -y [")); printAxis(cfg.axis, cfg.sgn); Serial.print(F("]: "));
    readLine();
    const char *s = skipSp(lineBuf);
    if (*s == 0) return;
    int8_t sg = 1;
    if (*s == '-') { sg = -1; s++; } else if (*s == '+') s++;
    char c = *s | 0x20;
    if (*skipSp(s + 1) == 0 && (c == 'z' || c == 'x' || c == 'y') && !(c == 'z' && sg < 0)) {
      cfg.axis = (c == 'x') ? AX_X : (c == 'y' ? AX_Y : AX_Z);
      cfg.sgn = sg;
      return;
    }
    Serial.println(F("  -> z, x, -x, y, -y 중 하나로 다시"));
  }
}

void printSpeeds(const float *v, uint8_t n) {
  for (uint8_t i = 0; i < n; i++) { if (i) Serial.print(' '); Serial.print(v[i], 1); }
}

void askSpeeds() {
  for (;;) {
    Serial.println(F("2. 속도 목록 mm/s — Enter = 아래 목록 그대로 / 0 = 기본 9단계 / 직접 = 띄어쓰기로 (최대 16개)"));
    Serial.print(F("   [")); printSpeeds(cfg.speeds, cfg.nSpeeds); Serial.print(F("]: "));
    readLine();
    const char *s = skipSp(lineBuf);
    if (*s == 0) return;
    float tmp[MAX_STAGES]; uint8_t n = 0; bool ok = true;
    while (*s) {
      char *e;
      double v = strtod(s, &e);
      if (e == s || n >= MAX_STAGES) { ok = false; break; }
      tmp[n++] = v;
      s = skipSp(e);
    }
    if (ok && n == 1 && tmp[0] == 0) {
      cfg.nSpeeds = sizeof(DEF_SPEEDS) / sizeof(DEF_SPEEDS[0]);
      for (uint8_t i = 0; i < cfg.nSpeeds; i++) cfg.speeds[i] = DEF_SPEEDS[i];
      return;
    }
    for (uint8_t i = 0; i < n; i++) if (!(tmp[i] >= V_MIN && tmp[i] <= V_MAX)) ok = false;
    if (ok && n > 0) {
      cfg.nSpeeds = n;
      for (uint8_t i = 0; i < n; i++) cfg.speeds[i] = tmp[i];
      return;
    }
    Serial.println(F("  -> 0.5 ~ 900 사이 숫자로, 16개까지 다시"));
  }
}

void printSec(uint32_t periods) { Serial.print(periods / 40000.0, 2); }

void printSchedule() {
  const float st = plan.stepMM;
  const bool z = (plan.axis == AX_Z);
  // 시뮬레이터(뷰어)용 한 줄. 키=값, 쉼표 구분. 뷰어는 이 줄과 아래 CSV 를 읽는다
  Serial.print(F("\nCFG,fw=lev_7d,axis=")); printAxis(plan.axis, cfg.sgn);
  Serial.print(F(",temp=")); Serial.print(cfg.tempC, 1);
  Serial.print(F(",c_air=")); Serial.print(plan.soundMps, 2);
  Serial.print(F(",c_tab=")); Serial.print(SOUND_MPS, 2);
  Serial.print(F(",gap=")); Serial.print(GAP_MM, 2);
  Serial.print(F(",top_shift=")); Serial.print(TOP_SHIFT_SLOTS);
  Serial.print(F(",bottom_trim=")); Serial.print(BOTTOM_TRIM);
  Serial.print(F(",bottom_start=")); Serial.print(BOTTOM_START);
  Serial.print(F(",flip_x=")); Serial.print(FLIP_X_TOP ? 1 : 0);
  Serial.print(F(",flip_y=")); Serial.print(FLIP_Y_TOP ? 1 : 0);
  Serial.print(F(",step_mm=")); Serial.print(plan.stepMM, 6);
  Serial.print(F(",d_steps=")); Serial.print(plan.dSteps);
  Serial.print(F(",t_ms=")); Serial.print(plan.tMs);
  Serial.print(F(",h_ms=")); Serial.print(plan.hMs);
  Serial.print(F(",trips=")); Serial.print(plan.trips);
  Serial.print(F(",start=")); Serial.print(plan.startStage);
  Serial.print(F(",first=")); Serial.print(plan.firstTrips);
  Serial.print(F(",tau_p="));
  for (uint8_t s = 0; s < plan.nStages; s++) { if (s) Serial.print(' '); Serial.print(plan.tauP[s]); }
  Serial.println();
  Serial.println(F("\n==== 설정 ===="));
  Serial.print(F("축 ")); printAxis(plan.axis, cfg.sgn);
  Serial.print(F(", 온도 ")); Serial.print(cfg.tempC, 1);
  Serial.print(F("℃ -> 음속 ")); Serial.print(plan.soundMps, 1); Serial.println(F("m/s"));
  Serial.print(F("위상표 음속 ")); Serial.print(SOUND_MPS, 1); Serial.print(F("m/s (업로드 고정값), 상판 뒤집힘 보정 x:"));
  Serial.print(FLIP_X_TOP ? F("예") : F("아니오")); Serial.print(F(" y:")); Serial.println(FLIP_Y_TOP ? F("예") : F("아니오"));
  Serial.print(F("D ")); Serial.print(plan.dSteps); Serial.print(z ? F("카운트") : F("점 이동"));
  Serial.print(F(" = ")); Serial.print(plan.dSteps * st, 3); Serial.print(F("mm (한 걸음 "));
  Serial.print(st, 5); Serial.print(F("mm), T ")); Serial.print(plan.tMs / 1000.0, 3);
  Serial.print(F("s, H ")); Serial.print(plan.hMs / 1000.0, 3); Serial.print(F("s, 왕복 "));
  Serial.print(plan.trips); Serial.print(F("회 (시작 단계 ")); Serial.print(plan.startStage);
  Serial.print(F("은 ")); Serial.print(plan.firstTrips); Serial.println(F("회)"));
  if (!z) { Serial.print(F("위상표 ")); Serial.print(plan.nPts); Serial.println(F("개 (경로 점마다 하나)")); }

  Serial.println(F("\n==== 단계표 (t=0 = 구동 시작 순간) ===="));
  Serial.println(F("단계  속도mm/s  τms      왕복  시작s     끝s"));
  uint32_t t = (uint32_t)plan.hMs * PERIODS_PER_MS;
  const uint32_t holdP = (uint32_t)plan.tMs * PERIODS_PER_MS;
  for (uint8_t s = plan.startStage - 1; s < plan.nStages; s++) {
    const uint8_t nt = (s == plan.startStage - 1) ? plan.firstTrips : plan.trips;
    const uint32_t moveP = (uint32_t)plan.dSteps * plan.tauP[s];
    Serial.print(F("  ")); Serial.print(s + 1); Serial.print(F("   "));
    Serial.print(speedFor(st, plan.tauP[s]), 3); Serial.print(F("   "));
    Serial.print(plan.tauP[s] / 40.0, 3); Serial.print(F("   ")); Serial.print(nt); Serial.print(F("    "));
    printSec(t); Serial.print(F("   "));
    t += (moveP + holdP) * 2 * nt;
    printSec(t);
    if (s > plan.startStage - 1 && plan.tauP[s] == plan.tauP[s - 1]) Serial.print(F("   <- 앞 단계와 실제 속도 같음"));
    Serial.println();
  }
  Serial.print(F("총 ")); Serial.print(t / 40000.0 / 60.0, 1); Serial.println(F("분. 그 뒤 가운데에서 계속 유지"));

  Serial.print(F("\n==== 일정표 CSV ("));
  Serial.print(z ? F("U = 위로, D = 아래로") : F("F = 고른 방향으로, B = 가운데로"));
  Serial.println(F(") ===="));
  Serial.println(F("axis,stage,v_mm_s,tau_ms,trip,dir,move_start_s,move_end_s,hold_end_s"));
  t = (uint32_t)plan.hMs * PERIODS_PER_MS;
  for (uint8_t s = plan.startStage - 1; s < plan.nStages; s++) {
    const uint8_t nt = (s == plan.startStage - 1) ? plan.firstTrips : plan.trips;
    const uint32_t moveP = (uint32_t)plan.dSteps * plan.tauP[s];
    for (uint8_t i = 0; i < nt; i++) {
      for (uint8_t d = 0; d < 2; d++) {
        printAxis(plan.axis, cfg.sgn); Serial.print(',');
        Serial.print(s + 1); Serial.print(',');
        Serial.print(speedFor(st, plan.tauP[s]), 3); Serial.print(',');
        Serial.print(plan.tauP[s] / 40.0, 3); Serial.print(',');
        Serial.print(i + 1); Serial.print(',');
        Serial.print(z ? (d ? 'D' : 'U') : (d ? 'B' : 'F')); Serial.print(',');
        printSec(t); Serial.print(','); t += moveP;
        printSec(t); Serial.print(','); t += holdP;
        printSec(t); Serial.println();
      }
    }
  }
  Serial.println(F("==== 끝 ===="));
}

void runMenu(uint8_t &st, uint8_t &ft) {
  if (!cfgValid(cfg)) loadDefaults();
  for (;;) {
    Serial.println(F("\n---- ⑦d 메뉴 (그냥 Enter = [ ] 안의 값) ----"));
    Serial.println(F("※ 지금 하판 리셋 버튼을 한 번 누를 것 (Enter 로 시작하기 전 아무 때나)"));
    askAxis();
    cfg.tempC = askNum(F("1. 지금 온도 (℃)"), cfg.tempC, 1, 0, 45, false);
    askSpeeds();
    cfg.trips = (uint8_t)askNum(F("3. 단계마다 왕복 수 N"), cfg.trips, 0, 1, MAX_TRIPS, true);
    const float dMax = dMaxFor(cfg.axis);
    if (cfg.dMM > dMax) cfg.dMM = dMax;
    cfg.dMM   = askNum(cfg.axis == AX_Z ? F("4. 이동 거리 D (mm, z 는 30 까지)") : F("4. 이동 거리 D (mm, x·y 는 10 까지)"),
                       cfg.dMM, 2, 0.1, dMax, false);
    cfg.tS    = askNum(F("5. 이동 뒤 유지 T (초)"), cfg.tS, 1, 0.1, 60, false);
    cfg.hS    = askNum(F("6. 시작 전 유지 H (초, 시료 올리는 시간)"), cfg.hS, 0, 1, 60, false);
    st = (uint8_t)askNum(F("7. 시작 단계 (이탈 뒤 다시 할 때만 바꿈)"), 1, 0, 1, cfg.nSpeeds, true);
    ft = (uint8_t)askNum(F("8. 시작 단계 왕복 수 (이탈 뒤: N - 돌아오는 쪽 판정 수)"), cfg.trips, 0, 1, MAX_TRIPS, true);
    if (totalTrips(cfg, st, ft) > MAX_TOTAL_TRIPS) {
      Serial.print(F("  -> 왕복 합계 ")); Serial.print(totalTrips(cfg, st, ft));
      Serial.println(F("회. 100회 이하가 되게 N 이나 속도 수를 줄여서 다시"));
      continue;
    }
    buildPlan(cfg, st, ft, true, plan, segs);
    printSchedule();
    Serial.println(F("\n하판 리셋 했는지 확인 -> 영상 녹화 시작 -> Enter = 구동 시작 / r = 다시 입력"));
    readLine();
    const char *s = skipSp(lineBuf);
    if (*s != 'r' && *s != 'R') break;
  }
  eeprom_update_block(&cfg, (void *)0, sizeof(cfg));
}

// ---------------- 하판: 설정 받기 ----------------
uint8_t rxBuf[sizeof(Packet)];
uint8_t rxN = 0;

bool pollPacket(Packet &out) {
  while (Serial3.available()) {
    uint8_t b = (uint8_t)Serial3.read();
    if (rxN == 0 && b != PK_H1) continue;
    if (rxN == 1 && b != PK_H2) { rxN = (b == PK_H1) ? 1 : 0; continue; }
    rxBuf[rxN++] = b;
    if (rxN == sizeof(Packet)) {
      rxN = 0;
      memcpy(&out, rxBuf, sizeof(Packet));
      if (packetOk(out)) return true;
    }
  }
  return false;
}

// ---- 한 주기(슬롯 10개) 출력: 인라인 어셈블리 ----
// 슬롯마다: 플래그(OCF5A) 기다림 -> 플래그 지움 -> 표에서 7바이트를 Z+ 로 차례로 읽어 7개 포트에 쓴다.
// ⑥·⑦a의 C 코드가 만들던 명령과 사이클이 같다 (sbis/rjmp, out, 2x7 읽기, out x5, sts x2).
// 70바이트 표를 Z+ 로 읽어서 오프셋 63 제한이 없고, 컴파일러가 순서를 바꿀 수 없다.
// 주소: TIFR5 = I/O 0x1A (OCF5A = 비트 1), PORTA 0x02, PORTC 0x08, PORTB 0x05, PORTF 0x11, PORTG 0x14 (I/O),
//       PORTK 0x108, PORTL 0x10B, OCR5AH 0x129, OCR5AL 0x128 (메모리). ⑥ 역어셈블의 주소와 같다.
#define S_WAIT "1: sbis 0x1a, 1\n\t" "rjmp 1b\n\t" "out 0x1a, %[flag]\n\t"
#define S_OUT  "ld __tmp_reg__, Z+\n\t" "out 0x02, __tmp_reg__\n\t" \
               "ld __tmp_reg__, Z+\n\t" "out 0x08, __tmp_reg__\n\t" \
               "ld __tmp_reg__, Z+\n\t" "out 0x05, __tmp_reg__\n\t" \
               "ld __tmp_reg__, Z+\n\t" "out 0x11, __tmp_reg__\n\t" \
               "ld __tmp_reg__, Z+\n\t" "out 0x14, __tmp_reg__\n\t" \
               "ld __tmp_reg__, Z+\n\t" "sts 0x108, __tmp_reg__\n\t" \
               "ld __tmp_reg__, Z+\n\t" "sts 0x10b, __tmp_reg__\n\t"
#define S_SLOT S_WAIT S_OUT
// 슬롯 경계 직후(TCNT5 가 0~2 일 때) OCR5A 를 바꾼다 (상위 바이트 먼저) — ⑥·⑦a와 같다
#define S_OCR(R) "sts 0x129, __zero_reg__\n\t" "sts 0x128, " R "\n\t"
// 구동 루프 전체 (상판·하판 공통). C 로 쓴 동작:
//   for (;;) {
//     q = cur;                                   // 이번 주기에 읽을 위상표
//     if (pend) { 주기_z한카운트(pend); pend = 0; } else { 주기_보통(); }
//     if (--tick == 0) {                         // 사건 (reload 주기마다)
//       pend = segAdj;  cur += segD;  tick = reload;
//       if (--n == 0) { 다음 구간 읽기 (끝 구간이면 그 구간 반복); tick = reload; }
//     }
//   }
// 사이클 (슬롯 9 출력 끝 -> 슬롯 0 대기 시작): 보통 8, 사건 19, 구간 바꿈 37 (⑥의 1ms 처리 최악 약 38).
// 사건 바로 다음 주기는 사건이 아니다 (reload >= 2) -> z 한카운트 주기와 구간 바꿈이 겹치지 않는다.
#define DRIVE_LOOP_ASM \
  ".Ltop%=:\n\t" \
  "movw r30, %[cur]\n\t" \
  "cpse %[pend], __zero_reg__\n\t" \
  "rjmp .Lpend%=\n\t" \
  S_SLOT S_SLOT S_SLOT S_SLOT S_SLOT S_SLOT S_SLOT S_SLOT S_SLOT S_SLOT \
  ".Lbook%=:\n\t" \
  "sbiw %A[tick], 1\n\t" \
  "breq .Levent%=\n\t" \
  "rjmp .Ltop%=\n\t" \
  ".Levent%=:\n\t" \
  "mov %[pend], %[sadj]\n\t" \
  "add %A[cur], %[sd]\n\t" \
  "adc %B[cur], __zero_reg__\n\t" \
  "sbrc %[sd], 7\n\t" \
  "dec %B[cur]\n\t" \
  "movw %A[tick], %A[rel]\n\t" \
  "subi %A[n], 1\n\t" \
  "sbci %B[n], 0\n\t" \
  "breq .Lload%=\n\t" \
  "rjmp .Ltop%=\n\t" \
  ".Lload%=:\n\t" \
  "cp %A[p], %A[pend_]\n\t" \
  "cpc %B[p], %B[pend_]\n\t" \
  "brne 7f\n\t" \
  "movw %A[p], %A[plast]\n\t" \
  "7:\n\t" \
  "ld %A[rel], X+\n\t" \
  "ld %B[rel], X+\n\t" \
  "ld %A[n], X+\n\t" \
  "ld %B[n], X+\n\t" \
  "ld %[sadj], X+\n\t" \
  "ld %[sd], X+\n\t" \
  "movw %A[tick], %A[rel]\n\t" \
  "rjmp .Ltop%=\n\t" \
  ".Lpend%=:\n\t" \
  S_SLOT \
  S_WAIT S_OCR("%[pend]") S_OUT \
  S_WAIT S_OCR("%[nine]") S_OUT \
  S_SLOT S_SLOT S_SLOT S_SLOT S_SLOT S_SLOT S_SLOT \
  "clr %[pend]\n\t" \
  "rjmp .Lbook%=\n\t"

void setup() {
  pinMode(3, INPUT_PULLUP);
  pinMode(47, INPUT_PULLUP);
  delay(5);
  const bool isTop = (digitalRead(3) == LOW);
  if (isTop) { digitalWrite(4, LOW); pinMode(4, OUTPUT); }   // 박자선을 먼저 LOW 로 잡아 둔다
  const uint8_t *pin = isTop ? CH_PIN_TOP : CH_PIN_BOT;
  for (uint8_t c = 0; c < 49; c++) { digitalWrite(pin[c], LOW); pinMode(pin[c], OUTPUT); }

  initPins(isTop);
  Serial.begin(115200);
  delay(50);
  Serial.println(F("\n[lev_7d] ⑦d z/x/y 속도 사다리 (2026-11-10)"));
  Serial.println(isTop ? F("[상판] D3=GND") : F("[하판] D3 비어 있음"));

  // 기본: 가운데 표 하나, 끝 구간 하나 (하판이 설정을 못 받았을 때도 이대로 돈다)
  cfg.magic = 0;
  plan.axis = AX_Z; plan.sgn = 1; plan.nPts = 1;
  buildAllTables(isTop, plan);
  segs[0] = { PERIODS_PER_MS, 1000, 0, 0 };
  plan.nSegs = 1;
  printSlots();

  // Timer5: 외부 4MHz(T5=D47) 상승엣지, CTC, 10카운트마다 플래그 = 슬롯
  TCCR5A = 0; TCCR5B = _BV(WGM52); OCR5A = 9; TCNT5 = 0; TIFR5 = _BV(OCF5A);

  if (isTop) {
    // ---- 상판: 메뉴 -> 하판에 설정 보내기 -> 구동 ----
    eeprom_read_block(&cfg, (const void *)0, sizeof(cfg));
    uint8_t st, ft;
    runMenu(st, ft);

    Serial3.begin(57600);
    Packet pk; makePacket(pk, cfg, st, ft);
    const unsigned long t0 = millis();
    for (uint8_t i = 0; i < 3; i++) { Serial3.write((const uint8_t *)&pk, sizeof(pk)); Serial3.flush(); delay(20); }
    Serial.println(F("[상판] 하판에 설정 보냄. 위상표 만드는 중..."));
    buildAllTables(true, plan);                          // 메뉴에서 만든 plan (segs 도 이미 있음)
    while (millis() - t0 < 2000) { }                     // 하판이 표를 다 만들 시간 (41개에 약 0.81초, simavr 측정)
    Serial3.end();

    pinMode(9, OUTPUT);
    TCCR2A = _BV(COM2B0) | _BV(WGM21); OCR2A = 1; OCR2B = 0; TCNT2 = 0; TCCR2B = _BV(CS20);  // D9 4MHz
    Serial.println(F("[상판] 4MHz 출력, 구동 시작 (t=0). 이후로는 아무것도 안 찍힘. 시리얼 모니터 다시 열지 말 것."));
    Serial.flush();
    cli(); TIMSK0 = 0;
    TCCR5B |= _BV(CS52) | _BV(CS51) | _BV(CS50);
  } else {
    // ---- 하판: 설정 기다리기 + 박자 기다리기 ----
    pinMode(18, INPUT_PULLUP);
    Serial3.begin(57600);
    Serial.println(F("[하판] 상판 설정과 박자 신호 기다리는 중... (D14->D15, D4->D18, D9->D47 선)"));
    bool got = false, armed = false;
    uint8_t lastCrc = 0;
    unsigned long lowSince = millis();
    for (;;) {
      Packet pk;
      if (pollPacket(pk)) {
        if (!got || pk.crc != lastCrc) {
          if (argsValid(pk.cfg, pk.start, pk.first)) {
            cfg = pk.cfg;
            buildPlan(cfg, pk.start, pk.first, false, plan, segs);
            buildAllTables(false, plan);
            got = true; lastCrc = pk.crc;
            Serial.print(F("[하판] 설정 받음: 축 ")); printAxis(plan.axis, cfg.sgn);
            Serial.print(F(", 단계 ")); Serial.print(plan.startStage); Serial.print('~'); Serial.print(plan.nStages);
            Serial.print(F(", D ")); Serial.print(plan.dSteps * plan.stepMM, 2);
            Serial.print(F("mm, 위상표 ")); Serial.print(plan.nPts); Serial.println(F("개 준비 끝"));
          } else {
            Serial.println(F("[하판] 받은 설정 값이 범위 밖. 무시"));
          }
        }
      }
      if (!(PIND & _BV(PD3))) {
        if (!armed && millis() - lowSince >= 100) armed = true;   // 박자선이 LOW 로 0.1초 = 상판이 메뉴에 있음
      } else if (!armed) {
        lowSince = millis();                                   // 상판이 리셋 중(선이 뜸): 아직 기다림
      } else {
        // 박자인지 확인: 40kHz 박자의 HIGH 는 12.5us. 1.5ms 넘게 HIGH 면 상판 리셋으로 본다
        cli(); TIMSK0 = 0;
        uint16_t k = 0;
        while ((PIND & _BV(PD3)) && k < 4000) k++;
        if (k < 4000) break;                                   // 박자 -> 동기로
        TIMSK0 = _BV(TOIE0); sei();
        armed = false; lowSince = millis();
      }
    }
    if (!got) Serial.println(F("[하판] 설정 없이 시작 -> 가운데 고정 표"));
    // ⑥과 같은 동기 순서 (인터럽트는 이미 꺼져 있음). 박자 하강 에지 -> 타이머 시작까지 명령을 ⑥과 똑같이:
    //   sbis/rjmp, sbic/rjmp, sts TCNT5H, sts TCNT5L, lds TCCR5B, ori 7, sts TCCR5B
    const uint8_t trim = BOTTOM_TRIM;
    asm volatile (
      "1: sbis 0x09, 3\n\t" "rjmp 1b\n\t"        // PIND bit3 (D18) HIGH 기다림
      "2: sbic 0x09, 3\n\t" "rjmp 2b\n\t"        // LOW 로 떨어지는 순간
      "sts 0x125, __zero_reg__\n\t"              // TCNT5H = 0
      "sts 0x124, %[trim]\n\t"                   // TCNT5L = BOTTOM_TRIM
      "lds r24, 0x121\n\t" "ori r24, 7\n\t" "sts 0x121, r24\n\t"   // TCCR5B |= 외부 클록 상승엣지
      :: [trim] "r" (trim) : "r24", "memory");
  }

  // ---- 구동 루프 (상판·하판 공통). 40kHz 한 주기마다 한 번씩 시간을 센다 ----
  uint16_t reload = segs[0].reload, n = segs[0].n, tick = reload;
  uint8_t  segAdj = segs[0].adj;      // z: 이번 구간 방향 (0 = 없음)
  int8_t   segD   = segs[0].d;        // x·y: 사건마다 표 포인터 이동 (0 / +70 / -70)
  uint8_t  pend   = 0;                // z: 다음 주기에 적용할 방향
  const uint8_t *cur  = tabs[0];
  const Seg *p        = segs + 1;                      // 다음에 읽을 구간
  const Seg *pEnd     = segs + plan.nSegs;             // 끝 다음
  const Seg *pLastSeg = segs + (plan.nSegs - 1);       // 끝 구간 (계속 반복)
  const uint8_t flagv = _BV(OCF5A), nine = 9;
  asm volatile (DRIVE_LOOP_ASM
    : [tick] "+w" (tick), [n] "+d" (n), [rel] "+r" (reload), [cur] "+r" (cur),
      [sadj] "+r" (segAdj), [sd] "+r" (segD), [pend] "+r" (pend), [p] "+x" (p)
    : [pend_] "r" (pEnd), [plast] "r" (pLastSeg), [flag] "r" (flagv), [nine] "r" (nine)
    : "r30", "r31", "memory");
  __builtin_unreachable();
}

void loop() { }
