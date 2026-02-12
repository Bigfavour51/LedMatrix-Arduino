#include <Arduino.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <RTClib.h>
#include <Wire.h>
#include <SPI.h>
#include <EEPROM.h>

/* ================= HARDWARE ================= */
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES   4
#define CS_PIN        PB1

#define BUZZER_PIN    PB10

#define BTN_SET       PA0
#define BTN_UP        PA1
#define BTN_DOWN      PA2

/* ================= OBJECTS ================= */
MD_Parola ledMatrix(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);
RTC_DS3231 rtc;

/* ================= EEPROM ================= */
#define EEPROM_ALARM_HOUR   0
#define EEPROM_ALARM_MIN    1

/* ================= ALARM ================= */
uint8_t alarmHour   = 7;
uint8_t alarmMinute = 0;

bool alarmActive = false;
bool alarmLatched = false;
unsigned long alarmStartMillis = 0;
const unsigned long ALARM_DURATION = 60000;

/* ================= UI ================= */
enum Mode {
  MODE_TIME,
  MODE_SET_HOUR,
  MODE_SET_MIN
};

Mode currentMode = MODE_TIME;

bool blinkState = true;
unsigned long lastBlinkMillis = 0;


bool buttonPressed(uint8_t pin);
void handleButtons();
void displayTime(const DateTime& now);
void displayAlarmSet();
void handleAlarm(const DateTime& now);
void saveAlarm();
void loadAlarm();
void updateBlink();


void setup()
{
  SPI.begin();
  Wire.begin();

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  pinMode(BTN_SET, INPUT_PULLUP);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);

  ledMatrix.begin();
  ledMatrix.setIntensity(5);
  ledMatrix.displayClear();

  if (!rtc.begin())
  {
    ledMatrix.print("RTC ERR");
    while (1);
  }

  loadAlarm();

  // Uncomment ONCE if RTC time is wrong
  // rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
}


void loop()
{
  DateTime now = rtc.now();

  handleButtons();

  if (currentMode == MODE_TIME)
  {
    handleAlarm(now);
    if (!alarmActive)
      displayTime(now);
  }
  else
  {
    displayAlarmSet();
  }
}


void displayTime(const DateTime& now)
{
  char buf[6];
  snprintf(buf, sizeof(buf), "%02d:%02d", now.hour(), now.minute());

  ledMatrix.setTextAlignment(PA_CENTER);
  ledMatrix.print(buf);
}

void displayAlarmSet()
{
  updateBlink();

  char buf[6];

  if (currentMode == MODE_SET_HOUR && !blinkState)
    snprintf(buf, sizeof(buf), "  :%02d", alarmMinute);
  else if (currentMode == MODE_SET_MIN && !blinkState)
    snprintf(buf, sizeof(buf), "%02d:  ", alarmHour);
  else
    snprintf(buf, sizeof(buf), "%02d:%02d", alarmHour, alarmMinute);

  ledMatrix.setTextAlignment(PA_CENTER);
  ledMatrix.print(buf);
}

void handleAlarm(const DateTime& now)
{
  if (now.hour() == alarmHour &&
      now.minute() == alarmMinute &&
      !alarmLatched)
  {
    alarmActive = true;
    alarmLatched = true;
    alarmStartMillis = millis();
    digitalWrite(BUZZER_PIN, HIGH);
    ledMatrix.displayClear();
  }

  if (now.minute() != alarmMinute)
    alarmLatched = false;

  if (alarmActive)
  {
    ledMatrix.setTextAlignment(PA_CENTER);
    ledMatrix.print("WAKE");

    if (millis() - alarmStartMillis >= ALARM_DURATION)
    {
      alarmActive = false;
      digitalWrite(BUZZER_PIN, LOW);
      ledMatrix.displayClear();
    }
  }
}

bool buttonPressed(uint8_t pin)
{
  static uint32_t lastPress[3] = {0};
  uint8_t index = (pin == BTN_SET) ? 0 : (pin == BTN_UP ? 1 : 2);

  if (digitalRead(pin) == LOW)
  {
    if (millis() - lastPress[index] > 250)
    {
      lastPress[index] = millis();
      return true;
    }
  }
  return false;
}

void handleButtons()
{
  if (alarmActive && buttonPressed(BTN_SET))
  {
    alarmActive = false;
    digitalWrite(BUZZER_PIN, LOW);
    ledMatrix.displayClear();
    return;
  }

  if (buttonPressed(BTN_SET))
  {
    if (currentMode == MODE_TIME)
      currentMode = MODE_SET_HOUR;
    else if (currentMode == MODE_SET_HOUR)
      currentMode = MODE_SET_MIN;
    else
    {
      currentMode = MODE_TIME;
      saveAlarm();
      ledMatrix.displayClear();
    }
  }

  if (buttonPressed(BTN_UP))
  {
    if (currentMode == MODE_SET_HOUR)
      alarmHour = (alarmHour + 1) % 24;
    else if (currentMode == MODE_SET_MIN)
      alarmMinute = (alarmMinute + 1) % 60;
  }

  if (buttonPressed(BTN_DOWN))
  {
    if (currentMode == MODE_SET_HOUR)
      alarmHour = (alarmHour + 23) % 24;
    else if (currentMode == MODE_SET_MIN)
      alarmMinute = (alarmMinute + 59) % 60;
  }
}

void updateBlink()
{
  if (millis() - lastBlinkMillis > 500)
  {
    lastBlinkMillis = millis();
    blinkState = !blinkState;
  }
}

void saveAlarm()
{
  EEPROM.update(EEPROM_ALARM_HOUR, alarmHour);
  EEPROM.update(EEPROM_ALARM_MIN, alarmMinute);
}

void loadAlarm()
{
  alarmHour   = EEPROM.read(EEPROM_ALARM_HOUR);
  alarmMinute = EEPROM.read(EEPROM_ALARM_MIN);

  if (alarmHour > 23) alarmHour = 7;
  if (alarmMinute > 59) alarmMinute = 0;
}
