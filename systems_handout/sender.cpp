#include <arpa/inet.h>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <sys/socket.h>
#include <unistd.h>

using namespace std;

static constexpr int kFrameBytes = 164;
static constexpr int kPayloadBytes = 160;
static constexpr uint32_t kParityFlag = 0x80000000u;

static void send_packet(int sock, const sockaddr_in &dst, uint32_t tag,
                        const unsigned char *payload) {
    unsigned char pkt[kFrameBytes];
    uint32_t net_tag = htonl(tag);
    memcpy(pkt, &net_tag, sizeof(net_tag));
    memcpy(pkt + 4, payload, kPayloadBytes);
    sendto(sock, pkt, sizeof(pkt), 0, (const sockaddr *)&dst, sizeof(dst));
}

int main() {
    int source_sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in source_addr = {0};
    source_addr.sin_family = AF_INET;
    source_addr.sin_port = htons(47010);
    source_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    bind(source_sock, (sockaddr *)&source_addr, sizeof(source_addr));

    int relay_sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in relay_addr = {0};
    relay_addr.sin_family = AF_INET;
    relay_addr.sin_port = htons(47001);
    relay_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    unsigned char frame[2][kPayloadBytes];
    bool have_frame[2] = {false, false};
    unsigned char pkt[kFrameBytes];

    for (;;) {
        int n = recvfrom(source_sock, pkt, sizeof(pkt), 0, nullptr, nullptr);
        if (n != kFrameBytes) {
            continue;
        }

        uint32_t seq_net = 0;
        memcpy(&seq_net, pkt, sizeof(seq_net));
        uint32_t seq = ntohl(seq_net);
        if (seq >= 100000) {
            continue;
        }

        memcpy(frame[seq & 1], pkt + 4, kPayloadBytes);
        have_frame[seq & 1] = true;

        sendto(relay_sock, pkt, sizeof(pkt), 0, (sockaddr *)&relay_addr,
               sizeof(relay_addr));

        if ((seq & 1) == 1 && have_frame[0]) {
            unsigned char parity[kPayloadBytes];
            for (int i = 0; i < kPayloadBytes; ++i) {
                parity[i] = frame[0][i] ^ frame[1][i];
            }
            send_packet(relay_sock, relay_addr, (seq - 1) | kParityFlag,
                        parity);
        }
    }

    return 0;
}