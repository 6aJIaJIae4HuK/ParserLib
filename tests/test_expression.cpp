#include "test_util.h"

#include <parser_lib/examples/expression_parser.h>

#include <gtest/gtest.h>

TEST(TestExpression, good_1) {
    auto parser = NExamples::CreateExpressionParser();
    RunTest(std::move(parser), "2", [](const NExamples::TExpressionPtr& expr) { return expr->Evaluate() == 2; }, "");
}

TEST(TestExpression, good_2) {
	auto parser = NExamples::CreateExpressionParser();
	RunTest(std::move(parser), "9*2+2*(2+3)", [](const NExamples::TExpressionPtr& expr) { return expr->Evaluate() == 28; }, "");
}

TEST(TestExpression, good_3) {
	auto parser = NExamples::CreateExpressionParser();
	RunTest(std::move(parser), "-9*2", [](const NExamples::TExpressionPtr& expr) { return expr->Evaluate() == -18; }, "");
}

TEST(TestExpression, bad_1) {
	auto parser = NExamples::CreateExpressionParser();
	RunTest(std::move(parser), "9*-2", NotParsable);
}
