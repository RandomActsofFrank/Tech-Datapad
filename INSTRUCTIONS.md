# Tech Datapad

The sketch is already on the ESP32-S3. This note is how to run it, and how the original Mega wiring maps onto this board.

## What you are holding

Bench board: Waveshare ESP32-S3-LCD-1.85, no touch, 360×360.

The round 2.1 inch touch board is the prop that goes in the case. Switch `DATAPAD_BOARD` in `config.h` to `BOARD_WS21` before uploading to that one. The 1.85 power notes are in the next section. The case build is the section after that.

## Using the screen

The glass is round and has no touch on this board. BOOT runs the menu. The power button only turns the pack on and off.

| Action | What it does |
| --- | --- |
| Power button press | Turns the pack on. The screen and the red power LED come up. Let go. It stays on. |
| Power button hold, 2 seconds | Turns the pack off. The screen says OFF, then goes dark when you let go. |
| BOOT tap | From standby, open the menu. On the menu, move to the next tool. Inside a tool, open the next tool. |
| BOOT hold (about half a second) | Open the highlighted tool, or leave a tool and return to the menu. |
| Nothing for 25 seconds | Return to standby. |

Serial Monitor at 115200 does the same job from the computer: `n` next, `s` select, `b` back.

Menu order, clockwise from the top:

| Code | Tool |
| --- | --- |
| DLH | Door lock |
| CST | Comm signal |
| FCC | Chain codes |
| RSC | Rear axle |
| CPU | Cannon power |
| ET | Enemy targets |
| EC | Explosive charges |
| SD | Spice detector |
| LA | Lifeform analyzer |
| ICD | Inhibitor chip |

## Charging lead and soft power button

Your plan is the one this board is built for. Two separate things:

**Charging.** A USB-C extension from the board's USB-C port out to a panel jack. That lead charges the pack and is also how the sketch gets uploaded. The charge LED stays lit while the pack is charging and goes out when it is full.

**Power.** A momentary button, the same action as the onboard PWR button. Two wires, one to each side of that button:

1. Unplug USB and the battery.
2. Set a meter to continuity.
3. On the PWR button, find two legs that are open at rest and beep when you press the button. A four-leg button has another pair that beeps all the time. Leave that pair alone.
4. Solder the external momentary button across those two legs.

Press: the pack connects and the ESP32 boots. The sketch holds the pack on, so you let go and it stays on. Hold the same button for 2 seconds: the sketch lets go of the pack. When you release the button, the ESP32 loses power and stays off until the next press.

The battery stays on the MX1.25 socket the whole time. The button is only the enable contact.

USB power walks around that button. With the charge lead plugged in, a 2 second hold blanks the screen and waits. The chip is still alive from USB. Press the button again and the screen comes back. Unplug the charge lead to see the button actually shut the ESP32 off.

The red power LED uses the 180 ohm resistor from the drawing, on the I2C or UART header:

- 3V3 → 180 ohm → long LED lead
- short LED lead → GND

It lights while the 3.3V rail is up. RESET restarts the sketch. Hold BOOT, tap RESET, and release BOOT only when the uploader needs the board.

## Case build, 2.1 inch touch board

Set `DATAPAD_BOARD` to `BOARD_WS21` before uploading to this board.

The pack stays plugged in. Off is deep sleep, not a cut in the battery lead. The cell's own BMS is the low-voltage cutoff. A momentary button is enough, and it uses a GPIO that is already on the header, so nothing has to be soldered to the onboard PWR button.

Wire the button from pin 12 of the 12-pin header (IO0) to any GND on that header. Press is on. Hold for 1.5 seconds is off. Press again to wake. The same shutdown is `enterDeepSleep()` if a later screen button needs to call it.

On each boot the sketch reads the pack on GPIO4. The onboard divider is 200k over 100k, so the pin voltage is multiplied by 3. Below 3.15V, and still above 2.50V, the backlight stays off and the board goes back to sleep. A reading under 2.50V means the pack is missing or the BMS has already opened, and the board keeps running so a USB session still works.

Sleep turns the backlight off, tells the ST7701 to sleep, puts the touch controller in standby, and stops the motion sensor. The panel chip-select is expander output EXIO3. GPIO42 is the memory card, so the sleep command does not use it. The sketch does not pulse the panel reset on the way into sleep.

While the board is asleep, an upload needs the usual recovery: hold the IO0 button, tap RESET, release RESET, upload, then release the button.

Touch runs the menu on this board. Tap the standby screen to open it. Tap a wedge to open that tool. Tap the center to go back.

## What not to wire from the drawing

The 3.5 inch TFT shield, the Mega, and the parallel LCD cable stay in the original build. This display is already on the ESP32-S3.

The four lamps (small white on pin 30, red on 31, white on 32, yellow on 33, each with 180 ohms) were status lights. The original input was the touch layer on the shield, not those lamps. They are not connected to this firmware. The screen shows the tool state instead. The separate red lamp on the right of the drawing is the power LED, wired from the 3.3V header as described above.

The sound pin on the Mega is not used. This board has a speaker and amplifier on it. Those lines are held idle so the speaker stays quiet until a later version plays the datapad tones.

## Upload settings

If you upload again:

- Board: ESP32S3 Dev Module
- USB CDC On Boot: Enabled
- USB Mode: Hardware CDC and JTAG
- Flash Size: 16MB (128Mb)
- Partition Scheme: Huge APP (3MB No OTA/1MB SPIFFS)
- PSRAM: OPI PSRAM
- Library: GFX Library for Arduino

If the port will not take the upload, hold BOOT, tap RESET, release BOOT, then upload.
