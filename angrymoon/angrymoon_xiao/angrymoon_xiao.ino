#include <SPI.h>
#include <math.h>
#include "pins.h"
#include "GxEPD2_display_selection_new_style.h"

#include <TimeLib.h>
#include <Wire.h>
#include <DS3232RTC.h>

#include "MoonImage.h"
#include "images/new_moon_cropped.h"
#include "images/full_moon_cropped.h"
#include "images/waxing_crescent_cropped.h"
#include "images/waning_crescent_cropped.h"
#include "images/waxing_gibbous_cropped.h"
#include "images/waning_gibbous_cropped.h"
#include "images/first_quarter_cropped.h"
#include "images/third_quarter_cropped.h"


DS3232RTC rtc;

float get_moon_phase_rtc(tmElements_t dt){
    // Returns moon phase fraction (0 = new, 1 = full)
    int year  = dt.Year + 1970;
    int month = dt.Month;
    int day   = dt.Day;

    // Algorithm from John Conway, simple and fast
    if (month < 3) {
        year--;
        month += 12;
    }

    ++month; // March = 3 → 4 (formula adjustment)
    float c = 365.25 * year;
    float e = 30.6 * month;
    float jd = c + e + day - 694039.09; // days since known new moon
    jd /= 29.5305882;                    // divide by lunar cycle
    float phase = jd - floor(jd);            // fractional part = phase
    return phase;
}

extern const uint8_t new_moon_cropped_bits[] PROGMEM;
const MoonImage new_moon = {
    new_moon_cropped_bits,
    96, 96
};

extern const uint8_t waxing_crescent_cropped_bits[] PROGMEM;
const MoonImage waxing_crescent = {
    waxing_crescent_cropped_bits,
    94, 96
};

extern const uint8_t first_quarter_cropped_bits[] PROGMEM;
const MoonImage first_quarter = {
    first_quarter_cropped_bits,
    95, 95
};

extern const uint8_t waxing_gibbous_cropped_bits[] PROGMEM;
const MoonImage waxing_gibbous = {
    waxing_gibbous_cropped_bits,
    95, 95
};

extern const uint8_t full_moon_cropped_bits[] PROGMEM;
const MoonImage full_moon = {
    full_moon_cropped_bits,
    95, 95
};

extern const uint8_t waning_gibbous_cropped_bits[] PROGMEM;
const MoonImage waning_gibbous = {
    waning_gibbous_cropped_bits,
    95, 95
};

extern const uint8_t third_quarter_cropped_bits[] PROGMEM;
const MoonImage third_quarter = {
    third_quarter_cropped_bits,
    95, 95
};

extern const uint8_t waning_crescent_cropped_bits[] PROGMEM;
const MoonImage waning_crescent = {
    waning_crescent_cropped_bits,
    95, 95
};

void drawMoon(const MoonImage& img)
{
    display.setRotation(1);
    display.firstPage();

    do {
        display.fillScreen(GxEPD_WHITE);

        int16_t x = (display.width() - img.width) / 2;
        int16_t y = (display.height() - img.height) / 2;

        display.drawXBitmap(
            x,
            y,
            img.data,
            img.width,
            img.height,
            GxEPD_BLACK
        );

    }
    while (display.nextPage());
}


void display_moon_phase(float p)
{
  /*
    Moon phase float:
    0.0         = New Moon
    0.0 – 0.25  = Waxing Crescent
    0.25        = First Quarter
    0.25–0.5    = Waxing Gibbous
    0.5         = Full Moon
    0.5–0.75    = Waning Gibbous
    0.75        = Third Quarter
    0.75–1.0    = Waning Crescent
  */

  if (p < 0.03 || p > 0.97) drawMoon(new_moon);
  else if (p < 0.22) drawMoon(waxing_crescent);
  else if (p < 0.28) drawMoon(first_quarter);
  else if (p < 0.47) drawMoon(waxing_gibbous);
  else if (p < 0.53) drawMoon(full_moon);
  else if (p < 0.72) drawMoon(waning_gibbous);
  else if (p < 0.78) drawMoon(third_quarter);
  else if (p <= 1) drawMoon(waning_crescent);
  else {
    Serial.print("Invalid moonphase value: ");
    Serial.println(p);
  }
}


