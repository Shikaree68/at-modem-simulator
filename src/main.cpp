#include "serial_server.hpp"
#include "command_matcher.hpp"
#include "config_loader.hpp"

#include <csignal>
#include <cstdlib>
#include <memory>
#include <iostream>
#include <ostream>
#include <string>
#include <fstream>

std::unique_ptr<SerialServer> server { nullptr };

void SignalHandler(int signum) {
    std::cout << "\n[INFO] Signal resived (" << signum << "). Server stops..." << std::endl;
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

    server->Start();

    std::clog << "[INFO] Server stopped. Exit" << std::endl;
    return  EXIT_SUCCESS;
}