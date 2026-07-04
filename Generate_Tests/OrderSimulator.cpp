#include "OrderSimulator.hpp"
#include "../core/TradingEngine.hpp"
#include "../core/PriceLevel.hpp"
#include "../core/Order.hpp"

#include <iostream>
#include <sstream>
#include <string>
#include <random>
#include <algorithm>
#include <functional>

OrderSimulator::OrderSimulator(TradingEngine* _book) : book(_book), gen(rd()) {}

void OrderSimulator::market()
{
    std::uniform_int_distribution<> quantityDist(1, 1000);
    std::uniform_int_distribution<> isBidDist(0, 1);

    int quantity = quantityDist(gen);
    bool isBid = isBidDist(gen);

    book->marketOrder(orderId, isBid, quantity);
    orderId ++;
}

void OrderSimulator::addLimit()
{
    std::uniform_int_distribution<> quantityDist(1, 1000);
    std::normal_distribution<> levelPriceDist(300, 50);
    std::uniform_int_distribution<> isBidDist(0, 1);


    int quantity = quantityDist(gen);
    bool isBid = isBidDist(gen);
    int levelPrice;

    if (isBid)
    {
        do {
            levelPrice = levelPriceDist(gen);
        } while (levelPrice >= book->getLowestSell()->getLimitPrice());  
    } else {
        do {
            levelPrice = levelPriceDist(gen);
        } while (levelPrice <= book->getHighestBuy()->getLimitPrice());  
    }

    book->addLimitOrder(orderId, isBid, quantity, levelPrice);
    orderId ++;
}

void OrderSimulator::cancelLimit()
{
    Order* order = book->getRandomOrder(0, gen);

    if (order == nullptr)
    {
        addLimit();
        return;
    }
    int orderId = order->getOrderId();
    book->cancelLimitOrder(orderId);
}

void OrderSimulator::modifyLimit()
{
    std::uniform_int_distribution<> quantityDist(1, 1000);
    std::normal_distribution<> levelPriceDist(book->getHighestBuy()->getLimitPrice(), 50);

    int quantity = quantityDist(gen);

    Order* order = book->getRandomOrder(0, gen);

    if (order == nullptr)
    {
        addLimit();
        return;
    }
    int orderId = order->getOrderId();
    bool isBid = order->getBuyOrSell();
    int levelPrice;
    if (isBid)
    {
        do {
            levelPrice = levelPriceDist(gen);
        } while (levelPrice >= book->getLowestSell()->getLimitPrice());  
    } else {
        do {
            levelPrice = levelPriceDist(gen);
        } while (levelPrice <= book->getHighestBuy()->getLimitPrice());  
    }
    book->modifyLimitOrder(orderId, quantity, levelPrice);
}

void OrderSimulator::addLimitMarket()
{
    std::uniform_int_distribution<> quantityDist(1, 1000);
    std::uniform_int_distribution<> isBidDist(0, 1);
    std::normal_distribution<> levelPriceDist(book->getHighestBuy()->getLimitPrice(), 50);

    int quantity = quantityDist(gen);
    int levelPrice;
    bool isBid = isBidDist(gen);

    if (isBid)
    {
        levelPrice = book->getLowestSell()->getLimitPrice() + 1;
    } else {
        levelPrice = book->getHighestBuy()->getLimitPrice() - 1;
    }
    
    book->addLimitOrder(orderId, isBid, quantity, levelPrice);
    orderId ++;
}

void OrderSimulator::addStop()
{
    std::uniform_int_distribution<> quantityDist(1, 1000);
    std::normal_distribution<> stopPriceDist(book->getHighestBuy()->getLimitPrice(), 50);
    std::uniform_int_distribution<> isBidDist(0, 1);


    int quantity = quantityDist(gen);
    bool isBid = isBidDist(gen);

    int stopPrice;
    if (isBid)
    {
        do {
            stopPrice = stopPriceDist(gen);
        } while (stopPrice <= book->getLowestSell()->getLimitPrice());  
    } else {
        do {
            stopPrice = stopPriceDist(gen);
        } while (stopPrice >= book->getHighestBuy()->getLimitPrice());  
    }

    book->addStopOrder(orderId, isBid, quantity, stopPrice);
    orderId ++;
}

