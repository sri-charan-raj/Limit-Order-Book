#ifndef GENERATEORDERS_HPP
#define GENERATEORDERS_HPP

#include <random>

class TradingEngine;

class OrderSimulator {
private:
    TradingEngine* book;
    int orderId = 11001;

    // Seed for random number generation
    std::random_device rd;
    std::mt19937 gen;

    void market();
    void addLimit();
    void cancelLimit();
    void modifyLimit();
    void addLimitMarket();
    void addStop();
    void cancelStop();
    void modifyStop();
    void addStopLimit();
    void cancelStopLimit();
    void modifyStopLimit();

public:
    OrderSimulator(TradingEngine* book);
    void createInitialOrders(int numberOfOrders, int centreOfBook);
    void createOrders(int numberOfOrders);
};

#endif