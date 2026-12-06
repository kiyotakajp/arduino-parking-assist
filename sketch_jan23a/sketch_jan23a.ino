#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===== LCD I2C =====
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ===== Пины (твои) =====
const int PIN_TRIG   = 9;
const int PIN_ECHO   = 10;

const int PIN_GREEN  = 3;   // зелёный
const int PIN_YELLOW = 6;   // жёлтый
const int PIN_RED    = 4;   // красный

const int PIN_BUZZ   = 5;   // PASSIVE buzzer

// ===== Тайминги =====
const unsigned long ECHO_TIMEOUT_US = 30000UL; // 30ms
const unsigned long MEASURE_MS      = 80;      // как в твоём коде
const unsigned long LCD_UPDATE_MS   = 250;     // чтобы LCD не мигал

// ===== Пороги (как в твоём коде) =====
const int MAX_CM     = 150;
const int TH_SAFE    = 100;
const int TH_CAUTION = 50;

// ===== Частоты (вот здесь “громкость” через резонанс) =====
// Попробуй по очереди: 3000, 3500, 4000, 4500, 5000
// Выбирай где САМЫЙ громкий звук у твоего буззера.
const int FREQ_CAUTION = 4000; // было 1800
const int FREQ_STOP    = 4500; // было 2500

int distCm = -1;
int state  = 0;  // 0=OUT/ERR, 1=SAFE, 2=CAUTION, 3=STOP

unsigned long lastMeasureMs = 0;
unsigned long lastLcdMs     = 0;

// buzzer: неблокирующее пиканье
bool buzOn = false;
unsigned long buzTimerMs = 0;
int lastStateForBuzzer = -1;

// ---------- SAFE echo reading (никогда не висит) ----------
long readEchoUsSafe() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  unsigned long t0 = micros();
  while (digitalRead(PIN_ECHO) == LOW) {
    if (micros() - t0 > ECHO_TIMEOUT_US) return -1;
  }

  unsigned long t1 = micros();
  while (digitalRead(PIN_ECHO) == HIGH) {
    if (micros() - t1 > ECHO_TIMEOUT_US) return -1;
  }

  return (long)(micros() - t1);
}

int readDistanceCm() {
  long us = readEchoUsSafe();
  if (us <= 0) return -1;

  float cm = us * 0.01723f;    // как в твоём коде
  if (cm < 3.0f) cm = 3.0f;
  return (int)(cm + 0.5f);
}

int calcState(int d) {
  if (d <= 0 || d > MAX_CM) return 0;
  if (d > TH_SAFE)    return 1; // SAFE
  if (d > TH_CAUTION) return 2; // CAUTION
  return 3;                      // STOP
}

void setLeds(int st) {
  digitalWrite(PIN_GREEN, LOW);
  digitalWrite(PIN_YELLOW, LOW);
  digitalWrite(PIN_RED, LOW);

  if (st == 1) digitalWrite(PIN_GREEN, HIGH);
  else if (st == 2) digitalWrite(PIN_YELLOW, HIGH);
  else if (st == 3) digitalWrite(PIN_RED, HIGH);
}

// Неблокирующее пиканье — ТАЙМИНГИ 1-в-1 как у тебя
void updateBuzzer(int st, unsigned long now) {
  if (st != lastStateForBuzzer) {
    noTone(PIN_BUZZ);
    buzOn = false;
    buzTimerMs = now;
    lastStateForBuzzer = st;
  }

  // SAFE / OUT => тишина
  if (st == 0 || st == 1) {
    noTone(PIN_BUZZ);
    buzOn = false;
    return;
  }

  int freq;
  unsigned long onMs, offMs;

  if (st == 2) {           // CAUTION: 80/400
    freq = FREQ_CAUTION;
    onMs = 80;
    offMs = 400;
  } else {                 // STOP: 120/120
    freq = FREQ_STOP;
    onMs = 120;
    offMs = 120;
  }

  unsigned long phaseMs = buzOn ? onMs : offMs;
  if (now - buzTimerMs >= phaseMs) {
    buzTimerMs = now;
    buzOn = !buzOn;

    if (buzOn) tone(PIN_BUZZ, freq);
    else noTone(PIN_BUZZ);
  }
}

// ===== LCD без мерцания =====
char lastRow0[17] = "";
char lastRow1[17] = "";

void lcdWriteRowIfChanged(int row, const char* txt16) {
  if (row == 0) {
    if (strcmp(lastRow0, txt16) == 0) return;
    strcpy(lastRow0, txt16);
  } else {
    if (strcmp(lastRow1, txt16) == 0) return;
    strcpy(lastRow1, txt16);
  }
  lcd.setCursor(0, row);
  lcd.print(txt16); // ровно 16 символов
}

void updateLcdStable(int cm, int st) {
  char row0[17];
  char row1[17];

  if (cm < 0) snprintf(row0, sizeof(row0), "Dist: --- cm     ");
  else        snprintf(row0, sizeof(row0), "Dist:%3d cm      ", cm);

  if      (st == 0) snprintf(row1, sizeof(row1), "OUT             ");
  else if (st == 1) snprintf(row1, sizeof(row1), "SAFE            ");
  else if (st == 2) snprintf(row1, sizeof(row1), "CAUTION         ");
  else              snprintf(row1, sizeof(row1), "STOP!           ");

  lcdWriteRowIfChanged(0, row0);
  lcdWriteRowIfChanged(1, row1);
}

void setup() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  pinMode(PIN_GREEN, OUTPUT);
  pinMode(PIN_YELLOW, OUTPUT);
  pinMode(PIN_RED, OUTPUT);

  pinMode(PIN_BUZZ, OUTPUT);
  noTone(PIN_BUZZ);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0,0); lcd.print("Smart Parking    ");
  lcd.setCursor(0,1); lcd.print("Init...          ");
  delay(900);
  lcd.clear();
}

void loop() {
  unsigned long now = millis();

  if (now - lastMeasureMs >= MEASURE_MS) {
    lastMeasureMs = now;
    distCm = readDistanceCm();
    state  = calcState(distCm);
    setLeds(state);
  }

  if (now - lastLcdMs >= LCD_UPDATE_MS) {
    lastLcdMs = now;
    updateLcdStable(distCm, state);
  }

  updateBuzzer(state, now);
}