void parseCompileTime(tmElements_t &tm)
{
    const char *months = "JanFebMarAprMayJunJulAugSepOctNovDec";

    char monthStr[4];
    int day, year;
    int hour, minute, second;

    sscanf(__DATE__, "%3s %d %d", monthStr, &day, &year);
    sscanf(__TIME__, "%d:%d:%d", &hour, &minute, &second);

    tm.Day = day;
    tm.Month = (strstr(months, monthStr) - months) / 3 + 1;
    tm.Year = CalendarYrToTm(year);

    tm.Hour = hour;
    tm.Minute = minute;
    tm.Second = second;
}


void setESPAlarms(const tmElements_t& tmNow) {
  // Schedule the first occurrence of 7:00 AM after the current RTC time.
  tmElements_t alarmTime = tmNow;
  alarmTime.Hour = 7;
  alarmTime.Minute = 0;
  alarmTime.Second = 0;

  time_t tNow = makeTime(tmNow);
  time_t tAlarm = makeTime(alarmTime);

  if (tAlarm <= tNow) tAlarm += 24 * 3600; // next day if past 7AM

  tmElements_t nextAlarm;
  breakTime(tAlarm, nextAlarm);

  rtc.setAlarm(DS3232RTC::ALM1_MATCH_HOURS, nextAlarm.Second, nextAlarm.Minute, nextAlarm.Hour, 0);
  rtc.alarmInterrupt(DS3232RTC::ALARM_1, true);

  // Wake ESP32 on EXT1 when INT pin goes low
  esp_sleep_enable_ext1_wakeup(1ULL << WAKE_PIN, ESP_EXT1_WAKEUP_ANY_LOW);
  
  
  Serial.print("Next wakeup will be at: ");
  Serial.print(nextAlarm.Hour);
  Serial.print(" ");
  Serial.print(nextAlarm.Minute);
  Serial.print(" ");
  Serial.println(nextAlarm.Second);
}

void loop()
{

}

void setup()
{
  Serial.begin(115200);
  delay(2000);

  Serial.println();
  Serial.println("======================");
  Serial.println("Boot");
  Serial.println("======================");

  SPI.begin(EPD_SCK, EPD_MISO, EPD_MOSI, EPD_CS);
  
  display.init(115200, true, 2, false); // USE THIS for Waveshare boards with "clever" reset circuit, 2ms reset pulse

  Wire.begin(RTC_SDA, RTC_SCL);

  pinMode(WAKE_PIN, INPUT_PULLUP);
  rtc.begin();

  tmElements_t tmNow;
  if (!rtc.read(tmNow)) {
    Serial.println("RTC not found or not responding!");
    return;
  }

  Serial.println("Checking RTC");

  if (rtc.oscStopped(true)) {
    Serial.println("RTC lost power. Setting time from compile time.");
    parseCompileTime(tmNow);
    rtc.write(tmNow);
  
    Serial.println(__DATE__);
    Serial.println(__TIME__);
    Serial.println("RTC written.");
  }
  else {
    Serial.println("RTC OK, clock running.");
  }

  Serial.print("Date: ");
  Serial.print(tmNow.Year+1970);
  Serial.print(" ");
  Serial.print(tmNow.Month);
  Serial.print(" ");
  Serial.println(tmNow.Day);

  rtc.setAlarm(DS3232RTC::ALM1_MATCH_HOURS, 0, 0, 0, 0); // clear
  rtc.setAlarm(DS3232RTC::ALM2_MATCH_HOURS, 0, 0, 0, 0);
  rtc.alarmInterrupt(DS3232RTC::ALARM_1, false);
  rtc.alarmInterrupt(DS3232RTC::ALARM_2, false);
  rtc.alarm(DS3232RTC::ALARM_1);
  rtc.alarm(DS3232RTC::ALARM_2);


  float current_moonphase = get_moon_phase_rtc(tmNow);

  Serial.println("Displaying moon");
  display_moon_phase(current_moonphase);
  Serial.println("Drew moon");

  Serial.print("Moon phase fraction: ");
  Serial.println(current_moonphase);

  Serial.print("Date: ");
  Serial.print(tmNow.Year+1970);
  Serial.print(" ");
  Serial.print(tmNow.Month);
  Serial.print(" ");
  Serial.println(tmNow.Day);
  Serial.print("Time: ");
  Serial.print(tmNow.Hour);
  Serial.print(" ");
  Serial.print(tmNow.Minute);
  Serial.print(" ");
  Serial.println(tmNow.Second);

  setESPAlarms(tmNow);

  delay(5000); // ensure display finishes
  Serial.println("Going to sleep...");
  display.hibernate();
  esp_deep_sleep_start();
}
