#include <arpa/inet.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <sys/socket.h>
#include <unistd.h>

using namespace std;

static constexpr int kFrameBytes = 164;
static constexpr int kPayloadBytes = 160;
static constexpr int kMaxFrames = 100000;
static constexpr uint32_t kParityFlag = 0x80000000u;

static unsigned char data_buf[kMaxFrames][kPayloadBytes];
static bool have_data[kMaxFrames] = {false};
static bool emitted[kMaxFrames] = {false};
static unsigned char parity_buf[kMaxFrames / 2][kPayloadBytes];
static bool have_parity[kMaxFrames / 2] = {false};

static void emit_frame(int sock, const sockaddr_in &dst, uint32_t seq,
                       const unsigned char *payload) {
    if (seq >= kMaxFrames || emitted[seq]) {
        return;
    }
    unsigned char pkt[kFrameBytes];
    uint32_t net_seq = htonl(seq);
    memcpy(pkt, &net_seq, sizeof(net_seq));
    memcpy(pkt + 4, payload, kPayloadBytes);
    sendto(sock, pkt, sizeof(pkt), 0, (const sockaddr *)&dst, sizeof(dst));
    emitted[seq] = true;
}

static void try_recover_pair(int sock, const sockaddr_in &dst, uint32_t base) {
    uint32_t other = base ^ 1u;
    uint32_t block = base / 2u;
    if (block >= static_cast<uint32_t>(kMaxFrames / 2) || !have_parity[block]) {
        return;
    }

    if (have_data[base] && !have_data[other]) {
        unsigned char recovered[kPayloadBytes];
        for (int i = 0; i < kPayloadBytes; ++i) {
            recovered[i] = parity_buf[block][i] ^ data_buf[base][i];
        }
        memcpy(data_buf[other], recovered, kPayloadBytes);
        have_data[other] = true;
        emit_frame(sock, dst, other, data_buf[other]);
    } else if (have_data[other] && !have_data[base]) {
        unsigned char recovered[kPayloadBytes];
        for (int i = 0; i < kPayloadBytes; ++i) {
            recovered[i] = parity_buf[block][i] ^ data_buf[other][i];
        }
        memcpy(data_buf[base], recovered, kPayloadBytes);
        have_data[base] = true;
        emit_frame(sock, dst, base, data_buf[base]);
    }
}

int main() {
    int relay_sock = socket(AF_INET, SOCK_DGRAM, 0);
    fcntl(relay_sock, F_SETFL, O_NONBLOCK);
    sockaddr_in relay_addr = {0};
    relay_addr.sin_family = AF_INET;
    relay_addr.sin_port = htons(47002);
    relay_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    bind(relay_sock, (sockaddr *)&relay_addr, sizeof(relay_addr));

    int player_sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in player_addr = {0};
    player_addr.sin_family = AF_INET;
    player_addr.sin_port = htons(47020);
    player_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    unsigned char pkt[kFrameBytes];

    for (;;) {
        for (;;) {
            int n = recvfrom(relay_sock, pkt, sizeof(pkt), 0, nullptr, nullptr);
            if (n <= 0) {
                break;
            }
            if (n != kFrameBytes) {
                continue;
            }

            uint32_t tag_net = 0;
            memcpy(&tag_net, pkt, sizeof(tag_net));
            uint32_t tag = ntohl(tag_net);

            if (tag & kParityFlag) {
                uint32_t base = tag & ~kParityFlag;
                uint32_t block = base / 2u;
                if (base + 1u >= kMaxFrames || block >= static_cast<uint32_t>(kMaxFrames / 2)) {
                    continue;
                }
                if (!have_parity[block]) {
                    memcpy(parity_buf[block], pkt + 4, kPayloadBytes);
                    have_parity[block] = true;
                }
                try_recover_pair(player_sock, player_addr, base);
            } else if (tag < kMaxFrames) {
                if (!have_data[tag]) {
                    memcpy(data_buf[tag], pkt + 4, kPayloadBytes);
                    have_data[tag] = true;
                }
                emit_frame(player_sock, player_addr, tag, data_buf[tag]);
                if (tag > 0) {
                    try_recover_pair(player_sock, player_addr, tag & ~1u);
                }
            }
        }
        usleep(200);
    }

    return 0;
}