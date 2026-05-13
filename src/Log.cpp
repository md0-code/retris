#include "Log.hpp"
#include <fstream>
#include <iostream>
#include <ctime>
#include <iomanip>

namespace retris {

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

Logger::Logger()
    : enabled_(false)
{}

Logger::~Logger() = default;

void Logger::setEnabled(bool enabled) {
    if (enabled_ == enabled) return;
    enabled_ = enabled;

    if (!enabled_) return;

    std::ofstream ofs("retris.log", std::ios::trunc);
    if (ofs.is_open()) {
        auto now = std::time(nullptr);
        auto tm = *std::localtime(&now);
        ofs << "[" << std::put_time(&tm, "%Y-%m-%d %H:%M:%S") << "] Retris log started\n";
    }
}

void Logger::log(const std::string& message) {
    if (!enabled_) return;

    std::ofstream ofs("retris.log", std::ios::app);
    if (ofs.is_open()) {
        auto now = std::time(nullptr);
        auto tm = *std::localtime(&now);
        ofs << "[" << std::put_time(&tm, "%Y-%m-%d %H:%M:%S") << "] [INFO] " << message << "\n";
    }
}

void Logger::logError(const std::string& message) {
    if (!enabled_) return;

    std::ofstream ofs("retris.log", std::ios::app);
    if (ofs.is_open()) {
        auto now = std::time(nullptr);
        auto tm = *std::localtime(&now);
        ofs << "[" << std::put_time(&tm, "%Y-%m-%d %H:%M:%S") << "] [ERROR] " << message << "\n";
    }
}

} // namespace retris