void OrderSimulator::cancelStop()
{
    Order* order = book->getRandomOrder(1, gen);

    if (order == nullptr)
    {
        addStop();
        return;
    }
    int orderId = order->getOrderId();
    book->cancelStopOrder(orderId);
}

void OrderSimulator::modifyStop()
{
    std::uniform_int_distribution<> quantityDist(1, 1000);
    std::normal_distribution<> stopPriceDist(book->getHighestBuy()->getLimitPrice(), 50);

    int quantity = quantityDist(gen);

    Order* order = book->getRandomOrder(1, gen);

    if (order == nullptr)
    {
        addStop();
        return;
    }
    int orderId = order->getOrderId();
    bool isBid = order->getBuyOrSell();
    int stopPrice;
    if (isBid)
    {
        do {
            stopPrice = stopPriceDist(gen);
        } while (stopPrice <= book->getLowestSell()->getLimitPrice());  
    } else {
        do {
            stopPrice = stopPriceDist(gen);
        } while (stopPrice >= book->getHighestBuy()->getLimitPrice());  
    }
    book->modifyStopOrder(orderId, quantity, stopPrice);
}

void OrderSimulator::addStopLimit()
{
    std::uniform_int_distribution<> quantityDist(1, 1000);
    std::normal_distribution<> stopPriceDist(book->getHighestBuy()->getLimitPrice(), 50);
    std::uniform_int_distribution<> levelPriceDist(1, 5);
    std::uniform_int_distribution<> isBidDist(0, 1);


    int quantity = quantityDist(gen);
    bool isBid = isBidDist(gen);

    int stopPrice;
    int levelPrice;
    if (isBid)
    {
        do {
            stopPrice = stopPriceDist(gen);
        } while (stopPrice <= book->getLowestSell()->getLimitPrice());  
        levelPrice = stopPrice + levelPriceDist(gen);
    } else {
        do {
            stopPrice = stopPriceDist(gen);
        } while (stopPrice >= book->getHighestBuy()->getLimitPrice());
        levelPrice = stopPrice - levelPriceDist(gen);
    }

    book->addStopLimitOrder(orderId, isBid, quantity, levelPrice, stopPrice);
    orderId ++;
}

void OrderSimulator::cancelStopLimit()
{
    Order* order = book->getRandomOrder(2, gen);

    if (order == nullptr)
    {
        addStopLimit();
        return;
    }
    int orderId = order->getOrderId();
    book->cancelStopLimitOrder(orderId);
}

void OrderSimulator::modifyStopLimit()
{
    std::uniform_int_distribution<> quantityDist(1, 1000);
    std::normal_distribution<> stopPriceDist(book->getHighestBuy()->getLimitPrice(), 50);
    std::uniform_int_distribution<> levelPriceDist(1, 5);

    int quantity = quantityDist(gen);

    Order* order = book->getRandomOrder(2, gen);

    if (order == nullptr)
    {
        addStopLimit();
        return;
    }
    int orderId = order->getOrderId();
    bool isBid = order->getBuyOrSell();
    int stopPrice;
    int levelPrice;
    if (isBid)
    {
        do {
            stopPrice = stopPriceDist(gen);
        } while (stopPrice <= book->getLowestSell()->getLimitPrice());  
        levelPrice = stopPrice + levelPriceDist(gen);
    } else {
        do {
            stopPrice = stopPriceDist(gen);
        } while (stopPrice >= book->getHighestBuy()->getLimitPrice());  
        levelPrice = stopPrice - levelPriceDist(gen);
    }
    book->modifyStopLimitOrder(orderId, quantity, levelPrice, stopPrice);
}

