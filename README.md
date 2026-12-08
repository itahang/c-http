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

## Limitations

- GET only, no HTTP keep-alive (one request per connection)
- IPv4 only (use `127.0.0.1` if `localhost` hangs in your browser)
- Request headers are limited to 8 KB
- Not intended for production or untrusted networks