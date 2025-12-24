#include "WiFi.h"
#include "esp_bt.h"

#include <TinyGPS++.h>
#include <DHT.h>

// ---- Motors (4) ----
const int M1_F = 13;
const int M1_B = 12;
const int M1_PWM = 14;

const int M2_F = 27;
const int M2_B = 26;
const int M2_PWM = 25;

const int M3_F = 33;
const int M3_B = 32;
const int M3_PWM = 15;

const int M4_F = 21;
const int M4_B = 22;
const int M4_PWM = 23;

// ---- Sensors ----
const int DHTPIN = 4;
#define DHTTYPE DHT11

const int MQ_PIN = 35;
const int SOUND_PIN = 34;

// ---- GPS UART (Serial2) pins ----
const int GPS_RX_PIN = 18;
const int GPS_TX_PIN = 19;

TinyGPSPlus gps;
DHT dht(DHTPIN, DHTTYPE);

// ===== HC-05 on HardwareSerial(1) =====
HardwareSerial BTserial(1);
const int BT_RX_PIN = 16;
const int BT_TX_PIN = 17;

// timing
unsigned long lastSend = 0;
const unsigned long SEND_INTERVAL = 250;
unsigned long lastDHTread = 0;
const unsigned long DHT_READ_INTERVAL = 2000;

// PWM config
const int PWM_CH_M1 = 0;
const int PWM_CH_M2 = 1;
const int PWM_CH_M3 = 2;
const int PWM_CH_M4 = 3;
const int PWM_FREQ = 5000;
const int PWM_RES = 8;
int speedValue = 255;

void stopMove() {
  digitalWrite(M1_F, LOW); digitalWrite(M1_B, LOW);
  digitalWrite(M2_F, LOW); digitalWrite(M2_B, LOW);
  digitalWrite(M3_F, LOW); digitalWrite(M3_B, LOW);
  digitalWrite(M4_F, LOW); digitalWrite(M4_B, LOW);

  ledcWrite(PWM_CH_M1, 0);
  ledcWrite(PWM_CH_M2, 0);
  ledcWrite(PWM_CH_M3, 0);
  ledcWrite(PWM_CH_M4, 0);
}

int readAir() {
  int raw = analogRead(MQ_PIN);
  float frac = (float)raw / 4095.0;
  return (int)round(frac * 500.0);
}

float readSoundDB() {
  int raw = analogRead(SOUND_PIN);
  return (raw / 4095.0) * 120.0;
}

void feedGPS() {
  while (Serial2.available()) gps.encode(Serial2.read());
}

String cmdBuf = "";

void setSingleMotorDir(int motorIndex, int dir, int speed) {
  int inF, inB, ch;
  switch (motorIndex) {
    case 1: inF = M1_F; inB = M1_B; ch = PWM_CH_M1; break;
    case 2: inF = M2_F; inB = M2_B; ch = PWM_CH_M2; break;
    case 3: inF = M3_F; inB = M3_B; ch = PWM_CH_M3; break;
    case 4: inF = M4_F; inB = M4_B; ch = PWM_CH_M4; break;
    default: return;
  }

  if (dir > 0) {
    digitalWrite(inF, HIGH); digitalWrite(inB, LOW);
    ledcWrite(ch, constrain(speed, 0, 255));
  } else if (dir < 0) {
    digitalWrite(inF, LOW); digitalWrite(inB, HIGH);
    ledcWrite(ch, constrain(speed, 0, 255));
  } else {
    digitalWrite(inF, LOW); digitalWrite(inB, LOW);
    ledcWrite(ch, 0);
  }
}

void setMotorsAll(int dir, int speed) {
  setSingleMotorDir(1, dir, speed);
  setSingleMotorDir(2, dir, speed);
  setSingleMotorDir(3, dir, speed);
  setSingleMotorDir(4, dir, speed);
}

void handleBTCommands() {
  while (BTserial.available()) {
    char c = (char)BTserial.read();

    if (c == 'F') {
      setMotorsAll(1, speedValue);
      BTserial.println("F");
    }

    else if (c == 'B') {
      setMotorsAll(-1, speedValue);
      BTserial.println("B");
    }

    // ---- NEW SOFT TURN LEFT ----
    else if (c == 'L') {
      int innerSpeed = speedValue / 2;
      setSingleMotorDir(1, 1, innerSpeed);
      setSingleMotorDir(3, 1, innerSpeed);
      setSingleMotorDir(2, 1, speedValue);
      setSingleMotorDir(4, 1, speedValue);
      BTserial.println("L");
    }

    // ---- NEW SOFT TURN RIGHT ----
    else if (c == 'R') {
      int innerSpeed = speedValue / 2;
      setSingleMotorDir(1, 1, speedValue);
      setSingleMotorDir(3, 1, speedValue);
      setSingleMotorDir(2, 1, innerSpeed);
      setSingleMotorDir(4, 1, innerSpeed);
      BTserial.println("R");
    }

    else if (c == 'S') {
      stopMove();
      BTserial.println("S");
    }

    else if (c == '+') {
      speedValue = min(255, speedValue + 10);
      BTserial.printf("SPD:%d\n", speedValue);
    }

    else if (c == '-') {
      speedValue = max(0, speedValue - 10);
      BTserial.printf("SPD:%d\n", speedValue);
    }
  }
}

