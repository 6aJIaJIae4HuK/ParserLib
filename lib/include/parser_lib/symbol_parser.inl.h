#pragma once

#include "parser.h"

#include <type_traits>

// Parser which accepts symbols by func
// Func returns std::optional<size_t> (nullopt if parse fails, x - if accepting first x symbols)
// Peek - just peek ahead or consume
template<typename Func, bool Peek = false>
	requires(std::is_invocable_r_v<std::optional<size_t>, Func, std::string_view>)
class TSymbolParser : public IParser<std::conditional_t<Peek, TUnitType, std::string_view>> {
private:
	Func F;
	using TBase = IParser<std::conditional_t<Peek, TUnitType, std::string_view>>;
	using typename TBase::TResultType;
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
		if constexpr (std::bool_constant<Peek>::value) {
			return TResultType {
				.Value = Unit,
				.Remaining = sv
			};
		} else {
			return TResultType {
				.Value = sv.substr(0, *x),
				.Remaining = sv.substr(*x)
			};
		}
	}
};

TParserPtr<TUnitType> Noop() {
	return StartsWith("");
}

TParserPtr<TUnitType> StartsWith(char c) {
	auto p = [c](std::string_view sv) -> std::optional<size_t> {
		if (sv.empty()) {
			return std::nullopt;
		}
		return size_t(sv[0] == c);
	};
	return std::make_unique<TSymbolParser<decltype(p), true>>(std::move(p));
}

TParserPtr<TUnitType> StartsWith(std::string_view s) {
	auto p = [s](std::string_view sv) -> std::optional<size_t> {
		if (s.starts_with(sv))
			return sv.length();
		return std::nullopt;
	};
	return std::make_unique<TSymbolParser<decltype(p), true>>(std::move(p));
}

TParserPtr<char> Consume(char c) {
	auto p = [c](std::string_view sv) -> std::optional<size_t> {
		if (sv.empty()) {
			return std::nullopt;
		}
		if (sv[0] != c) {
			return std::nullopt;
		}
		return 1;
	};
	TParserPtr<std::string_view> parser = std::make_unique<TSymbolParser<decltype(p)>>(std::move(p));
	return std::move(parser) >> [](std::string_view sv) { return sv[0]; };
}

TParserPtr<std::string_view> Consume(std::string_view sv) {
	auto p = [sv](std::string_view s) -> std::optional<size_t> {
		if (s.starts_with(sv))
			return sv.length();
		return std::nullopt;
	};
	return std::make_unique<TSymbolParser<decltype(p)>>(std::move(p));
}

TParserPtr<char> ConsumeAny() {
	return ConsumeExactly(1) >> ([](std::string_view sv) { return sv[0]; });
}

TParserPtr<std::string_view> ConsumeUntil(char c) {
	return ConsumeWhile([c](char x) { return x != c; });
}

template<Predicate Func>
TParserPtr<std::string_view> ConsumeWhile(Func&& f) {
	auto p = [f = std::forward<Func>(f)](std::string_view s) -> std::optional<size_t> {
		size_t i = 0;
		while (i < s.length() && f(s[i])) {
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

TParserPtr<TUnitType> Eof() {
	auto p = [](std::string_view s) -> std::optional<size_t> {
		if (s.empty()) {
			return 0;
		}
		return std::nullopt;
	};
	return std::make_unique<TSymbolParser<decltype(p)>>(std::move(p)) >> [](std::string_view s) { return Unit; };
}