#include "serial_server.hpp"
#include "command_matcher.hpp"
#include "config_loader.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <memory>
#include <iostream>
#include <ostream>
#include <string>
#include <fstream>
#include <thread>

std::unique_ptr<SerialServer> server { nullptr };
std::atomic<bool> shutdown_requested { false };

void SignalHandler(int signum) {
    std::cout << "\n[INFO] Signal resived (" << signum << "). Server stops..." << std::endl;
    shutdown_requested = true;
    if (server) {
        server->Stop();
    }
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "\n[ERROR] Wrong parameters count.\n";
        std::cerr << "Using: " << argv[0] << " <tty_device> <config_file>\n";
        std::cerr << "Example: " << argv[0] << " /dev/pts/2 config.txt\n";
        return EXIT_FAILURE;
    }

    std::string tty_device = argv[1];
    std::string filepath = argv[2];

    struct sigaction action;
    action.sa_handler = SignalHandler;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;  
    sigaction(SIGINT, &action, nullptr);
    sigaction(SIGTERM, &action, nullptr);

    CommandMatcher matcher;
    std::ifstream config_file(filepath);
    if (!config_file.is_open()) {
        std::cerr << "[ERROR] Can't open config file " << filepath << std::endl; 
        return EXIT_FAILURE;
    }
    ConfigLoader::Load(config_file, matcher);

    std::clog << "[INFO] Configuration loaded " << filepath << std::endl;

    server = std::make_unique<SerialServer>(tty_device, std::move(matcher));
    std::clog << "[INFO] Startup modem sumulation on " << tty_device << std::endl;
    std::clog << "[INFO] To cancel press Ctrl+C" << std::endl;

    while (!shutdown_requested) {
        std::clog << "[INFO] Attempting to start modem simulator on " << tty_device << "..." << std::endl;
        server->Start();

        if (!shutdown_requested) {
            std::clog << "[WARNING] Device is lost. Waiting 5 seconds before reconnect..." << std::endl;
            std::this_thread::sleep_for(std::chrono::seconds(5));
        }
    }

    std::clog << "[INFO] Server stop requested. Exit." << std::endl;
    return  EXIT_SUCCESS;
}