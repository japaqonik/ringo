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
- Text shown to end users (panel, pairing portal) is in Polish and English, in `include/strings_pl.h` and `include/strings_en.h`. Both files must have the same keys. The `language` setting picks one; `auto` follows the browser.
- The API returns English error codes such as `invalid_number`; the panel maps them to text.
- The firmware is generic. Use `output`, `trigger`, `pulse`, never `gate` or `open`. "Brama" is only a device name set in the panel.
- Fixed names: SSID `Ringo-Setup`, hostname `ringo.local`.

## Commands

- Build: `pio run`
- Host tests: `pio test -e native`
- Flash: `pio run -t upload` (ask first)
- The panel shows the commit of the build. Commit first, then build the file to install, or it is marked as modified.
- Calls without a provider: `python3 tools/sip_test_server.py` registers the device and calls it from any number
- `pio` may be missing from PATH: use `~/.platformio/penv/bin/pio`

## Modules

| Module | Responsibility |
|---|---|
| `lib/sip_core` | SIP parser and client: registration, incoming calls, caller number, ending calls |
| `calls` | Connects SIP with `access` and `output`; UDP socket, call log (last 20, in LittleFS), any-caller mode |
| `access` | Number normalization, allowed list, expiry, decision |
| `output` | GPIO pulse and lockout |
| `config` | Runtime settings in LittleFS, serial console |
| `storage` | Allowed numbers as JSON in LittleFS |
| `lib/devices` | List of devices that stay signed in to the panel |
| `web` | Admin panel, API, pairing portal, firmware upload |
| `net` | Wi-Fi, pairing, mDNS, NTP |
| `button` | FLASH button (5 s pairing, 15 s admin password reset) and status LED |

`access`, `sip_core` and `devices` stay free of Arduino dependencies and have host tests.

## Rules that must hold

- A reboot or power loss never triggers the output.
- One call triggers at most one pulse. Retransmitted INVITEs share a `Call-ID`.
- A caller who hangs up before the minimum ring time (default 3 s) triggers nothing.
- Accept SIP requests only from the registered server's address. Anything else on the LAN could forge a call.
- Pulse length (`pulse_ms`, default 800, 200-3000) and output pin (`output_pin`) are runtime settings, editable in the panel and validated on the device. The pin must be on the allowed list; changing it takes effect after a reboot and never causes a pulse.
- Unknown and hidden numbers never trigger the output, except visible numbers in the time-limited any-caller mode.
- After a pulse the output is locked for `lockout_ms` (default 5000, 2000-30000). Calls arriving in that time are rejected at once, without ringing. This stops the repeated calls some providers make, so keep it above 4 s.
- A lost Wi-Fi network means retrying forever, never entering pairing mode.
- Never log, display or export passwords. Never commit real phone numbers; use `+48600100200` style examples.
- No compile-time credentials: no secrets header, `.env` or build flags. All settings go through `config` at runtime. Until the panel exists they are set over the serial console (`help`), and only the user types them.
- Settings that must differ between setups are added to `kFields` in `src/config.cpp`, not hard-coded.

## Stages

All stages are implemented. Confirmed on hardware:

- Boot, serial console, Wi-Fi pairing portal, admin panel, firmware update from the panel.
- Reboot and power loss cause no pulse.
- Calls from `tools/sip_test_server.py`: trigger, early hang-up, hidden and unknown numbers.
- Calls from a mobile phone through a real VoIP provider, including opening the gate.
- The lockout rejecting the provider's second call after `480`, call history kept after a restart, switching the panel language.

Known provider behavior: after `603` or `480` it calls again over another route, with a new `Call-ID`, about 3.5 s after the rejection. The lockout ignores that second call. `486` is not repeated.

Not confirmed yet:

1. Reliable operation of the remote at its final location. Short pulses did not always move the gate from the first location.
2. Router restart, long run, calls after many idle hours.

Do not claim something works on hardware unless the user has confirmed it.
