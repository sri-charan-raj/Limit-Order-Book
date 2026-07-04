#include "Order.hpp"
#include "PriceLevel.hpp"
#include <iostream>

Order::Order(int _idNumber, bool _isBid, int _quantity, int _priceLimit)
    : idNumber(_idNumber), isBid(_isBid), quantity(_quantity), priceLimit(_priceLimit), 
    nextOrder(nullptr), prevOrder(nullptr), parentLimit(nullptr) {}

int Order::getShares() const
{
    return quantity;
}

int Order::getOrderId() const
{
    return idNumber;
}

bool Order::getBuyOrSell() const
{
    return isBid;
}

int Order::getLimit() const
{
    return priceLimit;
}

PriceLevel* Order::getParentLimit() const
{
    return parentLimit;
}

void Order::partiallyFillOrder(int orderedShares)
{
    quantity -= orderedShares;
    parentLimit->partiallyFillTotalVolume(orderedShares);
}

// Remove order from its parent priceLimit
void Order::cancel()
{
    if (prevOrder == nullptr)
    {
        parentLimit->headOrder = nextOrder;
    } else
    {
        prevOrder->nextOrder = nextOrder;
    }
    if (nextOrder == nullptr)
    {
        parentLimit->tailOrder = prevOrder;
    } else
    {
        nextOrder->prevOrder = prevOrder;
    }

    parentLimit->totalVolume -= quantity;
    parentLimit->orderCount -= 1;
}

// Execute head order
void Order::execute()
{
    parentLimit->headOrder = nextOrder;
    if (nextOrder == nullptr)
    {
        parentLimit->tailOrder = nullptr;
    } else
    {
        nextOrder->prevOrder = nullptr;
    }
    nextOrder = nullptr;
    prevOrder = nullptr;

    parentLimit->totalVolume -= quantity;
    parentLimit->orderCount -= 1;
}

void Order::modifyOrder(int newShares, int newLimit)
{
    quantity = newShares;
    priceLimit = newLimit;
    nextOrder = nullptr;
    prevOrder = nullptr;
    parentLimit = nullptr;
}

void Order::setShares(int newShares)
{
    quantity = newShares;
}

void Order::print() const
{
    std::cout << "Order ID: " << idNumber 
    << ", Order Type: " << (isBid == 1 ? "buy" : "sell") 
    << ", Order Size: " << quantity
    << ", Order PriceLevel: " << priceLimit 
    << std::endl;
}