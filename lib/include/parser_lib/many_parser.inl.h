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
	std::string_view Sep;
public:
	explicit TManyParser(TParserPtr<T> parser, std::string_view sep = "")
		: Parser(std::move(parser))
		, Sep(sep)
	{}

	std::optional<TResultType> Parse(std::string_view sv) const override {
		Cont c;
		bool finished = false;
		bool isFirst = true;
		while (!finished) {
			if (!isFirst) {
				if (sv.starts_with(Sep)) {
					sv.remove_prefix(Sep.length());
				} else {
					finished = true;
					continue;
				}
			}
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
			isFirst = false;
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
	return Many(std::move(parser)) >> (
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



template<Appendable Cont>
TParserPtr<Cont> ParseJoined(TParserPtr<typename Cont::value_type> parser, std::string_view sep) {
	return std::make_unique<TManyParser<Cont>>(std::move(parser), sep);
}

template<typename T>
TParserPtr<std::vector<T>> ParseJoined(TParserPtr<T> parser, std::string_view sep) {
	return ParseJoined<std::vector<T>>(std::move(parser), sep);
}
