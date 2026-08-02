#include "Orderbook.h"

#include <cassert>
#include <iostream>
#include <memory>

// ---------------------------------------------------------
// 1. Adding an order
// ---------------------------------------------------------
void TestAddOrder() {
  std::cout << "TestAddOrder... ";

  Orderbook orderbook;

  auto order =
      std::make_shared<Order>(OrderType::GoodTillCancel, 1, Side::Buy, 100, 10);

  auto trades = orderbook.AddOrder(order);

  assert(trades.empty());
  assert(orderbook.Size() == 1);
  assert(order->GetRemainingQuantity() == 10);

  std::cout << "PASSED\n";
}

// ---------------------------------------------------------
// 2. Cancelling an order
// ---------------------------------------------------------
void TestCancelOrder() {
  std::cout << "TestCancelOrder... ";

  Orderbook orderbook;

  auto order =
      std::make_shared<Order>(OrderType::GoodTillCancel, 1, Side::Buy, 100, 10);

  orderbook.AddOrder(order);

  assert(orderbook.Size() == 1);

  orderbook.CancelOrder(1);

  assert(orderbook.Size() == 0);

  std::cout << "PASSED\n";
}

// ---------------------------------------------------------
// 3. Orders that should NOT match
// ---------------------------------------------------------
void TestNonCrossingOrders() {
  std::cout << "TestNonCrossingOrders... ";

  Orderbook orderbook;

  auto buy =
      std::make_shared<Order>(OrderType::GoodTillCancel, 1, Side::Buy, 100, 10);

  auto sell = std::make_shared<Order>(OrderType::GoodTillCancel, 2, Side::Sell,
                                      101, 10);

  auto firstTrades = orderbook.AddOrder(buy);
  auto secondTrades = orderbook.AddOrder(sell);

  assert(firstTrades.empty());
  assert(secondTrades.empty());

  assert(orderbook.Size() == 2);

  std::cout << "PASSED\n";
}

// ---------------------------------------------------------
// 4. Exact match
// ---------------------------------------------------------
void TestExactMatch() {
  std::cout << "TestExactMatch... ";

  Orderbook orderbook;

  auto buy =
      std::make_shared<Order>(OrderType::GoodTillCancel, 1, Side::Buy, 100, 10);

  auto sell = std::make_shared<Order>(OrderType::GoodTillCancel, 2, Side::Sell,
                                      100, 10);

  orderbook.AddOrder(buy);

  auto trades = orderbook.AddOrder(sell);

  assert(trades.size() == 1);
  assert(orderbook.Size() == 0);

  assert(buy->isFilled());
  assert(sell->isFilled());

  const auto &trade = trades[0];

  assert(trade.GetBidTrade().orderId_ == 1);
  assert(trade.GetAskTrade().orderId_ == 2);

  assert(trade.GetBidTrade().quantity_ == 10);
  assert(trade.GetAskTrade().quantity_ == 10);

  assert(trade.GetBidTrade().price_ == 100);
  assert(trade.GetAskTrade().price_ == 100);

  std::cout << "PASSED\n";
}

// ---------------------------------------------------------
// 5. Partial fill
// ---------------------------------------------------------
void TestPartialFill() {
  std::cout << "TestPartialFill... ";

  Orderbook orderbook;

  auto buy =
      std::make_shared<Order>(OrderType::GoodTillCancel, 1, Side::Buy, 100, 10);

  auto sell =
      std::make_shared<Order>(OrderType::GoodTillCancel, 2, Side::Sell, 100, 4);

  orderbook.AddOrder(buy);

  auto trades = orderbook.AddOrder(sell);

  assert(trades.size() == 1);

  assert(buy->GetRemainingQuantity() == 6);
  assert(sell->GetRemainingQuantity() == 0);

  assert(!buy->isFilled());
  assert(sell->isFilled());

  assert(orderbook.Size() == 1);

  assert(trades[0].GetBidTrade().quantity_ == 4);
  assert(trades[0].GetAskTrade().quantity_ == 4);

  std::cout << "PASSED\n";
}

// ---------------------------------------------------------
// 6. Multiple matches across price levels
// ---------------------------------------------------------
void TestMultipleMatches() {
  std::cout << "TestMultipleMatches... ";

  Orderbook orderbook;

  auto sell1 =
      std::make_shared<Order>(OrderType::GoodTillCancel, 1, Side::Sell, 100, 5);

  auto sell2 =
      std::make_shared<Order>(OrderType::GoodTillCancel, 2, Side::Sell, 101, 5);

  auto buy =
      std::make_shared<Order>(OrderType::GoodTillCancel, 3, Side::Buy, 101, 10);

  orderbook.AddOrder(sell1);
  orderbook.AddOrder(sell2);

  assert(orderbook.Size() == 2);

  auto trades = orderbook.AddOrder(buy);

  assert(trades.size() == 2);
  assert(orderbook.Size() == 0);

  assert(buy->isFilled());
  assert(sell1->isFilled());
  assert(sell2->isFilled());

  assert(trades[0].GetBidTrade().quantity_ == 5);
  assert(trades[0].GetAskTrade().quantity_ == 5);

  assert(trades[1].GetBidTrade().quantity_ == 5);
  assert(trades[1].GetAskTrade().quantity_ == 5);

  std::cout << "PASSED\n";
}

// ---------------------------------------------------------
// 7. Duplicate order IDs
// ---------------------------------------------------------
void TestDuplicateOrderId() {
  std::cout << "TestDuplicateOrderId... ";

  Orderbook orderbook;

  auto first =
      std::make_shared<Order>(OrderType::GoodTillCancel, 1, Side::Buy, 100, 10);

  auto duplicate =
      std::make_shared<Order>(OrderType::GoodTillCancel, 1, Side::Buy, 101, 20);

  orderbook.AddOrder(first);
  auto trades = orderbook.AddOrder(duplicate);

  assert(trades.empty());
  assert(orderbook.Size() == 1);

  // Original order should be untouched.
  assert(first->GetRemainingQuantity() == 10);

  std::cout << "PASSED\n";
}

// ---------------------------------------------------------
// 8. Orderbook level information
// ---------------------------------------------------------
void TestLevelInfos() {
  std::cout << "TestLevelInfos... ";

  Orderbook orderbook;

  orderbook.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel, 1,
                                             Side::Buy, 100, 10));

  orderbook.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel, 2,
                                             Side::Buy, 100, 20));

  auto infos = orderbook.GetOrderInfos();

  const auto &bids = infos.GetBids();
  const auto &asks = infos.GetAsks();

  assert(bids.size() == 1);
  assert(asks.empty());

  assert(bids[0].price_ == 100);
  assert(bids[0].quantity_ == 30);

  std::cout << "PASSED\n";
}

int main() {
  std::cout << "\n=== ORDERBOOK TESTS ===\n\n";

  TestAddOrder();
  TestCancelOrder();
  TestNonCrossingOrders();
  TestExactMatch();
  TestPartialFill();
  TestMultipleMatches();
  TestDuplicateOrderId();
  TestLevelInfos();

  std::cout << "\n=== ALL TESTS PASSED ===\n\n";

  return 0;
}
