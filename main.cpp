#include <gtest/gtest.h>

#include "Book.hpp"
#include "Limit.hpp"
#include "Order.hpp"

// Helper: assert best pointers are correct
static void AssertBestBidAsk(const Book& b, int expectedBestBid, int expectedBestAsk) {
    auto* bestBid = b.getHighestBuy();
    auto* bestAsk = b.getLowestSell();

    if (expectedBestBid == -1) {
        ASSERT_EQ(bestBid, nullptr);
    }
    else {
        ASSERT_NE(bestBid, nullptr);
        EXPECT_EQ(bestBid->getLimitPrice(), expectedBestBid);
    }

    if (expectedBestAsk == -1) {
        ASSERT_EQ(bestAsk, nullptr);
    }
    else {
        ASSERT_NE(bestAsk, nullptr);
        EXPECT_EQ(bestAsk->getLimitPrice(), expectedBestAsk);
    }
}

TEST(BookPhase2, BestBidAndAskUpdateOnInsertViaOrders) {
    Book b;

    // Add buy-side levels via orders
    b.addLimitOrder(1, true, 10, 100);
    b.addLimitOrder(2, true, 10, 101);
    b.addLimitOrder(3, true, 10, 99);

    // Add sell-side levels via orders
    b.addLimitOrder(4, false, 10, 105);
    b.addLimitOrder(5, false, 10, 103);
    b.addLimitOrder(6, false, 10, 110);

    AssertBestBidAsk(b, /*bestBid*/101, /*bestAsk*/103);

    // Sanity: maps find levels
    EXPECT_NE(b.searchLimitMaps(101, true), nullptr);
    EXPECT_NE(b.searchLimitMaps(103, false), nullptr);
    EXPECT_EQ(b.searchLimitMaps(101, false), nullptr); // no sell level at 101
}

TEST(BookPhase3, RestingOrdersUpdateSizeAndVolume) {
    Book b;

    b.addLimitOrder(1, true, 10, 100);
    b.addLimitOrder(2, true, 20, 100);
    b.addLimitOrder(3, true, 30, 100);

    Limit* lvl = b.searchLimitMaps(100, true);
    ASSERT_NE(lvl, nullptr);

    EXPECT_EQ(lvl->getSize(), 3);
    EXPECT_EQ(lvl->getTotalVolume(), 60);

    // Head should be first inserted order (FIFO)
    Order* head = lvl->getHeadOrder();
    ASSERT_NE(head, nullptr);
    EXPECT_EQ(head->getOrderId(), 1);

    // orderMap points to correct objects
    EXPECT_NE(b.searchOrderMap(2), nullptr);
    EXPECT_NE(b.searchOrderMap(3), nullptr);
}

TEST(BookPhase3, CancelHeadUpdatesHeadAndAggregates) {
    Book b;

    b.addLimitOrder(1, true, 10, 100);
    b.addLimitOrder(2, true, 20, 100);
    b.addLimitOrder(3, true, 30, 100);

    Limit* lvl = b.searchLimitMaps(100, true);
    ASSERT_NE(lvl, nullptr);
    ASSERT_NE(lvl->getHeadOrder(), nullptr);
    EXPECT_EQ(lvl->getHeadOrder()->getOrderId(), 1);

    b.cancelLimitOrder(1);

    // Order removed from orderMap
    EXPECT_EQ(b.searchOrderMap(1), nullptr);

    // Head should now be 2
    ASSERT_NE(lvl->getHeadOrder(), nullptr);
    EXPECT_EQ(lvl->getHeadOrder()->getOrderId(), 2);

    EXPECT_EQ(lvl->getSize(), 2);
    EXPECT_EQ(lvl->getTotalVolume(), 50);
}

TEST(BookPhase3, CancelMiddleKeepsHeadAndUpdatesAggregates) {
    Book b;

    b.addLimitOrder(1, true, 10, 100);
    b.addLimitOrder(2, true, 20, 100);
    b.addLimitOrder(3, true, 30, 100);

    Limit* lvl = b.searchLimitMaps(100, true);
    ASSERT_NE(lvl, nullptr);

    // Cancel middle
    b.cancelLimitOrder(2);

    // Head should still be 1
    ASSERT_NE(lvl->getHeadOrder(), nullptr);
    EXPECT_EQ(lvl->getHeadOrder()->getOrderId(), 1);

    EXPECT_EQ(lvl->getSize(), 2);
    EXPECT_EQ(lvl->getTotalVolume(), 40);

    EXPECT_EQ(b.searchOrderMap(2), nullptr);
    EXPECT_NE(b.searchOrderMap(1), nullptr);
    EXPECT_NE(b.searchOrderMap(3), nullptr);
}

TEST(BookPhase3, CancelTailUpdatesAggregatesAndKeepsHead) {
    Book b;

    b.addLimitOrder(1, true, 10, 100);
    b.addLimitOrder(2, true, 20, 100);
    b.addLimitOrder(3, true, 30, 100);

    Limit* lvl = b.searchLimitMaps(100, true);
    ASSERT_NE(lvl, nullptr);

    // Cancel tail
    b.cancelLimitOrder(3);

    // Head stays 1
    ASSERT_NE(lvl->getHeadOrder(), nullptr);
    EXPECT_EQ(lvl->getHeadOrder()->getOrderId(), 1);

    EXPECT_EQ(lvl->getSize(), 2);
    EXPECT_EQ(lvl->getTotalVolume(), 30);

    EXPECT_EQ(b.searchOrderMap(3), nullptr);
}

