#ifndef ORDER_HPP
#define ORDER_HPP

class PriceLevel;

class Order {
private:
    int idNumber;
    bool isBid;
    int quantity;
    int priceLimit;
    Order *nextOrder;
    Order *prevOrder;
    PriceLevel *parentLimit;

    friend class PriceLevel;
public:
    Order(int _idNumber, bool _isBid, int _quantity, int _priceLimit);

    int getShares() const;
    int getOrderId() const;
    bool getBuyOrSell() const;
    int getLimit() const;
    PriceLevel* getParentLimit() const;

    void partiallyFillOrder(int orderedShares);
    void cancel();
    void execute();
    void modifyOrder(int newShares, int newLimit);
    void setShares(int newShares);

    void print() const;
};

#endif