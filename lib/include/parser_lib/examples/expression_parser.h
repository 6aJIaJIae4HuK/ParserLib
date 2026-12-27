#pragma once

#include "../parser.h"

// Example of expression parser
// with +, *, ()
namespace NExamples {

class IExpressionNode {
public:
    virtual int Evaluate() const = 0;

    ~IExpressionNode() {}
};

using TExpressionPtr = std::unique_ptr<IExpressionNode>;

TParserPtr<TExpressionPtr> CreateExpressionParser();

}
