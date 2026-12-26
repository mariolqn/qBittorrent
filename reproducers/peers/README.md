# An incorrect bit count after inverting a QBitArray

This example isolates the bit-array operation used to calculate [peer relevance](https://github.com/qbittorrent/qBittorrent/issues/22748). It needs Qt Core and a C++20 compiler. The only missing piece is at index zero. The individual bit tests and both bulk counts should therefore produce 1 for every row.

On macOS with Homebrew Qt, run the following from this directory.

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qtbase)"
cmake --build build
./build/check-bit-count
MallocScribble=1 ./build/check-bit-count
```

The program exits with status 1 when the counts disagree. The [normal run](qt-default.txt) passed on this machine. The [diagnostic run](qt-scribble.txt) counted 5 bits instead of 1 at lengths 17, 24, 49 and 56. The result on an affected Qt build depends on what was in the newly allocated memory.

[QBitArray::count](https://github.com/qt/qtbase/blob/v6.12.1/src/corelib/tools/qbitarray.cpp#L167-L194) includes the terminating byte in some reads and assumes it is zero. [Inverting a shared bit array](https://github.com/qt/qtbase/blob/v6.12.1/src/corelib/tools/qbitarray.cpp#L738-L765) allocates new storage but leaves the terminator uninitialized. The AND operation can reuse that storage. An [earlier Qt fix](https://github.com/qt/qtbase/commit/8ac57ff6bc778519bb1edc4036ce79ab8f688e27) initializes the terminator in the separate binary-operation allocation path.

With 102,417 pieces, 250 missing locally and a peer holding all pieces, the same four extra set bits gave 254 / 250, or 101.6%, in qBittorrent. Counting how many gaps the peer fills in the local map gave 250 / 250.
