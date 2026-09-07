#pragma once

#include "command_matcher.hpp"

#include <atomic>
#include <string>

class SerialServer {
public:
    SerialServer(std::string device, CommandMatcher matcher);
    ~SerialServer();
    void Start();
    void Stop();

private:
    std::string device_;
    CommandMatcher matcher_;
    int fd_ { -1 };
    std::atomic<bool> running_ { false };
    bool echo_enabled_ { true };

private:

    bool ConfigurePort();
    void ProcessIncomingData(const std::string& data, std::string& buffer);
};