TEST(BookPhase3, ModifyMovesOrderToNewPriceLevel) {
    Book b;

    b.addLimitOrder(1, true, 10, 100);
    b.addLimitOrder(2, true, 20, 100);
    b.addLimitOrder(3, true, 30, 100);

    Limit* lvl100 = b.searchLimitMaps(100, true);
    ASSERT_NE(lvl100, nullptr);
    EXPECT_EQ(lvl100->getSize(), 3);
    EXPECT_EQ(lvl100->getTotalVolume(), 60);

    // Modify order 2 to price 101, qty 25
    b.modifyLimitOrder(2, 25, 101);

    // Old level updated
    EXPECT_EQ(lvl100->getSize(), 2);
    EXPECT_EQ(lvl100->getTotalVolume(), 40); // 60 - 20

    // New level exists and contains order 2
    Limit* lvl101 = b.searchLimitMaps(101, true);
    ASSERT_NE(lvl101, nullptr);

    EXPECT_EQ(lvl101->getSize(), 1);
    EXPECT_EQ(lvl101->getTotalVolume(), 25);

    Order* head101 = lvl101->getHeadOrder();
    ASSERT_NE(head101, nullptr);
    EXPECT_EQ(head101->getOrderId(), 2);

    // orderMap still has order 2
    EXPECT_NE(b.searchOrderMap(2), nullptr);

    // Best bid should now be 101
    AssertBestBidAsk(b, /*bestBid*/101, /*bestAsk*/-1);
}

TEST(BookPhase3, ModifyToZeroCancelsOrder) {
    Book b;

    b.addLimitOrder(1, true, 10, 100);
    b.addLimitOrder(2, true, 20, 100);

    Limit* lvl100 = b.searchLimitMaps(100, true);
    ASSERT_NE(lvl100, nullptr);

    b.modifyLimitOrder(2, 0, 100); // treat as cancel

    EXPECT_EQ(b.searchOrderMap(2), nullptr);
    EXPECT_EQ(lvl100->getSize(), 1);
    EXPECT_EQ(lvl100->getTotalVolume(), 10);
}

// Simple helper: best bid/ask prices (or -1 if none)
static int BestBid(const Book& b) {
    auto* p = b.getHighestBuy();
    return p ? p->getLimitPrice() : -1;
}
static int BestAsk(const Book& b) {
    auto* p = b.getLowestSell();
    return p ? p->getLimitPrice() : -1;
}

TEST(BookPhase4_Delete, DeleteOnlyBuyLevelMakesBestBidNull) {
    Book b;
    b.addLimitOrder(1, true, 10, 100);

    ASSERT_EQ(BestBid(b), 100);
    ASSERT_NE(b.searchLimitMaps(100, true), nullptr);

    b.cancelLimitOrder(1);

    EXPECT_EQ(BestBid(b), -1);
    EXPECT_EQ(b.searchLimitMaps(100, true), nullptr);
}

TEST(BookPhase4_Delete, DeleteOnlySellLevelMakesBestAskNull) {
    Book b;
    b.addLimitOrder(1, false, 10, 105);

    ASSERT_EQ(BestAsk(b), 105);
    ASSERT_NE(b.searchLimitMaps(105, false), nullptr);

    b.cancelLimitOrder(1);

    EXPECT_EQ(BestAsk(b), -1);
    EXPECT_EQ(b.searchLimitMaps(105, false), nullptr);
}

TEST(BookPhase4_Delete, DeleteBestBidPromotesNextBestBid) {
    Book b;
    b.addLimitOrder(1, true, 10, 100);
    b.addLimitOrder(2, true, 10, 101);
    b.addLimitOrder(3, true, 10, 99);

    ASSERT_EQ(BestBid(b), 101);

    // Cancel the only order at 101 => level 101 should be deleted
    b.cancelLimitOrder(2);

    EXPECT_EQ(BestBid(b), 100);
    EXPECT_EQ(b.searchLimitMaps(101, true), nullptr);
    EXPECT_NE(b.searchLimitMaps(100, true), nullptr);
    EXPECT_NE(b.searchLimitMaps(99, true), nullptr);
}

TEST(BookPhase4_Delete, DeleteBestAskPromotesNextBestAsk) {
    Book b;
    b.addLimitOrder(1, false, 10, 105);
    b.addLimitOrder(2, false, 10, 103);
    b.addLimitOrder(3, false, 10, 110);

    ASSERT_EQ(BestAsk(b), 103);

    // Cancel the only order at 103 => level 103 should be deleted
    b.cancelLimitOrder(2);

    EXPECT_EQ(BestAsk(b), 105);
    EXPECT_EQ(b.searchLimitMaps(103, false), nullptr);
    EXPECT_NE(b.searchLimitMaps(105, false), nullptr);
    EXPECT_NE(b.searchLimitMaps(110, false), nullptr);
}

TEST(BookPhase4_Delete, DeleteInternalBuyLevelDoesNotChangeBestBid) {
    Book b;
    // Levels: 99, 100, 101, 102. Best bid 102.
    b.addLimitOrder(1, true, 10, 99);
    b.addLimitOrder(2, true, 10, 100);
    b.addLimitOrder(3, true, 10, 101);
    b.addLimitOrder(4, true, 10, 102);

    ASSERT_EQ(BestBid(b), 102);

    // Remove internal level 100
    b.cancelLimitOrder(2);

    EXPECT_EQ(BestBid(b), 102);
    EXPECT_EQ(b.searchLimitMaps(100, true), nullptr);

    // Remaining levels still exist
    EXPECT_NE(b.searchLimitMaps(99, true), nullptr);
    EXPECT_NE(b.searchLimitMaps(101, true), nullptr);
    EXPECT_NE(b.searchLimitMaps(102, true), nullptr);
}

TEST(BookPhase4_Delete, DeleteRootLevelWithTwoChildrenStillKeepsTreeWorking) {
    Book b;

    // Make a situation where root likely has 2 children after insertions:
    // We don't care what the actual root pointer is, we care that deletion works.
    b.addLimitOrder(1, true, 10, 100);
    b.addLimitOrder(2, true, 10, 90);
    b.addLimitOrder(3, true, 10, 110);

    ASSERT_EQ(BestBid(b), 110);

    // Delete middle level 100 (often becomes root in AVL after balancing)
    b.cancelLimitOrder(1);

    // Still should have 90 and 110 levels
    EXPECT_EQ(b.searchLimitMaps(100, true), nullptr);
    EXPECT_NE(b.searchLimitMaps(90, true), nullptr);
    EXPECT_NE(b.searchLimitMaps(110, true), nullptr);

    // Best bid remains 110
    EXPECT_EQ(BestBid(b), 110);

    // Delete best bid level, then best bid becomes 90
    b.cancelLimitOrder(3);
    EXPECT_EQ(BestBid(b), 90);

    // Delete last
    b.cancelLimitOrder(2);
    EXPECT_EQ(BestBid(b), -1);
}

