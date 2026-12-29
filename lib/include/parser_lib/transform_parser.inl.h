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

template<typename Func>
	requires(IsFunction<Func>)
TParserPtr<TTransformDst<Func>> operator>>(TParserPtr<TTransformSrc<Func>> parser, Func&& func) {
	using Dst = TFuncRes<TWrappedFunc<Func>>;
	static_assert(std::is_same_v<TTransformDst<Func>, TUnwrapped<Dst>>);
	return std::make_unique<TTransformParser<Dst, TWrappedFunc<Func>, TTransformSrc<Func>>>(std::move(parser), Wrap(std::forward<Func>(func)));
}

template<size_t Idx, typename... Ts>
	requires(Idx < sizeof...(Ts))
TParserPtr<std::tuple_element_t<Idx, std::tuple<Ts...>>> operator>>(TParserPtr<std::tuple<Ts...>> parser, TTupleItemGetterTag<Idx> func) {
	return std::move(parser) >> [](Ts&&... args) -> decltype(auto) { return std::get<Idx>(std::forward_as_tuple(std::forward<Ts>(args)...)); };
}
