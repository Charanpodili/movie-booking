#include "booking/BookingService.hpp"
#include <iostream>
#include <sstream>

using booking::BookingService;

static void printHelp(){
    std::cout << "Usage:\n"
              << "  booking_cli help\n"
              << "  booking_cli list-movies\n"
              << "  booking_cli list-theaters <movie>\n"
              << "  booking_cli show-seats  <movie> <theater>\n"
              << "  booking_cli show-booked <movie> <theater>\n"
              << "  booking_cli show-all    <movie> <theater>\n"
              << "  booking_cli book <movie> <theater> <seat1,seat2,...>\n";
}

static std::vector<std::string> splitCSV(const std::string& s){
    std::vector<std::string> out; std::stringstream ss(s); std::string tok;
    while (std::getline(ss, tok, ',')) out.push_back(tok);
    return out;
}

int main(int argc, char** argv){
    if (argc < 2) { printHelp(); return 1; }

    BookingService svc = BookingService::withDemoData();
    std::string cmd = argv[1];

    if (cmd == "help") { printHelp(); return 0; }

    if (cmd == "list-movies") {
        for (auto &m : svc.listMovies()) std::cout << m << "\n";
        return 0;
    }

    if (cmd == "list-theaters") {
        if (argc < 3) { std::cerr << "missing <movie>\n"; return 2; }
        for (auto &t : svc.listTheatersForMovie(argv[2])) std::cout << t << "\n";
        return 0;
    }

    if (cmd == "show-seats") {
        if (argc < 4) { std::cerr << "missing <movie> <theater>\n"; return 2; }
        auto free = svc.getAvailableSeats(argv[2], argv[3]);
        for (auto &s : free) std::cout << s << "\n";
        return 0;
    }

    if (cmd == "show-booked") {
        if (argc < 4) { std::cerr << "missing <movie> <theater>\n"; return 2; }
        auto booked = svc.getBookedSeats(argv[2], argv[3]);
        for (auto &s : booked) std::cout << s << "\n";
        return 0;
    }

    if (cmd == "show-all") {
        if (argc < 4) { std::cerr << "missing <movie> <theater>\n"; return 2; }
        for (auto &p : svc.getSeatMap(argv[2], argv[3])) {
            std::cout << p.first << (p.second ? " booked" : " free") << "\n";
        }
        return 0;
    }

    if (cmd == "book") {
        if (argc < 5) { std::cerr << "missing args\n"; return 2; }
        auto seats = splitCSV(argv[4]);
        auto res = svc.bookSeats(argv[2], argv[3], seats);
        std::cout << (res.success ? "OK: " : "FAIL: ") << res.message << "\n";
        if (!res.booked.empty()) {
            std::cout << "booked: ";
            for (size_t i=0;i<res.booked.size();++i){ if(i) std::cout<<","; std::cout<<res.booked[i]; }
            std::cout << "\n";
        }
        if (!res.unavailable.empty()) {
            std::cout << "unavailable: ";
            for (size_t i=0;i<res.unavailable.size();++i){ if(i) std::cout<<","; std::cout<<res.unavailable[i]; }
            std::cout << "\n";
        }
        return res.success ? 0 : 3;
    }

    std::cerr << "unknown command\n";
    printHelp();
    return 2;
}