TEST(BookPhase4_Delete, DeletingBuyDoesNotAffectSellBestAskAndViceVersa) {
    Book b;
    b.addLimitOrder(1, true, 10, 100);
    b.addLimitOrder(2, true, 10, 101);

    b.addLimitOrder(3, false, 10, 105);
    b.addLimitOrder(4, false, 10, 103);

    ASSERT_EQ(BestBid(b), 101);
    ASSERT_EQ(BestAsk(b), 103);

    // Delete best bid
    b.cancelLimitOrder(2);
    EXPECT_EQ(BestBid(b), 100);
    EXPECT_EQ(BestAsk(b), 103); // should not change

    // Delete best ask
    b.cancelLimitOrder(4);
    EXPECT_EQ(BestAsk(b), 105);
    EXPECT_EQ(BestBid(b), 100); // should not change
}

TEST(BookPhase4_Delete, StressDeleteManyLevelsBuySide) {
    Book b;
    int id = 1;

    // Insert 200 distinct levels, 1 order each
    for (int p = 1; p <= 200; ++p) {
        b.addLimitOrder(id++, true, 1, p);
    }
    EXPECT_EQ(BestBid(b), 200);

    // Delete all even prices
    id = 1;
    for (int p = 1; p <= 200; ++p) {
        if (p % 2 == 0) {
            b.cancelLimitOrder(id);
        }
        id++;
    }
    EXPECT_EQ(BestBid(b), 199);

    // Delete remaining odd prices
    id = 1;
    for (int p = 1; p <= 200; ++p) {
        if (p % 2 == 1) {
            b.cancelLimitOrder(id);
        }
        id++;
    }
    EXPECT_EQ(BestBid(b), -1);
}



TEST(BookPhase5_Matching, MarketBuyConsumesLowestSellsFirst) {
    Book b;

    // Sell side: 103 (qty 10), 105 (qty 10)
    b.addLimitOrder(1, false, 10, 105);
    b.addLimitOrder(2, false, 10, 103);

    ASSERT_EQ(BestAsk(b), 103);
    ASSERT_NE(b.searchLimitMaps(103, false), nullptr);
    ASSERT_NE(b.searchLimitMaps(105, false), nullptr);

    // Market BUY 12 should:
    // - take all 10 at 103 (delete level 103)
    // - take 2 from 105 (leave 8 at 105)
    b.marketOrder(1000, true, 12);

    EXPECT_EQ(b.searchLimitMaps(103, false), nullptr);
    EXPECT_NE(b.searchLimitMaps(105, false), nullptr);
    EXPECT_EQ(BestAsk(b), 105);

    Limit* lvl105 = b.searchLimitMaps(105, false);
    ASSERT_NE(lvl105, nullptr);
    EXPECT_EQ(lvl105->getSize(), 1);
    EXPECT_EQ(lvl105->getTotalVolume(), 8);

    // executedOrdersCount should have increased by 1 (the 103 order fully filled)
    EXPECT_EQ(b.executedOrdersCount, 1);
}

TEST(BookPhase5_Matching, MarketSellConsumesHighestBuysFirst) {
    Book b;

    // Buy side: 101 (qty 10), 99 (qty 10)
    b.addLimitOrder(1, true, 10, 99);
    b.addLimitOrder(2, true, 10, 101);

    ASSERT_EQ(BestBid(b), 101);

    // Market SELL 15:
    // - take all 10 at 101 (delete level 101)
    // - take 5 from 99 (leave 5 at 99)
    b.marketOrder(2000, false, 15);

    EXPECT_EQ(b.searchLimitMaps(101, true), nullptr);
    EXPECT_NE(b.searchLimitMaps(99, true), nullptr);
    EXPECT_EQ(BestBid(b), 99);

    Limit* lvl99 = b.searchLimitMaps(99, true);
    ASSERT_NE(lvl99, nullptr);
    EXPECT_EQ(lvl99->getSize(), 1);
    EXPECT_EQ(lvl99->getTotalVolume(), 5);

    EXPECT_EQ(b.executedOrdersCount, 1);
}

TEST(BookPhase5_Matching, CrossingBuyLimitExecutesAndRestsRemainder) {
    Book b;

    // Sell side at 105 qty 10
    b.addLimitOrder(1, false, 10, 105);
    ASSERT_EQ(BestAsk(b), 105);

    // Buy limit 106 qty 15 crosses:
    // - fills 10 at 105 (delete sell level)
    // - rests remaining 5 at 106 as a buy order
    b.addLimitOrder(2, true, 15, 106);

    EXPECT_EQ(b.searchLimitMaps(105, false), nullptr);
    EXPECT_EQ(BestAsk(b), -1);

    // Buy side should have level 106 with 5 qty
    Limit* lvl106 = b.searchLimitMaps(106, true);
    ASSERT_NE(lvl106, nullptr);
    EXPECT_EQ(lvl106->getSize(), 1);
    EXPECT_EQ(lvl106->getTotalVolume(), 5);
    EXPECT_EQ(BestBid(b), 106);

    // Order 2 should exist in orderMap with qty 5 (resting remainder)
    Order* o2 = b.searchOrderMap(2);
    ASSERT_NE(o2, nullptr);
    EXPECT_EQ(o2->getQuantity(), 5);

    // executedOrdersCount increments by 1 (sell order fully filled)
    EXPECT_EQ(b.executedOrdersCount, 1);
}

