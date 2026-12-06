#pragma once

#include "traits.h"
#include "parser.h"

template<Appendable Cont>
class TManyParser : public IParser<Cont> {
private:
	using T = typename Cont::value_type;
	using TBase = typename IParser<Cont>;
	using TBase::TResultType;
	TParserPtr<T> Parser;
public:
	explicit TManyParser(TParserPtr<T> parser)
		: Parser(std::move(parser))
	{}

	std::optional<TResultType> Parse(std::string_view sv) const override {
		Cont c;
		bool finished = false;
		while (!finished) {
			auto r = Parser->Parse(sv);
			if (!r.has_value()) {
				finished = true;
			} else {
				if constexpr (PushBackable<Cont>) {
					c.push_back(std::move(r->Value));
				} else if constexpr (Insertable<Cont>){
					c.insert(std::move(r->Value));
				} else {
					static_assert(AlwaysFalse<Cont>, "Container neither push_backable nor insertable");
				}
				sv = r->Remaining;
			}
		}
		return TResultType {
			.Value = std::move(c),
			.Remaining = sv
		};
	}
};

template<Appendable Cont>
TParserPtr<Cont> Many(TParserPtr<typename Cont::value_type> parser) {
	return std::make_unique<TManyParser<Cont>>(std::move(parser));
}

template<typename T>
TParserPtr<std::vector<T>> Many(TParserPtr<T> parser) {
	return Many<std::vector<T>>(std::move(parser));
}

template<Appendable Cont>
TParserPtr<Cont> AtLeastOne(TParserPtr<typename Cont::value_type> parser) {
	return Many(std::move(parser)) >>= (
		[]<typename T>(T&& t) -> std::optional<std::decay_t<T>> {
			if (t.size() == 0) {
				return std::nullopt;
			}
			return std::forward<T>(t);
		}
	);
}

template<typename T>
TParserPtr<std::vector<T>> AtLeastOne(TParserPtr<T> parser) {
	return AtLeastOne<std::vector<T>>(std::move(parser));
}