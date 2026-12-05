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

template<typename Dst, typename Func, typename Src>
	requires(std::is_invocable_r_v<Dst, Func, Src&&>)
TParserPtr<TUnwrapped<Dst>> TransformImpl(TParserPtr<Src> parser, Func&& func) {
	return std::make_unique<TTransformParser<Dst, Func, Src>>(std::move(parser), std::forward<Func>(func));
}

template<typename Dst, typename Func, typename Src>
	requires(std::is_invocable_r_v<Dst, Func, Src&&>)
TParserPtr<TUnwrapped<Dst>> Transform(TParserPtr<Src> parser, Func&& func) {
	return TransformImpl<Dst, Func, Src>(std::move(parser), std::forward<Func>(func));
}

template<typename Func, typename Src>
	requires(std::is_invocable_v<Func, Src&&>)
TParserPtr<TTransformedDst<Func, Src>> Transform(TParserPtr<Src> parser, Func&& func) {
	using Dst = TFuncRes<Func, Src>;
	return Transform<Dst, Func, Src>(std::move(parser), std::forward<Func>(func));
}

template<typename Func, typename Src>
	requires(std::is_invocable_v<Func, Src>)
TParserPtr<TTransformedDst<Func, Src>> operator>>=(TParserPtr<Src> parser, Func&& func) {
	using Dst = TFuncRes<Func, Src>;
	return Transform<Dst, Func, Src>(std::move(parser), std::forward<Func>(func));
}
