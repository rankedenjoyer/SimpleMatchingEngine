#include "Book.hpp"
#include "Order.hpp"	
#include "Limit.hpp"
#include <iostream>
#include <algorithm>
#include <iterator>

Book::Book()
	: buyTree(nullptr),
	sellTree(nullptr),
	lowestSell(nullptr),
	highestBuy(nullptr),
	stopBuyTree(nullptr),
	stopSellTree(nullptr),
	highestStopSell(nullptr),
	lowestStopBuy(nullptr),
	executedOrdersCount(0),
	AVLTreeBalanceCount(0) {
}
Book::~Book() {
}

static Limit* leftmost(Limit* n) {
	while (n && n->getLeftChild()) n = n->getLeftChild();
	return n;
}
static Limit* rightmost(Limit* n) {
	while (n && n->getRightChild()) n = n->getRightChild();
	return n;
}

// Replace subtree root in parent (handles root replacement)
static void replaceInParent(Limit*& root, Limit* oldNode, Limit* newNode) {
	Limit* p = oldNode->getParent();
	if (!p) {
		root = newNode;
		if (root) root->setParent(nullptr);
		return;
	}
	if (p->getLeftChild() == oldNode) p->setLeftChild(newNode);
	else                              p->setRightChild(newNode);
	if (newNode) newNode->setParent(p);
}

static Limit* successor(Limit* node) {
	Limit* s = node->getRightChild();
	while (s && s->getLeftChild()) s = s->getLeftChild();
	return s;
}

// Rebalance all the way to root and return final root
Limit* Book::rebalanceUpToRoot(Limit* root, Limit* from) {
	Limit* node = from;
	while (node) {
		Limit* p = node->getParent();
		Limit* balanced = balance(node);      // your existing balance()
		balanced->setParent(p);

		if (!p) {
			root = balanced;
			root->setParent(nullptr);
		}
		else {
			if (p->getLeftChild() == node) p->setLeftChild(balanced);
			else                           p->setRightChild(balanced);
		}
		node = p;
	}
	if (root) root->setParent(nullptr);
	return root;
}

// Erase a node from an AVL tree rooted at 'root'.
// Assumes parent pointers are correct. Returns new root.
// Sets 'rebalanceFrom' to the node where we should start rebalancing.
Limit* Book::eraseFromTree(Limit* root, Limit* target, Limit*& rebalanceFrom) {
	rebalanceFrom = nullptr;
	if (!target) return root;

	Limit* L = target->getLeftChild();
	Limit* R = target->getRightChild();
	Limit* parent = target->getParent();

	if (!L || !R) {
		Limit* child = L ? L : R;
		replaceInParent(root, target, child);
		rebalanceFrom = parent;
	}
	else {
		Limit* succ = successor(target);
		Limit* succParent = succ->getParent();
		Limit* succRight = succ->getRightChild();

		if (succParent != target) {
			// cut succ out of its current location
			succParent->setLeftChild(succRight);
			if (succRight) succRight->setParent(succParent);

			// succ adopts target's right subtree
			succ->setRightChild(R);
			R->setParent(succ);

			rebalanceFrom = succParent;
		}
		else {
			rebalanceFrom = succ;
		}

		// replace target with succ
		replaceInParent(root, target, succ);

		// succ adopts target's left subtree
		succ->setLeftChild(L);
		L->setParent(succ);
	}

	// fully detach target (so delete is safe)
	target->setLeftChild(nullptr);
	target->setRightChild(nullptr);
	target->setParent(nullptr);

	return root;
}

int Book::getLastTradePrice() const {
	return lastTradePrice; 
}

Limit* Book::getBuyTree() const {
	return buyTree;
}

Limit* Book::getSellTree() const {
	return sellTree;
}

Limit* Book::getLowestSell() const {
	return lowestSell;
}

Limit* Book::getHighestBuy() const {
	return highestBuy;
}

Limit* Book::getStopBuyTree() const {
	return stopBuyTree;
}

Limit* Book::getStopSellTree() const {
	return stopSellTree;
}

Limit* Book::getHighestStopSell() const {
	return highestStopSell;
}

Limit* Book::getLowestStopBuy() const {
	return lowestStopBuy;
}

