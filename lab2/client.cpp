#include <iostream>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <arpa/inet.h>

constexpr int BUFFER_SIZE = 1024;

int main(int argc, char* argv[]) {

    if (argc != 3) {
        std::cout << "Usage: " << argv[0]
                  << " <server_ip> <port>" << std::endl;
        return 1;
    }

    int sock;
    sockaddr_in server_addr{};
    char buffer[BUFFER_SIZE];
    int N;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(std::atoi(argv[2]));

    if (inet_pton(AF_INET, argv[1], &server_addr.sin_addr) <= 0) {
        perror("inet_pton");
        return 1;
    }

    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        return 1;
    }

    std::cout << "Enter N: ";
    std::cin >> N;

    while (true) {
        std::snprintf(buffer, BUFFER_SIZE, "%d", N);
        send(sock, buffer, std::strlen(buffer), 0);
        sleep(N);
    }

    close(sock);
    return 0;
}