TEST(BookPhase5_Matching, CrossingSellLimitExecutesAndRestsRemainder) {
    Book b;

    // Buy side at 101 qty 10
    b.addLimitOrder(1, true, 10, 101);
    ASSERT_EQ(BestBid(b), 101);

    // Sell limit 100 qty 12 crosses:
    // - fills 10 at 101 (delete buy level)
    // - rests remaining 2 at 100 (sell)
    b.addLimitOrder(2, false, 12, 100);

    EXPECT_EQ(b.searchLimitMaps(101, true), nullptr);
    EXPECT_EQ(BestBid(b), -1);

    Limit* lvl100 = b.searchLimitMaps(100, false);
    ASSERT_NE(lvl100, nullptr);
    EXPECT_EQ(lvl100->getSize(), 1);
    EXPECT_EQ(lvl100->getTotalVolume(), 2);
    EXPECT_EQ(BestAsk(b), 100);

    Order* o2 = b.searchOrderMap(2);
    ASSERT_NE(o2, nullptr);
    EXPECT_EQ(o2->getQuantity(), 2);

    EXPECT_EQ(b.executedOrdersCount, 1);
}

TEST(BookPhase5_Matching, LimitDoesNotTradePastItsLimitPrice) {
    Book b;

    // Sell book: 105 qty 10, 107 qty 10
    b.addLimitOrder(1, false, 10, 105);
    b.addLimitOrder(2, false, 10, 107);

    ASSERT_EQ(BestAsk(b), 105);

    // Buy limit at 106 qty 20:
    // - can trade with 105 (<=106) => fill 10
    // - must NOT trade with 107 (>106)
    // - remainder 10 should rest at 106
    b.addLimitOrder(3, true, 20, 106);

    // 105 should be gone
    EXPECT_EQ(b.searchLimitMaps(105, false), nullptr);

    // 107 should remain untouched
    Limit* lvl107 = b.searchLimitMaps(107, false);
    ASSERT_NE(lvl107, nullptr);
    EXPECT_EQ(lvl107->getTotalVolume(), 10);
    EXPECT_EQ(BestAsk(b), 107);

    // buy side should have level 106 with qty 10
    Limit* lvl106 = b.searchLimitMaps(106, true);
    ASSERT_NE(lvl106, nullptr);
    EXPECT_EQ(lvl106->getTotalVolume(), 10);
    EXPECT_EQ(BestBid(b), 106);

    // executedOrdersCount increments by 1 (sell order at 105 fully filled)
    EXPECT_EQ(b.executedOrdersCount, 1);
}

TEST(BookPhase5_Matching, PartialFillKeepsRestingOrderAliveWithReducedQuantity) {
    Book b;

    // One resting sell order at 105 qty 10
    b.addLimitOrder(1, false, 10, 105);

    // Market buy 3 => partially fill that order, should remain with qty 7
    b.marketOrder(999, true, 3);

    // Level still exists
    Limit* lvl105 = b.searchLimitMaps(105, false);
    ASSERT_NE(lvl105, nullptr);
    EXPECT_EQ(lvl105->getSize(), 1);
    EXPECT_EQ(lvl105->getTotalVolume(), 7);

    // Order should still exist and have qty 7
    Order* o1 = b.searchOrderMap(1);
    ASSERT_NE(o1, nullptr);
    EXPECT_EQ(o1->getQuantity(), 7);

    // No full execution happened
    EXPECT_EQ(b.executedOrdersCount, 0);
}

TEST(BookPhase5_Matching, MarketOrderBiggerThanBookConsumesAllAndStops) {
    Book b;

    // Sell side total 15
    b.addLimitOrder(1, false, 5, 103);
    b.addLimitOrder(2, false, 10, 105);

    ASSERT_EQ(BestAsk(b), 103);

    // Market buy 100 should consume everything and then stop cleanly
    b.marketOrder(123, true, 100);

    EXPECT_EQ(BestAsk(b), -1);
    EXPECT_EQ(b.searchLimitMaps(103, false), nullptr);
    EXPECT_EQ(b.searchLimitMaps(105, false), nullptr);

    // Both sell orders fully filled => 2 executed
    EXPECT_EQ(b.executedOrdersCount, 2);
}

TEST(BookPhase6_Stop, AddStopOrderCreatesStopLevelAndOrder) {
    Book b;

    b.addStopOrder(1, true, 10, 120);

    Limit* lvl = b.searchStopMap(120, true);
    ASSERT_NE(lvl, nullptr);
    EXPECT_EQ(lvl->getLimitPrice(), 120);
    EXPECT_EQ(lvl->getBuyOrSell(), true);
    EXPECT_EQ(lvl->getSize(), 1);
    EXPECT_EQ(lvl->getTotalVolume(), 10);

    Order* o = b.searchOrderMap(1);
    ASSERT_NE(o, nullptr);
    EXPECT_EQ(o->getQuantity(), 10);
    EXPECT_EQ(o->getBuyOrSell(), true);
    EXPECT_EQ(o->getLimit(), 120);   // in Phase 6 we store stopPrice in Order::limit
    EXPECT_EQ(o->getParentLimit(), lvl);
}

TEST(BookPhase6_Stop, CancelStopOrderDeletesOrderAndEmptyLevel) {
    Book b;

    b.addStopOrder(1, false, 7, 80);
    ASSERT_NE(b.searchStopMap(80, false), nullptr);

    b.cancelStopOrder(1);

    EXPECT_EQ(b.searchOrderMap(1), nullptr);
    EXPECT_EQ(b.searchStopMap(80, false), nullptr);
}

TEST(BookPhase6_Stop, CancelOneOfTwoOrdersKeepsStopLevel) {
    Book b;

    b.addStopOrder(1, true, 5, 100);
    b.addStopOrder(2, true, 7, 100);

    Limit* lvl = b.searchStopMap(100, true);
    ASSERT_NE(lvl, nullptr);
    EXPECT_EQ(lvl->getSize(), 2);
    EXPECT_EQ(lvl->getTotalVolume(), 12);

    b.cancelStopOrder(1);

    lvl = b.searchStopMap(100, true);
    ASSERT_NE(lvl, nullptr);
    EXPECT_EQ(lvl->getSize(), 1);
    EXPECT_EQ(lvl->getTotalVolume(), 7);
    EXPECT_EQ(b.searchOrderMap(1), nullptr);

    Order* o2 = b.searchOrderMap(2);
    ASSERT_NE(o2, nullptr);
    EXPECT_EQ(o2->getQuantity(), 7);
}