float lastTemp = NAN;
float lastHum = NAN;

void sendJSON_fast() {
  unsigned long now = millis();
  if (now - lastDHTread >= DHT_READ_INTERVAL) {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    if (!isnan(t)) lastTemp = t;
    if (!isnan(h)) lastHum = h;
    lastDHTread = now;
  }

  int air = readAir();
  float noise = readSoundDB();

  char timeBuf[20] = "null";
  char dateBuf[20] = "null";
  char latBuf[32] = "null";
  char lonBuf[32] = "null";

  if (gps.time.isValid()) {
    int h = gps.time.hour() + 2;
    if (h >= 24) h -= 24;
    sprintf(timeBuf, "%02d:%02d:%02d", h, gps.time.minute(), gps.time.second());
  }

  if (gps.date.isValid()) {
    sprintf(dateBuf, "%04d-%02d-%02d", gps.date.year(), gps.date.month(), gps.date.day());
  }

  if (gps.location.isValid()) {
    dtostrf(gps.location.lat(), 0, 6, latBuf);
    dtostrf(gps.location.lng(), 0, 6, lonBuf);
  }

  char buf[768];
  int len = 0;
  len += snprintf(buf + len, sizeof(buf) - len, "{");

  bool first = true;
  auto addField = [&](const char* key, const char* value, bool isString = false) {
    if (!first) len += snprintf(buf + len, sizeof(buf) - len, ",");
    if (isString)
      len += snprintf(buf + len, sizeof(buf) - len, "\"%s\":\"%s\"", key, value);
    else
      len += snprintf(buf + len, sizeof(buf) - len, "\"%s\":%s", key, value);
    first = false;
  };

  if (!isnan(lastTemp)) {
    char v[16]; sprintf(v, "%.1f", lastTemp);
    addField("temp", v);
  }

  if (!isnan(lastHum)) {
    char v[16]; sprintf(v, "%.1f", lastHum);
    addField("hum", v);
  }

  {
    char v[16]; sprintf(v, "%d", air);
    addField("air", v);
  }

  if (noise > 0.0) {
    char v[16]; sprintf(v, "%.1f", noise);
    addField("noise", v);
  }

  if (strcmp(timeBuf, "null") != 0) addField("time", timeBuf, true);
  if (strcmp(dateBuf, "null") != 0) addField("date", dateBuf, true);
  if (strcmp(latBuf, "null") != 0) addField("lat", latBuf);
  if (strcmp(lonBuf, "null") != 0) addField("lon", lonBuf);

  len += snprintf(buf + len, sizeof(buf) - len, "}");
  BTserial.println(buf);
}

void setup() {
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
  btStop();
  esp_bt_controller_disable();

  pinMode(M1_F, OUTPUT); pinMode(M1_B, OUTPUT);
  pinMode(M2_F, OUTPUT); pinMode(M2_B, OUTPUT);
  pinMode(M3_F, OUTPUT); pinMode(M3_B, OUTPUT);
  pinMode(M4_F, OUTPUT); pinMode(M4_B, OUTPUT);

  ledcSetup(PWM_CH_M1, PWM_FREQ, PWM_RES);
  ledcAttachPin(M1_PWM, PWM_CH_M1);

  ledcSetup(PWM_CH_M2, PWM_FREQ, PWM_RES);
  ledcAttachPin(M2_PWM, PWM_CH_M2);

  ledcSetup(PWM_CH_M3, PWM_FREQ, PWM_RES);
  ledcAttachPin(M3_PWM, PWM_CH_M3);

  ledcSetup(PWM_CH_M4, PWM_FREQ, PWM_RES);
  ledcAttachPin(M4_PWM, PWM_CH_M4);

  pinMode(MQ_PIN, INPUT);
  pinMode(SOUND_PIN, INPUT);

  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  BTserial.begin(9600, SERIAL_8N1, BT_RX_PIN, BT_TX_PIN);

  dht.begin();
  stopMove();

  BTserial.println("{\"status\":\"SYSTEM READY\"}");
}

void loop() {
  feedGPS();
  handleBTCommands();

  unsigned long now = millis();
  if (now - lastSend >= SEND_INTERVAL) {
    lastSend = now;
    sendJSON_fast();
  }
}
