#pragma once

#include "parser.h"

template<typename Dst, typename Func, typename Src>
	requires(std::is_invocable_r_v<Dst, Func, Src>)
class TTransformParser : public IParser<TUnwrapped<Dst>> {
private:
	using TBase = IParser<TUnwrapped<Dst>>;
	using TResultType = typename TBase::TResultType;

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
		if constexpr (Optional<Dst>) {
			auto v = std::invoke(F, std::move(r->Value));
			if (!v.has_value()) {
				return std::nullopt;
			}
			return TResultType {
				.Value = std::move(*v),
				.Remaining = r->Remaining
			};
		} else {
			return TResultType {
				.Value = std::invoke(F, std::move(r->Value)),
				.Remaining = r->Remaining
			};
		}
	}
};

template<typename Dst, typename Func>
	requires(IsFunction<Func>&& std::convertible_to<TUnwrapped<TFuncRes<Func>>, Dst>)
TParserPtr<TUnwrapped<Dst>> Transform(TParserPtr<TFuncArg<Func>> parser, Func&& func) {
	return std::make_unique<TTransformParser<Dst, Func, TFuncArg<Func>>>(std::move(parser), std::forward<Func>(func));
}

template<typename Func>
	requires(IsFunction<Func>)
TParserPtr<TUnwrapped<TFuncRes<Func>>> Transform(TParserPtr<TFuncArg<Func>> parser, Func&& func) {
	return std::make_unique<TTransformParser<TFuncRes<Func>, Func, TFuncArg<Func>>>(std::move(parser), std::forward<Func>(func));
}

template<typename Func>
	requires(IsFunction<Func>)
TParserPtr<TUnwrapped<TFuncRes<Func>>> operator>>(TParserPtr<TFuncArg<Func>> parser, Func&& func) {
	using Src = TFuncArg<Func>;
	using Dst = TFuncRes<Func>;
	return std::make_unique<TTransformParser<TFuncRes<Func>, Func, TFuncArg<Func>>>(std::move(parser), std::forward<Func>(func));
}
