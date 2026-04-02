#ifndef ORDER_HPP
#define ORDER_HPP

class Limit;

class Order {
private:
	int idNumber;
	bool buyOrSell;
	int quantity;
	int limit;
	Order* nextOrder;
	Order* prevOrder;
	Limit* parentLimit;
	friend class Limit;
public:
	Order(int _idNumber, bool _buyOrSell, int _quantity, int _limit);
	int getQuantity() const;
	int getOrderId() const;
	bool getBuyOrSell() const;
	int getLimit() const;
	Limit* getParentLimit() const;
	void partiallyFillOrder(int orderedQuantity);
	void cancel();
	void execute();
	void modifyOrder(int newQuantity, int newLimit);
	void setQuantity(int newQuantity);
	void print() const;
};


#endif
