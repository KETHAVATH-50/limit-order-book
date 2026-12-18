#include "book.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
using namespace lob;

template<class Engine>
void replay(std::istream& input, bool quotes) {
    Limits limits;
    Engine book(limits);
    // Names and formatting live outside the numeric matching path.
    std::unordered_map<std::string, Id> ids;
    std::vector<std::string> names{""};
    std::string line;
    unsigned line_no = 0, step = 0;
    if (quotes) std::cout << "step,bid,bid_qty,ask,ask_qty\n";
    while (std::getline(input, line)) {
        ++line_no;
        std::istringstream row(line);
        std::string op, name, extra;
        if (!(row >> op) || op.front() == '#') continue;
        auto malformed = [&] {
            throw std::runtime_error("malformed command at line " + std::to_string(line_no));
        };
        if (op == "TOP" || op == "DEPTH") {
            if (row >> extra) malformed();
            if (quotes) continue;
            auto print = [](Side s, Top level){
                if (level.price) std::cout << (s==Side::Buy ? "BID " : "ASK ")
                                           << level.price << ' ' << level.qty << '\n';
            };
            if (op=="TOP") {
                for (auto s : {Side::Buy,Side::Sell}) print(s,book.top(s));
            } else {
                Side side=Side::Buy;
                Top level;
                book.each([&](Order o){
                    if (o.side!=side || o.price!=level.price) {
                        print(side,level);
                        side=o.side;
                        level={o.price,0};
                    }
                    level.qty+=o.qty;
                });
                print(side,level);
            }
            std::cout << "END\n";
            continue;
        }
        if (op == "BOOK") {
            if (row >> extra) malformed();
            if (!quotes) {
                book.each([&](Order o) {
                    std::cout << (o.side == Side::Buy ? "BID " : "ASK ") << names[o.id]
                              << ' ' << o.price << ' ' << o.qty << '\n';
                });
                std::cout << "END\n";
            }
            continue;
        }
        Command c{Action::Limit};
        if (!(row >> name)) malformed();
        if (op == "CANCEL") c.action = Action::Cancel;
        else if (op == "MBUY" || op == "MSELL") c.action = Action::Market;
        else if (op == "IOC_BUY" || op == "IOC_SELL") c.action = Action::IOC;
        else if (op == "FOK_BUY" || op == "FOK_SELL") c.action = Action::FOK;
        else if (op == "AMEND") c.action = Action::Amend;
        else if (op != "BUY" && op != "SELL") malformed();
        c.side = (op == "BUY" || op == "MBUY" || op == "IOC_BUY" || op == "FOK_BUY") ? Side::Buy : Side::Sell;
        if (c.action != Action::Cancel) {
            if (c.action != Action::Market && !(row >> c.price)) malformed();
            if (!(row >> c.qty)) malformed();
        }
        if (row >> extra) malformed();
        ++step;
        auto found = ids.find(name);
        if (found != ids.end()) c.id = found->second;
        else if (c.action == Action::Cancel || c.action == Action::Amend) {
            if (!quotes) std::cout << "REJECT unknown-id\n";
            continue;
        } else {
            if (names.size() > limits.ids) throw std::runtime_error("session ID limit reached");
            c.id = static_cast<Id>(names.size());
            names.push_back(name);
            ids.emplace(name,c.id);
        }
        Result r = book.apply(c,[&](Fill f){
            if (!quotes) std::cout << "TRADE " << names[f.maker] << ' ' << names[f.taker]
                                   << ' ' << f.price << ' ' << f.qty << '\n';
        });
        if (quotes) {
            Top b = book.top(Side::Buy), a = book.top(Side::Sell);
            if (r.error == Error::None && b.price && a.price)
                std::cout << step << ',' << b.price << ',' << b.qty << ','
                          << a.price << ',' << a.qty << '\n';
        } else if (r.error != Error::None) std::cout << "REJECT " << reason(r.error) << '\n';
        else if (c.action == Action::Cancel) std::cout << "CANCELLED " << name << '\n';
        else if (r.expired) std::cout << "EXPIRED " << name << ' ' << r.expired << '\n';
    }
}

int main(int argc, char** argv) {
    try {
        bool standard = false, quotes = false;
        std::string file;
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--map") standard = true;
            else if (arg == "--quotes") quotes = true;
            else if (file.empty() && arg.rfind("--",0) != 0) file = arg;
            else throw std::runtime_error("usage: book [--map] [--quotes] [FILE]");
        }
        std::ifstream f;
        if (!file.empty()) {
            f.open(file);
            if (!f) throw std::runtime_error("cannot open " + file);
        }
        std::istream& input = file.empty() ? std::cin : f;
        if (standard) replay<StandardBook>(input,quotes);
        else replay<FlatBook>(input,quotes);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
