# Angry Moon for XIAO ESP32-C6

Angry Moon is a low-power moon-phase display built around a Seeed Studio XIAO ESP32-C6, a DS3232 RTC, and a Waveshare 1.54-inch monochrome e-paper module (200 x 200). It calculates the current lunar phase from the RTC date, renders a matching bitmap, schedules the next update, and enters deep sleep.

## Hardware

| Component | Model |
| --- | --- |
| Microcontroller | Seeed Studio XIAO ESP32-C6 |
| Display | Waveshare 1.54-inch E-Ink Display Module, 200 x 200, monochrome |
| Display controller | Good Display GDEY0154D67 / SSD1681 |
| Real-time clock | DS3232 |

The display configuration is intentionally limited to `GxEPD2_154_GDEY0154D67`; other GxEPD2 display selections have been removed from this project.

## Wiring

All pin assignments live in [pins.h](./pins.h).

| XIAO ESP32-C6 pin | Connected device | Signal |
| --- | --- | --- |
| 3V3 | e-paper, DS3232 | VCC |
| GND | e-paper, DS3232 | GND |
| D0 | DS3232 | INT/SQW |
| D1 | e-paper | CS |
| D2 | e-paper | DC |
| D3 | e-paper | BUSY |
| D4 | DS3232 | SDA |
| D5 | DS3232 | SCL |
| D8 | e-paper | CLK |
| D9 | e-paper | RST |
| D10 | e-paper | DIN |

The e-paper module does not use MISO; `EPD_MISO` is set to `-1`.

## Software setup

Open [angrymoon_xiao.ino](./angrymoon_xiao.ino) in Arduino IDE and select the XIAO ESP32-C6 board. Install these libraries through Library Manager:

- `GxEPD2`
- `DS3232RTC`
- `Time` by Michael Margolis (`TimeLib.h`)
- `Adafruit GFX Library` and its `Adafruit BusIO` dependency

Build and upload the sketch. Keep the USB serial monitor at `115200` baud to view startup diagnostics, RTC status, date, calculated phase fraction, and the next scheduled wake time.

## Daily operation

On every boot or RTC alarm wake-up, the firmware:

1. Initializes SPI, the e-paper display, I2C, and the DS3232.
2. Restores the DS3232 from the sketch compile time if its oscillator-stop flag indicates that it lost power.
3. Calculates the lunar phase from the RTC date.
4. Draws one of eight stored moon-phase bitmaps, centered on the 200 x 200 display.
5. Programs DS3232 alarm 1 for the next 7:00 AM wake-up.
6. Hibernates the display and puts the ESP32 into deep sleep.

The DS3232 `INT/SQW` output pulls low for the alarm and wakes the XIAO through `D0`.

## Moon phases

The phase calculation selects these images from the [images/](./images/) folder:

- New Moon
- Waxing Crescent
- First Quarter
- Waxing Gibbous
- Full Moon
- Waning Gibbous
- Third Quarter
- Waning Crescent

The phase thresholds and bitmap definitions are in [angrymoon_xiao.ino](./angrymoon_xiao.ino). Each image is a monochrome XBM-style header stored in program memory.

## Display configuration

[GxEPD2_display_selection_new_style.h](./GxEPD2_display_selection_new_style.h) creates the sole display instance with the `GxEPD2_154_GDEY0154D67` driver. It is configured for the Waveshare module's reset circuit using a 2 ms reset pulse:

```cpp
display.init(115200, true, 2, false);
```

If the connected panel has a different controller or revision, verify its part number before changing the selected GxEPD2 driver.

## Adding or replacing moon artwork

1. Create a monochrome 1-bit image for the 200 x 200 display.
2. Export it as XBM and change the extension to `.h`.
3. Ensure the image byte array is declared with `PROGMEM` so it stays in flash.
4. Add the header to [images/](./images/) and define a corresponding `MoonImage` entry in [angrymoon_xiao.ino](./angrymoon_xiao.ino).
5. Update `display_moon_phase()` to select the new artwork.

`drawMoon()` centers each bitmap using its declared width and height, so cropped phase images do not need fixed screen offsets.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| RTC is reset after upload | The sketch writes its compile date and time when the DS3232 oscillator-stop flag is set. Rebuild immediately before uploading if accurate initial time matters. |
| `RTC not found or not responding!` | Check DS3232 power, ground, and the `D4`/`D5` SDA/SCL connections. |
| Display stays blank or does not refresh | Check e-paper power and the `CS`, `DC`, `BUSY`, `RST`, `CLK`, and `DIN` wiring against the table above. |
| The board does not wake the next day | Confirm that DS3232 `INT/SQW` is connected to `D0` and that the RTC alarm is visible in the serial output. |
