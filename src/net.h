#pragma once
#include <Arduino.h>

// Wi-Fi, pairing access point, mDNS and clock.
namespace net {

constexpr char kHostname[] = "ringo";
constexpr char kSetupSsid[] = "Ringo-Setup";

void begin();
void loop();
bool online();

// Opens the Ringo-Setup network for a few minutes. Only a long button press or a
// missing Wi-Fi name starts it, never a lost network.
void startPairing();
bool pairing();
// Saves the network and leaves pairing shortly after, so the reply can be sent.
bool savePairing(const String& ssid, const String& password);

// Seconds since 1970, 0 while the clock is not set.
uint32_t now();
// Local date as YYYY-MM-DD, empty while the clock is not set.
String today();

}  // namespace net
