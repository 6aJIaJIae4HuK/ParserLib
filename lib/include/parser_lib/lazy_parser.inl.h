#pragma once

#include "parser.h"

template<typename T, typename Func>
	requires(std::is_invocable_r_v<TParserPtr<T>, Func>)
class TLazyParser : public IParser<T> {
private:
	Func F;
	mutable TParserPtr<T> Impl;
public:
	template<typename F1>
	TLazyParser(F1&& f)
		: F(std::forward<F1>(f))
	{
	}

	std::optional<TParseResult<T>> Parse(std::string_view sv) const override {
		if (Impl) {
			return Impl->Parse(sv);
		} else {
			Impl = F();
			return Impl->Parse(sv);
		}
	}
};

template<typename T, typename Func>
	requires(std::is_invocable_r_v<TParserPtr<T>, Func>)
TParserPtr<T> Lazy(Func&& func) {
	return std::make_unique<TLazyParser<T, Func>>(std::forward<Func>(func));
}