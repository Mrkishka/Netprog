#include <iostream>
#include <unistd.h>
#include <arpa/inet.h>

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cout << "Usage: " << argv[0] << " <IP> <PORT> <N>\n";
        return 1;
    }

    const char* ip = argv[1];
    int port = atoi(argv[2]);
    int N = atoi(argv[3]);

    int sock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serv_addr{};
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);

    inet_pton(AF_INET, ip, &serv_addr.sin_addr);

    connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr));

    while (true) {
        int send_val = htonl(N);
        send(sock, &send_val, sizeof(send_val), 0);

        int recv_val;
        read(sock, &recv_val, sizeof(recv_val));

        recv_val = ntohl(recv_val);

        std::cout << "Server ответ: " << recv_val << std::endl;

        sleep(N);
    }

    return 0;
}