TEST(BookPhase6_Stop, ModifyStopOrderSamePriceChangesQuantity) {
    Book b;

    b.addStopOrder(1, false, 10, 95);

    b.modifyStopOrder(1, 4, 95);

    Order* o = b.searchOrderMap(1);
    ASSERT_NE(o, nullptr);
    EXPECT_EQ(o->getQuantity(), 4);

    Limit* lvl = b.searchStopMap(95, false);
    ASSERT_NE(lvl, nullptr);
    EXPECT_EQ(lvl->getSize(), 1);
    EXPECT_EQ(lvl->getTotalVolume(), 4);
}

TEST(BookPhase6_Stop, ModifyStopOrderMovesBetweenStopPrices) {
    Book b;

    b.addStopOrder(1, true, 10, 120);
    ASSERT_NE(b.searchStopMap(120, true), nullptr);

    // Move to a different stop price
    b.modifyStopOrder(1, 10, 130);

    EXPECT_EQ(b.searchStopMap(120, true), nullptr);

    Limit* lvlNew = b.searchStopMap(130, true);
    ASSERT_NE(lvlNew, nullptr);
    EXPECT_EQ(lvlNew->getSize(), 1);
    EXPECT_EQ(lvlNew->getTotalVolume(), 10);

    Order* o = b.searchOrderMap(1);
    ASSERT_NE(o, nullptr);
    EXPECT_EQ(o->getLimit(), 130);
}

TEST(BookPhase6_Stop, ModifyStopOrderWithZeroQuantityActsAsCancel) {
    Book b;

    b.addStopOrder(1, false, 10, 90);
    ASSERT_NE(b.searchStopMap(90, false), nullptr);

    b.modifyStopOrder(1, 0, 90);

    EXPECT_EQ(b.searchOrderMap(1), nullptr);
    EXPECT_EQ(b.searchStopMap(90, false), nullptr);
}

TEST(BookPhase6_Stop, TwoSidesSameStopPriceAllowedWithTwoMaps) {
    Book b;

    // Same numeric stopPrice, different sides. Should both exist.
    b.addStopOrder(1, true, 5, 100);
    b.addStopOrder(2, false, 7, 100);

    EXPECT_NE(b.searchStopMap(100, true), nullptr);
    EXPECT_NE(b.searchStopMap(100, false), nullptr);

    b.cancelStopOrder(1);
    EXPECT_EQ(b.searchStopMap(100, true), nullptr);
    EXPECT_NE(b.searchStopMap(100, false), nullptr);

    b.cancelStopOrder(2);
    EXPECT_EQ(b.searchStopMap(100, false), nullptr);
}

TEST(BookPhase6_Stop, StopTreeHandlesManyLevels_InsertAndDelete) {
    Book b;
    int id = 1;

    // Insert many distinct stop-buy levels
    for (int p = 100; p < 200; ++p) {
        b.addStopOrder(id++, true, 1, p);
    }

    // Verify a few exist
    EXPECT_NE(b.searchStopMap(100, true), nullptr);
    EXPECT_NE(b.searchStopMap(150, true), nullptr);
    EXPECT_NE(b.searchStopMap(199, true), nullptr);

    // Cancel all => all stop levels should be removed
    for (int orderId = 1; orderId < id; ++orderId) {
        b.cancelStopOrder(orderId);
    }

    EXPECT_EQ(b.searchStopMap(100, true), nullptr);
    EXPECT_EQ(b.searchStopMap(150, true), nullptr);
    EXPECT_EQ(b.searchStopMap(199, true), nullptr);
}

TEST(BookPhase7_LimitRefactor, CrossingLimitFullyFills_NoRestingOrderCreated) {
    Book b;

    // Make book: sells at 100 with qty 10
    b.addLimitOrder(1, false, 10, 100);
    ASSERT_EQ(BestAsk(b), 100);

    // Aggressive buy limit crosses and fully fills 7
    b.addLimitOrder(2, true, 7, 105);

    // Sell level still exists with remaining 3
    EXPECT_EQ(BestAsk(b), 100);
    auto* lvl = b.searchLimitMaps(100, false);
    ASSERT_NE(lvl, nullptr);
    EXPECT_EQ(lvl->getTotalVolume(), 3);

    // Incoming orderId=2 should NOT be resting (fully executed)
    EXPECT_EQ(b.searchOrderMap(2), nullptr);
}

TEST(BookPhase7_LimitRefactor, CrossingLimitPartiallyFills_RestsLeftoverAtLimitPrice) {
    Book b;

    // Sells at 100 qty 5
    b.addLimitOrder(1, false, 5, 100);
    ASSERT_EQ(BestAsk(b), 100);

    // Buy limit at 101 wants 12: crosses 5 and rests 7 at 101
    b.addLimitOrder(2, true, 12, 101);

    // Sell side emptied
    EXPECT_EQ(b.searchLimitMaps(100, false), nullptr);
    EXPECT_EQ(BestAsk(b), -1);

    // Buy side should have a resting order at 101 qty 7
    EXPECT_EQ(BestBid(b), 101);
    auto* buyLvl = b.searchLimitMaps(101, true);
    ASSERT_NE(buyLvl, nullptr);
    EXPECT_EQ(buyLvl->getTotalVolume(), 7);

    Order* o = b.searchOrderMap(2);
    ASSERT_NE(o, nullptr);
    EXPECT_EQ(o->getQuantity(), 7);
    EXPECT_EQ(o->getLimit(), 101);
}

