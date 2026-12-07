# C-HTTP

A small HTTP server in C that uses `epoll`.
Currently only uses `index.html` file created along side `./server`


### To Build

```bash
mkdir build
cd build
cmake -S ..
make
```

### To Use
1. Create an `index.html` file inside the build folder (or any where that has `server`)
2. Run the server by `./server`. Check it on `localhost:9999`


Only works on Linux

