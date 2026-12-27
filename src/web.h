#pragma once

// Admin panel and API, or only the pairing portal while net::pairing().
namespace web {

void begin();
void loop();
// Forgets the admin password and signs everyone out. Other settings stay.
void resetPassword();

}  // namespace web
