#pragma once

#include <parser_lib/parser.h>

#include <gtest/gtest.h>

struct TNotParsable {};

static constexpr TNotParsable NotParsable;

template<typename T>
void RunTest(TParserPtr<T> parser, std::string_view sv, TNotParsable) {
	ASSERT_FALSE(parser->Parse(sv));
}

template<typename T, typename V>
	requires(IsFunction<V> && std::is_convertible_v<TFuncRes<V>, bool> && std::is_convertible_v<T, TFuncArg<V>>)
void RunTest(TParserPtr<T> parser, std::string_view sv, V&& predicate, std::string_view expectedRemaining) {
	auto res = parser->Parse(sv);
	ASSERT_TRUE(res);
	EXPECT_EQ(res->Remaining, expectedRemaining);
	EXPECT_TRUE(predicate(res->Value));

	// check reusability
	auto res1 = parser->Parse(sv);
	ASSERT_TRUE(res1);
	EXPECT_EQ(res1->Remaining, expectedRemaining);
	EXPECT_TRUE(predicate(res->Value));

	if (res->Remaining.empty()) {
		return;
	}
	if (res->Remaining == sv) { // Just peeking parser should not check further
		return;
	}

	ASSERT_TRUE(sv.length() >= res->Remaining.length());
	std::string_view parsedPrefix = sv.substr(0, sv.length() - res->Remaining.length());
	ASSERT_EQ(res->Remaining.data(), sv.data() + parsedPrefix.length());
	RunTest(std::move(parser), parsedPrefix, predicate, "");
}

template<typename T, typename V>
	requires std::equality_comparable_with<typename TParserPtr<T>::element_type::TValueType, const V&>
void RunTest(TParserPtr<T> parser, std::string_view sv, const V& expectedValue, std::string_view expectedRemaining) {
	RunTest(std::move(parser), sv, [&expectedValue](const T& t) { return t == expectedValue; }, expectedRemaining);
}
