#pragma once
#include <memory>
#include <string>
#include "Book.h"

int runInsertCancelBenchmark(Book& book);
int runMatchSimulationBenchmark(Book& book);
int runMixedLoadBenchmark(Book& book);
int runBenchmark(const std::string& type, const std::string& strategyName);