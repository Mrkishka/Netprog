#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <algorithm>
#include <random>

#define PORT 54000

// =====================================================
// ENUM
// =====================================================

enum GameType {
    NONE,
    BLACKJACK,
    DURAK
};

// =====================================================
// CARD
// =====================================================

struct Card {
    int rank;
    int suit;
};

std::string suit_name(int suit) {

    if (suit == 0) return "HEARTS";
    if (suit == 1) return "DIAMONDS";
    if (suit == 2) return "CLUBS";

    return "SPADES";
}

std::string card_to_string(const Card& c) {

    std::string r;

    if (c.rank <= 10)
        r = std::to_string(c.rank);
    else if (c.rank == 11)
        r = "J";
    else if (c.rank == 12)
        r = "Q";
    else if (c.rank == 13)
        r = "K";
    else
        r = "A";

    std::string s;

    if (c.suit == 0) s = "H";
    else if (c.suit == 1) s = "D";
    else if (c.suit == 2) s = "C";
    else s = "S";

    return r + s;
}

// =====================================================
// PLAYER
// =====================================================

struct Player {

    int socket;

    GameType game = NONE;

    int room_id = -1;

    std::vector<Card> hand;
};

std::vector<Player> players;

// =====================================================
// ROOM
// =====================================================

struct DurakRoom {

    std::vector<int> players;

    int attacker = 0;
    int defender = 1;

    std::vector<Card> deck;

    int trump_suit;

    std::vector<Card> attack_cards;
    std::vector<Card> defend_cards;

    std::vector<int> used_ranks;

    bool attack_finished = false;
};

std::vector<DurakRoom> rooms;

// =====================================================
// BLACKJACK
// =====================================================

struct BlackjackRoom {

    std::vector<int> players;

    std::vector<int> deck;

    int current_player = 0;
};

std::vector<BlackjackRoom> blackjack_rooms;

// =====================================================
// UTILS
// =====================================================

void send_msg(int sock,
              const std::string& msg) {

    send(sock,
         msg.c_str(),
         msg.size(),
         0);
}

Player* get_player(int sock) {

    for (auto& p : players) {

        if (p.socket == sock)
            return &p;
    }

    return nullptr;
}

// =====================================================
// DECK
// =====================================================

void init_deck(std::vector<Card>& deck) {

    deck.clear();

    for (int suit = 0;
         suit < 4;
         suit++) {

        for (int rank = 6;
             rank <= 14;
             rank++) {

            deck.push_back({rank, suit});
        }
    }

    std::shuffle(deck.begin(),
                 deck.end(),
                 std::mt19937(
                     std::random_device()()
                 ));
}

Card draw_card(std::vector<Card>& deck) {

    Card c = deck.back();

    deck.pop_back();

    return c;
}

// =====================================================
// RULES
// =====================================================

bool beats(Card attack,
           Card defend,
           int trump) {

    if (attack.suit == defend.suit &&
        defend.rank > attack.rank)
        return true;

    if (defend.suit == trump &&
        attack.suit != trump)
        return true;

    return false;
}

// =====================================================
// TABLE
// =====================================================

void send_table(DurakRoom& room) {

    std::string msg = "\nTABLE:\n";

    for (int i = 0;
         i < room.attack_cards.size();
         i++) {

        msg += card_to_string(
            room.attack_cards[i]
        );

        msg += " -> ";

        if (i < room.defend_cards.size())
            msg += card_to_string(
                room.defend_cards[i]
            );
        else
            msg += "?";

        msg += "\n";
    }

    msg += "\n";

    for (int sock : room.players) {

        send_msg(sock,
                 msg);
    }
}

// =====================================================
// HAND
// =====================================================