Order* Book::searchOrderMap(int orderId) const {
	auto it = orderMap.find(orderId);
	return (it == orderMap.end()) ? nullptr : it->second;
}

Limit* Book::searchLimitMaps(int limitPrice, bool buyOrSell) const {
	if (buyOrSell) {
		auto it = limitBuyMap.find(limitPrice);
		return (it == limitBuyMap.end()) ? nullptr : it->second;
	}
	else {
		auto it = limitSellMap.find(limitPrice);
		return (it == limitSellMap.end()) ? nullptr : it->second;
	}
}


int Book::getLimitHeight(Limit* limit) const {
	return (limit == nullptr) ? 0 : limit->getHeight();
}

int Book::limitHeightDifference(Limit* limit) {
	if (limit == nullptr) return 0;
	return getLimitHeight(limit->getLeftChild()) - getLimitHeight(limit->getRightChild());
}

static void updateHeight(Limit* node) {
	if (!node) return;
	int lh = node->getLeftChild() ? node->getLeftChild()->getHeight() : 0;
	int rh = node->getRightChild() ? node->getRightChild()->getHeight() : 0;
	node->setHeight(1 + std::max(lh, rh));
}

Limit* Book::ll_rotate(Limit* x) {
	Limit* y = x->getLeftChild();
	Limit* T2 = y ? y->getRightChild() : nullptr;
	y->setRightChild(x);
	x->setLeftChild(T2);
	y->setParent(x->getParent());
	x->setParent(y);
	if (T2) T2->setParent(x);
	updateHeight(x);
	updateHeight(y);
	AVLTreeBalanceCount++;
	return y;
}

Limit* Book::rr_rotate(Limit* x) {
	Limit* y = x->getRightChild();
	Limit* T2 = y ? y->getLeftChild() : nullptr;
	y->setLeftChild(x);
	x->setRightChild(T2);
	y->setParent(x->getParent());
	x->setParent(y);
	if (T2) T2->setParent(x);
	updateHeight(x);
	updateHeight(y);
	AVLTreeBalanceCount++;
	return y;
}

Limit* Book::lr_rotate(Limit* x) {
	x->setLeftChild(rr_rotate(x->getLeftChild()));
	if (x->getLeftChild()) x->getLeftChild()->setParent(x);
	return ll_rotate(x);
}

Limit* Book::rl_rotate(Limit* x) {
	x->setRightChild(ll_rotate(x->getRightChild()));
	if (x->getRightChild()) x->getRightChild()->setParent(x);
	return rr_rotate(x);
}

Limit* Book::balance(Limit* limit) {
	if (!limit) return nullptr;
	updateHeight(limit);
	int bf = limitHeightDifference(limit);
	if (bf > 1) {
		if (limitHeightDifference(limit->getLeftChild()) < 0) {
			return lr_rotate(limit);
		}
		return ll_rotate(limit);
	}
	if (bf < -1) {
		if (limitHeightDifference(limit->getRightChild()) > 0) {
			return rl_rotate(limit);
		}
		return rr_rotate(limit);
	}
	return limit;
}

Limit* Book::insert(Limit* root, Limit* node, Limit* parent) {
	if (root == nullptr) {
		node->setParent(parent);
		return node;
	}
	if (node->getLimitPrice() < root->getLimitPrice()) {
		Limit* newLeft = insert(root->getLeftChild(), node, root);
		root->setLeftChild(newLeft);
		if (newLeft) newLeft->setParent(root);
	}
	else if (node->getLimitPrice() > root->getLimitPrice()) {
		Limit* newRight = insert(root->getRightChild(), node, root);
		root->setRightChild(newRight);
		if (newRight) newRight->setParent(root);
	}
	else {
		return root;
	}
	Limit* newRoot = balance(root);
	newRoot->setParent(parent);
	return newRoot;
}

void Book::updateBookEdgeInsert(Limit* newLimit) {
	if (!newLimit) return;
	if (newLimit->getBuyOrSell()) {
		if (highestBuy == nullptr || newLimit->getLimitPrice() > highestBuy->getLimitPrice()) {
			highestBuy = newLimit;
		}
	}
	else {
		if (lowestSell == nullptr || newLimit->getLimitPrice() < lowestSell->getLimitPrice()) {
			lowestSell = newLimit;
		}
	}
}

