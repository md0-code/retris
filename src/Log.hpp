#pragma once
#include <string>

namespace retris {

class Logger {
public:
    static Logger& instance();

    void setEnabled(bool enabled);
    bool isEnabled() const { return enabled_; }
    void log(const std::string& message);
    void logError(const std::string& message);

private:
    Logger();
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    bool enabled_;
};

inline void logInfo(const std::string& msg) { Logger::instance().log(msg); }
inline void logError(const std::string& msg) { Logger::instance().logError(msg); }

} // namespace retris
