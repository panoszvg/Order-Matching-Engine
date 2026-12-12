#ifndef BOOK_H
#define BOOK_H

#pragma once

#include "Logger.h"
#include "IOrderBook.h"
#include "strategy/IOrderMatchingStrategy.h"
#include <mutex>
#include <chrono>
#include <functional>
#include <memory>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <unordered_map>
#include <nlohmann/json.hpp>

using std::unique_ptr;
using std::ostringstream;
using std::unordered_map;
using std::invalid_argument;

using json = nlohmann::json;

class Book : public IOrderBook {
public:
	using Clock = std::function<std::chrono::system_clock::time_point()>;

private:
	mutable std::mutex bookMutex;
	unordered_map<string, Order> allOrders;
	BuyBucket  buyOrders;
	SellBucket sellOrders;
	unique_ptr<IOrderMatchingStrategy> matcher;
	unique_ptr<Security> security;
	// Arrival order is the order in which the book accepts orders under bookMutex.
	// std::mutex is not fair: between orders racing for the lock, the winner is
	// arbitrary. The sequence matches the order matching ran in, not network order.
	// TODO: restore nextSequence (and each order's sequence) along with the book
	// state on startup, so time priority survives a restart.
	uint64_t nextSequence = 0;
	Clock clock;
	void insertOrderUnlocked(Order& order);
	void cancelOrderUnlocked(const std::string& orderId);
	Order& orderLookupUnlocked(const std::string& orderId);
	json toJsonUnlocked() const;

public:
	explicit Book(unique_ptr<IOrderMatchingStrategy> matcher, unique_ptr<Security> security,
	              Clock clock = [] { return std::chrono::system_clock::now(); });

	void insertOrder(Order& order) override;
	void cancelOrder(const string& orderId) override;
	void modifyOrder(const string& orderId, double newQty, double newPrice) override;
	void setMatchingStrategy(std::unique_ptr<IOrderMatchingStrategy> newMatcher);
	void setSecurity(std::unique_ptr<Security> security);
	Order& orderLookup(const string& orderId) override;

	Security& getSecurity() override;
	OrderMap& getOrders() override;
	BuyBucket& getBuyOrders() override;
	SellBucket& getSellOrders() override;

	void printBuyOrders() override;
	void printBuyOrdersFromAll() override;
	void printSellOrders() override;
	void printSellOrdersFromAll() override;

	void exportSnapshot() const;
	json toJson() const;

};

#endif // BOOK_H