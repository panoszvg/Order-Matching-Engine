#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "Order.h"
#include "Book.h"
#include "Security.h"
#include "strategy/PriceTimePriorityStrategy.h"
#include "strategy/TopProRataStrategy.h"

using Clock = std::chrono::high_resolution_clock;

Order createTestOrder(double price, double quantity, const std::string& security = "TEST", const std::string& typeStr = "BUY") {
	OrderType type = (typeStr == "BUY") ? BUY : SELL;
	return Order(security, type, quantity, price);
}

int runInsertCancelBenchmark(Book& book) {
	std::cout << "[Insert + Cancel Benchmark]\n";

	const int insertCount = 1000000;
	const int cancelCount = 100000;
	const std::string& symbol = book.getSecurity().getSymbol();

	auto buildStart = Clock::now();
	std::vector<Order> orders;
	orders.reserve(insertCount);
	for (int i = 0; i < insertCount; ++i) {
		orders.push_back(createTestOrder(100.0 + (i % 10), 1.0, symbol, "BUY"));
	}
	auto buildEnd = Clock::now();
	std::chrono::duration<double> buildElapsed = buildEnd - buildStart;
	std::cout << "Build: " << buildElapsed.count() << "s (not included below)\n";

	auto insertStart = Clock::now();

	for (auto& order : orders) {
		book.insertOrder(order);
	}

	auto cancelStart = Clock::now();

	for (int i = 0; i < cancelCount; ++i) {
		book.cancelOrder(orders[i].id);
	}

	auto end = Clock::now();
	std::chrono::duration<double> insertElapsed = cancelStart - insertStart;
	std::chrono::duration<double> cancelElapsed = end - cancelStart;
	std::chrono::duration<double> totalElapsed = end - insertStart;
	const int totalCount = insertCount + cancelCount;

	std::cout << "Inserts: " << insertCount
			  << " | Duration: " << insertElapsed.count() << "s"
			  << " | Throughput: " << insertCount / insertElapsed.count() << " inserts/sec\n";
	std::cout << "Cancels: " << cancelCount
			  << " | Duration: " << cancelElapsed.count() << "s"
			  << " | Throughput: " << cancelCount / cancelElapsed.count() << " cancels/sec\n";
	std::cout << "Total: " << totalCount
			  << " | Duration: " << totalElapsed.count() << "s"
			  << " | Throughput: " << totalCount / totalElapsed.count() << " ops/sec" << std::endl;

	return 0;
}

int runMatchSimulationBenchmark(Book& book) {
	std::cout << "[Match Simulation Benchmark]\n";

	const int pairCount = 500000;
	const std::string& symbol = book.getSecurity().getSymbol();

	auto buildStart = Clock::now();
	std::vector<Order> orders;
	orders.reserve(2 * pairCount);
	for (int i = 0; i < pairCount; ++i) {
		orders.push_back(createTestOrder(101.0, 1.0, symbol, "BUY"));
		orders.push_back(createTestOrder(100.0, 1.0, symbol, "SELL"));
	}
	auto buildEnd = Clock::now();
	std::chrono::duration<double> buildElapsed = buildEnd - buildStart;
	std::cout << "Build: " << buildElapsed.count() << "s (not included below)\n";

	auto start = Clock::now();

	for (auto& order : orders) {
		book.insertOrder(order);
	}

	auto end = Clock::now();
	std::chrono::duration<double> elapsed = end - start;
	const int orderCount = static_cast<int>(orders.size());
	double throughput = orderCount / elapsed.count();
	std::cout << "Orders inserted: " << orderCount
			<< " | Duration: " << elapsed.count() << "s"
			<< " | Throughput: " << throughput << " orders/sec\n";
	return 0;
}

int runMixedLoadBenchmark(Book& book) {
	std::cout << "[Mixed Load Benchmark]\n";

	const int insertCount = 1000000;
	const std::string& symbol = book.getSecurity().getSymbol();

	auto buildStart = Clock::now();
	std::vector<Order> orders;
	orders.reserve(insertCount);
	for (int i = 0; i < insertCount; ++i) {
		auto type = (i % 2 == 0) ? "BUY" : "SELL";
		orders.push_back(createTestOrder(100.0 + (i % 5), 1.0, symbol, type));
	}
	auto buildEnd = Clock::now();
	std::chrono::duration<double> buildElapsed = buildEnd - buildStart;
	std::cout << "Build: " << buildElapsed.count() << "s (not included below)\n";

	auto start = Clock::now();

	const OrderMap& resting = book.getOrders();
	int cancelCount = 0;
	int skippedCount = 0;
	for (int i = 0; i < insertCount; ++i) {
		book.insertOrder(orders[i]);

		if (i % 20 == 0 && i > 0) {
			const std::string& id = orders[i - 20].id;
			if (resting.count(id)) {
				book.cancelOrder(id); // occasional cancel
				++cancelCount;
			} else {
				++skippedCount;
			}
		}
	}

	auto end = Clock::now();
	std::chrono::duration<double> elapsed = end - start;
	const int totalCount = insertCount + cancelCount;
	std::cout << "Inserts: " << insertCount
			<< " | Cancels: " << cancelCount
			<< " | Skipped (already filled): " << skippedCount << "\n";
	std::cout << "Total: " << totalCount
			<< " | Duration: " << elapsed.count() << "s"
			<< " | Throughput: " << totalCount / elapsed.count() << " ops/sec" << std::endl;
	return 0;
}

int runBenchmark(const std::string& type, const std::string& strategyName) {
	std::unique_ptr<IOrderMatchingStrategy> strategy;
	if (strategyName == "pricetime") {
		strategy = std::make_unique<PriceTimePriorityStrategy>();
	} else if (strategyName == "prorata") {
		strategy = std::make_unique<TopProRataStrategy>();
	} else {
		std::cerr << "Unknown strategy '" << strategyName << "' (use pricetime or prorata)\n";
		return 1;
	}

	if (type != "insertcancel" && type != "match" && type != "mixed") {
		std::cerr << "Unknown benchmark '" << type << "' (use insertcancel, match or mixed)\n";
		return 1;
	}

	Book book(std::move(strategy), std::make_unique<Security>("BENCH", 0.001, 0.05));
	std::cout << "Strategy: " << strategyName << "\n";

	if (type == "insertcancel") return runInsertCancelBenchmark(book);
	if (type == "match") return runMatchSimulationBenchmark(book);
	return runMixedLoadBenchmark(book);
}
