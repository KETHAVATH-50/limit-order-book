#include "book.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace exchange;

void replay(std::istream& in) {
    Book book;
    std::string line;
    unsigned line_number = 0;
    while (std::getline(in, line)) {
        ++line_number;
        std::istringstream row(line);
        std::string op, id, extra;
        Number qty, price;
        if (!(row >> op) || op.front() == '#') continue;
        if (op == "BOOK" && !(row >> extra)) {
            book.print(std::cout);
            continue;
        }
        if (op == "CANCEL" && (row >> id) && !(row >> extra)) {
            if (book.cancel(id)) std::cout << "CANCELLED " << id << '\n';
            else std::cout << "REJECT unknown-id\n";
            continue;
        }
        bool market = op == "MBUY" || op == "MSELL";
        if ((!market && op != "BUY" && op != "SELL") || !(row >> id)
            || (!market && !(row >> price)) || !(row >> qty) || (row >> extra)) {
            throw std::runtime_error("malformed command at line " + std::to_string(line_number));
        }
        auto side = op == "BUY" || op == "MBUY" ? Side::buy : Side::sell;
        auto result = book.submit(side, id, market ? std::nullopt : std::optional<Number>(price), qty);
        if (!result.error.empty()) std::cout << "REJECT " << result.error << '\n';
        for (const auto& t : result.trades)
            std::cout << "TRADE " << t.maker << ' ' << t.taker << ' ' << t.price << ' ' << t.quantity << '\n';
        if (result.expired) std::cout << "EXPIRED " << id << ' ' << result.expired << '\n';
    }
}

int main(int argc, char** argv) {
    try {
        if (argc == 1) replay(std::cin);
        else if (argc == 2) {
            std::ifstream file(argv[1]);
            if (!file) throw std::runtime_error("cannot open event file");
            replay(file);
        } else throw std::runtime_error("usage: book [event-file]");
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
