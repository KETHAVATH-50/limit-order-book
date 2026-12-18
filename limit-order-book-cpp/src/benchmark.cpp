#include "workload.hpp"
#include <chrono>
#include <cmath>
#include <iostream>
using namespace demo;
using Clock = std::chrono::steady_clock;

template<class Engine>
Digest run(const char* name, const std::vector<Command>& events, bool report) {
    std::vector<long long> ns(events.size());
    Digest timed, batched;
    {
        Engine book;
        for (std::size_t i=0; i<events.size(); ++i) {
            const Command cmd = events[i];
            const auto start = Clock::now();
            timed.consume(book,cmd);
            ns[i] = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();
        }
        if (book.size()) throw std::logic_error("residual orders");
    }
    Engine book;
    const auto begin = Clock::now();
    for (const auto& c : events) batched.consume(book,c);
    const double seconds = std::chrono::duration<double>(Clock::now()-begin).count();
    if (batched != timed || book.size()) throw std::logic_error("inconsistent run");
    if (report) {
        std::sort(ns.begin(),ns.end());
        auto p = [&](double x) { return ns[static_cast<std::size_t>(std::ceil(x*ns.size()))-1]; };
        std::cout << name << ',' << ns.size() << ',' << timed.trades << ','
                  << p(.5) << ',' << p(.99) << ',' << p(.999) << ','
                  << std::uint64_t(ns.size()/seconds) << ',' << timed.hash << '\n';
    }
    return timed;
}
int main() {
    const auto warmup = tape(200);
    run<StandardBook>("map",warmup,false);
    run<FlatBook>("flat",warmup,false);
    const auto events = tape(10000);
    std::cout << "engine,commands,fills,p50_ns,p99_ns,p999_ns,commands_per_second,digest\n";
    auto a = run<StandardBook>("map",events,true);
    auto b = run<FlatBook>("flat",events,true);
    return a == b ? 0 : 1;
}
