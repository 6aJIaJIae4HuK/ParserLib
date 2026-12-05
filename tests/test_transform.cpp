#include "test_util.h"

#include <parser_lib/parser.h>

#include <gtest/gtest.h>

namespace {
	std::optional<int> ParseDigit(char c) {
		if ('0' <= c && c <= '9')
			return c - '0';
		return std::nullopt;
	}
}

TEST(TestTransform, transform_good_1) {
	auto parser = ConsumeAny() >>= ParseDigit;
	RunTest(std::move(parser), "1co", 1, "co");
}
