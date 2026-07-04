#include "PriceLevel.hpp"
#include "Order.hpp"
#include <iostream>

PriceLevel::PriceLevel(int _levelPrice, bool _isBid, int _orderCount, int _totalVolume)
    : levelPrice(_levelPrice), isBid(_isBid), orderCount(_orderCount), totalVolume(_totalVolume),
    height(1), parent(nullptr), leftChild(nullptr), rightChild(nullptr),
    headOrder(nullptr), tailOrder(nullptr) {}

PriceLevel::~PriceLevel()
{
    // Tree reconnection is handled by deleteLimit/deleteStopLevel before destruction
    // This destructor only needs to clear pointers to avoid dangling references
    // The actual tree removal happens in TradingEngine::deleteLimit/deleteStopLevel
}

Order* PriceLevel::getHeadOrder() const
{
    return headOrder;
}

int PriceLevel::getLimitPrice() const
{
    return levelPrice;
}

int PriceLevel::getSize() const
{
    return orderCount;
}

int PriceLevel::getTotalVolume() const
{
    return totalVolume;
}

bool PriceLevel::getBuyOrSell() const
{
    return isBid;
}

PriceLevel* PriceLevel::getParent() const
{
    return parent;
}

PriceLevel* PriceLevel::getLeftChild() const
{
    return leftChild;
}

PriceLevel* PriceLevel::getRightChild() const
{
    return rightChild;
}

int PriceLevel::getHeight() const
{
    return height;
}

void PriceLevel::setHeight(int h)
{
    height = h;
}

void PriceLevel::setParent(PriceLevel* newParent)
{
    parent = newParent;
}

void PriceLevel::setLeftChild(PriceLevel* newLeftChild)
{
    leftChild = newLeftChild;
}

void PriceLevel::setRightChild(PriceLevel* newRightChild)
{
    rightChild = newRightChild;
}

void PriceLevel::partiallyFillTotalVolume(int orderedShares)
{
    totalVolume -= orderedShares;
}

// Add an order to the priceLimit
void PriceLevel::append(Order *order)
{
        if (headOrder == nullptr) {
            headOrder = tailOrder = order;
        } else {
            tailOrder->nextOrder = order;
            order->prevOrder = tailOrder;
            order->nextOrder = nullptr;
            tailOrder = order;
        }
        orderCount += 1;
        totalVolume += order->getShares();
        order->parentLimit = this;
}

void PriceLevel::printForward() const
{
    Order* current = headOrder;
    while (current != nullptr) {
        std::cout << current->getOrderId() << " ";
        current = current->nextOrder;
    }
    std::cout << std::endl;
}

void PriceLevel::printBackward() const
{
    Order* current = tailOrder;
    while (current != nullptr) {
        std::cout << current->getOrderId() << " ";
        current = current->prevOrder;
    }
    std::cout << std::endl;
}

void PriceLevel::print() const
{
    std::cout << "PriceLevel Price: " << levelPrice 
    << ", PriceLevel Volume: " << totalVolume 
    << ", PriceLevel Size: " << orderCount 
    << std::endl;
}