void send_hand(Player& p,
               DurakRoom& room) {

    std::string msg = "\nHAND:\n";

    for (int i = 0;
         i < p.hand.size();
         i++) {

        msg += std::to_string(i);
        msg += ": ";
        msg += card_to_string(p.hand[i]);
        msg += "\n";
    }

    msg += "\nTRUMP: ";
    msg += suit_name(room.trump_suit);
    msg += "\n";

    msg += "DECK LEFT: ";
    msg += std::to_string(room.deck.size());
    msg += "\n";

    msg += "\nCOMMANDS:\n";
    msg += "ATTACK index\n";
    msg += "DEFEND index\n";
    msg += "TAKE\n";
    msg += "PASS\n";

    send_msg(p.socket,
             msg);
}

void refill_cards(Player& p,
                  DurakRoom& room) {

    while (p.hand.size() < 6 &&
           !room.deck.empty()) {

        p.hand.push_back(
            draw_card(room.deck)
        );
    }
}

// =====================================================
// TURN
// =====================================================

void next_turn(DurakRoom& room) {

    Player* attacker =
        get_player(
            room.players[room.attacker]
        );

    Player* defender =
        get_player(
            room.players[room.defender]
        );

    // attacker first

    refill_cards(*attacker,
                 room);

    refill_cards(*defender,
                 room);

    send_hand(*attacker,
              room);

    send_hand(*defender,
              room);

    room.attack_cards.clear();
    room.defend_cards.clear();
    room.used_ranks.clear();

    room.attack_finished = false;

    std::swap(room.attacker,
              room.defender);

    send_msg(room.players[room.attacker],
             "\nYOUR TURN ATTACK\n");

    send_msg(room.players[room.defender],
             "\nYOUR TURN DEFEND\n");
}

// =====================================================
// START GAME
// =====================================================

void start_game(DurakRoom& room) {

    for (int sock : room.players) {

        Player* p =
            get_player(sock);

        p->hand.clear();

        for (int i = 0;
             i < 6;
             i++) {

            p->hand.push_back(
                draw_card(room.deck)
            );
        }

        send_hand(*p,
                  room);
    }

    send_msg(room.players[room.attacker],
             "\nYOUR TURN ATTACK\n");

    send_msg(room.players[room.defender],
             "\nYOUR TURN DEFEND\n");
}

// =====================================================
// JOIN
// =====================================================

void join_room(Player& player) {

    for (int i = 0;
         i < rooms.size();
         i++) {

        if (rooms[i].players.size() == 1) {

            rooms[i].players.push_back(
                player.socket
            );

            player.room_id = i;

            send_msg(player.socket,
                     "\nSTARTING GAME\n");

            start_game(rooms[i]);

            return;
        }
    }

    DurakRoom room;

    room.players.push_back(
        player.socket
    );

    init_deck(room.deck);

    room.trump_suit =
        room.deck.front().suit;

    rooms.push_back(room);

    player.room_id =
        rooms.size() - 1;

    send_msg(player.socket,
             "\nWAITING SECOND PLAYER\n");
}

// =====================================================
// BLACKJACK
// =====================================================

void init_blackjack_deck(std::vector<int>& deck) {

    deck.clear();

    for (int i = 1; i <= 13; i++) {

        for (int j = 0; j < 4; j++) {

            int value = i;

            if (value > 10)
                value = 10;

            deck.push_back(value);
        }
    }

    std::shuffle(deck.begin(),
                 deck.end(),
                 std::mt19937(
                     std::random_device()()
                 ));
}

int draw_blackjack_card(
    std::vector<int>& deck) {

    int c = deck.back();

    deck.pop_back();

    return c;
}

void join_blackjack(Player& player) {

    for (int i = 0;
         i < blackjack_rooms.size();
         i++) {

        if (blackjack_rooms[i]
            .players.size() < 2) {

            blackjack_rooms[i]
                .players.push_back(
                    player.socket
                );

            player.room_id = i;

            send_msg(player.socket,
                     "\nBLACKJACK STARTED\n");

            return;
        }
    }

    BlackjackRoom room;

    room.players.push_back(
        player.socket
    );

    init_blackjack_deck(room.deck);

    blackjack_rooms.push_back(room);

    player.room_id =
        blackjack_rooms.size() - 1;

    send_msg(player.socket,
             "\nWAITING SECOND PLAYER\n");
}

