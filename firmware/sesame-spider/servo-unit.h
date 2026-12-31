#pragma once
// Pilote de la carte M5Stack "Unit 8Servos" (U165).
// La puce ESP32-S3 n'a que 2 contrôleurs I2C matériels : l'un sert à l'écran,
// l'autre au circuit audio. Les servos utilisent donc un I2C logiciel.
// Registres : 0x00 + voie = mode (3 = servo), 0x60 + 2 x voie = largeur d'impulsion en µs.
#ifdef ARDUINO
#include <Arduino.h>
#endif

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
    // PULLUP : sans carte, la ligne reste à 1 (sinon fausse réponse « OK »)
    pinMode(sda, OUTPUT_OPEN_DRAIN | PULLUP); pinMode(scl, OUTPUT_OPEN_DRAIN | PULLUP);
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

  // Courant des servos en ampères (registre 0xA0, nombre à virgule sur 4 octets).
  bool courant(float &a) {
    uint8_t reg = REG_COURANT, d[4];
    if (!send(&reg, 1)) return false;
    digitalWrite(sda, HIGH); sclHigh();
    digitalWrite(sda, LOW); pause(); sclLow();
    bool ok = sendByte((ADDR << 1) | 1);
    for (int i = 0; ok && i < 4; i++) d[i] = readByte(i < 3);
    digitalWrite(sda, LOW); pause(); sclHigh();
    digitalWrite(sda, HIGH); pause();
    if (ok) memcpy(&a, d, 4);
    return ok;
  }

 private:
  static const uint8_t REG_COURANT = 0xA0;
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

  uint8_t readByte(bool encore) {
    uint8_t b = 0;
    digitalWrite(sda, HIGH);
    for (int i = 0; i < 8; i++) { pause(); sclHigh(); b = (b << 1) | digitalRead(sda); sclLow(); }
    digitalWrite(sda, encore ? LOW : HIGH); pause();
    sclHigh(); sclLow();
    digitalWrite(sda, HIGH);
    return b;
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
