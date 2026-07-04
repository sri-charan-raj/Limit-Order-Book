#ifndef LIMIT_HPP
#define LIMIT_HPP

class Order;

class PriceLevel {
private:
    int levelPrice;
    int orderCount;
    int totalVolume;
    int height;
    bool isBid;
    PriceLevel *parent;
    PriceLevel *leftChild;
    PriceLevel *rightChild;
    Order *headOrder;
    Order *tailOrder;

    friend class Order;
public:
    PriceLevel(int _levelPrice, bool _isBid, int _orderCount=0, int _totalVolume=0);
    ~PriceLevel();

    Order* getHeadOrder() const;
    int getLimitPrice() const;
    int getSize() const;
    int getTotalVolume() const;
    bool getBuyOrSell() const;
    PriceLevel* getParent() const;
    PriceLevel* getLeftChild() const;
    PriceLevel* getRightChild() const;
    int getHeight() const;
    void setHeight(int h);
    void setParent(PriceLevel* newParent);
    void setLeftChild(PriceLevel* newLeftChild);
    void setRightChild(PriceLevel* newRightChild);
    void partiallyFillTotalVolume(int orderedShares);

    void append(Order *_order);

    void printForward() const;
    void printBackward() const;
    void print() const;
};

#endif