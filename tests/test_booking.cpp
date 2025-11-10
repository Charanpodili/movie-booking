#include "booking/BookingService.hpp"
#include "mini_test.hpp"
#include <thread>
#include <vector>
#include <atomic>

using booking::BookingService;
using booking::BookingResult;

TEST_CASE(test_catalog_and_seats){
    auto svc = BookingService::withDemoData();
    auto movies = svc.listMovies();
    REQUIRE(!movies.empty());

    auto th = svc.listTheatersForMovie(movies.front());
    REQUIRE(!th.empty());

    auto free = svc.getAvailableSeats(movies.front(), th.front());
    REQUIRE(free.size() == 20);
}

TEST_CASE(test_atomic_booking_success){
    BookingService svc; svc.upsertShowing("M", "T");
    BookingResult r = svc.bookSeats("M", "T", {"a1","a2","a3"});
    REQUIRE(r.success);
    REQUIRE(r.booked.size() == 3);
    auto free = svc.getAvailableSeats("M","T");
    REQUIRE(free.size() == 17);
}

TEST_CASE(test_atomic_booking_fail_on_unavailable){
    BookingService svc; svc.upsertShowing("M", "T", {"a2"});
    auto r = svc.bookSeats("M","T", {"a1","a2","a3"});
    REQUIRE(!r.success);
    auto free = svc.getAvailableSeats("M","T");
    REQUIRE(free.size() == 19);
}

TEST_CASE(test_concurrent_no_overbooking){
    BookingService svc; svc.upsertShowing("M", "T");

    std::atomic<int> ok{0};
    auto worker = [&](){
        auto r = svc.bookSeats("M","T", {"a1"});
        if (r.success) ok.fetch_add(1);
    };

    std::thread t1(worker), t2(worker), t3(worker), t4(worker);
    t1.join(); t2.join(); t3.join(); t4.join();

    REQUIRE(ok.load() == 1);

    auto free = svc.getAvailableSeats("M","T");
    REQUIRE(free.size() == 19);
}

int main(){
    try {
        test_catalog_and_seats();
        test_atomic_booking_success();
        test_atomic_booking_fail_on_unavailable();
        test_concurrent_no_overbooking();
        std::cout << "All tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
