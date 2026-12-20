# ESPHome Firmware for Panda Status P2

ESPHome firmware for the Biqu (BIGTREETECH) Panda Status P2, replacing the vendor's closed-source firmware with a fully open-source customisable alternative.

## Why ESPHome?

I already use [Home Assistant](https://www.home-assistant.io/) and [Bambuddy](https://bambuddy.cool/), together with the [HA Bambuddy integration](https://github.com/Spegeli/hacs_bambuddy). There is no need for the Panda Status P2 to be communicating directly with the printer.

Moreover, it wouldn't be able to integrate with Bambuddy - for example, I want a particular effect if the plate needs clearing because a queue item is waiting. I also want to wire in a button to mark the plate as cleared (currently I have a separate Zigbee button).

The stock firmware is a closed binary with no source, no API, and no way to control it or integrate with Home Assistant. ESPHome provides native HA integration, with the lights, sensors, and controls appearing as first-class entities.

The two existing open-source firmwares for the Status P2 (PandaStatusOS and Panda-State) are the most horrific AI slop, so I wanted to start from scratch using ESPHome as a foundation.

## The Firmware

The firmware provides custom effects for you to use to indicate device and printing status, optional OTA upgrades, provisioning (captive portal and Improv), and runs entirely locally without any cloud connectivity or direct printer connectivity.

It does not automatically do anything; HA automations are required to control the status bar (a blueprint will come in phase 2 of this project).

Note that this firmware is only for the Status P2, I have not used any other variant of Biqu's Status. Notably, the underside of my unit says "Panda Status V2.0". If yours has any other version, proceed only with caution.

## Status P2 Hardware

The Status P2 consists of an ESP32-C3-MINI board with 25 WS2812B LEDs, an ES8311 audio codec with analog microphone, a tiny button on the side, and a CH340 USB-serial bridge. The PCB is the light bar — the LEDs are mounted directly on the board, which sits inside a slim diffuser shell. Basic details on the hardware are on the [BTT wiki](https://neo.bttwiki.com/en/docs/panda-series/module/panda-status-p2/).

| Peripheral     | Component              | GPIO                     |
| -------------- | ---------------------- | ------------------------ |
| LED strip      | 25× WS2812B (GRB)      | GPIO 5 (data)            |
| Audio codec    | ES8311 (I2C addr 0x18) | SDA: GPIO 2, SCL: GPIO 3 |
| I2S clock      | MCLK                   | GPIO 0                   |
| I2S clock      | BCLK                   | GPIO 1                   |
| I2S clock      | LRCLK (WS)             | GPIO 4                   |
| I2S data in    | Mic (ASDOUT)           | GPIO 10                  |
| I2S data out   | (unused — no speaker)  | GPIO 7 (unused)          |
| Button         | Tactile (active low)   | GPIO 9                   |
| UART (console) | CH340 USB-serial       | TX: GPIO 21, RX: GPIO 20 |

There's also a 3-pin header on the back. As per the wiki, this is GND, RGB, and 5V, when looking at the device from above back with the ESP32 module on the left. Unfortunately, this isn't a separate GPIO, it's just daisy-chained off the last DOUT of the last LED in the strip (verified with an external WS2812B). You could potentially add additional external LEDs to the strip, subject to the current limit. However, a secondary problem is that those pin headers are lying flat on the PCB, so it's not possible to get Dupont connectors around them. That plus the hole in the plastic shell make me think they were trying to invent their own connector.

The shell around the main board appears to be non-removable and was probably put in place before the heat stakes of the LED strip were placed. I haven't found a way to spudge it open (let me know if you have any success). I was hoping to open it and use one of the spare pins on the ESP32 Mini module for my "plate cleared" button, but I'm likely to have to try and tap into the existing button via the vias below instead.

## Installation

### Initial flash (USB)

This is the simple method using my pre-compiled firmware, which doesn't require installing ESPHome:

1. Download the .factory.bin firmware from the [latest release](https://github.com/davidc/esphome-panda-status-p2/releases).
2. Connect the Status P2 to your computer via its USB-C port.
3. Open [web.esphome.io](https://web.esphome.io)
4. Click "Connect" and choose the USB serial port of the device (it'll show up with a generic name like "USB Serial").
5. Don't click on "Prepare for first use", that installs a generic ESPHome firmware that does nothing. Instead click on the tiny upload icon and select the firmware you downloaded in step 1.
6. Click "Install" and wait for it to install.

The firmware is installed successfully when the first quarter of lights show red, and the second quarter are pulsing orange, indicating it is waiting for provisioning. If this doesn't happen, use the third icon on that page to watch the device logs.

Advanced users may wish to instead download my YAML and install it with their existing ESPHome installation.

### WiFi provisioning

After the initial firmware flash, the device is waiting for you to provide it WiFi credentials. You need to connect it to a WiFi network that HA can access it through. It doesn't need outbound connections to anywhere (including HA), the only connection is from HA *to* the device. So a fully-firewalled IoT VLAN is fine.

You can provision the WiFi credentials with two methods:

- *Improv Serial* (simplest) - Use the [web.esphome.io](https://web.esphome.io) page you're already on, and click the third icon to configure WiFi.
- *Captive portal* - Connect to the device's access point (something like panda-status-p2-ABCDEF), and your phone/laptop will be redirected to the captive portal to configure the WiFi (navigate to `http://192.168.4.1` if the captive portal doesn't automatically open).

The device is in provisioning mode for 15 minutes after startup. The second section of the LED bar pulsing orange indicates it's waiting for WiFi credentials. If you don't provision it within this time limit, the orange pulse disappears. You'll then need to either power cycle the device, or hold down the side button for 5 seconds (which performs a factory reset), to re-enter provisioning mode.

### Connecting to Home Assistant

The ESPHome [provisioning](https://esphome.io/components/provisioning/) component starts with an unencrypted API; the first time HA connects to it, it sets the API key.

You need Home Assistant 2026.11 or later, because on-the-fly API encryption key setup was first implemented in that version.

If your HA instance is on the same VLAN as the device, or if you have mDNS repeated, it should show up automatically in [the ESPHome integration](https://my.home-assistant.io/redirect/integration/?domain=esphome) and you can just click to add the device.

If it doesn't show up there for automatic adding, you'll need to add it by IP address. I don't know if this then automatically negotiates the API key - please let me know. If it prompts you for an API key, it won't work because it hasn't got one yet. You'd need to build your own firmware for this and set a static API key. I've not tested this flow as I have my HA with a second interface on the same VLAN as my IoT devices.

### Upgrading the Firmware

My firmware releases deliberately do not have OTA upgrades enabled. While the API key is chosen when HA first connects, and while the OTA key can be configured to mirror the API key, ESPHome (at least version 2026.12) cannot currently do both - the OTA key always has to be set at compile time. Enabling OTA in my releases would mean I have to publish either a well-known OTA key, or enable the web server OTA with a well-known password, neither of which are secure.

If you're using firmware I've released, the simplest way to upgrade it is to plug it into your USB port again and upgrade it as if it was a new device. Remember to use the .factory.bin firmware.  Your settings will not be retained, you'll need to set it up as a new device again. However, if you delete it from HA before adding it, it should retain all the entity IDs from before, as the MAC address hasn't changed.

If you want to be able to upgrade OTA, you can install ESPHome and compile the YAML file yourself.

## Device Status

On startup (and whenever external control is lost), the strip automatically switches to the `_Device Status` effect. This visually shows the state of the device's connection on the LEDs (every other LED is skipped, to make it visually unique).

The LED strip is divided into four quarters:

| First quarter | Second quarter | Third quarter | Fourth quarter | Meaning                                  | Action required |
| ------------- | -------------- | ------------- | -------------- | ---------------------------------------- | --------------- |
| Red solid     |                |               |                | No WiFi, provisioning window closed      | Power cycle or factory reset the device to re-enter provisioning mode. |
| Red solid     | Orange pulsing |               |                | No WiFi, provisioning possible           | Configure WiFi according to [WiFi provisioning](#wifi-provisioning). |
| Red solid     | Orange solid   | Yellow pulsing |               | WiFi connected, no HA API connection     | Configure Home Assistant according to [Connecting to Home Assistant](#connecting-to-home-assistant). |
| Red solid     | Orange solid   | Red solid      |               | WiFi connected, no HA API connection, provisioning window closed     | Power cycle the device and then configure Home Assistant according to [Connecting to Home Assistant](#connecting-to-home-assistant). |
| Red solid     | Orange solid   | Yellow solid  | Green solid    | WiFi + HA connected - ready for control  | Start using it in HA! It remains in this state until you select a different effect in HA. |

The effect automatically transitions between states as conditions change (WiFi connects, HA connects, provisioning times out). The effect is automatically re-applied if WiFi or HA connection are lost.

During normal boot, the effect will also briefly cycle through these states until it is connected and HA takes control.

**Do not select `_Device Status` from the HA effect dropdown.** It is a device-internal effect that automatically shows WiFi/API/provisioning state. I have set the firmware to reject attempts to select this effect, because then you wouldn't have a way to tell if the device is really in a disconnected state. The leading underscore is a visual cue that it's internal, since there's no way for me to hide the effect entirely from HA.

## Factory reset

Holding down the side button for 5 seconds will factory reset the device, causing it to forget its WiFi credentials and API key. You'll need to configure the WiFi again as above, and you'll need to delete and re-add it to HA.

## Effects

All effects are selectable from the **effect** dropdown on the light entity in HA. The light's **colour** (set via the standard light entity) determines what colour the effect renders in.

### Pulse

A smooth pulse on all LEDs. The period is set by the **Pulse Period** entity (seconds), and the minimum brightness by **Pulse Min Brightness** (0–100%). The pulse min brightness defaults to 25% (anything below this, the LEDs look quite jerky at low brightness).

### Progress Up

A progress bar that fills from left to right. The number of lit LEDs is determined by the **Progress Percentage** number entity (0–100). At 0% no LEDs are lit; at 100% all 25 are lit.

The progress bar by default will also pulse, you can disable this by setting the **Pulse Min Brightness** to 100.

### Progress Down

The inverse - fills from right to left. Same percentage control. (e.g. if you want to show the bed cooling by progressing from right to left).

As with Progress Up, it will pulse unless you set **Pulse Min Brightness** to 100.

### VU Meter

An effect that visualises the microphone volume. The center LED is always lit; the bar expands symmetrically left and right in proportion to the microphone's RMS level. At silence, only the center LED is on. At full scale, all 25 LEDs are lit. The mic is started automatically when this effect is selected and stopped when any other effect is chosen.

It expands left and right because I like the symmetric effect, but it's not actually a stereo VU meter - the microphone is mono.

### Scan

A 2-LED-wide dot that scans back and forth along the strip.

### Twinkle

Random LEDs brighten and fade, using the current light colour.

### Rainbow

A hue gradient that sweeps along the length of the strip.

### _Device Status

See [Device Status](#device-status) above. This is for internal use - do not set it from HA.

## Home Assistant Entities

| Entity               | Type              | Purpose                                       |
| -------------------- | ----------------- | --------------------------------------------- |
| LED Strip            | Light             | Colour, brightness, effect selection          |
| Progress Percentage  | Number (0–100)    | Controls Progress Up/Progress Down fill level |
| Pulse Min Brightness | Number (0–100)    | Minimum brightness for the effects that pulse |
| Pulse Period         | Number (0.1–60 s) | Cycle duration for the effects that pulse     |
| Mic Level            | Sensor (%)        | Live RMS level (unknown when mic is off)      |
| Button               | Binary Sensor     | Physical button on the Status P2              |

### Button

Button events are passed through to HA, with one exception: if the button is held for 5 seconds, a factory reset is performed.

### Mic Level

The microphone is deactivated unless the VU Meter effect is in use, so the Mic Level entity is "unknown" except when running this effect.
