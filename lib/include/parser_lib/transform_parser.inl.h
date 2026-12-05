#pragma once

#include "parser.h"

template<typename Dst, typename Func, typename Src>
	requires(std::is_invocable_r_v<Dst, Func, Src>)
class TTransformParser : public IParser<Dst> {
private:
	using TBase = IParser<Dst>;
	using TBase::TResultType;

	TParserPtr<Src> SrcParser;
	Func F;

public:
	template<typename T = Func>
	TTransformParser(
		TParserPtr<Src> srcParser,
		T&& f
	)
		: SrcParser(std::move(srcParser))
		, F(std::forward<T>(f))
	{}

	std::optional<TResultType> Parse(std::string_view sv) const override {
		auto r = SrcParser->Parse(sv);
		if (!r.has_value()) {
			return std::nullopt;
		}
		return TResultType {
			.Value = std::invoke(F, r->Value),
			.Remaining = r->Remaining
		};
	}
};

template<typename Dst, typename Func, typename Src>
	requires(std::is_invocable_r_v<Dst, Func, Src&&>)
TParserPtr<Dst> Transform(TParserPtr<Src> parser, Func&& func) {
	return std::make_unique<TTransformParser<Dst, Func, Src>>(std::move(parser), std::forward<Func>(func));
}

template<typename Func, typename Src>
	requires(std::is_invocable_v<Func, Src&&>)
TParserPtr<TFuncRes<Func, Src>> Transform(TParserPtr<Src> parser, Func&& func) {
	using Dst = TFuncRes<Func, Src>;
	return Transform<Dst, Func, Src>(std::move(parser), std::forward<Func>(func));
}

template<typename Func, typename Src>
	requires(std::is_invocable_v<Func, Src>)
TParserPtr<TFuncRes<Func, Src>> operator>>=(TParserPtr<Src> parser, Func&& func) {
	using Dst = TFuncRes<Func, Src>;
	return Transform<Dst, Func, Src>(std::move(parser), std::forward<Func>(func));
}
