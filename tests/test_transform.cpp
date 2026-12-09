#include "test_util.h"

#include <parser_lib/parser.h>

#include <gtest/gtest.h>

namespace {
	std::optional<int> ParseDigit(char c) {
		if ('0' <= c && c <= '9')
			return c - '0';
		return std::nullopt;
	}

	int Double(int v) {
		return 2 * v;
	}
}

TEST(TestTransform, transform_good_1) {
	auto parser = ConsumeAny() >> ParseDigit;
	RunTest(std::move(parser), "1co", 1, "co");
}

TEST(TestTransform, transform_good_2) {
	auto parser = Many(ConsumeAny() >> [](char c) -> int { return c; });
	RunTest(std::move(parser), "cco", std::vector<int> { 99, 99, 111 }, "");
}

TEST(TestTransform, transform_good_3) {
	auto parser = ConsumeAny() >> ParseDigit >> Double;
	RunTest(std::move(parser), "9co", 18, "co");
}