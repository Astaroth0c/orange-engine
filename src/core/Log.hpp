#pragma once

#include <string>

namespace orange {

enum class LogLevel {
    Debug,
    Info,
    Warning,
    Error,
};

void log(LogLevel level, const std::string& message);

}