TEST(BookPhase7_LimitRefactor, NonCrossingLimitRestsEntireQuantity) {
    Book b;

    // Best ask is 110
    b.addLimitOrder(1, false, 4, 110);
    ASSERT_EQ(BestAsk(b), 110);

    // Buy limit at 100 does not cross -> rests at 100
    b.addLimitOrder(2, true, 6, 100);

    EXPECT_EQ(BestBid(b), 100);
    auto* lvl = b.searchLimitMaps(100, true);
    ASSERT_NE(lvl, nullptr);
    EXPECT_EQ(lvl->getTotalVolume(), 6);
}

// -----------------------------
// Phase 7B: Stop-Limit CRUD (stored in stop trees)
// stopPrice implicit from parent stop level
// order->getLimit() == limitPrice (non-zero) means stop-limit
// -----------------------------

TEST(BookPhase7_StopLimit, AddStopLimitOrderCreatesStopLevelAndStoresLimitPriceInOrder) {
    Book b;

    b.addStopLimitOrder(10, true, 8, 123, 150); // id=10 buy qty=8 limit=123 stop=150

    Order* o = b.searchOrderMap(10);
    ASSERT_NE(o, nullptr);
    EXPECT_EQ(o->getBuyOrSell(), true);
    EXPECT_EQ(o->getQuantity(), 8);
    EXPECT_EQ(o->getLimit(), 123); // limitPrice stored here

    Limit* stopLvl = o->getParentLimit();
    ASSERT_NE(stopLvl, nullptr);
    EXPECT_EQ(stopLvl->getBuyOrSell(), true);
    EXPECT_EQ(stopLvl->getLimitPrice(), 150); // stopPrice is the stop level key
    EXPECT_EQ(stopLvl->getSize(), 1);
    EXPECT_EQ(stopLvl->getTotalVolume(), 8);

    // Side-aware stop map lookup should find it
    EXPECT_EQ(b.searchStopMap(150, true), stopLvl);
}

TEST(BookPhase7_StopLimit, CancelStopLimitOrderDeletesEmptyStopLevel) {
    Book b;

    b.addStopLimitOrder(10, false, 5, 90, 80);
    ASSERT_NE(b.searchStopMap(80, false), nullptr);

    b.cancelStopLimitOrder(10);

    EXPECT_EQ(b.searchOrderMap(10), nullptr);
    EXPECT_EQ(b.searchStopMap(80, false), nullptr);
}

TEST(BookPhase7_StopLimit, ModifyStopLimitOrderMovesStopPriceAndUpdatesLimitPrice) {
    Book b;

    b.addStopLimitOrder(10, true, 10, 120, 150);
    ASSERT_NE(b.searchStopMap(150, true), nullptr);

    b.modifyStopLimitOrder(10, 7, 125, 160);

    // old stop level should be gone (it had only one order)
    EXPECT_EQ(b.searchStopMap(150, true), nullptr);

    // new stop level exists
    auto* newLvl = b.searchStopMap(160, true);
    ASSERT_NE(newLvl, nullptr);
    EXPECT_EQ(newLvl->getSize(), 1);
    EXPECT_EQ(newLvl->getTotalVolume(), 7);

    // order updated
    Order* o = b.searchOrderMap(10);
    ASSERT_NE(o, nullptr);
    EXPECT_EQ(o->getQuantity(), 7);
    EXPECT_EQ(o->getLimit(), 125);
    EXPECT_EQ(o->getParentLimit(), newLvl);
}

TEST(BookPhase7_StopLimit, ModifyStopLimitOrderWithZeroQtyCancels) {
    Book b;

    b.addStopLimitOrder(10, false, 6, 95, 85);
    ASSERT_NE(b.searchStopMap(85, false), nullptr);

    b.modifyStopLimitOrder(10, 0, 95, 85);

    EXPECT_EQ(b.searchOrderMap(10), nullptr);
    EXPECT_EQ(b.searchStopMap(85, false), nullptr);
}

// -----------------------------
// Phase 7C: Manual conversion (no Phase 8 triggering yet)
// stopLimitOrdertoLimitOrder detaches stop-limit and activates it via addLimitOrder
// -----------------------------

TEST(BookPhase7_StopLimitConversion, ConvertsToActiveLimitAndRestsIfNotCrossing) {
    Book b;

    // No active sells. A converted buy limit should simply rest.
    b.addStopLimitOrder(10, true, 9, 101, 150);

    Order* o = b.searchOrderMap(10);
    ASSERT_NE(o, nullptr);

    // Convert manually (simulate trigger)
    b.stopLimitOrdertoLimitOrder(o, true);

    // After conversion, it should be an active limit order at 101
    EXPECT_EQ(b.searchStopMap(150, true), nullptr); // stop level should be empty and deleted
    EXPECT_EQ(BestBid(b), 101);

    Order* live = b.searchOrderMap(10);
    ASSERT_NE(live, nullptr);
    EXPECT_EQ(live->getQuantity(), 9);
    EXPECT_EQ(live->getLimit(), 101);
    EXPECT_NE(live->getParentLimit(), nullptr);
    EXPECT_EQ(live->getParentLimit()->getLimitPrice(), 101);
}

TEST(BookPhase7_StopLimitConversion, ConvertsToActiveLimitAndCrossesImmediately) {
    Book b;

    // Active sells at 100 qty 5
    b.addLimitOrder(1, false, 5, 100);
    ASSERT_EQ(BestAsk(b), 100);

    // Stop-limit buy: qty 8, limit 105, stop 150 (not triggered here, we will manually convert)
    b.addStopLimitOrder(10, true, 8, 105, 150);
    Order* o = b.searchOrderMap(10);
    ASSERT_NE(o, nullptr);

    // Manual trigger conversion
    b.stopLimitOrdertoLimitOrder(o, true);

    // It should cross 5 at 100 and rest 3 at 105
    EXPECT_EQ(BestAsk(b), -1); // sell side emptied
    EXPECT_EQ(BestBid(b), 105);

    auto* buyLvl = b.searchLimitMaps(105, true);
    ASSERT_NE(buyLvl, nullptr);
    EXPECT_EQ(buyLvl->getTotalVolume(), 3);

    Order* live = b.searchOrderMap(10);
    ASSERT_NE(live, nullptr);
    EXPECT_EQ(live->getQuantity(), 3);
    EXPECT_EQ(live->getLimit(), 105);
}

