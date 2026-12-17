# C-HTTP
 
A small static HTTP server written in C on top of Linux `epoll`.
It is single-threaded and event-driven, and it only handles `GET` requests.
Other methods are rejected.
 
## Requirements
 
- Linux (it uses `epoll`)
- GCC or Clang, CMake, and Make
 
## Build
 
```bash
make
```
 
This produces an optimized (Release) binary at `build/server`.
 
## Usage
 
1. Create a `wwwroot` folder and put your static site in it
   (it needs an `index.html` to be served at `/`).
2. Run the server from the directory that contains `wwwroot`:
 
   ```bash
   ./build/server
   ```
 
3. Open `http://localhost:9999`.
 
You can also copy the `server` binary into your site's project folder and run
it there. `wwwroot` is looked up relative to the directory you run it from.
 
## Performance
 
Measured with ApacheBench over localhost, serving a 1 KB file from a binary
built with `gcc -O2`. The server and `ab` ran on the same machine.
 
| Concurrent clients | Requests/sec | p99 latency | Failed |
|---|---|---|---|
| 10 | 50,610 | <1 ms | 0 |
| 100 | 51,490 | 3 ms | 0 |
| 500 | 47,659 | 13 ms | 0 |
| 1000 | 42,769 | 27 ms | 0 |
 
Each level used 100,000 requests. In a separate run of 500,000 requests at 500
concurrent clients, the server handled 46,523 requests/sec with 16 ms p99
latency and 5,576 KB peak memory.
 
To reproduce, start the server with its output discarded, then run `ab`
(from the `apache2-utils` package on Ubuntu):
 
```bash
./build/server > /dev/null &
ulimit -n 4096
ab -n 100000 -c 500 http://127.0.0.1:9999/index.html
```
 
## Limitations
 
- GET only, no HTTP keep-alive (one request per connection)
- IPv4 only (use `127.0.0.1` if `localhost` hangs in your browser)
- Request headers are limited to 8 KB
- Large files can be truncated (a 100 MB test file arrived as about 14.9 MB)
- Not intended for production or untrusted networks
 
