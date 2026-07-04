#include "TradingEngine.hpp"
#include "Order.hpp"
#include "PriceLevel.hpp"
#include <iostream>
#include <algorithm>
#include <random>
#include <iterator>

TradingEngine::TradingEngine() : bidTree(nullptr), askTree(nullptr), bestAsk(nullptr), bestBid(nullptr), 
            stopBidTree(nullptr), stopAskTree(nullptr), highestStopAsk(nullptr), lowestStopBid(nullptr){}

// When deleting the book need to ensure all used memory is freed
TradingEngine::~TradingEngine()
{
    for (auto& [id, order] : orderMap) {
        orderPool_.free(order);
    }
    orderMap.clear();

    for (auto& [levelPrice, priceLimit] : bidLevelMap) {
        levelPool_.free(priceLimit);
    }
    bidLevelMap.clear();

    for (auto& [levelPrice, priceLimit] : askLevelMap) {
        levelPool_.free(priceLimit);
    }
    askLevelMap.clear();

    for (auto& [stopPrice, stopLevel] : stopOrderMap) {
        levelPool_.free(stopLevel);
    }
    stopOrderMap.clear();
}

PriceLevel* TradingEngine::getBuyTree() const
{
    return bidTree;
}

PriceLevel* TradingEngine::getSellTree() const
{
    return askTree;
}

PriceLevel* TradingEngine::getLowestSell() const
{
    return bestAsk;
}

PriceLevel* TradingEngine::getHighestBuy() const
{
    return bestBid;
}

PriceLevel* TradingEngine::getStopBuyTree() const
{
    return stopBidTree;
}

PriceLevel* TradingEngine::getStopSellTree() const
{
    return stopAskTree;
}

PriceLevel* TradingEngine::getHighestStopSell() const
{
    return highestStopAsk;
}

PriceLevel* TradingEngine::getLowestStopBuy() const
{
    return lowestStopBid;
}

// Execute a market order
void TradingEngine::marketOrder(int orderId, bool isBid, int quantity)
{
    executedOrdersCount = 0;
    AVLTreeBalanceCount = 0;
    marketOrderHelper(orderId, isBid, quantity);
    executeStopOrders(isBid);
}

// Add a new priceLimit order to the book
void TradingEngine::addLimitOrder(int orderId, bool isBid, int quantity, int levelPrice)
{
    AVLTreeBalanceCount = 0;
    // Account for order being executed immediately
    quantity = priceLimitOrderAsMarketOrder(orderId, isBid, quantity, levelPrice);
    
    if (quantity != 0) [[likely]]
    {
        Order* newOrder = orderPool_.alloc(orderId, isBid, quantity, levelPrice);
        orderMap.emplace(orderId, newOrder);

        auto& priceLimitMap = isBid ? bidLevelMap : askLevelMap;
        auto it = priceLimitMap.find(levelPrice);
        if (it == priceLimitMap.end()) {
            addLimit(levelPrice, newOrder->getBuyOrSell());
            it = priceLimitMap.find(levelPrice);
        }
        it->second->append(newOrder);
        // priceLimitOrders.insert(newOrder);
    } else {
        executeStopOrders(isBid);
    }
}

// Delete a priceLimit order from the book
void TradingEngine::cancelLimitOrder(int orderId)
{
    executedOrdersCount = 0;
    AVLTreeBalanceCount = 0;
    Order* order = searchOrderMap(orderId);

    if (order != nullptr)
    {
        order->cancel();
            if (order->getParentLimit()->getSize() == 0)
            {   
                deleteLimit(order->getParentLimit());
            }
        deleteFromOrderMap(orderId);
        orderPool_.free(order);
    }
}

// Modify an existing priceLimit order
void TradingEngine::modifyLimitOrder(int orderId, int newShares, int newLimit)
{
    executedOrdersCount = 0;
    AVLTreeBalanceCount = 0;
    Order* order = searchOrderMap(orderId);
    if (order != nullptr)
    {
        order->cancel();
            if (order->getParentLimit()->getSize() == 0)
            {
                deleteLimit(order->getParentLimit());
            }
        
        order->modifyOrder(newShares, newLimit);
        auto& priceLimitMap = order->getBuyOrSell() ? bidLevelMap : askLevelMap;
        auto it = priceLimitMap.find(newLimit);
        if (it == priceLimitMap.end()) {
            addLimit(newLimit, order->getBuyOrSell());
            it = priceLimitMap.find(newLimit);
        }
        it->second->append(order);
    }
}

// Add a stop order
void TradingEngine::addStopOrder(int orderId, bool isBid, int quantity, int stopPrice)
{
    executedOrdersCount = 0;
    AVLTreeBalanceCount = 0;
    // Account for stop order being executed immediately
    quantity = stopOrderAsMarketOrder(orderId, isBid, quantity, stopPrice);
    
    if (quantity != 0)
    {
        Order* newOrder = orderPool_.alloc(orderId, isBid, quantity, 0);
        orderMap.emplace(orderId, newOrder);

        auto stopIt = stopOrderMap.find(stopPrice);
        if (stopIt == stopOrderMap.end()) {
            addStop(stopPrice, newOrder->getBuyOrSell());
            stopIt = stopOrderMap.find(stopPrice);
        }
        stopIt->second->append(newOrder);
        // stopOrders.insert(newOrder);
    }
}

// Delete an stop order from the stop book
void TradingEngine::cancelStopOrder(int orderId)
{
    executedOrdersCount = 0;
    AVLTreeBalanceCount = 0;
    Order* order = searchOrderMap(orderId);

    if (order != nullptr)
    {
        order->cancel();
            if (order->getParentLimit()->getSize() == 0)
            {   
                deleteStopLevel(order->getParentLimit());
            }
        deleteFromOrderMap(orderId);
        orderPool_.free(order);
    }
}

