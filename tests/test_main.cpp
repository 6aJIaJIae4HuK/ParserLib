#include <parser_lib/parser.h>

#include <gtest/gtest.h>

TEST(TestConsume, starts_with) {
    auto parser = StartsWith('c');
    auto res = parser->Parse("com");
    EXPECT_TRUE(res.has_value());
    EXPECT_EQ(res->Value, std::make_tuple());
    EXPECT_EQ(res->Remaining, "com");
}

TEST(TestConsume, consume_char) {
    auto parser = Consume('c');
    auto res = parser->Parse("com");
    EXPECT_TRUE(res.has_value());
    EXPECT_EQ(res->Value, "c");
    EXPECT_EQ(res->Remaining, "om");
}

TEST(TestConsume, consume_str) {
    auto parser = Consume("com");
    auto res = parser->Parse("com");
    EXPECT_TRUE(res);
    EXPECT_EQ(res->Value, "com");
    EXPECT_EQ(res->Remaining, "");
}

TEST(TestConsume, consume_str_failed_1) {
    auto parser = Consume("com");
    auto res = parser->Parse("crm");
    EXPECT_FALSE(res);
}

TEST(TestConsume, consume_str_failed_2) {
    auto parser = Consume("com");
    auto res = parser->Parse("co");
    EXPECT_FALSE(res);
}

TEST(TestConsume, consume_until_1) {
    auto parser = ConsumeUntil('c');
    auto res = parser->Parse("co");
    EXPECT_TRUE(res);
    EXPECT_EQ(res->Value, "");
    EXPECT_EQ(res->Remaining, "co");
}

TEST(TestConsume, consume_until_2) {
    auto parser = ConsumeUntil('a');
    auto res = parser->Parse("co");
    EXPECT_TRUE(res);
    EXPECT_EQ(res->Value, "co");
    EXPECT_EQ(res->Remaining, "");
}

TEST(TestConsume, consume_until_3) {
    auto parser = ConsumeUntil('o');
    auto res = parser->Parse("co");
    EXPECT_TRUE(res);
    EXPECT_EQ(res->Value, "c");
    EXPECT_EQ(res->Remaining, "o");
}

TEST(TestConsume, consume_exactly_good_1) {
    auto parser = ConsumeExactly(5);
    auto res = parser->Parse("command");
    EXPECT_TRUE(res);
    EXPECT_EQ(res->Value, "comma");
    EXPECT_EQ(res->Remaining, "nd");
}

TEST(TestConsume, consume_exactly_good_2) {
    auto parser = ConsumeExactly(0);
    auto res = parser->Parse("command");
    EXPECT_TRUE(res);
    EXPECT_EQ(res->Value, "");
    EXPECT_EQ(res->Remaining, "command");
}

TEST(TestConsume, consume_exactly_good_3) {
    auto parser = ConsumeExactly(7);
    auto res = parser->Parse("command");
    EXPECT_TRUE(res);
    EXPECT_EQ(res->Value, "command");
    EXPECT_EQ(res->Remaining, "");
}


TEST(TestConsume, consume_exactly_failed_1) {
    auto parser = ConsumeExactly(5);
    auto res = parser->Parse("com");
    EXPECT_FALSE(res);
}

TEST(TestConsume, consume_exactly_failed_2) {
    auto parser = ConsumeExactly(4);
    auto res = parser->Parse("com");
    EXPECT_FALSE(res);
}
