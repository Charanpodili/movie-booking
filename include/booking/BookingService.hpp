#pragma once
/**
 * \file BookingService.hpp
 * \brief Public API for a thread-safe, in-memory movie ticket booking service.
 */

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <mutex>
#include <shared_mutex>
#include <memory>

namespace booking {

/** Key that identifies a showing (movie + theater). */
struct ShowingKey {
    /** Movie title. */
    std::string movie;
    /** Theater name. */
    std::string theater;
    bool operator==(const ShowingKey& other) const noexcept {
        return movie == other.movie && theater == other.theater;
    }
};

/** Hash for ShowingKey. */
struct ShowingKeyHash {
    std::size_t operator()(const ShowingKey& k) const noexcept {
        std::hash<std::string> h;
        return h(k.movie) ^ (h(k.theater) << 1);
    }
};

/** Result of a booking attempt. */
struct BookingResult {
    bool success {false};                        /**< True if booking succeeded. */
    std::vector<std::string> booked;            /**< Seats that were booked.   */
    std::vector<std::string> unavailable;       /**< Invalid or taken seats.   */
    std::string message;                         /**< Human-readable message.   */
};

/** Thread-safe booking service. */
class BookingService {
public:
    BookingService();
    BookingService(BookingService&&) noexcept;
    BookingService& operator=(BookingService&&) noexcept;
    BookingService(const BookingService&) = delete;
    BookingService& operator=(const BookingService&) = delete;

    /** Create a service preloaded with demo data. */
    static BookingService withDemoData();

    /** List all movies that have at least one showing. */
    std::vector<std::string> listMovies() const;

    /** List theaters showing the given movie. */
    std::vector<std::string> listTheatersForMovie(const std::string& movie) const;

    /** Get currently available seats for a showing. */
    std::vector<std::string> getAvailableSeats(const std::string& movie,
                                               const std::string& theater) const;

    /** Get currently booked seats for a showing. */
    std::vector<std::string> getBookedSeats(const std::string& movie,
                                            const std::string& theater) const;

    /** Get full seat map as pairs of (seatId, booked?). */
    std::vector<std::pair<std::string,bool>> getSeatMap(const std::string& movie,
                                                        const std::string& theater) const;

    /** Atomically book the requested seats (all-or-nothing). */
    BookingResult bookSeats(const std::string& movie,
                            const std::string& theater,
                            const std::vector<std::string>& seats);

    /** Insert or replace a showing; optionally prebook some seats. */
    void upsertShowing(const std::string& movie,
                       const std::string& theater,
                       const std::unordered_set<std::string>& prebooked = {});

private:
    struct SeatState {
        std::unordered_map<std::string, bool> seats; /**< seatId -> booked? */
        mutable std::mutex mtx;                      /**< protects seats     */
        SeatState() = default;
        SeatState(const SeatState&) = delete;
        SeatState& operator=(const SeatState&) = delete;
        SeatState(SeatState&&) = delete;
        SeatState& operator=(SeatState&&) = delete;
    };

    std::unordered_map<ShowingKey, std::shared_ptr<SeatState>, ShowingKeyHash> showings_;
    mutable std::shared_mutex catalogMtx_;
    std::unordered_map<std::string, std::unordered_set<std::string>> byMovie_;

    static std::vector<std::string> generateSeatIds();
    static bool isValidSeatId(const std::string& id);
};

} // namespace booking
