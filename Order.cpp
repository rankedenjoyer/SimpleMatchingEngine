#include "Order.hpp"
#include "Limit.hpp"
#include <iostream>

Order::Order(int _idNumber, bool _buyOrSell, int _quantity, int _limit)
	: idNumber(_idNumber), buyOrSell(_buyOrSell), quantity(_quantity), limit(_limit),
	nextOrder(nullptr), prevOrder(nullptr), parentLimit(nullptr) { }

int Order::getQuantity() const {
	return quantity;
}

int Order::getOrderId() const {
	return idNumber;
}

bool Order::getBuyOrSell() const {
	return buyOrSell;
}

int Order::getLimit() const {
	return limit;
}

Limit* Order::getParentLimit() const {
	return parentLimit;
}

void Order::partiallyFillOrder(int orderedQuantity) {
	quantity -= orderedQuantity;
	if (parentLimit != nullptr) parentLimit->partiallyFillTotalVolume(orderedQuantity);

}

void Order::cancel() {
	if (parentLimit == nullptr) {
		return;
	}
	if (prevOrder == nullptr) {
		parentLimit->headOrder = nextOrder;
	}
	else {
		prevOrder->nextOrder = nextOrder;
	}
	if (nextOrder == nullptr) {
		parentLimit->tailOrder = prevOrder;
	}
	else {
		nextOrder->prevOrder = prevOrder;
	}
	if (parentLimit != nullptr) {
		parentLimit->partiallyFillTotalVolume(quantity);
		parentLimit->size -= 1;
	}
	nextOrder = nullptr;
	prevOrder = nullptr;
	parentLimit = nullptr;

}

void Order::execute() {
	if (parentLimit == nullptr) {
		return;
	}
	parentLimit->headOrder = nextOrder;
	if (nextOrder == nullptr) {
		parentLimit->tailOrder = nullptr;
	}
	else {
		nextOrder->prevOrder = nullptr;
	}
	nextOrder = nullptr;
	prevOrder = nullptr;
	parentLimit->partiallyFillTotalVolume(quantity);
	parentLimit->size -= 1;
}

void Order::modifyOrder(int newQuantity, int newLimit) {
	cancel();
	quantity = newQuantity;
	limit = newLimit;
	nextOrder = nullptr;
	prevOrder = nullptr;
	parentLimit = nullptr;
}

void Order::setQuantity(int newQuantity) {
	if (parentLimit != nullptr) {
		int delta = quantity - newQuantity;
		parentLimit->partiallyFillTotalVolume(delta);
	}
	quantity = newQuantity;

}

void Order::print() const
{
	std::cout << "Order ID: " << idNumber
		<< ", Order Type: " << (buyOrSell == 1 ? "buy" : "sell")
		<< ", Order Size: " << quantity
		<< ", Order Limit: " << limit
		<< std::endl;
}