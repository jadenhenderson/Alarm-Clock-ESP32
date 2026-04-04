#include <Arduino.h>
#include <WiFI.h>
#include "time.h"

#define RELAY1 15

const int segmentPins[8] = {12,25,33,14,32,27,26,13}; // A–G, DP original {13, 12, 14, 27, 26, 25, 33, 32}
const int digitPins[4] = {5,4,2,18};
const int buttonPin = 21;
const int buzzerPin = 19;
const int alarmTime = 745;
const int secondAlarm = 800;

bool buttonPressed = true;
/*
const byte digits[10] = {

  0b01001000, // 0

  0b00000001, // f
  0b00000010, // d
  0b00000100, // e
  0b00001000, // g
  0b00010000, // a
  0b00100000, // c
  0b01000000, // DP
  0b10000000, // b
}; */

#define F 0b00000001
#define D 0b00000010
#define E 0b00000100
#define G 0b00001000
#define A 0b00010000
#define C 0b00100000
#define DP 0b01000000
#define B 0b10000000

uint8_t digits[10] = {
  (uint8_t)~(A | B | C | D | E | F),         // 0
  (uint8_t)~(B | C),                         // 1
  (uint8_t)~(A | B | G | E | D),             // 2
  (uint8_t)~(A | B | C | D | G),             // 3
  (uint8_t)~(F | G | B | C),                 // 4
  (uint8_t)~(A | F | G | C | D),             // 5
  (uint8_t)~(A | F | G | E | D | C),         // 6
  (uint8_t)~(A | B | C),                     // 7
  (uint8_t)~(A | B | C | D | E | F | G),     // 8
  (uint8_t)~(A | B | C | D | F | G)          // 9
};

int counter = 0;
unsigned long lastUpdate = 0;

void displayNumber(int number) {
  int digitValues[4] = {
    (number / 1000) % 10,
    (number / 100) % 10,
    (number / 10) % 10,
    number % 10
  };

  for (int i=0; i<4; i++){
    for (int j=0; j<4; j++) digitalWrite(digitPins[j], LOW);

    // segment pins for this digit
    if (i == 0 and digitValues[i] == 0) continue;
    byte segData = digits[digitValues[i]];
    for (int s=0; s<8; s++){
      digitalWrite(segmentPins[s], (segData & (1 << s)) ? HIGH : LOW);
    }

    // turn on current digit
    
    digitalWrite(digitPins[i], HIGH);
    delay(2);
    digitalWrite(digitPins[i], LOW);
  }
}

void setup() {
  // put your setup code here, to run once:
  for (int i=0; i<8; i++) {
    pinMode(segmentPins[i], OUTPUT);
    digitalWrite(segmentPins[i], HIGH);
  }
  for (int i=0; i<4; i++) {
    pinMode(digitPins[i], OUTPUT);
    digitalWrite(digitPins[i], LOW);
  }

  displayNumber(8888);

  WiFi.begin("NETGEAR76", "perfectsquirrel534");
  while (WiFi.status() != WL_CONNECTED){
    delay(100);
    displayNumber(8888);
  }

  configTzTime("EST5EDT,M3.2.0/2,M11.1.0/2", "pool.ntp.org");
  struct tm timeinfo;
  while (!getLocalTime(&timeinfo)){
    delay(100);
    displayNumber(8888);
  }

  pinMode(buzzerPin, OUTPUT);
  digitalWrite(buzzerPin, LOW);
  pinMode(buttonPin, INPUT_PULLUP);
}

unsigned long lastTimeUpdate = 0;
int currentTimeNumber = 999;
bool debounce = true;

void loop() {
  // Refresh the display constantly
  if (digitalRead(buttonPin) == LOW){
    buttonPressed = true;
  }

  // buzzer logic

  if (!buttonPressed){
    digitalWrite(buzzerPin, HIGH);
  } else {
    digitalWrite(buzzerPin,LOW);
  }

  displayNumber(currentTimeNumber);

  // Update the time
  if (millis() - lastTimeUpdate >= 100) {
    lastTimeUpdate = millis();
    
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
      int hour = timeinfo.tm_hour % 12;
      if (hour == 0) hour = 12;
      int minute = timeinfo.tm_min;
      currentTimeNumber = hour * 100 + minute;

      int militaryTime = timeinfo.tm_hour * 100 + minute;
      if ((militaryTime == alarmTime || militaryTime == secondAlarm) && debounce){
        buttonPressed = false;
        debounce = false;
      } else if (militaryTime != alarmTime && militaryTime != secondAlarm)
      {
        debounce = true;
      }
      
    }
  }
}