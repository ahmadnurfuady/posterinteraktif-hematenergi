#include <SoftwareSerial.h>

SoftwareSerial mp3Serial(10, 11); // RX, TX (hubungkan ke TX, RX DFPlayer)

// --- Konfigurasi pin ---
const int button1 = 2;
const int button2 = 3;
const int button3 = 4;
const int buttonOn = 8;
const int buttonOff = 9;
const int ldrPin = A0;
const int ledKuning = 6;
const int ledPutih = 5;

// --- Variabel status ---
bool lastButton1 = HIGH;
bool lastButton2 = HIGH;
bool lastButton3 = HIGH;
bool lastButtonOn = HIGH;
bool lastButtonOff = HIGH;
int lastLdrState = -1;

bool systemActive = false; // status sistem ON/OFF

unsigned long lastLdrTrigger = 0;
const unsigned long ldrCooldown = 3000;
unsigned long lastButtonTime = 0;
const unsigned long buttonCooldown = 500;

// --- Fungsi Kirim Perintah ke DFPlayer ---
void sendCommand(byte command, byte param1 = 0, byte param2 = 0) {
  byte startByte = 0x7E;
  byte version = 0xFF;
  byte length = 0x06;
  byte feedback = 0x00;
  byte endByte = 0xEF;
  unsigned int checksum = 0 - (version + length + command + feedback + param1 + param2);
  byte checksumHigh = (checksum >> 8) & 0xFF;
  byte checksumLow = checksum & 0xFF;

  mp3Serial.write(startByte);
  mp3Serial.write(version);
  mp3Serial.write(length);
  mp3Serial.write(command);
  mp3Serial.write(feedback);
  mp3Serial.write(param1);
  mp3Serial.write(param2);
  mp3Serial.write(checksumHigh);
  mp3Serial.write(checksumLow);
  mp3Serial.write(endByte);
}

void playTrack(byte track) {
  sendCommand(0x03, 0x00, track);
  Serial.print("Mainkan audio ke-");
  Serial.println(track);
}

void setup() {
  Serial.begin(9600);
  mp3Serial.begin(9600);
  delay(1000);
  Serial.println("Sistem siap.");

  pinMode(button1, INPUT_PULLUP);
  pinMode(button2, INPUT_PULLUP);
  pinMode(button3, INPUT_PULLUP);
  pinMode(buttonOn, INPUT_PULLUP);
  pinMode(buttonOff, INPUT_PULLUP);
  pinMode(ledKuning, OUTPUT);
  pinMode(ledPutih, OUTPUT);

  // Set volume 30 (0–30)
  sendCommand(0x06, 0x00, 30);
  delay(200);
}

void loop() {
  unsigned long currentTime = millis();

  // ==== BACA TOMBOL ON / OFF ====
  bool btnOn = digitalRead(buttonOn);
  bool btnOff = digitalRead(buttonOff);

  if (btnOn == LOW && lastButtonOn == HIGH && (currentTime - lastButtonTime > buttonCooldown)) {
    if (!systemActive) {
      systemActive = true;
      playTrack(6); // 0006.mp3
      Serial.println("Sistem AKTIF");
    }
    lastButtonTime = currentTime;
  }

  if (btnOff == LOW && lastButtonOff == HIGH && (currentTime - lastButtonTime > buttonCooldown)) {
    if (systemActive) {
      systemActive = false;
      playTrack(7); // 0007.mp3
      Serial.println("Sistem NONAKTIF");
      // Matikan LED saat sistem off
      digitalWrite(ledKuning, LOW);
      digitalWrite(ledPutih, LOW);
    }
    lastButtonTime = currentTime;
  }

  lastButtonOn = btnOn;
  lastButtonOff = btnOff;

  // Jika sistem mati, hentikan semua proses lain
  if (!systemActive) return;

  // ==== Tombol 1–3 ====
  bool btn1 = digitalRead(button1);
  bool btn2 = digitalRead(button2);
  bool btn3 = digitalRead(button3);

  if (btn1 == LOW && lastButton1 == HIGH && (currentTime - lastButtonTime > buttonCooldown)) {
    playTrack(1);
    lastButtonTime = currentTime;
  }

  if (btn2 == LOW && lastButton2 == HIGH && (currentTime - lastButtonTime > buttonCooldown)) {
    playTrack(2);
    lastButtonTime = currentTime;
  }

  if (btn3 == LOW && lastButton3 == HIGH && (currentTime - lastButtonTime > buttonCooldown)) {
    playTrack(3);
    lastButtonTime = currentTime;
  }

  lastButton1 = btn1;
  lastButton2 = btn2;
  lastButton3 = btn3;

  // ==== Sensor LDR ====
  int ldrValue = analogRead(ldrPin);
  int threshold = 500;
  int ldrState = (ldrValue < threshold) ? 0 : 1;

  if (ldrState != lastLdrState && (currentTime - lastLdrTrigger > ldrCooldown)) {
    if (ldrState == 0) {
      Serial.println("Gelap → LED putih ON, LED kuning OFF");
      digitalWrite(ledPutih, HIGH);
      digitalWrite(ledKuning, LOW);
      playTrack(4); // 0004.mp3
    } else {
      Serial.println("Terang → LED kuning ON, LED putih OFF");
      digitalWrite(ledPutih, LOW);
      digitalWrite(ledKuning, HIGH);
      playTrack(5); // 0005.mp3
    }
    lastLdrState = ldrState;
    lastLdrTrigger = currentTime;
  }
}