#include <iostream>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 54000

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    connect(sock, (sockaddr*)&server, sizeof(server));

    fd_set readfds;

    while (true) {
        FD_ZERO(&readfds);
        FD_SET(sock, &readfds);
        FD_SET(0, &readfds);

        select(sock + 1, &readfds, nullptr, nullptr, nullptr);

        if (FD_ISSET(sock, &readfds)) {
            char buf[1024]{};
            int bytes = recv(sock, buf, sizeof(buf), 0);

            if (bytes <= 0) {
                std::cout << "Disconnected\n";
                break;
            }

            std::cout << std::string(buf, bytes);
        }

        if (FD_ISSET(0, &readfds)) {
            std::string cmd;
            std::getline(std::cin, cmd);

            if (!cmd.empty()) {
                send(sock, cmd.c_str(), cmd.size(), 0);
            }
        }
    }

    close(sock);
}