// Modify an existing stop order
void TradingEngine::modifyStopOrder(int orderId, int newShares, int newStopPrice)
{
    executedOrdersCount = 0;
    AVLTreeBalanceCount = 0;
    Order* order = searchOrderMap(orderId);
    if (order != nullptr)
    {
        order->cancel();
            if (order->getParentLimit()->getSize() == 0)
            {
                deleteStopLevel(order->getParentLimit());
            }
        
        order->modifyOrder(newShares, 0);

        auto stopIt = stopOrderMap.find(newStopPrice);
        if (stopIt == stopOrderMap.end()) {
            addStop(newStopPrice, order->getBuyOrSell());
            stopIt = stopOrderMap.find(newStopPrice);
        }
        stopIt->second->append(order);
    }
}

// Add a stop priceLimit order
void TradingEngine::addStopLimitOrder(int orderId, bool isBid, int quantity, int levelPrice, int stopPrice)
{
    executedOrdersCount = 0;
    AVLTreeBalanceCount = 0;
    // Account for stop priceLimit order being executed immediately
    quantity = stopLimitOrderAsLimitOrder(orderId, isBid, quantity, levelPrice, stopPrice);
    
    if (quantity != 0)
    {
        Order* newOrder = orderPool_.alloc(orderId, isBid, quantity, levelPrice);
        orderMap.emplace(orderId, newOrder);

        auto stopIt = stopOrderMap.find(stopPrice);
        if (stopIt == stopOrderMap.end()) {
            addStop(stopPrice, newOrder->getBuyOrSell());
            stopIt = stopOrderMap.find(stopPrice);
        }
        stopIt->second->append(newOrder);
    }
}

void TradingEngine::cancelStopLimitOrder(int orderId)
{
    executedOrdersCount = 0;
    AVLTreeBalanceCount = 0;
    Order* order = searchOrderMap(orderId);

    if (order != nullptr)
    {
        order->cancel();
            if (order->getParentLimit()->getSize() == 0)
            {   
                deleteStopLevel(order->getParentLimit());
            }
        deleteFromOrderMap(orderId);
        orderPool_.free(order);
    }
}

// Modify an existing stop priceLimit order
void TradingEngine::modifyStopLimitOrder(int orderId, int newShares, int newLimitPrice, int newStopPrice)
{
    executedOrdersCount = 0;
    AVLTreeBalanceCount = 0;
    Order* order = searchOrderMap(orderId);
    if (order != nullptr)
    {
        order->cancel();
            if (order->getParentLimit()->getSize() == 0)
            {
                deleteStopLevel(order->getParentLimit());
            }
        
        order->modifyOrder(newShares, newLimitPrice);

        auto stopIt = stopOrderMap.find(newStopPrice);
        if (stopIt == stopOrderMap.end()) {
            addStop(newStopPrice, order->getBuyOrSell());
            stopIt = stopOrderMap.find(newStopPrice);
        }
        stopIt->second->append(order);
    }
}

// Get the height of a priceLimit (O(1) from stored value)
int TradingEngine::getLimitHeight(PriceLevel* priceLimit) const {
    return priceLimit ? priceLimit->getHeight() : 0;
}

// Search the order map to find an order
Order* TradingEngine::searchOrderMap(int orderId) const
{
    auto it = orderMap.find(orderId);
    if (it != orderMap.end())
    {
        return it->second;
    }
    return nullptr;
}

// Search the priceLimit maps to find a priceLimit
PriceLevel* TradingEngine::searchLimitMaps(int levelPrice, bool isBid) const
{
    auto& priceLimitMap = isBid ? bidLevelMap : askLevelMap;
    auto it = priceLimitMap.find(levelPrice);
    if (it != priceLimitMap.end())
    {
        return it->second;
    }
    return nullptr;
}

// Search the stop map to find a stop level
PriceLevel* TradingEngine::searchStopMap(int stopPrice) const
{
    auto it = stopOrderMap.find(stopPrice);
    if (it != stopOrderMap.end())
    {
        return it->second;
    }
    return nullptr;
}

void TradingEngine::printLimit(int levelPrice, bool isBid) const
{
    searchLimitMaps(levelPrice, isBid)->print();
}

void TradingEngine::printOrder(int orderId) const
{
    searchOrderMap(orderId)->print();
}

void TradingEngine::printBookEdges() const
{
    std::cout << "Buy edge: " << bestBid->getLimitPrice() 
    << "Sell edge: " << bestAsk->getLimitPrice() << std::endl;
}

