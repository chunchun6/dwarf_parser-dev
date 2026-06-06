#include <unordered_map>
#include "gmock/gmock.h"
#include "gtest/gtest.h"

namespace dwarf_parser {
  class CommonTests : public testing::Test {
  public:
    void SetUp() override {}
    void TearDown() override {}
  };
  TEST_F(CommonTests, Common) {
    EXPECT_TRUE(true) << "Common Test\n";
  }
} // namespace dwarf_parser
