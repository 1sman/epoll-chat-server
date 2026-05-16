#include "TcpServer.h"

#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 3) {
        std::cerr << "Usage: " << argv[0] << " <port> [--mode=lt|--mode=et]\n";
        return 1;
    }
    bool et = false;
    if (argc == 3) {
        std::string mode = argv[2];
        if (mode == "--mode=et") et = true;
        else if (mode == "--mode=lt") et = false;
        else {
            std::cerr << "invalid mode: " << mode << "\n";
            return 1;
        }
    }
    try {
        TcpServer server(static_cast<uint16_t>(std::stoi(argv[1])), et);
        server.run();
    } catch (const std::exception& e) {
        std::cerr << "fatal: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
