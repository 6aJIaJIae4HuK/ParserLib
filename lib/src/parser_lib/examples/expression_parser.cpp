#include <parser_lib/examples/expression_parser.h>

#include <charconv>

namespace NExamples {

class TIntNode : public IExpressionNode {
private:
    int Value;
public:
    explicit TIntNode(int value)
        : Value(value)
    {
    }

    int Evaluate() const override {
        return Value;
    }
};

class TPlusNode : public IExpressionNode {
private:
    std::unique_ptr<IExpressionNode> Left;
    std::unique_ptr<IExpressionNode> Right;
public:
    TPlusNode(
        std::unique_ptr<IExpressionNode> left,
        std::unique_ptr<IExpressionNode> right
    )
        : Left(std::move(left))
        , Right(std::move(right))
    {}

    int Evaluate() const override {
        return Left->Evaluate() + Right->Evaluate();
    }
};

class TMulNode : public IExpressionNode {
private:
    std::unique_ptr<IExpressionNode> Left;
    std::unique_ptr<IExpressionNode> Right;
public:
    TMulNode(
        std::unique_ptr<IExpressionNode> left,
        std::unique_ptr<IExpressionNode> right
    )
        : Left(std::move(left))
        , Right(std::move(right))
    {
    }

    int Evaluate() const override {
        return Left->Evaluate() * Right->Evaluate();
    }
};

class TNegateNode : public IExpressionNode {
private:
    std::unique_ptr<IExpressionNode> Expr;
public:
    explicit TNegateNode(std::unique_ptr<IExpressionNode> expr)
        : Expr(std::move(expr))
    {
    }

    int Evaluate() const override {
        return -Expr->Evaluate();
    }
};

std::optional<int> StrToInt(std::string_view sv) {
    int res{};
    if (std::from_chars(sv.data(), sv.data() + sv.length(), res).ec == std::errc{})
        return res;
    return std::nullopt;
}

TParserPtr<TExpressionPtr> Expression();
TParserPtr<TExpressionPtr> Term();
TParserPtr<TExpressionPtr> Factor();
TParserPtr<TExpressionPtr> Number();

TParserPtr<TExpressionPtr> Expression() {
    return ParseJoined(Term(), "+") >>
        [](std::vector<TExpressionPtr> terms) -> TExpressionPtr {
            auto cur = std::move(terms[0]);
            for (size_t i = 1; i < terms.size(); ++i)
                cur = std::make_unique<TPlusNode>(std::move(cur), std::move(terms[i]));
            return cur; 
        };
}

TParserPtr<TExpressionPtr> Term() {
    return Maybe(Consume('-')) * ParseJoined(Factor(), "*") >>
        [](std::optional<char> c, std::vector<TExpressionPtr> terms) -> TExpressionPtr {
            auto cur = std::move(terms[0]);
            if (c) {
                cur = std::make_unique<TNegateNode>(std::move(cur));
            }
            for (size_t i = 1; i < terms.size(); ++i)
                cur = std::make_unique<TMulNode>(std::move(cur), std::move(terms[i]));
            return cur;
        };
}

TParserPtr<TExpressionPtr> Factor() {
    return Number() + (Seq(Consume('('), Lazy<TExpressionPtr>(Expression), Consume(')')) >> GetItem<1>);
}

TParserPtr<TExpressionPtr> Number() {
    return ConsumeWhile([](char c) { return '0' <= c && c <= '9'; }) >> StrToInt >> [](int i) -> TExpressionPtr { return std::make_unique<TIntNode>(i); };
}

TParserPtr<TExpressionPtr> CreateExpressionParser() {
    // TODO: how to rewrite to GetItem<0>?
    // Now it's CE
    return Expression() * Eof() >> [](std::tuple<TExpressionPtr> p) { return std::move(std::get<0>(p)); };
}

}