// Print out all the priceLimit and stop levels and their liquidity
void TradingEngine::printOrderBook() const
{
    std::vector<int> vec = inOrderTreeTraversal(getStopBuyTree());
    std::cout << "[";
    for (size_t i = 0; i < vec.size(); ++i) {
        std::cout << vec[i] << "-" << searchStopMap(vec[i])->getTotalVolume();
        if (i != 0 && i != vec.size()-1 && vec[i] < vec[i-1]) {
            throw std::runtime_error("Error: vector is error");
        }
        if (i != vec.size() - 1) {
            std::cout << ", ";
        }
    }
    std::cout << "]" << std::endl;

    vec = inOrderTreeTraversal(getStopSellTree());
    std::cout << "[";
    for (size_t i = 0; i < vec.size(); ++i) {
        std::cout << vec[i] << "-" << searchStopMap(vec[i])->getTotalVolume();
        if (i != 0 && i != vec.size()-1 && vec[i] < vec[i-1]) {
            throw std::runtime_error("Error: Vector is error");
        }
        if (i != vec.size() - 1) {
            std::cout << ", ";
        }
    }
    std::cout << "]" << std::endl;

    vec = inOrderTreeTraversal(getBuyTree());
    std::cout << "[";
    for (size_t i = 0; i < vec.size(); ++i) {
        std::cout << vec[i] << "-" << searchLimitMaps(vec[i], true)->getTotalVolume();
        if (i != 0 && i != vec.size()-1 && vec[i] < vec[i-1]) {
            throw std::runtime_error("Error: vector is error");
        }
        if (i != vec.size() - 1) {
            std::cout << ", ";
        }
    }
    std::cout << "]" << std::endl;

    vec = inOrderTreeTraversal(getSellTree());
    std::cout << "[";
    for (size_t i = 0; i < vec.size(); ++i) {
        std::cout << vec[i] << "-" << searchLimitMaps(vec[i], false)->getTotalVolume();
        if (i != 0 && i != vec.size()-1 && vec[i] < vec[i-1]) {
            throw std::runtime_error("Error: Vector is error");
        }
        if (i != vec.size() - 1) {
            std::cout << ", ";
        }
    }
    std::cout << "]" << std::endl;
}

// In order traversal of the binary search tree
std::vector<int> TradingEngine::inOrderTreeTraversal(PriceLevel* root) const
{
    std::vector<int> result;
    if (root == nullptr)
        return result;

    std::vector<int> leftSubtree = inOrderTreeTraversal(root->getLeftChild());
    result.insert(result.end(), leftSubtree.begin(), leftSubtree.end());
    
    result.push_back(root->getLimitPrice());

    std::vector<int> rightSubtree = inOrderTreeTraversal(root->getRightChild());
    result.insert(result.end(), rightSubtree.begin(), rightSubtree.end());

    return result;
}

// Pre order traversal of the binary search tree
std::vector<int> TradingEngine::preOrderTreeTraversal(PriceLevel* root) const
{
    std::vector<int> result;
    if (root == nullptr)
        return result;

    result.push_back(root->getLimitPrice());

    std::vector<int> leftSubtree = preOrderTreeTraversal(root->getLeftChild());
    result.insert(result.end(), leftSubtree.begin(), leftSubtree.end());
    
    std::vector<int> rightSubtree = preOrderTreeTraversal(root->getRightChild());
    result.insert(result.end(), rightSubtree.begin(), rightSubtree.end());

    return result;
}

// Post order traversal of the binary search tree
std::vector<int> TradingEngine::postOrderTreeTraversal(PriceLevel* root) const
{
    std::vector<int> result;
    if (root == nullptr)
        return result;

    std::vector<int> leftSubtree = postOrderTreeTraversal(root->getLeftChild());
    result.insert(result.end(), leftSubtree.begin(), leftSubtree.end());
    
    std::vector<int> rightSubtree = postOrderTreeTraversal(root->getRightChild());
    result.insert(result.end(), rightSubtree.begin(), rightSubtree.end());
    
    result.push_back(root->getLimitPrice());

    return result;
}

// Return a random active order
// 0:PriceLevel, 1:Stop, 2:StopLimit
Order* TradingEngine::getRandomOrder(int key, std::mt19937 gen) const
{
    if (key == 0)
    {
        if (priceLimitOrders.size() > 10000)
        {
            // Generate a random index within the range of the hash set orderCount
            std::uniform_int_distribution<> mapDist(0, priceLimitOrders.size() - 1);
            int randomIndex = mapDist(gen);

            // Access the element at the random index directly
            auto it = priceLimitOrders.begin();
            std::advance(it, randomIndex);
            return *it;
        }
        return nullptr;
    } else if (key == 1)
    {
        if (stopOrders.size() > 500)
        {
            // Generate a random index within the range of the hash set orderCount
            std::uniform_int_distribution<> mapDist(0, stopOrders.size() - 1);
            int randomIndex = mapDist(gen);

            // Access the element at the random index directly
            auto it = stopOrders.begin();
            std::advance(it, randomIndex);
            return *it;
        }
        return nullptr;
    } else if (key == 2)
    {
        if (stopLimitOrders.size() > 500)
        {
            // Generate a random index within the range of the hash set orderCount
            std::uniform_int_distribution<> mapDist(0, stopLimitOrders.size() - 1);
            int randomIndex = mapDist(gen);

            // Access the element at the random index directly
            auto it = stopLimitOrders.begin();
            std::advance(it, randomIndex);
            return *it;
        }
        return nullptr;
    }
    return nullptr;
}

// Add a new priceLimit to the book
void TradingEngine::addLimit(int levelPrice, bool isBid)
{
    auto& priceLimitMap = isBid ? bidLevelMap : askLevelMap;
    auto& tree = isBid ? bidTree : askTree;
    auto& bookEdge = isBid ? bestBid : bestAsk;

    PriceLevel* newLimit = levelPool_.alloc(levelPrice, isBid);
    priceLimitMap.emplace(levelPrice, newLimit);

    if (tree == nullptr)
    {
        tree = newLimit;
        bookEdge = newLimit;
    } else
    {
        tree = insert(tree, newLimit);
        updateBookEdgeInsert(newLimit);
    }
}

// Add a new stop level to the book
void TradingEngine::addStop(int stopPrice, bool isBid)
{
    auto& tree = isBid ? stopBidTree : stopAskTree;
    auto& bookEdge = isBid ? lowestStopBid : highestStopAsk;

    PriceLevel* newStop = levelPool_.alloc(stopPrice, isBid);
    stopOrderMap.emplace(stopPrice, newStop);

    if (tree == nullptr)
    {
        tree = newStop;
        bookEdge = newStop;
    } else
    {
        tree = insertStop(tree, newStop);
        updateStopBookEdgeInsert(newStop);
    }
}

