<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo-dark.svg">
    <img src="assets/logo.svg" alt="Ringo" width="360">
  </picture>
</p>

<p align="center">Ring a phone number, trigger an output.</p>

Ringo is ESP8266 firmware that turns an incoming phone call into a pulse on a GPIO pin. The first use is opening a driveway gate: guests call a number, Ringo checks who is calling, presses the gate remote and ends the call. Guests need no app and no smartphone.

> **Status:** early development. The firmware currently only contains Wi-Fi connection and settings code, not yet built or tested on the ESP8266 board.

## How it works

1. Ringo registers with a VoIP provider over SIP, using your home Wi-Fi. No GSM modem, SIM card or open router ports.
2. On an incoming call it reads the caller's number and checks it against the allowed list.
3. It lets the phone ring for about 3 seconds, so a call made by mistake can be cancelled.
4. It pulses the output and ends the call. No audio is ever handled.

## Planned features

- Allowed numbers with names and optional expiry dates
- Admin panel at `http://ringo.local`
- Wi-Fi pairing through the `Ringo-Setup` network
- Configurable pulse length and output pin
- Configurable way of ending the call
- OTA updates

## Hardware

- ESP8266 NodeMCU V3 board (ESP-12F, 4 MB flash, CH340)
- Relay or optocoupler between the output pin (GPIO5, marked D1, by default) and the controlled device
- 10 kΩ resistor holding the output pin at its idle level (to GND for an active-high output)

Never connect a remote's button contacts directly to a GPIO pin.

## Getting started

Requires [PlatformIO](https://platformio.org/).

```sh
pio run                      # build
pio run -t upload            # flash
pio device monitor --echo    # serial console
```

No credentials live in the source. Everything is set at runtime and stored in the board's flash. Until the pairing portal and admin panel exist, use the serial console:

```
set wifi_ssid My Network
set wifi_pass my-password
reboot
```

`show` lists all settings (passwords are masked) and `clear` erases them.

## Safety

- Caller ID can be spoofed. Do not use Ringo for house doors or anything that protects valuables.
- A gate moves without supervision, so its photocells and obstacle detection must work.
- Never expose the admin panel to the internet.
