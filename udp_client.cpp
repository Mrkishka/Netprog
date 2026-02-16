#include <iostream>
#include <cstring>
#include <string>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define BUFFER_SIZE 1024

int main(int argc, char* argv[]) {

    if (argc != 5) {
        std::cout << "Usage: "
                  << argv[0]
                  << " <server_ip> <server_port> <i> <count>\n";
        return 1;
    }

    std::string server_ip = argv[1];
    int server_port = std::stoi(argv[2]);
    int i = std::stoi(argv[3]);
    int count = std::stoi(argv[4]);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port);
    inet_pton(AF_INET, server_ip.c_str(), &server_addr.sin_addr);

    char buffer[BUFFER_SIZE];

    for (int j = 0; j < count; j++) {

        std::string message = std::to_string(i);

        sendto(sockfd,
               message.c_str(),
               message.size(),
               0,
               (sockaddr*)&server_addr,
               sizeof(server_addr));

        int recv_len = recvfrom(sockfd,
                                buffer,
                                BUFFER_SIZE - 1,
                                0,
                                nullptr,
                                nullptr);

        buffer[recv_len] = '\0';

        std::cout << "Server response: "
                  << buffer
                  << std::endl;

        sleep(i);
    }

    close(sockfd);
    return 0;
}