// Insert a priceLimit into its binary search tree
PriceLevel* TradingEngine::insert(PriceLevel* root, PriceLevel* priceLimit, PriceLevel* parent)
{
    if (root == nullptr)
    {
        priceLimit->setParent(parent);
        return priceLimit;
    }
    if (priceLimit->getLimitPrice() < root->getLimitPrice())
    {
        root->setLeftChild(insert(root->getLeftChild(), priceLimit, root));
        updateLimitHeight(root);
        root = balance(root);
    } else if (priceLimit->getLimitPrice() > root->getLimitPrice())
    {
        root->setRightChild(insert(root->getRightChild(), priceLimit, root));
        updateLimitHeight(root);
        root = balance(root);
    }

    return root;
}

// Insert a priceLimit into its stop binary search tree
PriceLevel* TradingEngine::insertStop(PriceLevel* root, PriceLevel* priceLimit, PriceLevel* parent)
{
    if (root == nullptr)
    {
        priceLimit->setParent(parent);
        return priceLimit;
    }
    if (priceLimit->getLimitPrice() < root->getLimitPrice())
    {
        root->setLeftChild(insertStop(root->getLeftChild(), priceLimit, root));
        updateLimitHeight(root);
        root = balanceStop(root);
    } else if (priceLimit->getLimitPrice() > root->getLimitPrice())
    {
        root->setRightChild(insertStop(root->getRightChild(), priceLimit, root));
        updateLimitHeight(root);
        root = balanceStop(root);
    }
    return root;
}

// Update the edge of the book if new priceLimit is on edge of the book
void TradingEngine::updateBookEdgeInsert(PriceLevel* newLimit)
{
    if (newLimit->getBuyOrSell())
    {
        if (newLimit->getLimitPrice() > bestBid->getLimitPrice())
        {
            bestBid = newLimit;
        }
    } else
    {
        if (newLimit->getLimitPrice() < bestAsk->getLimitPrice())
        {
            bestAsk = newLimit;
        }
    }
}

// Update the edge of the stop book if new stop is on edge of the book
void TradingEngine::updateStopBookEdgeInsert(PriceLevel* newStop)
{
    if (newStop->getBuyOrSell())
    {
        if (newStop->getLimitPrice() < lowestStopBid->getLimitPrice())
        {
            lowestStopBid = newStop;
        }
    } else
    {
        if (newStop->getLimitPrice() > highestStopAsk->getLimitPrice())
        {
            highestStopAsk = newStop;
        }
    }
}

// Update the edge of the book if current edge of the book is emptied
void TradingEngine::updateBookEdgeRemove(PriceLevel* priceLimit)
{
    auto& bookEdge = priceLimit->getBuyOrSell() ? bestBid : bestAsk;
    auto& tree = priceLimit->getBuyOrSell() ? bidTree : askTree;

    if (priceLimit == bookEdge)
    {
        if (bookEdge != tree)
        {
            if (priceLimit->getBuyOrSell() && bookEdge->getLeftChild() != nullptr)
            {
                bookEdge = bookEdge->getLeftChild();
            } else if (!priceLimit->getBuyOrSell() && bookEdge->getRightChild() != nullptr)
            {
                bookEdge = bookEdge->getRightChild();
            } else {
            bookEdge = bookEdge->getParent();
            }
        } else {
            if (priceLimit->getBuyOrSell() && bookEdge->getLeftChild() != nullptr)
            {
                bookEdge = bookEdge->getLeftChild();
            } else if (!priceLimit->getBuyOrSell() && bookEdge->getRightChild() != nullptr)
            {
                bookEdge = bookEdge->getRightChild();
            } else {
            bookEdge = nullptr;
            }
        }
    }
}

// Update the edge of the stop book if current edge of the stop book is emptied
void TradingEngine::updateStopBookEdgeRemove(PriceLevel* stopLevel)
{
    auto& bookEdge = stopLevel->getBuyOrSell() ? lowestStopBid : highestStopAsk;
    auto& tree = stopLevel->getBuyOrSell() ? stopBidTree : stopAskTree;
    
    if (stopLevel == bookEdge)
    {
        if (bookEdge != tree)
        {
            if (stopLevel->getBuyOrSell() && bookEdge->getRightChild() != nullptr)
            {
                bookEdge = bookEdge->getRightChild();
            } else if (!stopLevel->getBuyOrSell() && bookEdge->getLeftChild() != nullptr)
            {
                bookEdge = bookEdge->getLeftChild();
            } else {
            bookEdge = bookEdge->getParent();
            }
        } else {
            if (stopLevel->getBuyOrSell() && bookEdge->getRightChild() != nullptr)
            {
                bookEdge = bookEdge->getRightChild();
            } else if (!stopLevel->getBuyOrSell() && bookEdge->getLeftChild() != nullptr)
            {
                bookEdge = bookEdge->getLeftChild();
            } else {
                bookEdge = nullptr;
            }
        }
    }
}

// Change the root priceLimit in the AVL tree if the root priceLimit is deleted
void TradingEngine::changeBookRoots(PriceLevel* priceLimit){
    auto& tree = priceLimit->getBuyOrSell() ? bidTree : askTree;
    if (priceLimit == tree)
    {
        if (priceLimit->getRightChild() != nullptr)
        {
            tree = tree->getRightChild();
            while (tree->getLeftChild() != nullptr)
            {
                tree = tree->getLeftChild();
            }
        } else
        {
            tree = priceLimit->getLeftChild();
        }
    }
}

