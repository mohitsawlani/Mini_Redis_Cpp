# Mini Redis — In-Memory Key Value Store

A simplified Redis-like in-memory key-value store written in C++, supporting O(1) operations, LRU eviction, TTL-based expiry, and snapshot persistence to disk.

## Features

- `SET`, `GET`, `DEL`, `EXISTS` — all O(1) average case
- **LRU eviction** — If store hits capacity then the least recently used key is evicted automatically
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

# Design Decisions

A few notes on the reasoning behind some of the trickier choices in this cache — mostly so future me (or anyone else reading the code) doesn't have to guess.

## Why a hashmap *and* a doubly linked list for LRU?

The linked list (`std::list<Node>`) keeps entries ordered by recency — most recently used at the front, least recently used at the back. That solves ordering, but on its own a list is bad at lookups: finding a specific node means scanning through it, which is O(n).

The hashmap fixes that. `std::unordered_map<string, list<Node>::iterator>` points every key straight at its exact spot in the list, so lookup is O(1). And because `std::list` doesn't invalidate iterators when nodes move around (unlike a vector), we can use `splice()` to relocate a node to the front in O(1) too — no copying, no dangling pointers.

Put together: the map gets you to the right node instantly, the list keeps everything ordered, and moving a node costs almost nothing.

## Why keep TTL in its own map instead of storing it on the Node?

Because most keys don't actually have an expiry. If TTL lived directly on the Node struct, every entry would carry that field around whether it needed it or not.

A separate `unordered_map<string, time_point>` means only keys that actually expire pay for it. It also keeps the LRU logic completely unaware that time exists — eviction and ordering don't need to know anything about expiry, and expiry doesn't need to touch the list. Two concerns, two structures, no tangled logic.

## Why doesn't `EXISTS` refresh recency, but `GET` does?

`GET` actually retrieves the value — that's a real use of the key, so bumping it to "recently used" makes sense.

`EXISTS` only checks whether a key is present; it never touches the value. Counting that as a "use" felt wrong, so it's deliberately left out of the recency update — just checking if something is there shouldn't be enough to save it from eviction.

## Why plain files instead of a real database?

Mostly to keep the project dependency-free — no server to install, no drivers to configure, just clone it and run it. That fits a project meant to be simple to read and build more than one meant to scale.

The save/load format matches that philosophy: a plain tab-separated snapshot of keys and values, written out on save and replayed on load. Nothing clever — just enough to survive a restart.

## Complexity

| Operation | Time complexity |
|---|---|
| SET | O(1) average |
| GET | O(1) average |
| DEL | O(1) average |
| EXISTS | O(1) average |
| Eviction | O(1) |


