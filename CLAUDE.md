# Ringo

ESP8266 firmware (PlatformIO, Arduino core) that turns an incoming VoIP call into a pulse on a GPIO pin. First use: opening a driveway gate.

A detailed plan in Polish is in `local/PLAN.md`. It is git-ignored, so searches skip it and it may be missing in a fresh clone: open it by path. If it conflicts with this file, ask.

## Hardware

- Board: ESP8266 NodeMCU V3 (ESP-12F, 4 MB flash, CH340, 3.3 V logic). Do not use ESP32-only APIs such as `Preferences` or `WiFi.h`.
- No NVS or partition table: settings and data live in LittleFS, flash layout `eagle.flash.4m1m.ld`, firmware under about 1 MB.
- Little RAM and one core shared with Wi-Fi: no blocking waits, stream large responses.
- Output pin: GPIO5 (D1, default) or GPIO4 (D2). GPIO12-14 only after measuring that they stay idle at boot. Never GPIO0, 1, 2, 3, 6-11, 15 or 16.

## Language and naming

- Everything committed is in English: code, comments, file and branch names, commits, docs, API paths, JSON keys, serial logs.
- Only text shown to end users (panel, pairing portal) is in Polish. Keep it all in `include/strings_pl.h`.
- The API returns English error codes such as `invalid_number`; the panel maps them to Polish.
- The firmware is generic. Use `output`, `trigger`, `pulse`, never `gate` or `open`. "Brama" is only a device name set in the panel.
- Fixed names: SSID `Ringo-Setup`, hostname `ringo.local`.

## Commands

- Build: `pio run`
- Host tests: `pio test -e native`
- Flash: `pio run -t upload` (ask first)

## Modules

| Module | Responsibility |
|---|---|
| `sip` | Registration, incoming calls, caller number, ending calls |
| `access` | Number normalization, allowed list, expiry, decision |
| `output` | GPIO pulse and lockout |
| `config` | Runtime settings in LittleFS, serial console |
| `storage` | Allowed numbers as JSON in LittleFS |
| `web` | Admin panel and API |
| `net` | Wi-Fi, pairing, mDNS, NTP, OTA |

`access` and the SIP parser stay free of Arduino dependencies and have host tests.

## Rules that must hold

- A reboot or power loss never triggers the output.
- One call triggers at most one pulse. Retransmitted INVITEs share a `Call-ID`.
- A caller who hangs up before the minimum ring time (default 3 s) triggers nothing.
- Accept SIP requests only from the registered server's address. Anything else on the LAN could forge a call.
- Pulse length (`pulse_ms`, default 800, 200-3000) and output pin (`output_pin`) are runtime settings, editable in the panel and validated on the device. The pin must be on the allowed list; changing it takes effect after a reboot and never causes a pulse.
- Unknown and hidden numbers never trigger the output, except visible numbers in the time-limited party mode.
- Lock the output only 2-3 s after a pulse, not for the whole gate cycle.
- A lost Wi-Fi network means retrying forever, never entering pairing mode.
- Never log, display or export passwords. Never commit real phone numbers; use `+48600100200` style examples.
- No compile-time credentials: no secrets header, `.env` or build flags. All settings go through `config` at runtime. Until the panel exists they are set over the serial console (`help`), and only the user types them.
- Settings that must differ between setups are added to `kFields` in `src/config.cpp`, not hard-coded.

## Stages

Work on one stage at a time and stop for hardware testing at the end of each.

1. **SIP prototype (current).** REGISTER over UDP with digest auth, keep-alive, OPTIONS, INVITE, CANCEL, ACK. Log the caller number. Test against a local Asterisk server.
2. Output pulse with configurable length and pin, tested on an LED.
3. Allowed numbers in LittleFS.
4. Wi-Fi pairing portal.
5. Admin panel.
6. OTA, watchdog, long-run test.

Do not claim something works on hardware unless the user has confirmed it.