// Change the root stop level in the AVL tree if the root stop level is deleted
void TradingEngine::changeStopBookRoots(PriceLevel* stopLevel){
    auto& tree = stopLevel->getBuyOrSell() ? stopBidTree : stopAskTree;
    if (stopLevel == tree)
    {
        if (stopLevel->getRightChild() != nullptr)
        {
            tree = tree->getRightChild();
            while (tree->getLeftChild() != nullptr)
            {
                tree = tree->getLeftChild();
            }
        } else
        {
            tree = stopLevel->getLeftChild();
        }
    }
}

// Delete a priceLimit after it has been emptied
void TradingEngine::deleteLimit(PriceLevel* priceLimit)
{
    updateBookEdgeRemove(priceLimit);
    deleteFromLimitMaps(priceLimit->getLimitPrice(), priceLimit->getBuyOrSell());
    
    // Disconnect priceLimit from tree before freeing
    PriceLevel* parent = priceLimit->getParent();
    PriceLevel* leftChild = priceLimit->getLeftChild();
    PriceLevel* rightChild = priceLimit->getRightChild();
    
    if (parent != nullptr)
    {
        bool isLeftChild = (priceLimit->getLimitPrice() < parent->getLimitPrice());
        if (leftChild == nullptr)
        {
            if (isLeftChild) parent->setLeftChild(rightChild);
            else parent->setRightChild(rightChild);
            if (rightChild != nullptr) rightChild->setParent(parent);
        }
        else if (rightChild == nullptr)
        {
            if (isLeftChild) parent->setLeftChild(leftChild);
            else parent->setRightChild(leftChild);
            leftChild->setParent(parent);
        }
        else
        {
            // Two children: find successor
            PriceLevel* successor = rightChild;
            while (successor->getLeftChild() != nullptr)
            {
                successor = successor->getLeftChild();
            }
            if (successor->getParent() != priceLimit)
            {
                successor->getParent()->setLeftChild(successor->getRightChild());
                if (successor->getRightChild() != nullptr)
                {
                    successor->getRightChild()->setParent(successor->getParent());
                }
                successor->setRightChild(rightChild);
                rightChild->setParent(successor);
            }
            successor->setLeftChild(leftChild);
            leftChild->setParent(successor);
            successor->setParent(parent);
            if (isLeftChild) parent->setLeftChild(successor);
            else parent->setRightChild(successor);
        }
    }
    else
    {
        // Root case - handled by changeBookRoots
        changeBookRoots(priceLimit);
    }

    int levelPrice = priceLimit->getLimitPrice();
    levelPool_.free(priceLimit);
    while (parent != nullptr)
    {
        updateLimitHeight(parent);
        parent = balance(parent);
        if (parent->getParent() != nullptr)
        {
            if (parent->getParent()->getLimitPrice() > levelPrice)
            {
                parent->getParent()->setLeftChild(parent);
            } else {
                parent->getParent()->setRightChild(parent);
            }
        }
        parent = parent->getParent();
    }
}

// Delete a stop level after it has been emptied
void TradingEngine::deleteStopLevel(PriceLevel* stopLevel)
{
    updateStopBookEdgeRemove(stopLevel);
    deleteFromStopMap(stopLevel->getLimitPrice());
    
    // Disconnect stopLevel from tree before freeing
    PriceLevel* parent = stopLevel->getParent();
    PriceLevel* leftChild = stopLevel->getLeftChild();
    PriceLevel* rightChild = stopLevel->getRightChild();
    
    if (parent != nullptr)
    {
        bool isLeftChild = (stopLevel->getLimitPrice() < parent->getLimitPrice());
        if (leftChild == nullptr)
        {
            if (isLeftChild) parent->setLeftChild(rightChild);
            else parent->setRightChild(rightChild);
            if (rightChild != nullptr) rightChild->setParent(parent);
        }
        else if (rightChild == nullptr)
        {
            if (isLeftChild) parent->setLeftChild(leftChild);
            else parent->setRightChild(leftChild);
            leftChild->setParent(parent);
        }
        else
        {
            // Two children: find successor
            PriceLevel* successor = rightChild;
            while (successor->getLeftChild() != nullptr)
            {
                successor = successor->getLeftChild();
            }
            if (successor->getParent() != stopLevel)
            {
                successor->getParent()->setLeftChild(successor->getRightChild());
                if (successor->getRightChild() != nullptr)
                {
                    successor->getRightChild()->setParent(successor->getParent());
                }
                successor->setRightChild(rightChild);
                rightChild->setParent(successor);
            }
            successor->setLeftChild(leftChild);
            leftChild->setParent(successor);
            successor->setParent(parent);
            if (isLeftChild) parent->setLeftChild(successor);
            else parent->setRightChild(successor);
        }
    }
    else
    {
        // Root case - handled by changeStopBookRoots
        changeStopBookRoots(stopLevel);
    }

    int stopPrice = stopLevel->getLimitPrice();
    levelPool_.free(stopLevel);
    while (parent != nullptr)
    {
        updateLimitHeight(parent);
        parent = balanceStop(parent);
        if (parent->getParent() != nullptr)
        {
            if (parent->getParent()->getLimitPrice() > stopPrice)
            {
                parent->getParent()->setLeftChild(parent);
            } else {
                parent->getParent()->setRightChild(parent);
            }
        }
        parent = parent->getParent();
    }
}

// Delete an order from the order map
void TradingEngine::deleteFromOrderMap(int orderId)
{
    orderMap.erase(orderId);
}

