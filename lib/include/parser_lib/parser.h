#pragma once

#include <string_view>
#include <optional>
#include <memory>

// Result of successful parsing
// Value - value (duh!)
// Remaining - what remains from parsed string
template<typename T>
struct TParseResult {
	T Value;
	std::string_view Remaining;
};

// Interface of parser
// Parser expected to be stateless, reusable
template<typename T>
	requires(!std::is_reference_v<T>)
class IParser {
public:
	using TValueType = T;

	using TResultType = TParseResult<T>;

	// Parsing given string
	// Would using words
	// "parse failed"            <=> !Parse(sv).has_value()
	// "parsed x and remains y"  <=> Parse(sv).has_value() && Parse(sv)->Value == x && Parse(sv)->Remaining == y
	// Holds invariant "String without remaining parses to same value" (except peeking parsers):
	//     given Parse(sv).has_value():
	//     sv == a + Parse(sv).Remaining => Parse(a).Value == Parse(sv) && Parse(a).Remaining == ""
	virtual std::optional<TResultType> Parse(std::string_view sv) const = 0;

	virtual ~IParser() = default;
};

template<typename T>
using TParserPtr = std::unique_ptr<IParser<T>>;

using TUnitType = std::tuple<>;

static const TUnitType Unit = std::make_tuple();

// Parser doing nothing but pass
TParserPtr<TUnitType> Noop();

// Parser checks whether sv starts with char/chars
TParserPtr<TUnitType> StartsWith(char c);
TParserPtr<TUnitType> StartsWith(std::string_view sv);

// Parser consuming prefix char/chars
// (TODO: Make Consume(char) returns TParserPtr<char>)
TParserPtr<std::string_view> Consume(char c);
TParserPtr<std::string_view> Consume(std::string_view sv);

// Parser consuming any char
// (TODO: Make Consume(char) returns TParserPtr<char>) 
TParserPtr<std::string_view> ConsumeAny();

// Parser consuming until first occurance of c (excluding c)
TParserPtr<std::string_view> ConsumeUntil(char c);

// Parser consuming exactly x chars
TParserPtr<std::string_view> ConsumeExactly(size_t cnt);

#include "symbol_parser.inl.h" // IWYU pragma: export
