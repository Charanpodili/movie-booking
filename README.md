# Movie Ticket Booking Service (C++)

C++17 library + CLI. In-memory, thread-safe. 20 seats per showing (`a1`..`a20`). Atomic booking (no partials). Concurrency-safe (no over-bookings).

## PDF Tasks Coverage
- **View all playing movies** → `booking_cli list-movies`
- **Select a movie** → pass the movie name to subcommands (e.g., `list-theaters "<movie>"`)
- **See all theaters showing the movie** → `booking_cli list-theaters "<movie>"`
- **Select a theater** → pass the theater to subcommands
- **See available seats** → `booking_cli show-seats "<movie>" "<theater>"` (always 20 seats per theater; `a1..a20`)
- **Book one or more seats (no over-bookings)** → `booking_cli book "<movie>" "<theater>" a1,a2,...` (atomic; safe under concurrent requests)

Extra :
- **See booked seats** → `booking_cli show-booked "<movie>" "<theater>"`
- **See full map** → `booking_cli show-all "<movie>" "<theater>"`

## Build (Windows MSYS2 UCRT64)
```bash
pacman -Syu
pacman -Syu
pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja

cd /c/Users/reach/Documents/movie-booking
cmake -S . -B build -G "Ninja" -DMB_BUILD_TESTS=ON -DMB_BUILD_CLI=ON
cmake --build build -j
```

## Build (Linux / macOS)
```bash
mkdir -p build && cd build
cmake -DMB_BUILD_TESTS=ON -DMB_BUILD_CLI=ON ..
cmake --build . -j
```

## CLI
```bash
./booking_cli help
./booking_cli list-movies
./booking_cli list-theaters "Inception"
./booking_cli show-seats  "Inception" "Downtown"
./booking_cli show-booked "Inception" "Downtown"
./booking_cli show-all    "Inception" "Downtown"
./booking_cli book "Inception" "Downtown" a1,a2,a3
```

## Tests
```bash
./build/booking_tests.exe   # Windows
./build/booking_tests       # Linux/macOS
# Expect: "All tests passed"
```

## Docs (Doxygen)
1. Install **Doxygen** (and optionally **Graphviz** if you want diagrams).
2. From the project root, run:
   ```bash
   doxygen Doxyfile
   ```
3. Open the generated HTML:
   ```
   docs/html/index.html
   ```

*Optional:* To enable diagrams, set `HAVE_DOT = YES` in `Doxyfile` (requires Graphviz).
