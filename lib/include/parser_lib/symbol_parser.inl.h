#pragma once

#include "parser.h"

#include <type_traits>
#include <variant>

// Parser which doing nothing and returns empty string_view
class TNoopParser : public IParser<std::string_view> {
public:
	std::optional<TResultType> Parse(std::string_view sv) const override {
		return TResultType{
			.Value = sv.substr(0, 0),
			.Remaining = sv
		};
	}
};

// Parser which just peek ahead and do not consume any
class TPrefixPeekParser : public IParser<std::tuple<>> {
private:
	std::variant<char, std::string_view> Data;

	std::string_view AsStringView() const {
		if (const auto* c = std::get_if<char>(&Data)) {
			return std::string_view(c, 1);
		}
		return std::get<std::string_view>(Data);
	}
public:
	explicit TPrefixPeekParser(std::string_view prefix)
		: Data(prefix)
	{}

	explicit TPrefixPeekParser(char c)
		: Data(c)
	{}

	std::optional<TResultType> Parse(std::string_view sv) const override {
		if (sv.starts_with(AsStringView())) {
			return TResultType{
				.Value = std::make_tuple(),
				.Remaining = sv
			};
		}
		return std::nullopt;
	}
};

// Parser which accepts symbols by func
// Func returns std::optional<size_t> (nullopt if parse fails, x - if accepting first x symbols)
template<typename Func>
	requires(std::is_invocable_r_v<std::optional<size_t>, Func, std::string_view>)
class TSymbolParser : public IParser<std::string_view> {
private:
	Func F;
public:
	template<typename F1 = Func>
		requires(!std::is_same_v<F1, TSymbolParser>)
	explicit TSymbolParser(F1&& f)
		: F(std::forward<Func>(f))
	{}

	std::optional<TResultType> Parse(std::string_view sv) const override {
		auto x = F(sv);
		if (!x) {
			return std::nullopt;
		}
		return TResultType{
			.Value = sv.substr(0, *x),
			.Remaining = sv.substr(*x)
		};
	}
};

TParserPtr<std::string_view> Noop() {
	return ConsumeExactly(0);
}

TParserPtr<std::tuple<>> StartsWith(char c) {
	return std::make_unique<TPrefixPeekParser>(c);
}

TParserPtr<std::tuple<>> StartsWith(std::string_view prefix) {
	return std::make_unique<TPrefixPeekParser>(prefix);
}

TParserPtr<std::string_view> Consume(char c) {
	auto p = [c](std::string_view sv) -> std::optional<size_t> {
		if (sv.empty()) {
			return std::nullopt;
		}
		return size_t(sv[0] == c);
	};
	return std::make_unique<TSymbolParser<decltype(p)>>(std::move(p));
}

TParserPtr<std::string_view> Consume(std::string_view sv) {
	auto p = [sv](std::string_view s) -> std::optional<size_t> {
		if (s.starts_with(sv))
			return sv.length();
		return std::nullopt;
	};
	return std::make_unique<TSymbolParser<decltype(p)>>(std::move(p));
}

TParserPtr<std::string_view> ConsumeUntil(char c) {
	auto p = [c](std::string_view s) -> std::optional<size_t> {
		size_t i = 0;
		while (i < s.length() && s[i] != c) {
			++i;
		}
		return i;
	};
	return std::make_unique<TSymbolParser<decltype(p)>>(std::move(p));
}

TParserPtr<std::string_view> ConsumeExactly(size_t cnt) {
	auto p = [cnt](std::string_view s) -> std::optional<size_t> {
		if (s.length() < cnt) {
			return std::nullopt;
		}
		return cnt;
	};
	return std::make_unique<TSymbolParser<decltype(p)>>(std::move(p));
}
