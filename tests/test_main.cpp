#include "test_util.h"

#include <parser_lib/parser.h>

#include <gtest/gtest.h>

TEST(TestConsume, starts_with_good_1) {
    auto parser = StartsWith('c');
    RunTest(std::move(parser), "com", Unit, "com");
}

TEST(TestConsume, consume_char_good_1) {
    auto parser = Consume('c');
    RunTest(std::move(parser), "com", std::string_view{ "c" }, "om");
}

TEST(TestConsume, consume_str_good_1) {
    auto parser = Consume("com");
    RunTest(std::move(parser), "com", std::string_view{ "com" }, "");
}

TEST(TestConsume, consume_str_failed_1) {
    auto parser = Consume("com");
    RunTest(std::move(parser), "crm", NotParsable);
}

TEST(TestConsume, consume_str_failed_2) {
    auto parser = Consume("com");
    RunTest(std::move(parser), "co", NotParsable);
}

TEST(TestConsume, consume_any_good_1) {
    auto parser = ConsumeAny();
    RunTest(std::move(parser), "co", std::string_view{ "c" }, "o");
}

TEST(TestConsume, consume_any_failed_1) {
    auto parser = ConsumeAny();
    RunTest(std::move(parser), "", NotParsable);
}

TEST(TestConsume, consume_until_good_1) {
    auto parser = ConsumeUntil('c');
    RunTest(std::move(parser), "co", std::string_view{ "" }, "co");
}

TEST(TestConsume, consume_until_good_2) {
    auto parser = ConsumeUntil('a');
    RunTest(std::move(parser), "co", std::string_view{ "co" }, "");
}

TEST(TestConsume, consume_until_good_3) {
    auto parser = ConsumeUntil('o');
    RunTest(std::move(parser), "co", std::string_view{ "c" }, "o");
}

TEST(TestConsume, consume_exactly_good_1) {
    auto parser = ConsumeExactly(5);
    RunTest(std::move(parser), "command", std::string_view{ "comma" }, "nd");
}

TEST(TestConsume, consume_exactly_good_2) {
    auto parser = ConsumeExactly(0);
    RunTest(std::move(parser), "command", std::string_view{ "" }, "command");
}

TEST(TestConsume, consume_exactly_good_3) {
    auto parser = ConsumeExactly(7);
    RunTest(std::move(parser), "command", std::string_view{ "command" }, "");
}


TEST(TestConsume, consume_exactly_failed_1) {
    auto parser = ConsumeExactly(5);
    RunTest(std::move(parser), "com", NotParsable);
}

TEST(TestConsume, consume_exactly_failed_2) {
    auto parser = ConsumeExactly(4);
    RunTest(std::move(parser), "com", NotParsable);
}
