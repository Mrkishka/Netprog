#include <iostream>
#include <unistd.h>
#include <arpa/inet.h>
#include <cstring>

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cout << "Usage: ./client <IP> <PORT> <N>\n";
        return 1;
    }

    const char* ip = argv[1];
    int port = atoi(argv[2]);
    int N = atoi(argv[3]);

    int sock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(port);
    inet_pton(AF_INET, ip, &server.sin_addr);

    connect(sock, (sockaddr*)&server, sizeof(server));

    while (true) {
        int net_num = htonl(N);

        send(sock, &net_num, sizeof(net_num), 0);

        int response;
        int bytes = recv(sock, &response, sizeof(response), 0);
        if (bytes <= 0) break;

        response = ntohl(response);

        std::cout << "Server response: " << response << std::endl;

        sleep(N);
    }

    close(sock);
    return 0;
}