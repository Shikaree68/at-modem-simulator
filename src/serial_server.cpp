#include "serial_server.hpp"
#include "command_matcher.hpp"
#include <cerrno>
#include <cstring>
#include <ostream>
#include <string>
#include <sys/types.h>
#include <utility>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <iostream>

SerialServer::SerialServer(std::string device, CommandMatcher matcher) :
device_(std::move(device)),
matcher_(std::move(matcher)) {

}
SerialServer::~SerialServer() {
    Stop();
}
void SerialServer::Start() {
    if (!ConfigurePort()) {
        std::cerr << "[ERROR] Failed to open/configure device: " << device_ << std::endl;
        return;
    }
    running_ = true;
    std::string buffer;
    char read_buf[256];
    
    std::clog << "[INFO] Modem simulator started on " << device_ << std::endl;

    while (running_) {
        auto num_bytes { read(fd_, &read_buf, sizeof(read_buf
         ) - 1) };
        if (num_bytes > 0) {
            read_buf[num_bytes] = '\0';
            std::string incoming(read_buf, num_bytes);
            ProcessIncomingData(incoming, buffer);
        }
        else if (num_bytes == 0) {
            std::cerr << "[INFO] Device " << device_ << " was disconnected (EOF)." << std::endl;
            Stop();
        }
        else {
            if (errno == EINTR) {
                continue;
            }
            std::cerr << "[ERROR] Read error on " << device_ << ": " << strerror(errno) << std::endl;
            Stop();
        }
    }
}
void SerialServer::Stop() {
    running_ = false;
    if (fd_ != -1) {
        close(fd_);
        fd_ = -1;
    }
}
bool SerialServer::ConfigurePort() {
    fd_ = open(device_.c_str(), O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd_ == -1) {
        return false;
    }
    fcntl(fd_, F_SETFL, 0);

    struct termios options;
    tcgetattr(fd_, &options);
    cfsetispeed(&options, B115200);
    cfsetospeed(&options, B115200);

    options.c_cflag |= (CLOCAL | CREAD);
    options.c_cflag &= ~PARENB;
    options.c_cflag &= ~CSTOPB;
    options.c_cflag &= ~CSIZE;
    options.c_cflag |= CS8;

    options.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    options.c_oflag &= ~OPOST;

    options.c_cc[VMIN] = 1;
    options.c_cc[VTIME] = 0;

    tcsetattr(fd_, TCSANOW, &options);
    return true;
}
void SerialServer::ProcessIncomingData(const std::string& data, std::string& buffer) {
    for (char c : data) {
        if (echo_enabled_) {
            write(fd_, &c, 1);
        }

        if (c == '\r' || c == '\n') {
            if (!buffer.empty()) {
                std::string response { matcher_.Match(buffer) };

                if (buffer == "ATE0") {
                    echo_enabled_ = false;
                }
                if (buffer == "ATE1") {
                    echo_enabled_ = true;
                }

                std::string full_response { "\r\n" + response + "\r\n" };
                write(fd_, full_response.data(), full_response.size());
                buffer.clear();
            }
        }
        else {
            buffer += c;
        }
    }
}