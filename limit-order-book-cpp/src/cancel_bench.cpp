// Isolate ID lookup plus erasure at a single known price level.
#include <algorithm>
#include <chrono>
#include <iostream>
#include <list>
#include <numeric>
#include <random>
#include <stdexcept>
#include <unordered_map>
#include <vector>

using Clock = std::chrono::steady_clock;
using Ns = std::chrono::nanoseconds;
double percentile(const std::vector<double>& sorted, double p) {
    return sorted[static_cast<std::size_t>(p * (sorted.size() - 1))];
}

void measure(int depth, bool indexed) {
    std::vector<double> samples;
    double total_ns = 0;
    for (int round = 0; round < 21; ++round) {
        std::list<int> queue;
        std::unordered_map<int, std::list<int>::iterator> lookup;
        std::vector<int> ids(depth);
        std::iota(ids.begin(), ids.end(), 0);
        for (auto id : ids) {
            auto node = queue.insert(queue.end(), id);
            if (indexed) lookup.emplace(id, node);
        }
        std::mt19937 rng(round);
        std::shuffle(ids.begin(), ids.end(), rng);
        auto start = Clock::now();
        for (int id : ids) {
            auto begin = Clock::now();
            if (indexed) {
                auto found = lookup.find(id);
                queue.erase(found->second);
                lookup.erase(found);
            } else {
                queue.erase(std::find(queue.begin(), queue.end(), id));
            }
            auto end = Clock::now();
            if (round) samples.push_back(std::chrono::duration<double, std::nano>(end - begin).count());
        }
        if (round) total_ns += std::chrono::duration<double, std::nano>(Clock::now() - start).count();
        if (!queue.empty()) throw std::logic_error("queue not empty");
    }
    std::sort(samples.begin(), samples.end());
    std::cout << depth << ',' << (indexed ? "indexed" : "scan") << ',' << samples.size()
              << ',' << percentile(samples, .5) << ',' << percentile(samples, .99) << ','
              << samples.size()*1e9/total_ns << '\n';
}
int main() {
    std::cout << "starting_depth,method,samples,p50_ns,p99_ns,cancels_per_second\n";
    for (int depth : {16, 4096}) for (bool indexed : {false, true}) measure(depth, indexed);
}
