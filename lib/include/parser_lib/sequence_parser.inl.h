#pragma once

#include "parser.h"

template<typename T>
decltype(auto) AsTuple(T&& t) {
    if constexpr (Tuple<T>) {
        return std::forward<T>(t);
    } else {
        return std::forward_as_tuple(std::forward<T>(t));
    }
}

template<EitherNonTupleOrFlatTuple... Ts>
class TSequenceParser : public IParser<TFlattenTuple<Ts...>> {
private:
    using TBase = IParser<TFlattenTuple<Ts...>>;
    using typename TBase::TResultType;
    std::tuple<TParserPtr<Ts>...> InnerParsers;

    template<size_t I, typename... AccTs>
    std::optional<TResultType> ParseStep(std::string_view cur, AccTs&&... acc) const {
        if constexpr (I == sizeof...(Ts)) {
            return std::optional<TResultType>(
                std::in_place,
                TResultType{
                    .Value = std::tuple_cat(AsTuple(std::forward<AccTs>(acc))...),
                    .Remaining = cur
                }
            );
        } else {
            auto r = std::get<I>(InnerParsers)->Parse(cur);
            if (!r.has_value()) {
                return std::nullopt;
            }
            return ParseStep<I + 1>(r->Remaining, std::forward<AccTs>(acc)..., std::move(r->Value));
        }
    }

public:
    explicit TSequenceParser(TParserPtr<Ts>... parsers)
        : InnerParsers(std::move(parsers)...)
    {}

    std::optional<TResultType> Parse(std::string_view sv) const override {
        return ParseStep<0>(sv);
    }
};

template<EitherNonTupleOrFlatTuple... Ts>
TParserPtr<TFlattenTuple<Ts...>> Seq(TParserPtr<Ts>... parsers) {
    return std::make_unique<TSequenceParser<Ts...>>(std::move(parsers)...);
}

template<EitherNonTupleOrFlatTuple T1, EitherNonTupleOrFlatTuple T2>
TParserPtr<TFlattenTuple<T1, T2>> operator*(TParserPtr<T1> p1, TParserPtr<T2> p2) {
    return Seq(std::move(p1), std::move(p2));
}
