Pin remap for battery sensing. Move EPD_CS from D1 to D6 and EPD_DC from D2 to D7. Put BAT_SENSE on D1 (ADC) through a divider of two 1 MΩ resistors plus 100 nF. D2 then stays free for a time-set button, and D0, D1, and D2 can all wake from deep sleep. Update pins.h and the schematic together.

Switch to the RV-3028-C7. This waits on the dev board. Use a new library, rewrite the alarm code, and add an external 10 kΩ pull-up on INT to 3V3. Test the wake from deep sleep on D0.

Baseline sleep current. Measure the current DS3231 setup at the battery, then compare it with the RV-3028.

Manual set day capability.

LiPo. 3.7 V 600 mAh 503040 with JST-PH. Verify the polarity against the carrier’s pinout, and wire the XIAO’s back pads (+ near D5, - near D8).