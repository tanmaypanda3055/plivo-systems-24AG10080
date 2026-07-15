#include <iostream>
#include <cstring>
#include <vector>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

constexpr int CACHE_LIMIT = 200000;
std::vector<uint8_t> played_frames(CACHE_LIMIT, 0);

void forward_to_harness(int player_tx_sock, struct sockaddr_in* target_player, uint32_t seq, const uint8_t* payload) {
    if (seq >= CACHE_LIMIT) return;
    if (played_frames[seq]) return; // Avoid duplicate playouts

    std::vector<uint8_t> tx_buffer(164);
    uint32_t net_seq = htonl(seq);
    std::memcpy(tx_buffer.data(), &net_seq, 4);
    std::memcpy(tx_buffer.data() + 4, payload, 160);

    sendto(player_tx_sock, tx_buffer.data(), 164, 0,
           reinterpret_cast<struct sockaddr*>(target_player), sizeof(*target_player));
    played_frames[seq] = 1;
}

int main() {
    // Setup UDP socket to receive packets from the hostile relay
    int relay_rx_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (relay_rx_sock < 0) {
        std::perror("socket 47002 failed");
        return 1;
    }

    struct sockaddr_in rx_addr{};
    rx_addr.sin_family = AF_INET;
    rx_addr.sin_port = htons(47002);
    rx_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(relay_rx_sock, reinterpret_cast<struct sockaddr*>(&rx_addr), sizeof(rx_addr)) < 0) {
        std::perror("bind 47002 failed");
        close(relay_rx_sock);
        return 1;
    }

    // Setup UDP socket to forward played frames to the harness player
    int player_tx_sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (player_tx_sock < 0) {
        std::perror("socket 47020 failed");
        close(relay_rx_sock);
        return 1;
    }

    struct sockaddr_in target_player{};
    target_player.sin_family = AF_INET;
    target_player.sin_port = htons(47020);
    target_player.sin_addr.s_addr = inet_addr("127.0.0.1");

    std::vector<uint8_t> rx_buffer(2048);

    while (true) {
        ssize_t bytes_received = recvfrom(relay_rx_sock, rx_buffer.data(), rx_buffer.size(), 0, nullptr, nullptr);
        if (bytes_received <= 0) continue;
        if (bytes_received < 164) continue;

        uint32_t pkt_sequence;
        std::memcpy(&pkt_sequence, rx_buffer.data(), 4);
        pkt_sequence = ntohl(pkt_sequence);

        if (pkt_sequence >= CACHE_LIMIT) continue;

        // Forward current frame
        forward_to_harness(player_tx_sock, &target_player, pkt_sequence, rx_buffer.data() + 4);

        // Recover and forward previous frame if FEC payload is present
        if (bytes_received >= 324 && pkt_sequence > 0) {
            uint32_t previous_sequence = pkt_sequence - 1;
            forward_to_harness(player_tx_sock, &target_player, previous_sequence, rx_buffer.data() + 164);
        }
    }

    close(relay_rx_sock);
    close(player_tx_sock);
    return 0;
}
