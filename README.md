
# Keychain Tamagotchi

A pocket-sized virtual pet that lives on your keychain. A custom KiCad PCB carries a XIAO ESP32-S3-Plus, a 0.96 inch OLED, two Cherry MX switches, a DHT11 temperature/humidity sensor and a MPU 6050 Motion sensor. Your pet hatches, grows up, gets hungry, makes a mess and reacts to the real world: it feels the room temperature and gets shaken awake when you shake your keys.

## Why I made this

I wanted a Tamagotchi I would actually carry every day, and I wanted it to react to the real world instead of just counting down a timer. Designing the PCB myself let me fit the sensors, screen and clicky switches into one keychain-sized board.

## Pictures

Here is a Image of 3D Model of the PCB which I made in KiCAD!!!

![3D model](https://github.com/Aaron-230/keychainTamagotchi/blob/main/Screenshot.png)

## Features

- **Life stages:** Egg, Baby, Child, Adult. The pet evolves as it ages.
- **Stats:** Food, Fun, Energy and Health, shown as bars on the OLED.
- **Actions:** Feed, Play (a 3-round "which way is it looking?" guessing game), Sleep, Clean and Info.
- **Real-world sensing:**
  - The DHT11 measures the room. If it is too hot or too cold, the pet shows "HOT!" or "BRR!" and loses Health.
  - The motion sensor detects shakes. Shaking makes the pet happy, or wakes it up (and annoys it) if it is asleep.
- **Saves its state:** the pet is stored in flash and survives power cycles.
- **Battery friendly:** the screen turns off after 30 s of inactivity. Any button press or shake wakes it.

## Controls

| Input | Action |
| --- | --- |
| Button 1 (D2) | Move to the next menu item (Feed, Play, Sleep, Clean, Info) |
| Button 2 (D3) | Select the current item. Wakes the pet if it is asleep |
| Shake the keychain | Cheer the pet up, or wake it |
| Hold both buttons for 2 s (after the pet dies) | Start a new egg |

## Hardware overview

| Function | Part | Connection |
| --- | --- | --- |
| Microcontroller | Seeed XIAO ESP32-S3-Plus | - |
| Display | 128x64 I2C OLED (SSD1306, 0x3C) | SDA = D4, SCL = D5 |
| Motion sensor | MPU6050 breakout (0x68) | SDA = D4, SCL = D5 |
| Temperature / humidity | DHT11 (10k pull-up on DATA) | D1 |
| Button 1 | Switch to GND (internal pull-up) | D2 |
| Button 2 | Switch to GND (internal pull-up) | D3 |
| Power | Battery through slide switch to VBAT | BAT-IN / VBAT |

Everything is wired on the PCB, so no extra wiring diagram is needed.

## How to assemble

1. **Check the PCB.** Look over the board for shorts or damage before soldering anything.
2. **Solder the 10k resistor (R1)** next to the DHT11 footprint.
3. **Solder the XIAO ESP32-S3-Plus (U1)** onto its footprint. Line up the USB-C end with the board edge and make sure every castellated pad (and the bottom pads) are soldered.
4. **Solder the slide power switch (SW3).**
5. **Solder the DHT11 (U2).** Check the pin orientation against the silkscreen: pin 1 is VDD and pin 4 is GND.
6. **Solder the OLED header (J1).** Pin 1 is GND and pin 2 is 3.3 V. The pin order on many OLED modules is GND, VCC, SCL, SDA, so check yours against the silkscreen before plugging it in.
7. **Solder the motion sensor header (J2).** Pin 1 is 3.3 V, pin 2 is GND, pin 3 is SCL and pin 4 is SDA. Plug in the MPU6050 breakout.
8. **Install the two Cherry MX switches (SW1, SW2)** and solder them. Fit the keycaps afterwards.
9. **Connect the battery** to the BAT-IN pads, with the correct polarity, and keep the power switch off while doing so.
10. **Test before enclosing.** Plug in USB-C, flash the firmware (see below) and check that the screen, buttons, shake detection and temperature readout all work.
11. **Attach a keyring** through the mounting hole on the right-hand side of the board.

## How to flash

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Open **File > Preferences** and add this URL to "Additional boards manager URLs":
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Open **Tools > Board > Boards Manager**, search for **esp32** (by Espressif Systems) and install it.
4. Open **Tools > Manage Libraries** and install:
   - Adafruit SSD1306
   - Adafruit GFX Library
   - DHT sensor library (by Adafruit), plus Adafruit Unified Sensor if prompted
5. Select **Tools > Board > esp32 > XIAO_ESP32S3**.
6. Set **USB CDC On Boot** to **Enabled** if you want serial output.
7. Open `Keychain_Tamagotchi.ino` and plug the board in over USB-C.
8. Select the port under **Tools > Port** and press **Upload**.
9. If the board is not detected, hold the **BOOT** button on the XIAO while plugging in the USB cable to enter bootloader mode, then upload again.

## Bill of materials

| Name                            | Purpose                         | Quantity | Total Cost (USD) | Link                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          | Distributor |
|---------------------------------|---------------------------------|----------|------------------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|-------------|
| Keychain Tamagotchi PCB         | Custom main board               | 1        | 30               | https://jlcpcb.com                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                            | JLCPCB      |
| Seeed Studio XIAO ESP32-S3 Plus | Microcontroller                 | 1        | 10.78            | https://robocraze.com/products/seeed-studio-xiao-esp32s3-plus-wifi-and-bluetooth-development-board                                                                                                                                                                                                                                                                                                                                                                                                                                            | Robocraze   |
| OLED Display                    | Display                         | 1        | 2.23             | https://robocraze.com/products/0-96in-oled-display-module-4pin                                                                                                                                                                                                                                                                                                                                                                                                                                                                                | Robocraze   |
| DHT11                           | Humidity and Temperature Sensor | 1        | 0.59             | https://robocraze.com/products/dht11-humidity-temperature-sensor-module?_pos=1&_sid=d6ff24292&_ss=r                                                                                                                                                                                                                                                                                                                                                                                                                                           | Robocraze   |
| MPU6050 Module                  | Motion Sensor                   | 1        | 2.2              | https://robu.in/product/mpu-6050-gyro-sensor-2-accelerometer/                                                                                                                                                                                                                                                                                                                                                                                                                                                                                 | Robu        |
| Cherry MX Switch                | Buttons                         | 2        | 8.64             | https://meckeys.com/shop/accessories/keyboard-accessories/key-switches/cherry-mx-rgb-switch/                                                                                                                                                                                                                                                                                                                                                                                                                                                  | Meckeys     |
| MX Keycap                       | Button Caps                     | 2        | 3.24             | https://meckeys.com/shop/accessories/keyboard-accessories/keycaps/blank/blank-cherry-translucent-keycap-1u/                                                                                                                                                                                                                                                                                                                                                                                                                                   | Meckeys     |
| 10k Resistor                    | DHT11 Pull-up                   | 1        | 0.1              | https://robu.in/product/mfr-25frf52-10k-yageo-metal-film-resistors-10k%CF%89-250mw-%C2%B1100ppm-%E2%84%83-%C2%B11-plugind2-4xl6-3mm-through-hole-resistors-rohs/                                                                                                                                                                                                                                                                                                                                                                              | Robu        |
| SPDT Slide Switch               | Power Switch                    | 1        | 0.6              | https://robu.in/product/mini-mts-203-6-pin-dpdt-6a-125vac-toggle-switch-pack-of-5/                                                                                                                                                                                                                                                                                                                                                                                                                                                            | Robu        |
| 3.7V 1000mAh 1S LiPo Battery    | Battery                         | 1        | 4.02             | https://robu.in/product/wly394058-1000mah-3-7v-single-cell-rechargeable-lipo-battery/                                                                                                                                                                                                                                                                                                                                                                                                                                                         | Robu        |
| Keyring                         | Keychain Attachment             | 1        | 2.2              | https://www.amazon.in/Keychain-Hardware-Wristlet-Lanyards-Accessories/dp/B0H6HGJXGN/ref=sr_1_8?dib=eyJ2IjoiMSJ9.-i3rK1_UJBnoRYlfdWesq2C5EOx4SEs48Qb7yZ10c98A4JLHftWtDzhj29xWWL6t6RJOvcK7jaVvPfIUS3EsPHHGBZK3slgbw4LsPyKCNZ0yUkpEtPIWzOXvKtjK77Y0nT97R2XvKPp9CtjcDWRaI38kvxI461HlluVKbB7V_oB_Mk_trzRXo2on0RSZi3QVLr70KQVFcW9M2ZiMrZWT42PR2ZLVvvwkipEqh9ftRbpsMcRLXmKv3ZasjmDtm_SBSw3LckJyVV6paDBD8BIOwJSfuySpfm-nUhdVUuSST38.ui7yegXQGv_BgsxhPXzFTKWoFjl6QhyNA71GrjKuFhM&dib_tag=se&keywords=keychain%2Baccessories&qid=1796757937&sr=8-8&th=1 | Amazon      |


## Known issues

- **DHT11 reads warm:** the sensor sits close to the ESP32, so temperatures can read a few degrees high. Adjust `TEMP_HOT` and `TEMP_COLD` in the sketch if your pet complains too early.
- **Motion sensor assumption:** the firmware assumes an MPU6050 at address 0x68. Other I2C accelerometers need small changes to the register reads.
- **OLED controller:** the code uses the SSD1306 driver. Some 1.3" screens use an SH1106 and will show shifted or garbled output with this driver.
- **Time only passes while powered on:** there is no real-time clock, so a pet that is switched off does not get hungry.
- **Schematic naming:** the schematic labels the switches "Tacky Buttons" in its text blocks. They are the Cherry MX switches on the board.