void Book::addLimit(int limitPrice, bool buyOrSell) {
	if (buyOrSell) {
		if (limitBuyMap.find(limitPrice) != limitBuyMap.end()) return;
	}
	else {
		if (limitSellMap.find(limitPrice) != limitSellMap.end()) return;
	}
	Limit* level = new Limit(limitPrice, buyOrSell);
	if (buyOrSell) {
		buyTree = insert(buyTree, level, nullptr);
		limitBuyMap[limitPrice] = level;
	}
	else {
		sellTree = insert(sellTree, level, nullptr);
		limitSellMap[limitPrice] = level;
	}
	updateBookEdgeInsert(level);
}



void Book::deleteFromOrderMap(int orderId) {
	auto it = orderMap.find(orderId);
	if (it != orderMap.end()) orderMap.erase(it);
}

void Book::deleteFromLimitMaps(int limitPrice, bool buyOrSell) {
	if (buyOrSell) {
		limitBuyMap.erase(limitPrice);
	}
	else limitSellMap.erase(limitPrice);
}

void Book::addLimitOrder(int orderId, bool buyOrSell, int quantity, int limitPrice) {
	if (quantity <= 0) return;
	if (orderMap.find(orderId) != orderMap.end()) return;

	// First, execute any crossing portion using the shared helper
	int remaining = limitOrderAsMarketOrder(orderId, buyOrSell, quantity, limitPrice);

	// If fully filled, we do NOT add to book or orderMap
	if (remaining <= 0) return;

	// Rest remaining on book
	addLimit(limitPrice, buyOrSell);
	Limit* level = searchLimitMaps(limitPrice, buyOrSell);
	if (!level) return;

	Order* o = new Order(orderId, buyOrSell, remaining, limitPrice);
	level->append(o);
	orderMap[orderId] = o;
}


void Book::cancelLimitOrder(int orderId) {
	Order* order = searchOrderMap(orderId);
	if (!order) return;

	Limit* level = order->getParentLimit();
	order->cancel();

	deleteFromOrderMap(orderId);
	delete order;

	if (level && level->getSize() == 0) {
		deleteLimit(level);
	}
}

void Book::modifyLimitOrder(int orderId, int newQuantity, int newLimit) {
	if (newQuantity <= 0) {
		cancelLimitOrder(orderId);
		return;
	}
	Order* order = searchOrderMap(orderId);
	if (!order) return;
	bool side = order->getBuyOrSell();
	cancelLimitOrder(orderId);
	addLimitOrder(orderId, side, newQuantity, newLimit);
}

void Book::changeBookRoots(Limit* limit) {
	if (!limit) return;
	Limit* root = limit;
	while (root->getParent() != nullptr) {
		root = root->getParent();
	}
	if (limit->getBuyOrSell()) buyTree = root;
	else sellTree = root;
}

void Book::updateBookEdgeRemove() {
	highestBuy = rightmost(buyTree);
	lowestSell = leftmost(sellTree);
}


void Book::deleteLimit(Limit* limit) {
	if (!limit) return;
	if (limit->getSize() != 0) return;

	bool side = limit->getBuyOrSell();
	int price = limit->getLimitPrice();

	deleteFromLimitMaps(price, side);

	// pick correct root by side
	Limit*& root = side ? buyTree : sellTree;

	Limit* rebalanceFrom = nullptr;
	root = eraseFromTree(root, limit, rebalanceFrom);
	root = rebalanceUpToRoot(root, rebalanceFrom);

	delete limit;
	updateBookEdgeRemove();
}


void Book::marketOrder(int orderId, bool buyOrSell, int quantity) {
	if (quantity <= 0) return;
	 if (orderMap.find(orderId) != orderMap.end()) return;
	marketOrderHelper(orderId, buyOrSell, quantity);
}

