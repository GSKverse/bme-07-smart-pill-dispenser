/*
 * Smart Medication Dispenser with Adherence Logging
 * -------------------------------------------------
 * DS3231 real-time clock schedules up to 4 daily doses. At dose time a
 * servo carousel rotates to the next compartment and the buzzer/LED
 * remind the patient until the TAKEN button is pressed. Doses not
 * confirmed within 30 minutes are logged as MISSED. The last 16 events
 * are stored in EEPROM and printed on request ("LOG" over serial).
 * Educational prototype - not a medical device.
 * Author: Gudipudi Sravan Kumar | MIT License
 */
#include <Wire.h>
#include <RTClib.h>
#include <Servo.h>
#include <EEPROM.h>
#include <LiquidCrystal_I2C.h>

const uint8_t PIN_SERVO = 9, PIN_BUZZ = 6, PIN_LED = 5, PIN_TAKEN = 2;
const uint8_t DOSES = 4;
const uint8_t DOSE_HOUR[DOSES] = {8, 13, 18, 22};
const uint8_t DOSE_MIN[DOSES]  = {0, 0, 0, 0};
const uint8_t SLOT_DEG[DOSES]  = {0, 60, 120, 180};
const uint16_t MISS_AFTER_MIN = 30;

RTC_DS3231 rtc;
Servo carousel;
LiquidCrystal_I2C lcd(0x27, 16, 2);

struct Event { uint32_t unixTime; uint8_t dose; uint8_t status; };   // status: 1 taken, 2 missed
int8_t pending = -1;
uint32_t pendingSince = 0;
int lastFiredDay[DOSES] = {-1, -1, -1, -1};

void logEvent(uint8_t dose, uint8_t status, uint32_t when) {
  uint8_t head = EEPROM.read(0) % 16;
  Event e = {when, dose, status};
  EEPROM.put(1 + head * sizeof(Event), e);
  EEPROM.update(0, (head + 1) % 16);
}

void printLog() {
  for (uint8_t i = 0; i < 16; i++) {
    Event e; EEPROM.get(1 + i * sizeof(Event), e);
    if (e.status != 1 && e.status != 2) continue;
    DateTime d(e.unixTime);
    Serial.print(d.year()); Serial.print('-'); Serial.print(d.month()); Serial.print('-');
    Serial.print(d.day()); Serial.print(' '); Serial.print(d.hour()); Serial.print(':');
    if (d.minute() < 10) Serial.print('0');
    Serial.print(d.minute()); Serial.print(F(" dose ")); Serial.print(e.dose + 1);
    Serial.println(e.status == 1 ? F(" TAKEN") : F(" MISSED"));
  }
}

int8_t nextDose(const DateTime &now) {
  for (uint8_t i = 0; i < DOSES; i++)
    if (now.hour() < DOSE_HOUR[i] || (now.hour() == DOSE_HOUR[i] && now.minute() < DOSE_MIN[i])) return i;
  return 0;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZ, OUTPUT); pinMode(PIN_LED, OUTPUT); pinMode(PIN_TAKEN, INPUT_PULLUP);
  carousel.attach(PIN_SERVO);
  carousel.write(SLOT_DEG[0]);
  lcd.init(); lcd.backlight();
  if (!rtc.begin()) { lcd.print("RTC missing"); while (true) {} }
  if (rtc.lostPower()) rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
}

void loop() {
  DateTime now = rtc.now();
  if (Serial.available()) {
    String c = Serial.readStringUntil('\n'); c.trim();
    if (c.equalsIgnoreCase("LOG")) printLog();
  }
  for (uint8_t i = 0; i < DOSES; i++) {         // fire each dose once per day
    if (now.hour() == DOSE_HOUR[i] && now.minute() == DOSE_MIN[i] && lastFiredDay[i] != now.day()) {
      lastFiredDay[i] = now.day();
      pending = i;
      pendingSince = now.unixtime();
      carousel.write(SLOT_DEG[i]);
    }
  }
  if (pending >= 0) {
    bool on = (millis() / 500) % 2;
    digitalWrite(PIN_LED, on);
    if (on) tone(PIN_BUZZ, 2200, 100);
    lcd.setCursor(0, 0); lcd.print("TAKE DOSE "); lcd.print(pending + 1); lcd.print("     ");
    lcd.setCursor(0, 1); lcd.print("Press TAKEN btn ");
    if (digitalRead(PIN_TAKEN) == LOW) {
      logEvent(pending, 1, now.unixtime());
      pending = -1; digitalWrite(PIN_LED, LOW);
      lcd.clear(); lcd.print("Dose logged. :)"); delay(1500);
    } else if (now.unixtime() - pendingSince > MISS_AFTER_MIN * 60UL) {
      logEvent(pending, 2, now.unixtime());
      pending = -1; digitalWrite(PIN_LED, LOW);
    }
    return;
  }
  static unsigned long lastUi = 0;
  if (millis() - lastUi > 1000) {
    lastUi = millis();
    int8_t n = nextDose(now);
    char line[17];
    snprintf(line, sizeof(line), "%02d:%02d:%02d        ", now.hour(), now.minute(), now.second());
    lcd.setCursor(0, 0); lcd.print(line);
    snprintf(line, sizeof(line), "Next %d at %02d:%02d  ", n + 1, DOSE_HOUR[n], DOSE_MIN[n]);
    lcd.setCursor(0, 1); lcd.print(line);
  }
}
