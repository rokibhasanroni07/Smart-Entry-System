#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SPI.h>
#include <MFRC522.h>
#include <RTClib.h>
#include <SD.h>
#include <Servo.h>

// LCD Setup
LiquidCrystal_I2C lcd(0x27, 16, 2);

// RFID Setup
#define RFID_SS 10
#define RST_PIN 9
MFRC522 rfid(RFID_SS, RST_PIN);

// RTC Setup
RTC_DS3231 rtc;

// SD Card Setup
#define SD_SS 4

// Buzzer
#define BUZZER_PIN 6

// Servo
Servo doorLock;
#define SERVO_PIN 5

// UID Registry
byte roniUID[]  = {0x73, 0xE3, 0x9B, 0x2A};
byte ehsanUID[] = {0xA2, 0x90, 0x2F, 0xE4 };
byte rajonUID[] = {0x92, 0xD4, 0x72, 0xE4 };
byte maamUID[] = {0xC2, 0x954, 0xCF, 0xE2 };
// Add more UIDs as needed

void setup() {
  Serial.begin(9600);
  SPI.begin();

  pinMode(RFID_SS, OUTPUT);
  pinMode(SD_SS, OUTPUT);
  digitalWrite(RFID_SS, HIGH);
  digitalWrite(SD_SS, HIGH);

  pinMode(BUZZER_PIN, OUTPUT);
  doorLock.attach(SERVO_PIN);
  doorLock.write(0); // Start locked

  lcd.init();
  lcd.backlight();

  digitalWrite(SD_SS, HIGH);
  digitalWrite(RFID_SS, LOW);
  rfid.PCD_Init();
  Serial.println("RFID Ready");

  digitalWrite(RFID_SS, HIGH);
  digitalWrite(SD_SS, LOW);
  if (!SD.begin(SD_SS)) {
    Serial.println("SD Card failed");
    lcd.setCursor(0, 0);
    lcd.print("SD Card Failed");
  } else {
    Serial.println("SD Card OK");
  }

  lcd.clear();
  scrollText(" Welcome to Dept. of CSE at SFMU ", 200);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Scan Your Card...");
}

void loop() {
  showTime();

  digitalWrite(SD_SS, HIGH);
  digitalWrite(RFID_SS, LOW);

  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) return;

  tone(BUZZER_PIN, 1000, 100);

  DateTime now = rtc.now();
  String timeStr = formatTime(now);

  String name;
  if (checkUID(rfid.uid.uidByte, roniUID)) name = "Roni";
  else if (checkUID(rfid.uid.uidByte, ehsanUID)) name = "Ehsan";
  else if (checkUID(rfid.uid.uidByte, rajonUID)) name = "Rajon";
  else if (checkUID(rfid.uid.uidByte, maamUID)) name = "Afrin Jahan Chowdhury";
  else name = "Unknown";

  String status = (name == "Unknown") ? "Denied" : "Present";
  showStatus(name, status, timeStr);
  logSerial(name, status, timeStr);
  logSD(name, status, timeStr);

  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();

  delay(2000);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Scan Your Card...");
}

void scrollText(String text, int delayTime) {
  String msg = text + "   ";
  for (int i = 0; i < msg.length() - 15; i++) {
    lcd.setCursor(0, 0);
    lcd.print(msg.substring(i, i + 16));
    delay(delayTime);
    lcd.clear();
  }
}

void showTime() {
  DateTime now = rtc.now();
  lcd.setCursor(0, 1);
  lcd.print("Time ");
  if (now.hour() < 10) lcd.print("0");
  lcd.print(now.hour()); lcd.print(":");
  if (now.minute() < 10) lcd.print("0");
  lcd.print(now.minute()); lcd.print(":");
  if (now.second() < 10) lcd.print("0");
  lcd.print(now.second());
}

bool checkUID(byte *readUID, byte *knownUID) {
  for (byte i = 0; i < 4; i++) {
    if (readUID[i] != knownUID[i]) return false;
  }
  return true;
}

void showStatus(String name, String status, String time) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(name);
  lcd.setCursor(0, 1);
  lcd.print(status + " " + time);
  tone(BUZZER_PIN, 800, 200);

  if (status == "Present") {
    doorLock.write(90);  // Unlock door
    delay(3000);
    doorLock.write(0);   // Lock again
  }
}

void logSerial(String name, String status, String time) {
  Serial.print(name);
  Serial.print(", ");
  Serial.print(status);
  Serial.print(", ");
  Serial.println(time);
}

void logSD(String name, String status, String time) {
  digitalWrite(RFID_SS, HIGH);
  digitalWrite(SD_SS, LOW);

  File file = SD.open("attendance.csv", FILE_WRITE);
  if (file) {
    file.print(name); file.print(",");
    file.print(status); file.print(",");
    file.println(time);
    file.close();
  } else {
    Serial.println("SD write failed");
  }

  digitalWrite(SD_SS, HIGH);
}

String formatTime(DateTime dt) {
  char buf[9];
  sprintf(buf, "%02d:%02d:%02d", dt.hour(), dt.minute(), dt.second());
  return String(buf);
}