void Book::marketOrderHelper(int orderId, bool buyOrSell, int quantity) {
	if (quantity <= 0) return;
	if (buyOrSell) {
		// BUY market consumes from lowestSell upward
		while (quantity > 0 && lowestSell != nullptr) {
			Limit* level = lowestSell;
			Order* head = level->getHeadOrder();

			if (!head) {
				// defensive cleanup
				deleteLimit(level);
				continue;
			}
			int tradeQuantity = std::min(quantity, head->getQuantity());
			// trade occurs at resting level price
			lastTradePrice = level->getLimitPrice();

			head->partiallyFillOrder(tradeQuantity);
			quantity -= tradeQuantity;

			// Option B: trigger stops after EACH fill (guard prevents recursion)
			if (!executingStops) {
				executeStopOrders(true);
				executeStopOrders(false);
			}

			if (head->getQuantity() == 0) {
				int doneId = head->getOrderId();
				head->execute();               // detach from FIFO
				deleteFromOrderMap(doneId);
				delete head;
				executedOrdersCount++;
			}

			if (level->getSize() == 0) {
				deleteLimit(level);
			}
		}
	}
	else {
		// SELL market consumes from highestBuy downward
		while (quantity > 0 && highestBuy != nullptr) {
			Limit* level = highestBuy;
			Order* head = level->getHeadOrder();

			if (!head) {
				deleteLimit(level);
				continue;
			}

			int tradeQuantity = std::min(quantity, head->getQuantity());

			lastTradePrice = level->getLimitPrice();

			head->partiallyFillOrder(tradeQuantity);
			quantity -= tradeQuantity;

			if (!executingStops) {
				executeStopOrders(true);
				executeStopOrders(false);
			}

			if (head->getQuantity() == 0) {
				int doneId = head->getOrderId();
				head->execute();
				deleteFromOrderMap(doneId);
				delete head;
				executedOrdersCount++;
			}

			if (level->getSize() == 0) {
				deleteLimit(level);
			}
		}
	}
}


Limit* Book::searchStopMap(int stopPrice, bool buyOrSell) const {
	if (buyOrSell) {
		auto it = stopBuyMap.find(stopPrice);
		return (it == stopBuyMap.end()) ? nullptr : it->second;
	}
	else {
		auto it = stopSellMap.find(stopPrice);
		return (it == stopSellMap.end()) ? nullptr : it->second;
	}
}

void Book::updateStopBookEdgeInsert(Limit* newStop) {
	if (!newStop) return;

	if (newStop->getBuyOrSell()) {
		if (!lowestStopBuy || newStop->getLimitPrice() < lowestStopBuy->getLimitPrice())
			lowestStopBuy = newStop;
	}
	else {
		if (!highestStopSell || newStop->getLimitPrice() > highestStopSell->getLimitPrice())
			highestStopSell = newStop;
	}
}

void Book::updateStopBookEdgeRemove() {
	lowestStopBuy = leftmost(stopBuyTree);
	highestStopSell = rightmost(stopSellTree);
}

void Book::deleteFromStopMap(int stopPrice, bool buyOrSell) {
	if (buyOrSell) stopBuyMap.erase(stopPrice);
	else          stopSellMap.erase(stopPrice);
}

void Book::changeStopBookRoots(Limit* node) {
	if (!node) return;

	Limit* root = node;
	while (root->getParent()) root = root->getParent();

	if (node->getBuyOrSell()) stopBuyTree = root;
	else                         stopSellTree = root;
}


void Book::addStop(int stopPrice, bool buyOrSell) {
	// check correct side map
	if (buyOrSell) {
		if (stopBuyMap.find(stopPrice) != stopBuyMap.end()) return;
	}
	else {
		if (stopSellMap.find(stopPrice) != stopSellMap.end()) return;
	}

	Limit* level = new Limit(stopPrice, buyOrSell);

	if (buyOrSell) {
		stopBuyTree = insert(stopBuyTree, level, nullptr);   // reuse AVL insert
		stopBuyMap[stopPrice] = level;
	}
	else {
		stopSellTree = insert(stopSellTree, level, nullptr);
		stopSellMap[stopPrice] = level;
	}

	updateStopBookEdgeInsert(level);
}

void Book::deleteStopLevel(Limit* level) {
	if (!level) return;
	if (level->getSize() != 0) return;

	bool side = level->getBuyOrSell();
	int stopPrice = level->getLimitPrice();

	// remove from stop map (Option A)
	deleteFromStopMap(stopPrice, side);

	// choose correct stop root
	Limit*& root = side ? stopBuyTree : stopSellTree;

	Limit* rebalanceFrom = nullptr;
	root = eraseFromTree(root, level, rebalanceFrom);
	root = rebalanceUpToRoot(root, rebalanceFrom);

	delete level;
	updateStopBookEdgeRemove();   // recompute lowestStopBuy / highestStopSell
}


