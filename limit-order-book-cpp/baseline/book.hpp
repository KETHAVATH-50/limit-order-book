#pragma once
#include <algorithm>
#include <cstdint>
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace exchange {
using Number = std::int64_t;
using Id = std::string;
enum class Side { buy, sell };
struct Order { Id id; Number remaining; };
struct Trade { Id maker, taker; Number price, quantity; };
struct Result {
    std::vector<Trade> trades;
    Number resting = 0;
    Number expired = 0; // Unfilled market quantity.
    std::string error;
};

// A single ordered event stream determines FIFO; wall-clock time is unnecessary.
class Book {
    using Queue = std::list<Order>;
    using Levels = std::map<Number, Queue>;
    struct Location { Side side; Levels::iterator level; Queue::iterator order; };
    Levels bids_, asks_;
    std::unordered_set<Id> seen_;
    std::unordered_map<Id, Location> live_;
public:
    Book() = default;
    Book(const Book&) = delete;
    Book& operator=(const Book&) = delete;

    Result submit(Side side, const Id& id, std::optional<Number> limit, Number qty) {
        Result result;
        if (id.empty() || qty <= 0 || (limit && *limit <= 0)) {
            result.error = "invalid-values";
            return result;
        }
        if (!seen_.insert(id).second) {
            result.error = "duplicate-id";
            return result;
        }
        const bool buying = side == Side::buy;
        auto& opposite = buying ? asks_ : bids_;
        while (qty && !opposite.empty()) {
            auto best = buying ? opposite.begin() : std::prev(opposite.end());
            const Number price = best->first;
            if (limit && (buying ? price > *limit : price < *limit)) break;
            auto& queue = best->second;
            auto& maker = queue.front();
            const Number fill = std::min(qty, maker.remaining);
            result.trades.push_back({maker.id, id, price, fill});
            maker.remaining -= fill;
            qty -= fill;
            if (maker.remaining == 0) {
                live_.erase(maker.id);
                queue.pop_front();
                if (queue.empty()) opposite.erase(best);
            }
        }
        if (qty && limit) {
            auto& levels = buying ? bids_ : asks_;
            auto level = levels.try_emplace(*limit).first;
            auto node = level->second.insert(level->second.end(), Order{id, qty});
            live_.emplace(id, Location{side, level, node});
            result.resting = qty;
        } else {
            result.expired = qty;
        }
        return result;
    }

    bool cancel(const Id& id) {
        auto found = live_.find(id);
        if (found == live_.end()) return false;
        auto loc = found->second;
        live_.erase(found);
        auto& levels = loc.side == Side::buy ? bids_ : asks_;
        loc.level->second.erase(loc.order);
        if (loc.level->second.empty()) levels.erase(loc.level);
        return true;
    }

    void print(std::ostream& out) const {
        auto print_level = [&](const char* side, const auto& level) {
            for (const auto& order : level.second)
                out << side << ' ' << order.id << ' ' << level.first << ' '
                    << order.remaining << '\n';
        };
        for (auto i = bids_.rbegin(); i != bids_.rend(); ++i) print_level("BID", *i);
        for (const auto& level : asks_) print_level("ASK", level);
        out << "END\n";
    }
};
} // namespace exchange
