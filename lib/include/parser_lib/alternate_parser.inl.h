#pragma once

#include "parser.h"

template<EitherNonVariantOrUniqueVariant... Ts>
class TAlternateParser : public IParser<TUniqueVariant<Ts...>> {
private:
    using TBase = IParser<TUniqueVariant<Ts...>>;
    using typename TBase::TResultType;
    std::tuple<TParserPtr<Ts>...> InnerParsers;

    template<size_t I>
    std::optional<TResultType> ParseStep(std::string_view cur) const {
        if constexpr (I == sizeof...(Ts)) {
            return std::nullopt;
        } else {
            auto r = std::get<I>(InnerParsers)->Parse(cur);
            if (r.has_value()) {
                return TResultType{
                    .Value = std::move(r->Value),
                    .Remaining = r->Remaining
                };
            }
            return ParseStep<I + 1>(cur);
        }
    }

public:
    explicit TAlternateParser(TParserPtr<Ts>... parsers)
        : InnerParsers(std::move(parsers)...)
    {
    }

    std::optional<TResultType> Parse(std::string_view sv) const override {
        return ParseStep<0>(sv);
    }
};

template<EitherNonVariantOrFlatVariant... Ts>
TParserPtr<TUniqueVariant<Ts...>> OneOf(TParserPtr<Ts>... parsers) {
    static_assert(UniqueVariant<TVaredType<TUniqueVariant<Ts...>>>);
    return std::make_unique<TAlternateParser<Ts...>>(std::move(parsers)...);
}

// Helper operator for alternatives
// writing like p1 + p2 + p3 + p4 (result would be same as OneOf(p1, p2, p3, p4))
template<EitherNonVariantOrFlatVariant T1, EitherNonVariantOrFlatVariant T2>
TParserPtr<TUniqueVariant<T1, T2>> operator+(TParserPtr<T1> parser1, TParserPtr<T2> parser2) {
    static_assert(UniqueVariant<TVaredType<TUniqueVariant<T1, T2>>>);
    return std::make_unique<TAlternateParser<T1, T2>>(std::move(parser1), std::move(parser2));
}
