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
template<typename T>
	requires(!std::is_reference_v<T>)
class IParser {
public:
	using TValueType = T;

	using TResultType = TParseResult<T>;

	// Parsing given string
	// Would using words
	// "parse failed"    <=> std::nullopt
	// "parsed x"        <=> std::optional{r} (r.Value == x)
	// "remains y"       <=> std::optional{r} (r.Remaining == y)
	// Holds invariant      sv == a + Parse(sv).Remaining => Parse(a).Value == Parse(sv) && Parse(a).Remaining == ""
	// Parse longest prefix sv == a + Parse(sv).Remaining && Parse(sv).Remaining.length() > 0 => Parse(a + sv[0]) == std::nullopt
	virtual std::optional<TResultType> Parse(std::string_view sv) const = 0;

	virtual ~IParser() = default;
};

template<typename T>
using TParserPtr = std::unique_ptr<IParser<T>>;

// Parser doing nothing but pass
TParserPtr<std::string_view> Noop();

// Parser checks whether sv starts with char/chars
TParserPtr<std::tuple<>> StartsWith(char c);
TParserPtr<std::tuple<>> StartsWith(std::string_view sv);

// Parser consuming prefix char/chars
TParserPtr<std::string_view> Consume(char c);
TParserPtr<std::string_view> Consume(std::string_view sv);

// Parser consuming until first occurance of c (including c)
TParserPtr<std::string_view> ConsumeUntil(char c);

// Parser consuming exactly x chars
TParserPtr<std::string_view> ConsumeExactly(size_t cnt);

#include "symbol_parser.inl.h" // IWYU pragma: export
