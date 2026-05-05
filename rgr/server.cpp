#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <algorithm>
#include <random>

#define PORT 54000

struct Player {
    int socket;
    int score = 0;
    bool finished = false;
};

std::vector<Player> players;
int current_player = 0;

std::vector<int> deck;

void init_deck() {
    deck.clear();

    for (int i = 1; i <= 13; i++) {
        for (int j = 0; j < 4; j++) {
            int value = i;
            if (value > 10) value = 10; // J,Q,K
            deck.push_back(value);
        }
    }

    std::shuffle(deck.begin(), deck.end(), std::mt19937(std::random_device()()));
}

int draw_card() {
    if (deck.empty()) init_deck();
    int c = deck.back();
    deck.pop_back();
    return c;
}

void send_msg(int sock, const std::string& msg) {
    send(sock, msg.c_str(), msg.size(), 0);
}

void next_turn() {
    int count = players.size();
    for (int i = 1; i <= count; i++) {
        int idx = (current_player + i) % count;
        if (!players[idx].finished) {
            current_player = idx;
            send_msg(players[idx].socket, "YOUR TURN\n");
            return;
        }
    }

    int best = 0;
    for (auto& p : players) {
        if (p.score <= 21)
            best = std::max(best, p.score);
    }

    for (auto& p : players) {
        if (p.score > 21) send_msg(p.socket, "LOSE\n");
        else if (p.score == best) send_msg(p.socket, "WIN\n");
        else send_msg(p.socket, "LOSE\n");
    }

    for (auto& p : players) {
        p.score = 0;
        p.finished = false;
    }

    init_deck();
    current_player = 0;

    if (!players.empty())
        send_msg(players[0].socket, "NEW GAME. YOUR TURN\n");
}

int main() {
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(server_socket, (sockaddr*)&server, sizeof(server));
    listen(server_socket, 5);

    fd_set master;
    FD_ZERO(&master);
    FD_SET(server_socket, &master);

    init_deck();

    std::cout << "Server started...\n";

    while (true) {
        fd_set readfds = master;

        select(FD_SETSIZE, &readfds, nullptr, nullptr, nullptr);

        for (int i = 0; i < FD_SETSIZE; i++) {
            if (FD_ISSET(i, &readfds)) {

                if (i == server_socket) {
                    int client = accept(server_socket, nullptr, nullptr);
                    FD_SET(client, &master);

                    players.push_back({client});

                    send_msg(client, "WELCOME TO 21\n");
                    send_msg(client, "SUPPORTED COMMANDS: HIT, STAND\n");

                    if (players.size() == 1) {
                        send_msg(client, "YOUR TURN\n");
                    } else {
                        send_msg(client, "WAIT...\n");
                    }

                    std::cout << "New player connected\n";
                }

                else {
                    char buf[1024]{};
                    int bytes = recv(i, buf, sizeof(buf), 0);

                    if (bytes <= 0) {
                        close(i);
                        FD_CLR(i, &master);

                        players.erase(
                            std::remove_if(players.begin(), players.end(),
                                [i](const Player& p) { return p.socket == i; }),
                            players.end()
                        );

                        std::cout << "Player disconnected\n";
                    } else {
                        std::string cmd(buf, bytes);

                        auto it = std::find_if(players.begin(), players.end(),
                            [i](const Player& p) { return p.socket == i; });

                        if (it == players.end()) continue;

                        int idx = it - players.begin();

                        if (idx != current_player) {
                            send_msg(i, "NOT YOUR TURN\n");
                            continue;
                        }

                        if (cmd.find("HIT") != std::string::npos) {
                            int card = draw_card();
                            it->score += card;

                            send_msg(i, "CARD: " + std::to_string(card) +
                                             " TOTAL: " + std::to_string(it->score) + "\n");

                            if (it->score > 21) {
                                send_msg(i, "BUST\n");
                                it->finished = true;
                        }
                        send_msg(i, "WAIT YOUR TURN\n");
                        next_turn();
                        }
                        else if (cmd.find("STAND") != std::string::npos) {
                            it->finished = true;
                            next_turn();
                        }
                    }
                }
            }
        }
    }
}