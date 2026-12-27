#pragma once
#include <string>

// MD5 as lowercase hex. Only for SIP digest authentication, which requires it.
std::string md5Hex(const std::string& input);
