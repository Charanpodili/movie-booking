#include "booking/BookingService.hpp"
#include <algorithm>
#include <cctype>

namespace booking {

namespace {
    std::string toLower(std::string s){
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){return std::tolower(c);});
        return s;
    }
}

BookingService::BookingService() = default;

BookingService::BookingService(BookingService&& other) noexcept
    : showings_(std::move(other.showings_)), byMovie_(std::move(other.byMovie_)) {}

BookingService& BookingService::operator=(BookingService&& other) noexcept {
    if (this != &other) {
        showings_ = std::move(other.showings_);
        byMovie_ = std::move(other.byMovie_);
    }
    return *this;
}

BookingService BookingService::withDemoData() {
    BookingService svc;
    svc.upsertShowing("Inception", "Downtown");
    svc.upsertShowing("Inception", "Mall");
    svc.upsertShowing("Interstellar", "Downtown");
    svc.upsertShowing("The Dark Knight", "Uptown");
    return std::move(svc);
}

std::vector<std::string> list_sorted_keys(const std::unordered_map<std::string, std::unordered_set<std::string>>& byMovie){
    std::vector<std::string> out; out.reserve(byMovie.size());
    for (auto &kv : byMovie) out.push_back(kv.first);
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<std::string> BookingService::listMovies() const {
    std::shared_lock lk(catalogMtx_);
    std::vector<std::string> out; out.reserve(byMovie_.size());
    for (auto &kv : byMovie_) out.push_back(kv.first);
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<std::string> BookingService::listTheatersForMovie(const std::string& movie) const {
    std::shared_lock lk(catalogMtx_);
    auto it = byMovie_.find(movie);
    if (it == byMovie_.end()) return {};
    std::vector<std::string> out(it->second.begin(), it->second.end());
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<std::string> BookingService::getAvailableSeats(const std::string& movie,
                                                           const std::string& theater) const {
    ShowingKey key{movie, theater};
    auto it = showings_.find(key);
    if (it == showings_.end()) return {};

    const SeatState& st = *(it->second);
    std::lock_guard<std::mutex> lg(st.mtx);
    std::vector<std::string> free;
    free.reserve(st.seats.size());
    for (auto &kv : st.seats) if (!kv.second) free.push_back(kv.first);
    std::sort(free.begin(), free.end());
    return free;
}

std::vector<std::string> BookingService::getBookedSeats(const std::string& movie,
                                                        const std::string& theater) const {
    ShowingKey key{movie, theater};
    auto it = showings_.find(key);
    if (it == showings_.end()) return {};
    const SeatState& st = *(it->second);
    std::lock_guard<std::mutex> lg(st.mtx);
    std::vector<std::string> out;
    out.reserve(st.seats.size());
    for (auto &kv : st.seats) if (kv.second) out.push_back(kv.first);
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<std::pair<std::string,bool>> BookingService::getSeatMap(const std::string& movie,
                                                                    const std::string& theater) const {
    ShowingKey key{movie, theater};
    auto it = showings_.find(key);
    if (it == showings_.end()) return {};
    const SeatState& st = *(it->second);
    std::lock_guard<std::mutex> lg(st.mtx);
    std::vector<std::pair<std::string,bool>> v;
    v.reserve(st.seats.size());
    for (auto &kv : st.seats) v.emplace_back(kv.first, kv.second);
    std::sort(v.begin(), v.end(), [](const auto& a, const auto& b){ return a.first < b.first; });
    return v;
}

BookingResult BookingService::bookSeats(const std::string& movie,
                                        const std::string& theater,
                                        const std::vector<std::string>& seats) {
    BookingResult r;

    ShowingKey key{movie, theater};
    auto it = showings_.find(key);
    if (it == showings_.end()) {
        r.message = "unknown movie/theater";
        return r;
    }

    SeatState& st = *(it->second);
    std::lock_guard<std::mutex> lg(st.mtx);

    std::vector<std::string> normalized; normalized.reserve(seats.size());
    for (auto &s : seats) normalized.push_back(toLower(s));

    for (auto &s : normalized) {
        if (!isValidSeatId(s) || st.seats.find(s) == st.seats.end() || st.seats[s])
            r.unavailable.push_back(s);
    }

    if (!r.unavailable.empty()) {
        r.success = false;
        r.message = "one or more seats unavailable; no changes made";
        return r;
    }

    for (auto &s : normalized) st.seats[s] = true;

    r.success = true;
    r.booked = normalized;
    r.message = "booked";
    return r;
}

void BookingService::upsertShowing(const std::string& movie,
                                   const std::string& theater,
                                   const std::unordered_set<std::string>& prebooked) {
    auto st = std::make_shared<SeatState>();
    for (auto &id : generateSeatIds()) st->seats[id] = false;
    for (auto &p : prebooked) {
        std::string id = toLower(p);
        if (isValidSeatId(id)) st->seats[id] = true;
    }

    {
        std::unique_lock ul(catalogMtx_);
        byMovie_[movie].insert(theater);
    }
    showings_[ShowingKey{movie, theater}] = std::move(st);
}

std::vector<std::string> BookingService::generateSeatIds() {
    std::vector<std::string> ids; ids.reserve(20);
    for (int i = 1; i <= 20; ++i) ids.push_back(std::string("a") + std::to_string(i));
    return ids;
}

bool BookingService::isValidSeatId(const std::string& id) {
    if (id.size() < 2 || id[0] != 'a') return false;
    int num = 0;
    try { num = std::stoi(id.substr(1)); } catch(...) { return false; }
    return num >= 1 && num <= 20;
}

} // namespace booking
