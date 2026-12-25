#pragma once

#include "../parser.h"

#include <cctype>

static inline TParserPtr<std::string_view> ConsumeWhileSpaces() {
	return ConsumeWhile([](char c) -> bool { return std::isspace(static_cast<unsigned char>(c)); });
}

template<typename T>
TParserPtr<T> WrapInBrackets(TParserPtr<T> parser, char l, char r) {
	return Consume(l) * std::move(parser) * Consume(r) >> GetItem<1>;
}