// Delete a priceLimit from the priceLimit maps
void TradingEngine::deleteFromLimitMaps(int levelPrice, bool isBid)
{
    auto& priceLimitMap = isBid ? bidLevelMap : askLevelMap;
    priceLimitMap.erase(levelPrice);
}

// Delete a stop level from the stop map
void TradingEngine::deleteFromStopMap(int stopPrice)
{
    stopOrderMap.erase(stopPrice);
}

// When a priceLimit order overlaps with the highest buy or lowest sell, immediately
// execute it as if it were a market order (inline marketOrderHelper to reduce call overhead)
int TradingEngine::priceLimitOrderAsMarketOrder(int orderId, bool isBid, int quantity, int levelPrice)
{
    if (isBid) [[likely]]
    {
        PriceLevel*& bookEdge = bestAsk;
        while (bookEdge != nullptr && quantity != 0 && bookEdge->getLimitPrice() <= levelPrice)
        {
            PriceLevel* currentLimit = bookEdge;
            int priceLimitVolume = currentLimit->getTotalVolume();
            
            if (quantity <= priceLimitVolume)
            {
                // Execute remaining quantity using inline marketOrderHelper logic
                while (bookEdge != nullptr && bookEdge->getHeadOrder()->getShares() <= quantity)
                {
                    Order* headOrder = bookEdge->getHeadOrder();
                    quantity -= headOrder->getShares();
                    headOrder->execute();
                    if (bookEdge->getSize() == 0)
                    {
                        deleteLimit(bookEdge);
                    }
                    deleteFromOrderMap(headOrder->getOrderId());
                    orderPool_.free(headOrder);
                    executedOrdersCount += 1;
                }
                if (bookEdge != nullptr && quantity != 0)
                {
                    bookEdge->getHeadOrder()->partiallyFillOrder(quantity);
                    executedOrdersCount += 1;
                }
                return 0;
            } else {
                // Execute entire priceLimit level - use marketOrderHelper to consume all orders
                quantity -= priceLimitVolume;
                marketOrderHelper(orderId, isBid, priceLimitVolume);
            }
        }
        return quantity;
    } else [[unlikely]]
    {
        PriceLevel*& bookEdge = bestBid;
        while (bookEdge != nullptr && quantity != 0 && bookEdge->getLimitPrice() >= levelPrice)
        {
            PriceLevel* currentLimit = bookEdge;
            int priceLimitVolume = currentLimit->getTotalVolume();
            
            if (quantity <= priceLimitVolume)
            {
                // Execute remaining quantity using inline marketOrderHelper logic
                while (bookEdge != nullptr && bookEdge->getHeadOrder()->getShares() <= quantity)
                {
                    Order* headOrder = bookEdge->getHeadOrder();
                    quantity -= headOrder->getShares();
                    headOrder->execute();
                    if (bookEdge->getSize() == 0)
                    {
                        deleteLimit(bookEdge);
                    }
                    deleteFromOrderMap(headOrder->getOrderId());
                    orderPool_.free(headOrder);
                    executedOrdersCount += 1;
                }
                if (bookEdge != nullptr && quantity != 0)
                {
                    bookEdge->getHeadOrder()->partiallyFillOrder(quantity);
                    executedOrdersCount += 1;
                }
                return 0;
            } else {
                // Execute entire priceLimit level - use marketOrderHelper to consume all orders
                quantity -= priceLimitVolume;
                marketOrderHelper(orderId, isBid, priceLimitVolume);
            }
        }
        return quantity;
    }
}

// When a stop order overlaps with the highest buy or lowest sell, immediately
// execute it as if it were a market order (direct call to avoid recursion)
int TradingEngine::stopOrderAsMarketOrder(int orderId, bool isBid, int quantity, int stopPrice)
{
    if (isBid && bestAsk != nullptr && stopPrice <= bestAsk->getLimitPrice()) [[likely]]
    {
        executedOrdersCount = 0;
        AVLTreeBalanceCount = 0;
        marketOrderHelper(orderId, true, quantity);
        executeStopOrders(true);
        return 0;
    } else if (!isBid && bestBid != nullptr && stopPrice >= bestBid->getLimitPrice()) [[unlikely]]
    {
        executedOrdersCount = 0;
        AVLTreeBalanceCount = 0;
        marketOrderHelper(orderId, false, quantity);
        executeStopOrders(false);
        return 0;
    }
    return quantity;
}

// When a priceLimit order that used to be a stop priceLimit order overlaps with the highest buy or lowest sell, 
// immediately execute it as if it were a market order
int TradingEngine::existingOrderAsMarketOrder(Order* headOrder, bool isBid)
{
    int quantity = headOrder->getShares();
    int orderId = headOrder->getOrderId();
    int levelPrice = headOrder->getLimit();
    
    if (isBid) [[likely]]
    {
        while (bestAsk != nullptr && bestAsk->getLimitPrice() <= levelPrice)
        {
            if (quantity <= bestAsk->getTotalVolume())
            {
                deleteFromOrderMap(orderId);
                orderPool_.free(headOrder);
                marketOrderHelper(orderId, isBid, quantity);
                return 0;
            } else {
                quantity -= bestAsk->getTotalVolume();
                marketOrderHelper(orderId, isBid, bestAsk->getTotalVolume());
            }
        }
        return quantity;
    } else [[unlikely]]
    {
        while (bestBid != nullptr && bestBid->getLimitPrice() >= levelPrice)
        {
            if (quantity <= bestBid->getTotalVolume())
            {
                deleteFromOrderMap(orderId);
                orderPool_.free(headOrder);
                marketOrderHelper(orderId, isBid, quantity);
                return 0;
            } else {
                quantity -= bestBid->getTotalVolume();
                marketOrderHelper(orderId, isBid, bestBid->getTotalVolume());
            }
        }
        return quantity;
    }
}

