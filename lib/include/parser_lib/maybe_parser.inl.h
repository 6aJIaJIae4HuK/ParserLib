#pragma once

#include "parser.h"

template<typename T>
class TMaybeParser : public IParser<std::optional<T>> {
private:
	TParserPtr<T> Parser;

	using TBase = IParser<std::optional<T>>;
	using TResultType = typename TBase::TResultType;
public:
	explicit TMaybeParser(TParserPtr<T> parser)
		: Parser(std::move(parser))
	{}

	std::optional<TResultType> Parse(std::string_view sv) const override {
		auto r = Parser->Parse(sv);
		if (r.has_value()) {
			return TResultType{
				.Value = std::move(r->Value),
				.Remaining = r->Remaining
			};
		} else {
			return TResultType{
				.Value = std::nullopt,
				.Remaining = sv
			};
		}
	}
};

template<typename T>
TParserPtr<std::optional<T>> Maybe(TParserPtr<T> parser) {
	return std::make_unique<TMaybeParser<T>>(std::move(parser));
}
