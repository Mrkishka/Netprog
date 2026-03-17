#include <iostream>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <signal.h>

constexpr int BACKLOG = 10;
constexpr int BUFFER_SIZE = 1024;

void sigchld_handler(int) {
    while (waitpid(-1, nullptr, WNOHANG) > 0);
}

int main() {
    int server_fd, client_fd;
    sockaddr_in server_addr{}, client_addr{};
    socklen_t addr_len = sizeof(sockaddr_in);
    char buffer[BUFFER_SIZE];

    signal(SIGCHLD, sigchld_handler);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(0); // авто-порт

    if (bind(server_fd, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        return EXIT_FAILURE;
    }

    if (getsockname(server_fd, (sockaddr*)&server_addr, &addr_len) < 0) {
        perror("getsockname");
        return EXIT_FAILURE;
    }

    std::cout << "Server started on port: "
              << ntohs(server_addr.sin_port) << std::endl;

    if (listen(server_fd, BACKLOG) < 0) {
        perror("listen");
        return EXIT_FAILURE;
    }

    while (true) {
        client_fd = accept(server_fd, (sockaddr*)&client_addr, &addr_len);
        if (client_fd < 0) {
            perror("accept");
            continue;
        }

        pid_t pid = fork();

        if (pid == 0) { // дочерний процесс
            close(server_fd);

            while (true) {
                int bytes = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
                if (bytes <= 0)
                    break;

                buffer[bytes] = '\0';
                std::cout << "Received (PID "
                          << getpid() << "): "
                          << buffer << std::endl;
            }

            close(client_fd);
            exit(0);
        }
        else if (pid > 0) { // родитель
            close(client_fd);
        }
        else {
            perror("fork");
        }
    }

    close(server_fd);
    return 0;
}