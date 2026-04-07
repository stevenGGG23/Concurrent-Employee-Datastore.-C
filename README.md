# CSCI3240 Project 4 — Concurrent Employee Datastore

## Overview
This project extends Project 3 by adding concurrency to the server. The server can now handle multiple clients at the same time using threads, and uses a reader-writer lock to safely manage access to `records.csv`.

## Files
- `server.c` — concurrent server with threading and reader-writer lock
- `client.c` — interactive client for adding and searching records
- `csapp.c` / `csapp.h` — CS:APP library
- `records.csv` — employee records database
- `Makefile` — builds both server and client

## How to Compile
```
make
```

## How to Run

Start the server on a port:
```
./server 8080
```

Connect a client in another terminal:
```
./client localhost 8080
```

Multiple clients can connect at the same time.

## Client Menu Options
1. Add a new employee record
2. Search by name
3. Search by zip code
4. Search by salary (supports `>`, `<`, `>=`, `<=`, `==`)
5. Disconnect

## Concurrency Design

### Threading
Each client connection is handled in its own thread. The main loop allocates a fresh `int` on the heap for each `connfd` before passing it to the thread, avoiding a race condition where the next `Accept` could overwrite the value before the thread reads it. Each thread detaches itself so it gets cleaned up automatically.

### Reader-Writer Lock
Access to `records.csv` is protected by a custom reader-writer lock that prioritizes writers:
- **Reads** (search operations) can run concurrently — multiple clients can search at the same time
- **Writes** (add record) get exclusive access — no other client can read or write while an add is in progress
- **Writer priority** is enforced using a `read_try` semaphore that blocks new readers when a writer is waiting, preventing writer starvation

## Stopping the Server
The server runs until manually stopped:
```
Ctrl+C
```
