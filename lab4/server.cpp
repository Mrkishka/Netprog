#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

#define MAX_CLIENTS 10

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    socklen_t addrlen = sizeof(address);

    int client_sockets[MAX_CLIENTS] = {0};

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = 0; // авто-порт

    bind(server_fd, (struct sockaddr*)&address, sizeof(address));

    getsockname(server_fd, (struct sockaddr*)&address, &addrlen);
    std::cout << "Server started on port: " << ntohs(address.sin_port) << std::endl;

    listen(server_fd, 5);

    fd_set readfds;

    while (true) {
        FD_ZERO(&readfds);

        FD_SET(server_fd, &readfds);
        int max_sd = server_fd;

        for (int i = 0; i < MAX_CLIENTS; i++) {
            int sd = client_sockets[i];
            if (sd > 0)
                FD_SET(sd, &readfds);
            if (sd > max_sd)
                max_sd = sd;
        }

        int activity = select(max_sd + 1, &readfds, NULL, NULL, NULL);

        if (FD_ISSET(server_fd, &readfds)) {
            new_socket = accept(server_fd, (struct sockaddr*)&address, &addrlen);
            std::cout << "New connection\n";

            for (int i = 0; i < MAX_CLIENTS; i++) {
                if (client_sockets[i] == 0) {
                    client_sockets[i] = new_socket;
                    break;
                }
            }
        }

        for (int i = 0; i < MAX_CLIENTS; i++) {
            int sd = client_sockets[i];

            if (FD_ISSET(sd, &readfds)) {
                int num;
                int valread = read(sd, &num, sizeof(num));

                if (valread == 0) {
                    close(sd);
                    client_sockets[i] = 0;
                    std::cout << "Client disconnected\n";
                } else {
                    num = ntohl(num);

                    std::cout << "Received: " << num << std::endl;

                    int result = num * 2;
                    int send_val = htonl(result);

                    send(sd, &send_val, sizeof(send_val), 0);
                }
            }
        }
    }

    return 0;
}