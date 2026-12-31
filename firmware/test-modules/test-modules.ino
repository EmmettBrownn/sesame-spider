// Test des modules a la reception : ecran, servos, micro et haut-parleur.
// Carte : "ESP32S3 Dev Module", PSRAM "OPI PSRAM", USB CDC On Boot "Enabled".
// Ordres du Serial Monitor : etat | bip | micro | demo | 90 (un angle) | stop
#include <M5Unified.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
// Pilote de la carte M5Stack "Unit 8Servos" (U165).
// La puce ESP32-S3 n'a que 2 contrôleurs I2C matériels : l'un sert à l'écran,
// l'autre au circuit audio. Les servos utilisent donc un I2C logiciel.
// Registres : 0x00 + voie = mode (3 = servo), 0x60 + 2 x voie = largeur d'impulsion en µs.

class ServoUnit {
 public:
  static const uint8_t ADDR = 0x25;
  static const uint8_t REG_MODE = 0x00;
  static const uint8_t REG_PULSE = 0x60;
  static const uint8_t MODE_SERVO = 3;
  static const uint16_t MIN_US = 500;    // Miuzei MF90 : 0 degré
  static const uint16_t MAX_US = 2500;   // Miuzei MF90 : 180 degrés

  bool begin(int sdaPin, int sclPin) {
    sda = sdaPin; scl = sclPin;
    digitalWrite(sda, HIGH); digitalWrite(scl, HIGH);
    pinMode(sda, OUTPUT_OPEN_DRAIN); pinMode(scl, OUTPUT_OPEN_DRAIN);
    delay(10);
    return send(nullptr, 0);             // la carte répond-elle à son adresse ?
  }

  static uint16_t pulseFor(int angle) {
    if (angle < 0) angle = 0;
    if (angle > 180) angle = 180;
    return MIN_US + (uint32_t)(MAX_US - MIN_US) * angle / 180;
  }

  // L'impulsion est réglée AVANT d'activer la voie : pas de saut au démarrage.
  bool write(uint8_t channel, int angle) {
    if (channel > 7) return false;
    uint16_t us = pulseFor(angle);
    uint8_t pulse[3] = {(uint8_t)(REG_PULSE + channel * 2), (uint8_t)(us & 0xFF), (uint8_t)(us >> 8)};
    if (!send(pulse, 3)) return false;
    if (!ready[channel]) {
      uint8_t mode[2] = {(uint8_t)(REG_MODE + channel), MODE_SERVO};
      if (!send(mode, 2)) return false;
      ready[channel] = true;
    }
    return true;
  }

  // Coupe le signal : le servo ne force plus.
  bool release(uint8_t channel) {
    if (channel > 7) return false;
    uint8_t mode[2] = {(uint8_t)(REG_MODE + channel), 0};
    ready[channel] = false;
    return send(mode, 2);
  }

 private:
  int sda = -1, scl = -1;
  bool ready[8] = {};

  void pause() { delayMicroseconds(5); }               // environ 80 kHz
  void sclHigh() {
    digitalWrite(scl, HIGH);
    uint32_t t = micros();
    while (!digitalRead(scl) && micros() - t < 2000) {} // la carte peut ralentir l'horloge
    pause();
  }
  void sclLow() { digitalWrite(scl, LOW); pause(); }

  bool sendByte(uint8_t b) {
    for (int i = 7; i >= 0; i--) {
      digitalWrite(sda, (b >> i) & 1); pause();
      sclHigh(); sclLow();
    }
    digitalWrite(sda, HIGH); pause();
    sclHigh();
    bool ack = !digitalRead(sda);
    sclLow();
    return ack;
  }

  bool send(const uint8_t *data, size_t n) {
    digitalWrite(sda, HIGH); sclHigh();
    digitalWrite(sda, LOW); pause(); sclLow();          // START
    bool ok = sendByte(ADDR << 1);
    for (size_t i = 0; ok && i < n; i++) ok = sendByte(data[i]);
    digitalWrite(sda, LOW); pause(); sclHigh();
    digitalWrite(sda, HIGH); pause();                   // STOP
    return ok;
  }
};

Adafruit_SSD1306 ecran(128, 64, &Wire, -1);
ServoUnit servos;
static const size_t N = 16000 * 2;   // 2 secondes de son
int16_t *son = nullptr;
bool ecranOk = false, servosOk = false;

void affiche(const char *texte) {
  Serial.println(texte);
  ecran.clearDisplay();
  ecran.setCursor(0, 0);
  ecran.print(texte);
  ecran.display();
}

void etat() {
  Serial.printf("Ecran : %s\nCarte servos : %s\nMemoire son : %s\n",
                ecranOk ? "OK" : "absent", servosOk ? "OK" : "absente", son ? "OK" : "erreur");
}

bool bouge(int angle) {
  bool ok = true;
  for (int i = 0; i < 8; i++) ok = servos.write(i, angle) && ok;
  return ok;
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  Serial.begin(115200);
  Wire.begin(5, 6);
  ecran.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  Wire.beginTransmission(0x3C);
  ecranOk = Wire.endTransmission() == 0;   // l'ecran repond-il ?
  ecran.setTextColor(SSD1306_WHITE);
  servosOk = servos.begin(2, 1);
  son = (int16_t *)ps_malloc(N * sizeof(int16_t));
  delay(1500);
  etat();
  affiche("Pret");
}

void loop() {
  M5.update();
  if (!Serial.available()) return;
  String ordre = Serial.readStringUntil('\n');
  ordre.trim();
  if (ordre == "bip") {
    M5.Mic.end();
    M5.Speaker.begin();
    M5.Speaker.setVolume(128);
    M5.Speaker.tone(880, 400);
    affiche("Bip !");
  } else if (ordre == "micro" && son) {
    M5.Speaker.end();                 // le micro et le haut-parleur se relaient
    M5.Mic.begin();
    affiche("Parle pendant 2 s...");
    M5.Mic.record(son, N, 16000);
    while (M5.Mic.isRecording()) delay(1);
    M5.Mic.end();
    affiche("Je repete");
    M5.Speaker.begin();
    M5.Speaker.playRaw(son, N, 16000);
    while (M5.Speaker.isPlaying()) delay(1);
  } else if (ordre.length() && isDigit(ordre[0])) {
    int angle = constrain(ordre.toInt(), 0, 180);
    affiche(bouge(angle) ? ("Servo a " + String(angle) + " degres").c_str() : "Carte servos muette");
  } else if (ordre == "demo") {
    affiche("Demo");
    bool ok = bouge(90); delay(600);
    for (int a = 90; ok && a >= 45; a--) { ok = bouge(a); delay(12); }
    for (int a = 45; ok && a <= 135; a++) { ok = bouge(a); delay(12); }
    for (int a = 135; ok && a >= 90; a--) { ok = bouge(a); delay(12); }
    affiche(ok ? "Demo finie, servo a 90" : "Carte servos muette");
  } else if (ordre == "stop") {
    bool ok = true;
    for (int i = 0; i < 8; i++) ok = servos.release(i) && ok;
    affiche(ok ? "Signal coupe" : "Carte servos muette");
  } else if (ordre == "etat") {
    etat();
  } else if (ordre.length()) {
    affiche("Ordres : etat, bip, micro, demo, 90, stop");
  }
}
