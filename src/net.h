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

enum class Join { Idle, Connecting, Connected, WrongPassword, NotFound, Failed, StorageFailed };

// Tries a network while pairing. It is saved only once the connection works; pairing
// then ends by itself after a while, so the page can show the result.
void tryNetwork(const String& ssid, const String& password);
Join joinState();

// Seconds since 1970, 0 while the clock is not set.
uint32_t now();
// Local date as YYYY-MM-DD, empty while the clock is not set.
String today();

}  // namespace net
