#include "ring.hpp"
#include "workload.hpp"
#include <thread>
#include <iostream>
using namespace demo;

int main() {
    const auto events = tape(2000);
    FlatBook direct, threaded;
    Digest expected, actual;
    for (const Command& c : events) expected.consume(direct,c);
    Ring<Command,1024> q;
    std::thread producer([&]{
        for (const auto& c : events)
            while (!q.push(c)) std::this_thread::yield();
    });
    // The calling thread owns the book. The producer never reads it.
    Command c{};
    for (std::size_t i = 0; i < events.size(); ++i) {
        while (!q.pop(c)) std::this_thread::yield();
        actual.consume(threaded,c);
    }
    producer.join();
    if (expected != actual || direct.size() || threaded.size() || q.pop(c)) return 1;
    std::cout << events.size() << " commands, " << actual.trades
              << " fills. Direct and SPSC digests agree.\n";
}
