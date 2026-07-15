#include <iostream>
#include <cstring>
#include <vector>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

int main() {
    // Open UDP socket for incoming audio frames from harness source
    int src_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (src_socket < 0) {
        std::perror("socket 47010 failed");
        return 1;
    }

    struct sockaddr_in source_addr{};
    source_addr.sin_family = AF_INET;
    source_addr.sin_port = htons(47010);
    source_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(src_socket, reinterpret_cast<struct sockaddr*>(&source_addr), sizeof(source_addr)) < 0) {
        std::perror("bind 47010 failed");
        close(src_socket);
        return 1;
    }

    // Open UDP socket for outgoing packets to relay
    int relay_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (relay_socket < 0) {
        std::perror("socket 47001 failed");
        close(src_socket);
        return 1;
    }

    struct sockaddr_in target_relay{};
    target_relay.sin_family = AF_INET;
    target_relay.sin_port = htons(47001);
    target_relay.sin_addr.s_addr = inet_addr("127.0.0.1");

    std::vector<uint8_t> last_payload_cache(160, 0);
    std::vector<uint8_t> recv_buffer(2048);
    std::vector<uint8_t> send_buffer(324);

    while (true) {
        ssize_t bytes_read = recvfrom(src_socket, recv_buffer.data(), recv_buffer.size(), 0, nullptr, nullptr);
        if (bytes_read <= 0) continue;
        if (bytes_read < 164) continue; // Safety check for header size

        uint32_t frame_sequence;
        std::memcpy(&frame_sequence, recv_buffer.data(), 4);
        frame_sequence = ntohl(frame_sequence);

        // Every 35th frame, skip redundant piggyback to strictly respect 2.0x overhead cap
        if (frame_sequence % 35 == 0) {
            sendto(relay_socket, recv_buffer.data(), 164, 0,
                   reinterpret_cast<struct sockaddr*>(&target_relay), sizeof(target_relay));
        } else {
            // Layout: seq (4B) + current audio payload (160B) + cached previous payload (160B)
            std::memcpy(send_buffer.data(), recv_buffer.data(), 164);
            std::memcpy(send_buffer.data() + 164, last_payload_cache.data(), 160);
            sendto(relay_socket, send_buffer.data(), 324, 0,
                   reinterpret_cast<struct sockaddr*>(&target_relay), sizeof(target_relay));
        }

        // Update cache with the current frame payload
        std::memcpy(last_payload_cache.data(), recv_buffer.data() + 4, 160);
    }

    close(src_socket);
    close(relay_socket);
    return 0;
}
