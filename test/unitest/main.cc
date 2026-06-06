#include <gtest/gtest.h>
#include "dwarfParser.h"
#include "google/protobuf/stubs/strutil.h"
#include "google/protobuf/util/json_util.h"
#include "libelfin/dwarf/dwarf++.hh"
#include "libelfin/elf/elf++.hh"
#include "shared/struct_layout.pb.h"
class DwarfParserTest : public testing::Test {
protected:
    void SetUp() override {
        elf_path_ = "../../../../dwarf_test";
        struct_name_ = "ComplexStruct";
    }

    std::string elf_path_;
    std::string struct_name_;
};

TEST_F(DwarfParserTest, BaseTypeUnsignedIntMappedToUINT32) {  // NOLINT
    DwarfParams params{.elf_name = elf_path_, .target_struct_name = struct_name_};
    DwarfParser parser(params);

    const auto& type_map = parser.GetTypeMap();
    const auto& info_map = parser.GetInfoMap();
    
    bool found_unsigned_int = false;
    for (const auto& entry : info_map) {
        const dwarf::die& node = entry.second;
        if (node.tag == dwarf::DW_TAG::base_type) {
            std::string type_name;
            for (const auto& attr : node.attributes()) {
                if (attr.first == dwarf::DW_AT::name) {
                    type_name = dwarf::to_string(attr.second);
                    break;
                }
            }
            if (type_name == "unsigned int") {
                // 验证对应的类型是否正确映射为UINT32
                EXPECT_EQ(type_map.at(entry.first), struct_layout::UINT32);
                found_unsigned_int = true;
                break;
            }
        }
    }

    EXPECT_TRUE(found_unsigned_int);
}
auto main(int argc, char** argv) -> int {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
