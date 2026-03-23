#include <iostream>
#include <pthread.h>
#include <unistd.h>
#include <cstring>
#include <arpa/inet.h>
#include <sys/socket.h>

pthread_mutex_t file_mutex = PTHREAD_MUTEX_INITIALIZER;

void* client_handler(void* arg) {
    int client_sock = *(int*)arg;
    delete (int*)arg;

    int number;

    while (true) {
        int bytes = recv(client_sock, &number, sizeof(number), 0);
        if (bytes <= 0) break;

        number = ntohl(number);
        // Логи
        pthread_mutex_lock(&file_mutex);

        FILE* f = fopen("log.txt", "a");
        if (f) {
            fprintf(f, "Received: %d\n", number);
            fclose(f);
        }

        pthread_mutex_unlock(&file_mutex);

        std::cout << "Client sent: " << number << std::endl;

        int result = number * 2;
        int net_result = htonl(result);

        send(client_sock, &net_result, sizeof(net_result), 0);
    }

    close(client_sock);
    return nullptr;
}

int main() {
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(0);

    bind(server_sock, (sockaddr*)&addr, sizeof(addr));

    // Узнать причал
    socklen_t len = sizeof(addr);
    getsockname(server_sock, (sockaddr*)&addr, &len);

    std::cout << "Server port: " << ntohs(addr.sin_port) << std::endl;

    listen(server_sock, 5);

    while (true) {
        int client_sock = accept(server_sock, nullptr, nullptr);

        int* pclient = new int(client_sock);

        pthread_t thread;
        pthread_create(&thread, nullptr, client_handler, pclient);
        pthread_detach(thread);
    }

    close(server_sock);
    return 0;
}