// When a stop priceLimit order overlaps with the highest buy or lowest sell, immediately
// execute it as if it were a priceLimit order
int TradingEngine::stopLimitOrderAsLimitOrder(int orderId, bool isBid, int quantity, int levelPrice, int stopPrice)
{
    if (isBid && bestAsk != nullptr && stopPrice <= bestAsk->getLimitPrice())
    {
        addLimitOrder(orderId, true, quantity, levelPrice);
        return 0;
    } else if (!isBid && bestBid != nullptr && stopPrice >= bestBid->getLimitPrice())
    {
        addLimitOrder(orderId, false, quantity, levelPrice);
        return 0;
    }
    return quantity;
}

// Executes any stop orders which need to be executed
void TradingEngine::executeStopOrders(bool isBid)
{
    if (isBid) [[likely]]
    {
        // Execute any buy stop market orders
        // If the book is empty and can't complete stop market order then it just doesn't execute and is forgotten.
        while (lowestStopBid != nullptr && (bestAsk == nullptr || lowestStopBid->getLimitPrice() <= bestAsk->getLimitPrice()))
        {
            Order* headOrder = lowestStopBid->getHeadOrder();
            if (headOrder->getLimit() == 0)
            {
                int quantity = headOrder->getShares();
                headOrder->execute();
                if (lowestStopBid->getSize() == 0)
                {
                    deleteStopLevel(lowestStopBid);
                }
                deleteFromOrderMap(headOrder->getOrderId());
                orderPool_.free(headOrder);
                marketOrderHelper(0, true, quantity);
            } else {
                // stopLimitOrders.erase(headOrder);
                stopLimitOrderToLimitOrder(headOrder, isBid);
            }
        }
    } else [[unlikely]]
    {
        // Execute any sell stop market orders
        // If the book is empty and can't complete stop market order then it just doesn't execute and is forgotten.
        while (highestStopAsk != nullptr && (bestBid == nullptr || highestStopAsk->getLimitPrice() >= bestBid->getLimitPrice()))
        {
            Order* headOrder = highestStopAsk->getHeadOrder();
            if (headOrder->getLimit() == 0)
            {
                int quantity = headOrder->getShares();
                headOrder->execute();
                if (highestStopAsk->getSize() == 0)
                {
                    deleteStopLevel(highestStopAsk);
                }
                deleteFromOrderMap(headOrder->getOrderId());
                orderPool_.free(headOrder);
                marketOrderHelper(0, false, quantity);
            } else {
                // stopLimitOrders.erase(headOrder);
                stopLimitOrderToLimitOrder(headOrder, isBid);
            }
        }
    }
}

// Turn stop priceLimit order into priceLimit order
void TradingEngine::stopLimitOrderToLimitOrder(Order* headOrder, bool isBid)
{
    auto& bookEdge = isBid ? lowestStopBid : highestStopAsk;
    headOrder->execute();
    if (bookEdge->getSize() == 0)
    {
        deleteStopLevel(bookEdge);
    }

    // Account for order being executed immediately - majority of cases
    int quantity = existingOrderAsMarketOrder(headOrder, isBid);
    
    if (quantity != 0)
    {
        headOrder->setShares(quantity);
        auto& priceLimitMap = isBid ? bidLevelMap : askLevelMap;
        int levelPrice = headOrder->getLimit();
        auto it = priceLimitMap.find(levelPrice);
        if (it == priceLimitMap.end()) {
            addLimit(levelPrice, isBid);
            it = priceLimitMap.find(levelPrice);
        }
        it->second->append(headOrder);
        // priceLimitOrders.insert(headOrder);
    }
}

// Function which actually executes the market order.
// If the book is empty and can't complete market order then market order just doesn't execute and is forgotten
void TradingEngine::marketOrderHelper(int orderId, bool isBid, int quantity)
{
    PriceLevel*& bookEdge = isBid ? bestAsk : bestBid;

    while (bookEdge != nullptr && bookEdge->getHeadOrder()->getShares() <= quantity)
    {
        Order* headOrder = bookEdge->getHeadOrder();
        quantity -= headOrder->getShares();
        headOrder->execute();
        if (bookEdge->getSize() == 0)
        {
            deleteLimit(bookEdge);
        }
        deleteFromOrderMap(headOrder->getOrderId());
        orderPool_.free(headOrder);
        executedOrdersCount += 1;
    }
    if (bookEdge != nullptr && quantity != 0)
    {
        bookEdge->getHeadOrder()->partiallyFillOrder(quantity);
        executedOrdersCount += 1;
    }
}

// Update height from children (O(1))
void TradingEngine::updateLimitHeight(PriceLevel* priceLimit) {
    int lh = priceLimit->getLeftChild() ? priceLimit->getLeftChild()->getHeight() : 0;
    int rh = priceLimit->getRightChild() ? priceLimit->getRightChild()->getHeight() : 0;
    priceLimit->setHeight(1 + std::max(lh, rh));
}

// Get height difference between a priceLimits children (O(1))
int TradingEngine::priceLimitHeightDifference(PriceLevel* priceLimit) {
    int lh = priceLimit->getLeftChild() ? priceLimit->getLeftChild()->getHeight() : 0;
    int rh = priceLimit->getRightChild() ? priceLimit->getRightChild()->getHeight() : 0;
    return lh - rh;
}

