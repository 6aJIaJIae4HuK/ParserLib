#include "test_util.h"

#include <parser_lib/examples/expression_parser.h>

#include <gtest/gtest.h>

TEST(TestExpression, good_1) {
    auto parser = NExamples::CreateExpressionParser();
    RunTest(std::move(parser), "2", [](const NExamples::TExpressionPtr& expr) { return expr->Evaluate() == 2; }, "");
}
