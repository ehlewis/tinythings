# Angry Moon for XIAO ESP32-C6

Angry Moon is a low-power moon-phase display built around a Seeed Studio XIAO ESP32-C6, an RV-3028-C7 RTC, and a Waveshare 1.54-inch monochrome e-paper module (200 x 200). It calculates the current lunar phase from the RTC date, renders a matching bitmap, schedules the next update, and enters deep sleep.

## Hardware

| Component | Model |
| --- | --- |
| Microcontroller | Seeed Studio XIAO ESP32-C6 |
| Display | Waveshare 1.54-inch E-Ink Display Module, 200 x 200, monochrome |
| Display controller | Good Display GDEY0154D67 / SSD1681 |
| Real-time clock | RV-3028-C7 |

The display configuration is intentionally limited to `GxEPD2_154_GDEY0154D67`; other GxEPD2 display selections have been removed from this project.

## Wiring

All pin assignments live in [pins.h](./pins.h).

| XIAO ESP32-C6 pin | Connected device | Signal |
| --- | --- | --- |
| 3V3 | e-paper, RV-3028-C7 | VCC |
| GND | e-paper, RV-3028-C7 | GND |
| D0 | RV-3028-C7 | INT |
| D1 | e-paper | CS |
| D2 | e-paper | DC |
| D3 | e-paper | BUSY |
| D4 | RV-3028-C7 | SDA |
| D5 | RV-3028-C7 | SCL |
| D8 | e-paper | CLK |
| D9 | e-paper | RST |
| D10 | e-paper | DIN |

The e-paper module does not use MISO; `EPD_MISO` is set to `-1`.

## Software setup

Open [angrymoon_xiao.ino](./angrymoon_xiao.ino) in Arduino IDE and select the XIAO ESP32-C6 board. Install these libraries through Library Manager:

- `GxEPD2`
- `RTC_RV-3028-C7_Arduino_Library` version `2.1.0` from [constiko/RV-3028_C7-Arduino_Library](https://github.com/constiko/RV-3028_C7-Arduino_Library)
- `Time` by Michael Margolis (`TimeLib.h`)
- `Adafruit GFX Library` and its `Adafruit BusIO` dependency

Build and upload the sketch. Keep the USB serial monitor at `115200` baud to view startup diagnostics, RTC status, date, calculated phase fraction, and the next scheduled wake time.

### Initial RTC time

On first launch, the sketch sets the RV-3028-C7 from the Arduino compile date and time when its power/battery-switch status flags indicate that the clock needs initialization. Later boots and alarm wake-ups preserve the RTC's current time. Build immediately before the first upload if the initial time needs to be accurate.

To intentionally initialize the RTC again, remove its backup power or use the RV-3028-C7 reset/status controls so its power/battery-switch flags are set.

## Daily operation

On every boot or RTC alarm wake-up, the firmware:

1. Initializes SPI, the e-paper display, I2C, and the RV-3028-C7.
2. On the first launch or after RTC power loss, writes the sketch compile time to the RV-3028-C7 when its status flags require initialization.
3. Calculates the lunar phase from the RTC date.
4. Draws one of eight stored moon-phase bitmaps, centered on the 200 x 200 display.
5. Programs the RV-3028-C7 daily alarm for the next 7:00 AM wake-up.
6. Hibernates the display and puts the ESP32 into deep sleep.

The RV-3028-C7 `INT` output pulls low for the alarm and wakes the XIAO through `D0`.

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

The display page buffer is limited to 65536 bytes. `MAX_DISPLAY_BUFFER_SIZE` must remain a 32-bit value; storing `65536` in a 16-bit integer wraps it to zero and creates a display instance with a zero-height page. That causes a panic inside `display.nextPage()`.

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
| RTC is reset after upload | The sketch sets the RTC only when the RV-3028-C7 power/battery-switch status flags require initialization. Rebuild immediately before the first upload if accurate initial time matters. |
| `RTC not found or not responding!` | Check RV-3028-C7 power, ground, and the `D4`/`D5` SDA/SCL connections. |
| Display stays blank or does not refresh | Check e-paper power and the `CS`, `DC`, `BUSY`, `RST`, `CLK`, and `DIN` wiring against the table above. |
| Panic reports `GxEPD2_BW<..., 0>::nextPage()` | Check that `MAX_DISPLAY_BUFFER_SIZE` in [GxEPD2_display_selection_new_style.h](./GxEPD2_display_selection_new_style.h) is declared as `uint32_t`, not `uint16_t`. Clear the Arduino build cache and recompile. |
| The board does not wake the next day | Confirm that RV-3028-C7 `INT` is connected to `D0` and that the RTC alarm is visible in the serial output. |