// RR rotation for AVL restructure
PriceLevel* TradingEngine::rr_rotate(PriceLevel* parent) {
    PriceLevel* newParent = parent->getRightChild();
    parent->setRightChild(newParent->getLeftChild());
    if (newParent->getLeftChild() != nullptr)
    {
        newParent->getLeftChild()->setParent(parent);
    }
    newParent->setLeftChild(parent);
    if (parent->getParent() != nullptr)
    {
        newParent->setParent(parent->getParent());
    } else {
        newParent->setParent(nullptr);
        auto& tree = parent->getBuyOrSell() ? bidTree : askTree;
        tree = newParent;
    }
    parent->setParent(newParent);
    updateLimitHeight(parent);
    updateLimitHeight(newParent);
    return newParent;
}

// LL rotation for AVL restructure
PriceLevel* TradingEngine::ll_rotate(PriceLevel* parent) {
    PriceLevel* newParent = parent->getLeftChild();
    parent->setLeftChild(newParent->getRightChild());
    if (newParent->getRightChild() != nullptr)
    {
        newParent->getRightChild()->setParent(parent);
    }
    newParent->setRightChild(parent);
    if (parent->getParent() != nullptr)
    {
        newParent->setParent(parent->getParent());
    } else {
        newParent->setParent(nullptr);
        auto& tree = parent->getBuyOrSell() ? bidTree : askTree;
        tree = newParent;
    }
    parent->setParent(newParent);
    updateLimitHeight(parent);
    updateLimitHeight(newParent);
    return newParent;
}

// LR rotation for AVL restructure
PriceLevel* TradingEngine::lr_rotate(PriceLevel* parent) {
    PriceLevel* newParent = parent->getLeftChild();
    parent->setLeftChild(rr_rotate(newParent));
    return ll_rotate(parent);
}

// RL rotation for AVL restructure
PriceLevel* TradingEngine::rl_rotate(PriceLevel* parent) {
    PriceLevel* newParent = parent->getRightChild();
    parent->setRightChild(ll_rotate(newParent));
    return rr_rotate(parent);
}

// Check if the AVL tree needs to be restructured
PriceLevel* TradingEngine::balance(PriceLevel* priceLimit) {
    int bal_factor = priceLimitHeightDifference(priceLimit);
    if (bal_factor > 1) {
        if (priceLimitHeightDifference(priceLimit->getLeftChild()) >= 0)
            priceLimit = ll_rotate(priceLimit);
        else
            priceLimit = lr_rotate(priceLimit);
        AVLTreeBalanceCount += 1;
    } else if (bal_factor < -1) {
        if (priceLimitHeightDifference(priceLimit->getRightChild()) > 0)
            priceLimit = rl_rotate(priceLimit);
        else
            priceLimit = rr_rotate(priceLimit);
        AVLTreeBalanceCount += 1;
    }
    return priceLimit;
}

// RR rotation for AVL stop tree restructure
PriceLevel* TradingEngine::rr_rotateStop(PriceLevel* parent) {
    PriceLevel* newParent = parent->getRightChild();
    parent->setRightChild(newParent->getLeftChild());
    if (newParent->getLeftChild() != nullptr)
    {
        newParent->getLeftChild()->setParent(parent);
    }
    newParent->setLeftChild(parent);
    if (parent->getParent() != nullptr)
    {
        newParent->setParent(parent->getParent());
    } else {
        newParent->setParent(nullptr);
        auto& tree = parent->getBuyOrSell() ? stopBidTree : stopAskTree;
        tree = newParent;
    }
    parent->setParent(newParent);
    updateLimitHeight(parent);
    updateLimitHeight(newParent);
    return newParent;
}

// LL rotation for AVL stop tree restructure
PriceLevel* TradingEngine::ll_rotateStop(PriceLevel* parent) {
    PriceLevel* newParent = parent->getLeftChild();
    parent->setLeftChild(newParent->getRightChild());
    if (newParent->getRightChild() != nullptr)
    {
        newParent->getRightChild()->setParent(parent);
    }
    newParent->setRightChild(parent);
    if (parent->getParent() != nullptr)
    {
        newParent->setParent(parent->getParent());
    } else {
        newParent->setParent(nullptr);
        auto& tree = parent->getBuyOrSell() ? stopBidTree : stopAskTree;
        tree = newParent;
    }
    parent->setParent(newParent);
    updateLimitHeight(parent);
    updateLimitHeight(newParent);
    return newParent;
}

// LR rotation for AVL stop tree restructure
PriceLevel* TradingEngine::lr_rotateStop(PriceLevel* parent) {
    PriceLevel* newParent = parent->getLeftChild();
    parent->setLeftChild(rr_rotateStop(newParent));
    return ll_rotateStop(parent);
}

// RL rotation for AVL stop tree restructure
PriceLevel* TradingEngine::rl_rotateStop(PriceLevel* parent) {
    PriceLevel* newParent = parent->getRightChild();
    parent->setRightChild(ll_rotateStop(newParent));
    return rr_rotateStop(parent);
}

// Check if the AVL stop tree needs to be restructured
PriceLevel* TradingEngine::balanceStop(PriceLevel* priceLimit) {
    int bal_factor = priceLimitHeightDifference(priceLimit);
    if (bal_factor > 1) {
        if (priceLimitHeightDifference(priceLimit->getLeftChild()) >= 0)
            priceLimit = ll_rotateStop(priceLimit);
        else
            priceLimit = lr_rotateStop(priceLimit);
        AVLTreeBalanceCount += 1;
    } else if (bal_factor < -1) {
        if (priceLimitHeightDifference(priceLimit->getRightChild()) > 0)
            priceLimit = rl_rotateStop(priceLimit);
        else
            priceLimit = rr_rotateStop(priceLimit);
        AVLTreeBalanceCount += 1;
    }
    return priceLimit;
}
