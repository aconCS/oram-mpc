#include "CircuitORAM.h"
#include <cstdio>

int main(int argc, char** argv) {
    if (argc < 3) {
        printf("Usage: %s <party: 1=Alice, 2=Bob> <port>\n", argv[0]);
        return 1;
    }
    int party = atoi(argv[1]);
    int port  = atoi(argv[2]);
    NetIO* io = new NetIO(party == ALICE ? nullptr : "127.0.0.1", port); // setting network input output
    SH2PCSession session(io, party);

    int N = 16; int Z = 2;
    auto oram = CircuitORAM::createCircORAM(session, N, Z);
    auto& ctx = oram.getCtx();

    // Alice writes 42 to address 5
    auto addr = UnsignedInteger::constant(ctx, 5);
    auto val  = session.input<UnsignedInteger>(ALICE, 42);
    oram.write(addr, val);
    printf("[Party %d] Wrote to address 5\n", party);

    // Both read address 5, reveal to both
    auto out = oram.read(UnsignedInteger::constant(ctx, 5));
    auto revealed = session.reveal(out, PUBLIC);
    if (revealed.has_value())
        printf("[Party %d] Read back: %llu\n", party, (unsigned long long)revealed.value());

    // Bob writes 99 to address 10
    auto addr2 = UnsignedInteger::constant(ctx, 10);
    auto val2  = session.input<UnsignedInteger>(BOB, 99);
    oram.write(addr2, val2);
    printf("[Party %d] Wrote to address 10\n", party);

    // Both read address 10, reveal to both
    auto out2 = oram.read(UnsignedInteger::constant(ctx, 10));
    auto revealed2 = session.reveal(out2, PUBLIC);
    if (revealed2.has_value())
        printf("[Party %d] Read back: %llu\n", party, (unsigned long long)revealed2.value());

    delete io;
    return 0;
}