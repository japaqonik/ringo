<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo-dark.svg">
    <img src="assets/logo.svg" alt="Ringo" width="360">
  </picture>
</p>

<p align="center">Ring a phone number, trigger an output.</p>

Ringo is ESP8266 firmware that turns an incoming phone call into a pulse on a GPIO pin. The first use is opening a driveway gate: guests call a number, Ringo checks who is calling, presses the gate remote and ends the call. Guests need no app and no smartphone.

> **Status:** beta. Everything works on the board, including opening a gate with a call from a mobile phone through a real VoIP provider. Long-term operation has not been tested yet.

## How it works

1. Ringo registers with a VoIP provider over SIP, using your home Wi-Fi. No GSM modem, SIM card or open router ports.
2. On an incoming call it reads the caller's number and checks it against the allowed list.
3. It lets the phone ring for about 3 seconds, so a call made by mistake can be cancelled.
4. It pulses the output and ends the call. No audio is ever handled.

## Features

- Allowed numbers with names and optional expiry dates
- Admin panel at `http://ringo.local`
- Wi-Fi pairing through the `Ringo-Setup` network
- Configurable pulse length and output pin
- Configurable way of ending the call
- Firmware updates from the panel

## Admin panel

The panel is made for phones and is available in English and Polish, with a light and a dark theme that follow the phone's setting. The numbers below are examples.

<p align="center">
  <picture><source media="(prefers-color-scheme: dark)" srcset="assets/panel-numbers-dark.png"><img src="assets/panel-numbers.png" alt="Allowed numbers with names and expiry dates" width="30%"></picture>
  <picture><source media="(prefers-color-scheme: dark)" srcset="assets/panel-calls-dark.png"><img src="assets/panel-calls.png" alt="Call history with the result of each call" width="30%"></picture>
  <picture><source media="(prefers-color-scheme: dark)" srcset="assets/panel-output-dark.png"><img src="assets/panel-output.png" alt="Output settings: ring time, call ending, pulse length and pin" width="30%"></picture>
</p>

## Hardware

- ESP8266 NodeMCU V3 board (ESP-12F, 4 MB flash, CH340)
- Relay or optocoupler between the output pin (GPIO5, marked D1, by default) and the controlled device
- 10 kΩ resistor holding the output pin at its idle level (to GND for an active-high output)

With a PC817 optocoupler: output pin → 330 Ω resistor → PC817 pin 1 (anode), PC817 pin 2 (cathode) → GND, and pins 4 and 3 across the button contacts, pin 4 on the more positive one. The series resistor is required: without it the LED overloads the GPIO.

Never connect a remote's button contacts directly to a GPIO pin.

## Getting started

Requires [PlatformIO](https://platformio.org/).

```sh
pio run                      # build
pio run -t upload            # flash
pio device monitor --echo    # serial console
```

No credentials live in the source. Everything is set at runtime and stored in the board's flash.

1. Without a saved network the board opens the `Ringo-Setup` Wi-Fi for 5 minutes. Join it, open `http://192.168.4.1` and choose your home network.
2. Open `http://ringo.local` and set the admin password. Until then calls trigger nothing.
3. Add allowed numbers and enter the SIP account in the panel.

Holding the FLASH button for 5 s opens pairing again; 15 s resets the admin password. The serial console (`help`) can also show and change settings.

### Testing without a phone number

`tools/sip_test_server.py` acts as a VoIP provider on your computer and calls the board from any made-up number:

```sh
python3 tools/sip_test_server.py
call +48600100200      # rings, then triggers if the number is allowed
call +48600100200 1    # hangs up after 1 second, must trigger nothing
```

Host tests run with `pio test -e native`.

### Repeated calls

Some providers treat a declined call as failed and ring again a few seconds later over another route. To Ringo that is a new call, so for a few seconds after a pulse (5 by default, set in the panel) further calls are rejected at once and shown as skipped in the call history. If a repeated call still causes a second pulse, make that time longer or change how calls end. With the provider tested so far, `603` (the default) and `480` were repeated and `486` (busy) was not. A phone may then offer to call again.

## Safety

- Caller ID can be spoofed. Do not use Ringo for house doors or anything that protects valuables.
- A gate moves without supervision, so its photocells and obstacle detection must work.
- Never expose the admin panel to the internet.
