#pragma once

// FLASH button and status LED. Hold 5 s for Wi-Fi pairing, 15 s to reset the admin
// password. The LED shows each threshold; the action follows on release.
namespace button {

void begin();
void loop();

}  // namespace button
