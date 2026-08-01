# Order Book (C++)

A single-instrument limit order book written from scratch in C++, following
price–time priority (FIFO) matching. This is the Part 1 core engine: two order
types, full add / cancel / modify support, and matching.

## What it does

- Maintains two sides of a book — **bids** (buy orders) and **asks** (sell orders).
- Sorts bids highest-price-first and asks lowest-price-first, so the best price
  on each side is always at the front.
- Within a price level, orders rest in arrival order (FIFO) and match in that order.
- Supports **add**, **cancel**, and **modify** (modify = cancel + re-add).
- Produces a list of `Trade`s whenever an incoming order crosses the book.
- Exposes an aggregated Level 2 view (price + total resting quantity per level).

## Supported order types

| Type            | Behaviour                                                                 |
|-----------------|---------------------------------------------------------------------------|
| `GoodTillCancel`| Rests on the book until matched or explicitly cancelled.                  |
| `FillAndKill`   | Matches whatever it can immediately; any unfilled remainder is discarded (never rests). |

## Design overview

The code is layered bottom-up so each type only depends on types defined above it:

1. **Vocabulary** — `enum class OrderType`, `enum class Side`, and the aliases
   `Price` (`int32_t`), `Quantity` (`uint32_t`), `OrderId` (`uint64_t`).
2. **Plain data holders** — `LevelInfo`, `TradeInfo`.
3. **Objects with behaviour** — `Order`, `OrderModify`, `Trade`, `OrderBookLevelInfos`.
4. **Container aliases** — `OrderPointer` (`shared_ptr<Order>`),
   `OrderPointers` (`list<OrderPointer>`), `Trades`.
5. **`OrderBook`** — owns the containers and holds the matching logic.

### Core data structures

- `std::map<Price, OrderPointers, std::greater<Price>> bids_` — price levels,
  best (highest) bid first.
- `std::map<Price, OrderPointers, std::less<Price>> asks_` — price levels,
  best (lowest) ask first.
- `std::unordered_map<OrderId, OrderEntry> orders_` — O(1) lookup from an order
  ID to the order and its exact position (a `std::list` iterator) in its price
  level, so cancels don't have to search the book.

`std::list` is used for the per-level order queue because its iterators stay
valid as the list grows and shrinks, which lets `orders_` hold a stable handle
to each order's location.

## Public API

- `Trades AddOrder(OrderPointer order)` — add an order; returns any resulting trades.
- `void CancelOrder(OrderId id)` — remove a resting order.
- `Trades MatchOrder(const OrderModify& modify)` — modify an existing order.
- `std::size_t Size() const` — number of orders currently in the book.
- `OrderBookLevelInfos GetOrderInfos() const` — aggregated L2 snapshot.

## Building

Requires a **C++20** compiler as written (uses `std::format` and
`std::map::contains`). Example:

```sh
g++ -std=c++20 -O2 orderbook.cpp -o orderbook
./orderbook
```

> **C++17 note:** to build under C++17, replace `std::format(...)` in
> `Order::Fill` with an `std::ostringstream`, and replace
> `orders_.contains(id)` in `AddOrder` with `orders_.count(id) > 0`.

