#ifndef BOOK_HPP
#define BOOK_HPP

#include <unordered_map>
#include <vector>
#include <random>
#include <unordered_set>

class Limit;
class Order;
class Book {
private:
	Limit* buyTree;
	Limit* sellTree;
	Limit* lowestSell;
	Limit* highestBuy;

	Limit* stopBuyTree;
	Limit* stopSellTree;
	Limit* highestStopSell;
	Limit* lowestStopBuy;
	int lastTradePrice = -1;
	bool executingStops = false;
	std::unordered_map<int, Order*> orderMap;
	std::unordered_map<int, Limit*> limitBuyMap;
	std::unordered_map<int, Limit*> limitSellMap;
	std::unordered_map<int, Limit*> stopBuyMap; 
	std::unordered_map<int, Limit*> stopSellMap;
	Limit* rebalanceUpToRoot(Limit* root, Limit* from);
	Limit* eraseFromTree(Limit* root, Limit* target, Limit*& rebalanceFrom);
	void addLimit(int limitPrice, bool buyOrSell);
	void addStop(int stopPrice, bool buyOrSell);
	Limit* insert(Limit* root, Limit* limit, Limit* parent = nullptr);
	//Limit* insertStop(Limit* root, Limit* limit, Limit* parent = nullptr);
	void updateBookEdgeInsert(Limit* newLimit);
	void updateStopBookEdgeInsert(Limit* newStop);
	void updateBookEdgeRemove();
	void updateStopBookEdgeRemove();
	void changeBookRoots(Limit* limit);
	void changeStopBookRoots(Limit* limit);
	void deleteLimit(Limit* limit);
	void deleteStopLevel(Limit* limit);
	void deleteFromOrderMap(int orderId);
	void deleteFromLimitMaps(int LimitPrice, bool buyOrSell);
	void deleteFromStopMap(int StopPrice, bool buyOrSell);
	int limitOrderAsMarketOrder(int orderId, bool buyOrSell, int quantity, int limitPrice);
	int existingOrderAsMarketOrder(Order* headOrder, bool buyOrSell);
	int stopLimitOrderAsMarketOrder(int orderId, bool buyOrSell, int quantity, int limitPrice, int StopPrice);
	
	void marketOrderHelper(int orderId, bool buyOrSell, int quantity);

	int limitHeightDifference(Limit* limit);
	Limit* rr_rotate(Limit* limit);
	Limit* ll_rotate(Limit* limit);
	Limit* lr_rotate(Limit* limit);
	Limit* rl_rotate(Limit* limit);
	Limit* balance(Limit* limit);
	Limit* rr_rotateStop(Limit* limit);
	Limit* ll_rotateStop(Limit* limit);
	Limit* lr_rotateStop(Limit* limit);
	Limit* rl_rotateStop(Limit* limit);
	Limit* balanceStop(Limit* limit);

public: 
	Book();
	~Book();
	int executedOrdersCount = 0;
	int AVLTreeBalanceCount = 0;
	

	Limit* getBuyTree() const;
	Limit* getSellTree() const;
	Limit* getLowestSell() const;
	Limit* getHighestBuy() const;
	Limit* getStopBuyTree() const;
	Limit* getStopSellTree() const;
	Limit* getHighestStopSell() const;
	Limit* getLowestStopBuy() const;

	void marketOrder(int orderId, bool buyOrSell, int quantity);
	void addLimitOrder(int orderId, bool buyOrSell, int quantity, int limitPrice);
	void cancelLimitOrder(int orderId);
	void modifyLimitOrder(int orderId, int newQuantity, int newLimit);
	void addStopOrder(int orderId, bool buyOrSell, int quantity, int stopPrice);
	void cancelStopOrder(int orderId);
	void modifyStopOrder(int orderId, int newQuantity, int newStopPrice);
	void addStopLimitOrder(int orderId, bool buyOrSell, int quantity, int limitPrice, int stopPrice);
	void cancelStopLimitOrder(int orderId);
	void modifyStopLimitOrder(int orderid, int newQuantity, int newLimitPrice, int newStopPrice);

	int getLimitHeight(Limit* limit) const;
	Order* searchOrderMap(int orderId) const;
	Limit* searchLimitMaps(int limitPrice, bool buyOrSell) const;
	Limit* searchStopMap(int stopPrice, bool buyOrSell) const;
	void executeStopOrders(bool buyOrSell);
	int getLastTradePrice() const;

	void stopLimitOrdertoLimitOrder(Order* headOrder, bool buyOrSell);


};

#endif