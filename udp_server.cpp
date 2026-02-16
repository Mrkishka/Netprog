#include <iostream>
#include <cstring>
#include <string>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define BUFFER_SIZE 1024

int main() {

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return 1;
    }

    sockaddr_in server_addr{};
    sockaddr_in client_addr{};
    socklen_t client_len = sizeof(client_addr);

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(0);

    if (bind(sockfd, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        close(sockfd);
        return 1;
    }

    socklen_t len = sizeof(server_addr);
    if (getsockname(sockfd, (sockaddr*)&server_addr, &len) == -1) {
        perror("getsockname");
        close(sockfd);
        return 1;
    }

    std::cout << "Server started on port: "
              << ntohs(server_addr.sin_port)
              << std::endl;

    char buffer[BUFFER_SIZE];

    while (true) {

        int recv_len = recvfrom(
            sockfd,
            buffer,
            BUFFER_SIZE - 1,
            0,
            (sockaddr*)&client_addr,
            &client_len
        );

        if (recv_len < 0) {
            perror("recvfrom");
            continue;
        }

        buffer[recv_len] = '\0';

        std::cout << "Received from "
                  << inet_ntoa(client_addr.sin_addr)
                  << ":"
                  << ntohs(client_addr.sin_port)
                  << " -> "
                  << buffer
                  << std::endl;

        int number = std::stoi(buffer);
        int result = number * 2;

        std::string response = "Result: " + std::to_string(result);

        sendto(sockfd,
               response.c_str(),
               response.size(),
               0,
               (sockaddr*)&client_addr,
               client_len);
    }

    close(sockfd);
    return 0;
}
