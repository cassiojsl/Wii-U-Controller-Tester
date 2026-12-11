#pragma once
#include <cstdio>
#include <string>

// printf-style formatting into a std::string.
template <typename... Args>
std::string fmt(const char* format, Args... args) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), format, args...);
    return buf;
}