static int LowestStopBuy(const Book& b) {
    auto* p = b.getLowestStopBuy();
    return p ? p->getLimitPrice() : -1;
}
static int HighestStopSell(const Book& b) {
    auto* p = b.getHighestStopSell();
    return p ? p->getLimitPrice() : -1;
}
// Helper: confirm stop order is still parked at stop level (inactive)
static void ExpectStopOrderAt(Book& b, int orderId, int stopPrice, bool side) {
    Order* o = b.searchOrderMap(orderId);
    ASSERT_NE(o, nullptr);
    ASSERT_NE(o->getParentLimit(), nullptr);
    EXPECT_EQ(o->getParentLimit()->getLimitPrice(), stopPrice);
    EXPECT_EQ(o->getBuyOrSell(), side);
}

// Helper: confirm stop level is gone (map lookup null)
static void ExpectNoStopLevel(Book& b, int stopPrice, bool side) {
    EXPECT_EQ(b.searchStopMap(stopPrice, side), nullptr);
}

// Helper: force lastTradePrice update by creating a real trade at a known price.
// We do that by placing a 1-lot resting order at px, then crossing it with a 1-lot aggressive order.
static void ForceTradeAt(Book& b, int px) {
    // resting sell at px
    b.addLimitOrder(9001, false, 1, px);
    // cross with buy
    b.addLimitOrder(9002, true, 1, px + 1000);
}

static void ForceTradeAtSell(Book& b, int px) {
    // resting buy at px
    b.addLimitOrder(9001, true, 1, px);
    // cross with sell
    b.addLimitOrder(9002, false, 1, px - 1000);
}

// ------------------------------------
// Phase 8.0: No trade yet => no triggers
// ------------------------------------

TEST(BookPhase8, NoTradeYet_StopDoesNotTrigger) {
    Book b;

    b.addStopOrder(10, true, 5, 100);
    ExpectStopOrderAt(b, 10, 100, true);

    // No trades yet => should still be in stop book
    EXPECT_NE(b.searchStopMap(100, true), nullptr);
}

// ------------------------------------
// Phase 8.1: Stop Market triggers
// ------------------------------------

TEST(BookPhase8_StopMarket, StopBuyTriggersAfterTradeExecutesAsMarket) {
    Book b;

    // Liquidity: sells 100 x10
    b.addLimitOrder(1, false, 10, 100);
    ASSERT_EQ(BestAsk(b), 100);

    // stop-market buy stop=100 qty=6  (limit must be 0 in Order)
    b.addStopOrder(10, true, 6, 100);
    ExpectStopOrderAt(b, 10, 100, true);

    // Create trade at 100 => triggers stop-buy
    b.addLimitOrder(2, true, 1, 1000); // crosses 100

    // stop buy should consume 6 more at 100 => total consumed 7 => remaining 3
    auto* lvl = b.searchLimitMaps(100, false);
    ASSERT_NE(lvl, nullptr);
    EXPECT_EQ(lvl->getTotalVolume(), 3);

    // stop order removed and stop level deleted (it had only 1 order)
    EXPECT_EQ(b.searchOrderMap(10), nullptr);
    ExpectNoStopLevel(b, 100, true);
}

TEST(BookPhase8_StopMarket, StopSellTriggersAfterTradeExecutesAsMarket) {
    Book b;

    // Liquidity: buys 100 x10
    b.addLimitOrder(1, true, 10, 100);
    ASSERT_EQ(BestBid(b), 100);

    // stop-market sell stop=100 qty=6
    b.addStopOrder(10, false, 6, 100);
    ExpectStopOrderAt(b, 10, 100, false);

    // Create trade at 100 => triggers stop-sell
    b.addLimitOrder(2, false, 1, -1000); // crosses 100

    // total consumed 7 => remaining 3
    auto* lvl = b.searchLimitMaps(100, true);
    ASSERT_NE(lvl, nullptr);
    EXPECT_EQ(lvl->getTotalVolume(), 3);

    EXPECT_EQ(b.searchOrderMap(10), nullptr);
    ExpectNoStopLevel(b, 100, false);
}

// ------------------------------------
// Phase 8.2: Stop Limit triggers (convert to active limit)
// ------------------------------------

TEST(BookPhase8_StopLimit, StopLimitBuyTriggers_ConvertsAndRestsIfNotCrossing) {
    Book b;

    // Stop-limit buy: stop=100, limit=101, qty=5
    b.addStopLimitOrder(10, true, 5, 101, 100);
    ExpectStopOrderAt(b, 10, 100, true);

    // Create trade at 100 to trigger
    ForceTradeAt(b, 100);

    // Stop level should be gone
    ExpectNoStopLevel(b, 100, true);

    // Active limit should now rest at 101 (no sells left)
    EXPECT_EQ(BestBid(b), 101);
    Order* live = b.searchOrderMap(10);
    ASSERT_NE(live, nullptr);
    EXPECT_EQ(live->getLimit(), 101);
    EXPECT_EQ(live->getQuantity(), 5);
    ASSERT_NE(live->getParentLimit(), nullptr);
    EXPECT_EQ(live->getParentLimit()->getLimitPrice(), 101);
}

TEST(BookPhase8_StopLimit, StopLimitBuyTriggers_ConvertsAndCrossesImmediately) {
    Book b;

    // Provide sell liquidity at 100 x6
    b.addLimitOrder(1, false, 6, 100);

    // Stop-limit buy: stop=100, limit=105, qty=8
    b.addStopLimitOrder(10, true, 8, 105, 100);
    ExpectStopOrderAt(b, 10, 100, true);

    // Trigger at 100 by buying 1 (resting sells exist)
    b.addLimitOrder(2, true, 1, 1000);

    // After trigger, stop-limit converts to buy limit 105:
    // remaining sell at 100 after id=2 is 5, consumed => rest 3 at 105
    EXPECT_EQ(b.searchLimitMaps(100, false), nullptr);
    EXPECT_EQ(BestAsk(b), -1);

    EXPECT_EQ(BestBid(b), 105);
    auto* buyLvl = b.searchLimitMaps(105, true);
    ASSERT_NE(buyLvl, nullptr);
    EXPECT_EQ(buyLvl->getTotalVolume(), 3);

    Order* live = b.searchOrderMap(10);
    ASSERT_NE(live, nullptr);
    EXPECT_EQ(live->getLimit(), 105);
    EXPECT_EQ(live->getQuantity(), 3);

    ExpectNoStopLevel(b, 100, true);
}

