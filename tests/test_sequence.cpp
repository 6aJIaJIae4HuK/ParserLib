#include "test_util.h"

#include <parser_lib/parser.h>

#include <gtest/gtest.h>

TEST(TestSequence, sequence_good_1) {
	auto parser = ConsumeAny() * (ConsumeAny() * ConsumeAny()) >> [](char c1, char c2, char c3) { return std::string(1, c1) + std::string(1, c2) + std::string(1, c3); };
	RunTest(std::move(parser), "1co", "1co", "");
}

