#pragma once
#include "book.hpp"
#include <random>

namespace demo {
using namespace lob;
// Generate once, then feed identical decoded commands to each engine.
// Every block creates resting orders, cancels, amends and sweeps both sides.
inline std::vector<Command> tape(int blocks) {
    std::mt19937 rng(20261217);
    std::vector<Command> out;
    out.reserve(blocks*100);
    Id id = 0;
    for (int b = 0; b < blocks; ++b) {
        const int mid = 10000 + int(rng()%801) - 400;
        const Id start = id+1;
        for (int i=0; i<64; ++i) {
            const int d = 1 + int(rng()%10);
            out.push_back({Action::Limit, ++id, i%2 ? Side::Sell : Side::Buy,
                           mid+(i%2 ? d : -d), 1+int(rng()%12)});
        }
        for (Id i=0; i<16; ++i) out.push_back({Action::Cancel,start+i*4});
        for (Id i=0; i<10; ++i)
            out.push_back({Action::Amend,start+i*4+1,Side::Sell,mid+1+int(rng()%5),3});
        for (int i=0; i<8; ++i)
            out.push_back({Action::Market,++id,i%2 ? Side::Sell : Side::Buy,0,1+int(rng()%12)});
        for (auto side : {Side::Buy,Side::Sell}) out.push_back({Action::Market,++id,side,0,1000});
    }
    return out;
}
struct Digest {
    std::uint64_t hash = 17, trades = 0;
    void mix(std::uint64_t n) { hash = hash*1000003u + n; } // unsigned wrap is intended
    template<class Engine> void consume(Engine& b, Command c) {
        auto r = b.apply(c,[&](Fill f){
            ++trades;
            mix(f.maker); mix(f.taker); mix(f.price); mix(f.qty);
        });
        if (r.error != Error::None) throw std::logic_error(reason(r.error));
        mix(r.resting); mix(r.expired);
    }
    bool operator==(const Digest&) const = default;
};
}