TEST(BookPhase8_StopLimit, StopLimitSellTriggers_ConvertsAndCrossesImmediately) {
    Book b;

    // Provide buy liquidity at 100 x6
    b.addLimitOrder(1, true, 6, 100);

    // Stop-limit sell: stop=100, limit=95, qty=8
    b.addStopLimitOrder(10, false, 8, 95, 100);
    ExpectStopOrderAt(b, 10, 100, false);

    // Trigger trade at 100 by selling 1
    b.addLimitOrder(2, false, 1, -1000);

    // Remaining buy at 100 is 5. Converted sell limit 95 crosses 100 => rest 3 at 95.
    EXPECT_EQ(b.searchLimitMaps(100, true), nullptr);

    EXPECT_EQ(BestBid(b), 95);
    auto* sellLvl = b.searchLimitMaps(95, false);
    ASSERT_NE(sellLvl, nullptr);
    EXPECT_EQ(sellLvl->getTotalVolume(), 3);

    Order* live = b.searchOrderMap(10);
    ASSERT_NE(live, nullptr);
    EXPECT_EQ(live->getLimit(), 95);
    EXPECT_EQ(live->getQuantity(), 3);

    ExpectNoStopLevel(b, 100, false);
}

// ------------------------------------
// Phase 8.3: Multiple stop levels trigger ordering
// ------------------------------------

TEST(BookPhase8_Stop, MultipleStopBuyLevelsTriggerInAscendingOrder) {
    Book b;

    // Big sell liquidity so stop-buys can execute without running out
    b.addLimitOrder(1, false, 50, 100);

    // stop-buys at 98, 100, 105
    b.addStopOrder(10, true, 1, 98);
    b.addStopOrder(11, true, 1, 100);
    b.addStopOrder(12, true, 1, 105);

    // Trade at 100 triggers 98 & 100, not 105 (since lastTradePrice=100)
    b.addLimitOrder(2, true, 1, 1000);

    EXPECT_EQ(b.searchOrderMap(10), nullptr);
    EXPECT_EQ(b.searchOrderMap(11), nullptr);
    EXPECT_NE(b.searchOrderMap(12), nullptr);

    ExpectNoStopLevel(b, 98, true);
    ExpectNoStopLevel(b, 100, true);
    EXPECT_NE(b.searchStopMap(105, true), nullptr);

    // Now create trade at 110 to trigger remaining 105
    b.addLimitOrder(3, false, 1, 110);   // add resting? (sell at 110)
    b.addLimitOrder(4, true, 1, 9999);   // trade at 110 triggers stop 105

    EXPECT_EQ(b.searchOrderMap(12), nullptr);
    ExpectNoStopLevel(b, 105, true);
}

TEST(BookPhase8_Stop, MultipleStopSellLevelsTriggerInDescendingOrder) {
    Book b;

    // Big buy liquidity
    b.addLimitOrder(1, true, 50, 100);

    // stop-sells at 105, 100, 95
    b.addStopOrder(10, false, 1, 105);
    b.addStopOrder(11, false, 1, 100);
    b.addStopOrder(12, false, 1, 95);

    // Trade at 100 triggers 105 & 100, not 95 (since lastTradePrice=100 <= stopPrice)
    b.addLimitOrder(2, false, 1, -1000);

    EXPECT_EQ(b.searchOrderMap(10), nullptr);
    EXPECT_EQ(b.searchOrderMap(11), nullptr);
    EXPECT_NE(b.searchOrderMap(12), nullptr);

    ExpectNoStopLevel(b, 105, false);
    ExpectNoStopLevel(b, 100, false);
    EXPECT_NE(b.searchStopMap(95, false), nullptr);

    // Now trade at 90 to trigger 95 (since lastTradePrice=90 <= 95)
    b.addLimitOrder(3, true, 1, 90);     // resting buy at 90
    b.addLimitOrder(4, false, 1, -9999); // trade at 90 triggers stop 95

    EXPECT_EQ(b.searchOrderMap(12), nullptr);
    ExpectNoStopLevel(b, 95, false);
}

// ------------------------------------
// Phase 8.4: Cascade trigger (stop->trade updates lastTradePrice->triggers more)
// ------------------------------------

TEST(BookPhase8_StopCascade, StopBuyCascadeTriggersMoreThanOneInOneGo) {
    Book b;

    // Setup:
    // - first trade at 100 triggers stop-buy at 100 (qty 3)
    // - those market buys consume at 110 => lastTradePrice becomes 110
    // - that should trigger stop-buy at 110 (qty 2) in same stop execution loop

    // Liquidity: sell 100 x1 (to make initial trade), sell 110 x5 (for stops)
    b.addLimitOrder(1, false, 1, 100);
    b.addLimitOrder(2, false, 5, 110);

    // Stops
    b.addStopOrder(10, true, 3, 100);
    b.addStopOrder(11, true, 2, 110);

    // Initial trade at 100
    b.addLimitOrder(3, true, 1, 9999);

    // Both stops should have fired, consuming 5 @110 => that level gone
    EXPECT_EQ(b.searchLimitMaps(110, false), nullptr);

    EXPECT_EQ(b.searchOrderMap(10), nullptr);
    EXPECT_EQ(b.searchOrderMap(11), nullptr);
    ExpectNoStopLevel(b, 100, true);
    ExpectNoStopLevel(b, 110, true);
}
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}