void Book::addStopOrder(int orderId, bool buyOrSell, int quantity, int stopPrice) {
	if (quantity <= 0) return;
	if (orderMap.find(orderId) != orderMap.end()) return;

	addStop(stopPrice, buyOrSell);
	Limit* level = searchStopMap(stopPrice, buyOrSell);
	if (!level) return;

	// Store stopPrice in Order::limit field for now (inactive stop)
	Order* o = new Order(orderId, buyOrSell, quantity, 0);
	level->append(o);
	orderMap[orderId] = o;
}

void Book::cancelStopOrder(int orderId) {
	Order* o = searchOrderMap(orderId);
	if (!o) return;

	Limit* level = o->getParentLimit();
	o->cancel();

	deleteFromOrderMap(orderId);
	delete o;

	if (level && level->getSize() == 0) {
		deleteStopLevel(level);
	}
}

void Book::modifyStopOrder(int orderId, int newQuantity, int newStopPrice) {
	if (newQuantity <= 0) {
		cancelStopOrder(orderId);
		return;
	}

	Order* o = searchOrderMap(orderId);
	if (!o) return;

	bool side = o->getBuyOrSell();
	cancelStopOrder(orderId);
	addStopOrder(orderId, side, newQuantity, newStopPrice);
}

int Book::limitOrderAsMarketOrder(int orderId, bool buyOrSell, int quantity, int limitPrice) {
	if (quantity <= 0) return 0;

	int remaining = quantity;

	if (buyOrSell) {
		// BUY crosses the sell book while best ask <= limit
		while (remaining > 0 && lowestSell != nullptr &&
			lowestSell->getLimitPrice() <= limitPrice) {

			Limit* level = lowestSell;

			// If the whole remaining can be satisfied at this level, just execute remaining
			if (level->getTotalVolume() >= remaining) {
				marketOrderHelper(orderId, true, remaining);
				return 0;
			}

			// Otherwise consume the entire level
			int take = level->getTotalVolume();
			if (take <= 0) {
				// defensive cleanup
				deleteLimit(level);
				continue;
			}
			marketOrderHelper(orderId, true, take);
			remaining -= take;
		}
		return remaining;
	}
	else {
		// SELL crosses the buy book while best bid >= limit
		while (remaining > 0 && highestBuy != nullptr &&
			highestBuy->getLimitPrice() >= limitPrice) {

			Limit* level = highestBuy;

			if (level->getTotalVolume() >= remaining) {
				marketOrderHelper(orderId, false, remaining);
				return 0;
			}

			int take = level->getTotalVolume();
			if (take <= 0) {
				deleteLimit(level);
				continue;
			}
			marketOrderHelper(orderId, false, take);
			remaining -= take;
		}
		return remaining;
	}
}

int Book::existingOrderAsMarketOrder(Order* headOrder, bool buyOrSell) {
	if (!headOrder) return 0;

	int remaining = headOrder->getQuantity();
	int limitPrice = headOrder->getLimit();

	// Stop-market shouldn't come here, but keep safe:
	if (limitPrice == 0) {
		// execute as pure market
		marketOrderHelper(0, buyOrSell, remaining);
		return 0;
	}

	if (buyOrSell) {
		while (lowestSell && remaining > 0 && lowestSell->getLimitPrice() <= limitPrice) {
			int take = std::min(remaining, lowestSell->getTotalVolume());
			marketOrderHelper(0, true, take);
			remaining -= take;
		}
	}
	else {
		while (highestBuy && remaining > 0 && highestBuy->getLimitPrice() >= limitPrice) {
			int take = std::min(remaining, highestBuy->getTotalVolume());
			marketOrderHelper(0, false, take);
			remaining -= take;
		}
	}

	return remaining;
}


