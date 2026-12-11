#include "test_util.h"

#include <parser_lib/parser.h>

#include <gtest/gtest.h>

namespace {
	std::optional<int> ParseDigit(char c) {
		if ('0' <= c && c <= '9')
			return c - '0';
		return std::nullopt;
	}

	int MultiplyByTwo(int v) {
		return 2 * v;
	}

	std::optional<std::string> ToString(int d) {
		switch (d) {
		case 0:
			return "zero";
		case 1:
			return "one";
		case 2:
			return "two";
		case 3:
			return "three";
		case 4:
			return "four";
		case 5:
			return "five";
		case 6:
			return "six";
		case 7:
			return "seven";
		case 8:
			return "eight";
		case 9:
			return "nine";
		default:
			return std::nullopt;
		}
	}

	struct TStringier {
		std::optional<std::string> Stringify(int v) const {
			return ToString(v);
		}
	};

	struct TStringifierFunctor {
		std::optional<std::string> operator()(int v) const {
			return ToString(v);
		}
	};

	struct TStringifieble {
		int V;

		std::string Stringify() const {
			return *ToString(V);
		}
	};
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
	auto parser = ConsumeAny() >> ParseDigit >> MultiplyByTwo;
	RunTest(std::move(parser), "9co", 18, "co");
}

TEST(TestTransform, transform_good_4) {
	auto parser = ConsumeAny() >> ParseDigit >> [](int v) { return std::make_tuple(TStringier{}, v); } >> [](const TStringier& s, int v) { return s.Stringify(v); };
	RunTest(std::move(parser), "9co", "nine", "co");
}

TEST(TestTransform, transform_good_5) {
	auto parser = ConsumeAny() >> ParseDigit >> TStringifierFunctor{};
	RunTest(std::move(parser), "9co", "nine", "co");
}

TEST(TestTransform, transform_good_6) {
	auto parser = ConsumeAny() >> ParseDigit >> [](int v) { return TStringifieble{ v }; } >> &TStringifieble::Stringify;
	RunTest(std::move(parser), "9co", "nine", "co");
}