void OrderSimulator::createOrders(int numberOfOrders)
{
    std::uniform_real_distribution<> dis(0.0, 1.0);

    // Define the probabilities and actions
    std::vector<double> probabilities = {0.025, 0, 0.195, 0.295, 0.025, 0, 0.12, 0.12, 0, 0.12, 0.12};
    // std::vector<double> probabilities = {0.05, 0, 0.2, 0.3, 0, 0, 0.15, 0.15, 0, 0, 0.15};
    std::vector<std::function<void()>> actions = {
        std::bind(&OrderSimulator::market, this),
        std::bind(&OrderSimulator::addLimit, this),
        std::bind(&OrderSimulator::cancelLimit, this),
        std::bind(&OrderSimulator::modifyLimit, this),
        std::bind(&OrderSimulator::addLimitMarket, this),
        std::bind(&OrderSimulator::addStop, this),
        std::bind(&OrderSimulator::cancelStop, this),
        std::bind(&OrderSimulator::modifyStop, this),
        std::bind(&OrderSimulator::addStopLimit, this),
        std::bind(&OrderSimulator::cancelStopLimit, this),
        std::bind(&OrderSimulator::modifyStopLimit, this),
    };

    // Calculate the cumulative probabilities
    std::partial_sum(probabilities.begin(), probabilities.end(), probabilities.begin());

    for (size_t i = 1; i < numberOfOrders + 1; i++)
    {
        // Generate a random number between 0 and 1 
        double randNum = dis(gen);

        // Use std::lower_bound to find the first element greater than randNum
        auto it = std::lower_bound(probabilities.begin(), probabilities.end(), randNum);

        // Calculate the index of the selected action
        int selectedAction = std::distance(probabilities.begin(), it);

        // Perform the selected action
        if (selectedAction < probabilities.size()) {
            actions[selectedAction]();

            // if (i%100000 == 0)
            // {
            //     std::cout << "-------------------------------------" << std::endl;
            //     std::cout << "Number of orders done: " << i << std::endl;
                
            //     std::cout << "Highest Stop Sell: " << book->getHighestStopSell()->getLimitPrice() << ", Lowest Stop Buy: " << book->getLowestStopBuy()->getLimitPrice() << std::endl;
            //     std::cout << "Lowest Sell: " << book->getLowestSell()->getLimitPrice() << ", Highest Buy: " << book->getHighestBuy()->getLimitPrice() << std::endl;
            //     book->printOrderBook();
            // }
            
        } else {
            std::cerr << "Error: No action selected!" << std::endl;
        }
    }
}

void OrderSimulator::createInitialOrders(int numberOfOrders, int centreOfBook)
{
    std::uniform_int_distribution<> quantityDist(1, 1000);
    std::normal_distribution<> levelPriceDist(centreOfBook, 50);

    for (int order = 1; order <= numberOfOrders; ++order) {
        int quantity = quantityDist(gen);
        int levelPrice = levelPriceDist(gen);
        bool isBid = levelPrice < centreOfBook;
        book->addLimitOrder(order, isBid, quantity, levelPrice);
    }

    std::uniform_int_distribution<> stopLimitPriceDist(1, 5);
    std::uniform_int_distribution<> stopOrStopLimitDist(0, 1);

    for (int order = numberOfOrders + 1; order <= numberOfOrders * 1.1; ++order) {
        int quantity = quantityDist(gen);
        int stopPrice = levelPriceDist(gen);
        bool isBid = stopPrice > centreOfBook;
        bool stopOrStopLimit = stopOrStopLimitDist(gen);

        if (stopOrStopLimit) {
            book->addStopOrder(order, isBid, quantity, stopPrice);
        } else {
            int levelPrice = isBid ? stopPrice + stopLimitPriceDist(gen) : stopPrice - stopLimitPriceDist(gen);
            book->addStopLimitOrder(order, isBid, quantity, levelPrice, stopPrice);
        }
    }
}