void Book::stopLimitOrdertoLimitOrder(Order* headOrder, bool buyOrSell) {
	if (!headOrder) return;

	// IMPORTANT: capture stop level via parent pointer BEFORE execute()
	Limit* stopLevel = headOrder->getParentLimit();

	// Detach from stop FIFO (updates stopLevel size/volume)
	headOrder->execute();

	// If stop level empty, delete it (updates lowestStopBuy/highestStopSell internally)
	if (stopLevel && stopLevel->getSize() == 0) {
		deleteStopLevel(stopLevel);
	}

	// Now the SAME order becomes active.
	// It already has limitPrice stored in headOrder->getLimit().
	int remaining = existingOrderAsMarketOrder(headOrder, buyOrSell);

	if (remaining <= 0) {
		// Fully executed during crossing -> remove from map + free
		int id = headOrder->getOrderId();
		deleteFromOrderMap(id);
		delete headOrder;
		return;
	}

	// Rest remaining at its limit
	headOrder->setQuantity(remaining);

	int limitPrice = headOrder->getLimit();
	auto& limitMap = buyOrSell ? limitBuyMap : limitSellMap;

	if (limitMap.find(limitPrice) == limitMap.end()) {
		addLimit(limitPrice, buyOrSell);
	}
	limitMap.at(limitPrice)->append(headOrder);
}


void Book::addStopLimitOrder(int orderId, bool buyOrSell, int quantity, int limitPrice, int stopPrice) {
	if (quantity <= 0) return;
	if (orderMap.find(orderId) != orderMap.end()) return;
	if (limitPrice <= 0) return; // stop-limit must have a limit

	// Create stop level for this side at stopPrice
	addStop(stopPrice, buyOrSell);

	Limit* stopLevel = searchStopMap(stopPrice, buyOrSell);
	if (!stopLevel) return;

	// Store limitPrice in Order::limit; stopPrice is implied by stopLevel->getLimitPrice()
	Order* o = new Order(orderId, buyOrSell, quantity, limitPrice);
	stopLevel->append(o);
	orderMap[orderId] = o;
}

void Book::cancelStopLimitOrder(int orderId) {
	Order* o = searchOrderMap(orderId);
	if (!o) return;

	Limit* stopLevel = o->getParentLimit();
	o->cancel();

	deleteFromOrderMap(orderId);
	delete o;

	if (stopLevel && stopLevel->getSize() == 0) {
		deleteStopLevel(stopLevel);
	}
}

void Book::modifyStopLimitOrder(int orderId, int newQuantity, int newLimitPrice, int newStopPrice) {
	if (newQuantity <= 0) {
		cancelStopLimitOrder(orderId);
		return;
	}
	if (newLimitPrice <= 0) {
		// invalid stop-limit; treat as cancel
		cancelStopLimitOrder(orderId);
		return;
	}

	Order* o = searchOrderMap(orderId);
	if (!o) return;

	bool side = o->getBuyOrSell();
	cancelStopLimitOrder(orderId);
	addStopLimitOrder(orderId, side, newQuantity, newLimitPrice, newStopPrice);
}

void Book::executeStopOrders(bool buyOrSell) {
	if (executingStops) return;
	if (lastTradePrice < 0) return;

	executingStops = true;

	if (buyOrSell) {
		while (lowestStopBuy && lastTradePrice >= lowestStopBuy->getLimitPrice()) {
			Order* head = lowestStopBuy->getHeadOrder();
			if (!head) {
				deleteStopLevel(lowestStopBuy);
				continue;
			}

			if (head->getLimit() == 0) {
				int id = head->getOrderId();
				int qty = head->getQuantity();

				head->execute();
				if (lowestStopBuy->getSize() == 0) deleteStopLevel(lowestStopBuy);

				deleteFromOrderMap(id);
				delete head;

				marketOrderHelper(0, true, qty);
			}
			else {
				// stop-limit conversion handles stopLevel deletion internally
				stopLimitOrdertoLimitOrder(head, true);
			}
		}
	}
	else {
		while (highestStopSell && lastTradePrice <= highestStopSell->getLimitPrice()) {
			Order* head = highestStopSell->getHeadOrder();
			if (!head) {
				deleteStopLevel(highestStopSell);
				continue;
			}

			if (head->getLimit() == 0) {
				int id = head->getOrderId();
				int qty = head->getQuantity();

				head->execute();
				if (highestStopSell->getSize() == 0) deleteStopLevel(highestStopSell);

				deleteFromOrderMap(id);
				delete head;

				marketOrderHelper(0, false, qty);
			}
			else {
				stopLimitOrdertoLimitOrder(head, false);
			}
		}
	}

	executingStops = false;
}