// =====================================================
// MAIN
// =====================================================

int main() {

    int server_socket =
        socket(AF_INET,
               SOCK_STREAM,
               0);

    sockaddr_in server{};

    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr =
        INADDR_ANY;

    bind(server_socket,
         (sockaddr*)&server,
         sizeof(server));

    listen(server_socket,
           5);

    fd_set master;

    FD_ZERO(&master);

    FD_SET(server_socket,
           &master);

    std::cout
        << "SERVER STARTED\n";

    while (true) {

        fd_set readfds = master;

        select(FD_SETSIZE,
               &readfds,
               nullptr,
               nullptr,
               nullptr);

        for (int i = 0;
             i < FD_SETSIZE;
             i++) {

            if (!FD_ISSET(i,
                          &readfds))
                continue;

            // =========================================
            // NEW CLIENT
            // =========================================

            if (i == server_socket) {

                int client =
                    accept(server_socket,
                           nullptr,
                           nullptr);

                FD_SET(client,
                       &master);

                players.push_back(
                    {client}
                );

                send_msg(client,

                    "\nSELECT GAME:\n"
                    "1 - BLACKJACK\n"
                    "2 - DURAK\n\n"

                    "BLACKJACK COMMANDS:\n"
                    "HIT\n"
                    "STAND\n\n"

                    "DURAK COMMANDS:\n"
                    "ATTACK index\n"
                    "DEFEND index\n"
                    "TAKE\n"
                    "PASS\n"
                );

                continue;
            }

            // =========================================
            // CLIENT MESSAGE
            // =========================================

            char buf[1024]{};

            int bytes =
                recv(i,
                     buf,
                     sizeof(buf),
                     0);

            if (bytes <= 0) {

                close(i);

                FD_CLR(i,
                       &master);

                players.erase(

                    std::remove_if(

                        players.begin(),
                        players.end(),

                        [i](const Player& p) {

                            return
                                p.socket == i;
                        }
                    ),

                    players.end()
                );

                continue;
            }

            std::string cmd(buf,
                            bytes);

            cmd.erase(
                std::remove(cmd.begin(),
                            cmd.end(),
                            '\n'),
                cmd.end()
            );

            Player* player =
                get_player(i);

            if (!player)
                continue;

            // =========================================
            // SELECT GAME
            // =========================================

            if (player->game == NONE) {

                if (cmd == "1") {
                
                    player->game =
                        BLACKJACK;
                
                    join_blackjack(*player);
                }

                else if (cmd == "2") {
                
                    player->game =
                        DURAK;
                
                    join_room(*player);
                }
                continue;
            }
            // =========================================
            // BLACKJACK
            // =========================================
                    
            if (player->game ==
                BLACKJACK) {
                
                BlackjackRoom& room =
                    blackjack_rooms[
                        player->room_id
                    ];
                
                if (cmd == "HIT") {
                
                    int c =
                        draw_blackjack_card(
                            room.deck
                        );
                    
                    send_msg(i,
                    
                             "\nYOU DRAW: "
                             + std::to_string(c)
                             + "\n");
                }
            
                else if (cmd == "STAND") {
                
                    send_msg(i,
                             "\nYOU STAND\n");
                }
            
                continue;
            }
            // =========================================
            // ROOM
            // =========================================

            DurakRoom& room =
                rooms[
                    player->room_id
                ];

            int attacker_sock =
                room.players[
                    room.attacker
                ];

            int defender_sock =
                room.players[
                    room.defender
                ];

            // =========================================
            // ATTACK
            // =========================================

            if (i == attacker_sock &&
                cmd.rfind("ATTACK", 0) == 0) {

                int index =
                    std::stoi(
                        cmd.substr(7)
                    );

                if (index < 0 ||
                    index >= player->hand.size()) {

                    send_msg(i,
                             "BAD INDEX\n");

                    continue;
                }

                Card c =
                    player->hand[index];

                // first attack or throw

                if (!room.attack_cards.empty()) {

                    bool ok = false;

                    for (int r :
                         room.used_ranks) {

                        if (r == c.rank)
                            ok = true;
                    }

                    if (!ok) {

                        send_msg(i,
                                 "BAD THROW CARD\n");

                        continue;
                    }
                }

                Player* defender_player =
                    get_player(defender_sock);

                if (room.attack_cards.size() >=
                    defender_player->hand.size() +
                    room.defend_cards.size()) {

                    send_msg(i,
                             "DEFENDER HAS NO MORE CARDS\n");

                    continue;
                }

                room.attack_cards
                    .push_back(c);

                room.used_ranks
                    .push_back(c.rank);

                player->hand.erase(
                    player->hand.begin()
                    + index
                );

                room.attack_finished =
                    false;

                send_msg(attacker_sock,
                         "\nATTACK SUCCESS\n");

                send_msg(defender_sock,

                         "\nNEW ATTACK CARD: "
                         + card_to_string(c)
                         + "\n"
                );

                send_hand(*player,
                          room);

                send_table(room);
            }

            // =========================================
            // DEFEND
            // =========================================

            else if (i == defender_sock &&
                     cmd.rfind("DEFEND", 0)
                     == 0) {

                int index =
                    std::stoi(
                        cmd.substr(7)
                    );

                if (index < 0 ||
                    index >= player->hand.size()) {

                    send_msg(i,
                             "BAD INDEX\n");

                    continue;
                }

                if (room.defend_cards.size()
                    >=
                    room.attack_cards.size()) {

                    send_msg(i,
                             "NOTHING TO DEFEND\n");

                    continue;
                }

                Card defend =
                    player->hand[index];

                Card attack =
                    room.attack_cards[
                        room.defend_cards.size()
                    ];

                if (!beats(attack,
                           defend,
                           room.trump_suit)) {

                    send_msg(i,
                             "CARD DOES NOT BEAT\n");

                    continue;
                }

                room.defend_cards
                    .push_back(defend);

                room.used_ranks
                    .push_back(defend.rank);

                player->hand.erase(

                    player->hand.begin()
                    + index
                );

                send_msg(i,
                         "\nDEFEND SUCCESS\n");

                send_hand(*player,
                          room);

                send_table(room);

                if (room.defend_cards.size()
                    ==
                    room.attack_cards.size()) {

                    room.attack_finished =
                        true;

                    send_msg(attacker_sock,

                             "\nALL CARDS DEFENDED\n"
                             "YOU MAY THROW MORE\n"
                             "OR TYPE PASS\n");

                    send_msg(defender_sock,

                             "\nWAIT ATTACKER\n");
                }
            }

            // =========================================
            // TAKE
            // =========================================

            else if (i == defender_sock &&
                     cmd == "TAKE") {

                for (auto& c :
                     room.attack_cards) {

                    player->hand.push_back(c);
                }

                for (auto& c :
                     room.defend_cards) {

                    player->hand.push_back(c);
                }

                Player* attacker =
                    get_player(attacker_sock);

                Player* defender =
                    get_player(defender_sock);

                refill_cards(*attacker,
                             room);

                refill_cards(*defender,
                             room);

                send_hand(*attacker,
                          room);

                send_hand(*defender,
                          room);

                room.attack_cards.clear();
                room.defend_cards.clear();
                room.used_ranks.clear();

                room.attack_finished =
                    false;

                send_msg(attacker_sock,
                         "\nYOUR TURN ATTACK\n");

                send_msg(defender_sock,
                         "\nYOUR TURN DEFEND\n");
            }

            // =========================================
            // PASS
            // =========================================

            else if (i == attacker_sock &&
                     cmd == "PASS") {

                if (!room.attack_finished) {

                    send_msg(i,
                             "\nNOT ALL DEFENDED\n");

                    continue;
                }

                next_turn(room);
            }
        }
    }
}