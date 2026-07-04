#ifndef BOOK_HPP
#define BOOK_HPP

#include "MemoryManager.hpp"
#include "Order.hpp"
#include "PriceLevel.hpp"
#include <unordered_map>
#include <vector>
#include <random>
#include <unordered_set>

class TradingEngine {
private:
    MemoryManager<Order> orderPool_;
    MemoryManager<PriceLevel> levelPool_;

    PriceLevel *bidTree;
    PriceLevel *askTree;
    PriceLevel *bestAsk;
    PriceLevel *bestBid;

    PriceLevel *stopBidTree;
    PriceLevel *stopAskTree;
    PriceLevel *highestStopAsk;
    PriceLevel *lowestStopBid;

    std::unordered_map<int, Order*> orderMap;
    std::unordered_map<int, PriceLevel*> bidLevelMap;
    std::unordered_map<int, PriceLevel*> askLevelMap;
    std::unordered_map<int, PriceLevel*> stopOrderMap;

    void addLimit(int levelPrice, bool isBid);
    void addStop(int stopPrice, bool isBid);
    PriceLevel* insert(PriceLevel* root, PriceLevel* priceLimit, PriceLevel* parent=nullptr);
    PriceLevel* insertStop(PriceLevel* root, PriceLevel* priceLimit, PriceLevel* parent=nullptr);
    void updateBookEdgeInsert(PriceLevel* newLimit);
    void updateStopBookEdgeInsert(PriceLevel* newStop);
    void updateBookEdgeRemove(PriceLevel* priceLimit);
    void updateStopBookEdgeRemove(PriceLevel* stopLevel);
    void changeBookRoots(PriceLevel* priceLimit);
    void changeStopBookRoots(PriceLevel* stopLevel);
    void deleteLimit(PriceLevel* priceLimit);
    void deleteStopLevel(PriceLevel* priceLimit);
    void deleteFromOrderMap(int orderId);
    void deleteFromLimitMaps(int LimitPrice, bool isBid);
    void deleteFromStopMap(int StopPrice);
    int priceLimitOrderAsMarketOrder(int orderId, bool isBid, int quantity, int levelPrice);
    int stopOrderAsMarketOrder(int orderId, bool isBid, int quantity, int stopPrice);
    int existingOrderAsMarketOrder(Order* headOrder, bool isBid);
    int stopLimitOrderAsLimitOrder(int orderId, bool isBid, int quantity, int levelPrice, int stopPrice);
    void executeStopOrders(bool isBid);
    void stopLimitOrderToLimitOrder(Order* headOrder, bool isBid);
    void marketOrderHelper(int orderId, bool isBid, int quantity);

    // Functions to balance AVL tree
    void updateLimitHeight(PriceLevel* priceLimit);
    int priceLimitHeightDifference(PriceLevel* priceLimit);
    PriceLevel* rr_rotate(PriceLevel* priceLimit);
    PriceLevel* ll_rotate(PriceLevel* priceLimit);
    PriceLevel* lr_rotate(PriceLevel* priceLimit);
    PriceLevel* rl_rotate(PriceLevel* priceLimit);
    PriceLevel* balance(PriceLevel* priceLimit);
    PriceLevel* rr_rotateStop(PriceLevel* priceLimit);
    PriceLevel* ll_rotateStop(PriceLevel* priceLimit);
    PriceLevel* lr_rotateStop(PriceLevel* priceLimit);
    PriceLevel* rl_rotateStop(PriceLevel* priceLimit);
    PriceLevel* balanceStop(PriceLevel* priceLimit);

public:
    TradingEngine();
    ~TradingEngine();

    // Counts used in order book perforamce visualisations
    int executedOrdersCount=0;
    int AVLTreeBalanceCount=0;

    // Getter and setter functions
    PriceLevel* getBuyTree() const;
    PriceLevel* getSellTree() const;
    PriceLevel* getLowestSell() const;
    PriceLevel* getHighestBuy() const;
    PriceLevel* getStopBuyTree() const;
    PriceLevel* getStopSellTree() const;
    PriceLevel* getHighestStopSell() const;
    PriceLevel* getLowestStopBuy() const;

    // Functions for different types of orders
    void marketOrder(int orderId, bool isBid, int quantity);
    void addLimitOrder(int orderId, bool isBid, int quantity, int levelPrice);
    void cancelLimitOrder(int orderId);
    void modifyLimitOrder(int orderId, int newShares, int newLimit);
    void addStopOrder(int orderId, bool isBid, int quantity, int stopPrice);
    void cancelStopOrder(int orderId);
    void modifyStopOrder(int orderId, int newShares, int newStopPrice);
    void addStopLimitOrder(int orderId, bool isBid, int quantity, int levelPrice, int stopPrice);
    void cancelStopLimitOrder(int orderId);
    void modifyStopLimitOrder(int orderId, int newShares, int newLimitPrice, int newStopPrice);

    // Functions that needed to be public for testing purposes
    int getLimitHeight(PriceLevel* priceLimit) const;
    Order* searchOrderMap(int orderId) const;
    PriceLevel* searchLimitMaps(int levelPrice, bool isBid) const;
    PriceLevel* searchStopMap(int stopPrice) const;

    // Functions for visualising the order book
    void printLimit(int levelPrice, bool isBid) const;
    void printOrder(int orderId) const;
    void printBookEdges() const;
    void printOrderBook() const;
    std::vector<int> inOrderTreeTraversal(PriceLevel* root) const;
    std::vector<int> preOrderTreeTraversal(PriceLevel* root) const;
    std::vector<int> postOrderTreeTraversal(PriceLevel* root) const;

    // Functions and data structures needed for generating sample data
    Order* getRandomOrder(int key, std::mt19937 gen) const;
    std::unordered_set<Order*> priceLimitOrders;
    std::unordered_set<Order*> stopOrders;
    std::unordered_set<Order*> stopLimitOrders;
};

#endif