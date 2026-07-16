# Mini Redis — In-Memory Key-Value Store

A simplified Redis-like in-memory key-value store written in C++, supporting O(1) operations, LRU eviction, TTL-based expiry, and snapshot persistence to disk.

## Features

- `SET`, `GET`, `DEL`, `EXISTS` — all O(1) average case
- **LRU eviction** — when the store hits capacity, the least recently used key is evicted automatically
- **TTL / expiry** — keys can optionally expire after N seconds
- **Persistence** — state is saved to `store.txt` on exit (or via `SAVE`) and reloaded on startup

## Build & Run

```bash
g++ -std=c++17 mini_redis.cpp -o mini_redis
./mini_redis
```

## Commands

```
SET key value [ttl_seconds]
GET key
DEL key
EXISTS key
SAVE
exit
```

## Example session

```
> SET name Mohit
OK
> GET name
Mohit
> SET temp val 5
OK
> GET temp
val
(wait 6 seconds)
> GET temp
not found
```

## Design decisions

**Why a hashmap + doubly linked list for LRU?**
A `std::list<Node>` keeps items ordered from most recently used (front) to least recently used (back). A `std::unordered_map<string, list<Node>::iterator>` maps each key directly to its position in that list. This gives O(1) access to any node (via the map) and O(1) reordering (via `list::splice`, which moves a node without invalidating any iterators). Without the map, finding a node to move would be O(n).

**Why is TTL a separate map instead of being stored on the Node?**
Most keys in a typical cache don't have a TTL. Keeping expiry in its own `unordered_map<string, time_point>` means keys without a TTL carry no extra overhead, and the eviction/LRU logic doesn't need to know anything about time at all — the two concerns stay decoupled.

**Why doesn't `EXISTS` update recency, but `GET` does?**
`GET` represents an actual use of the value, so it counts as "recently used." `EXISTS` is just a existence check — it doesn't touch the value — so it deliberately does not refresh the key's position in the LRU order.

**Why file-based persistence instead of a real database?**
Keeps the project dependency-free and easy to build anywhere. The save/load logic is intentionally simple: a tab-separated snapshot of current keys and values.

## Complexity

| Operation | Time complexity |
|---|---|
| SET | O(1) average |
| GET | O(1) average |
| DEL | O(1) average |
| EXISTS | O(1) average |
| Eviction | O(1) |

## Known limitations (possible future work)

- TTLs are not persisted across restarts (reloaded keys never expire)
- Single-threaded — no concurrent access handling
- Persistence is a flat file, not a real database (could swap in SQLite)
- No network interface — everything runs through a local CLI (could add a TCP server for multi-client access, similar to real Redis)
