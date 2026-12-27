#pragma once

// The only code that touches the output pin.
namespace output {

enum class Result { Triggered, Locked, Disabled };

// Applies the configured pin. Stays disabled when the stored settings are invalid.
void begin();
bool enabled();
// Starts one pulse, unless one is running or the lockout has not passed.
Result trigger();
const char* name(Result result);

}  // namespace output
