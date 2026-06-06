#ifndef DWARFPARSER_H_
#define DWARFPARSER_H_
#include <fcntl.h>
#include <unistd.h>

#include <cerrno>
#include <cinttypes>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <ostream>
#include <stack>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "libelfin/dwarf/dwarf++.hh"
#include "libelfin/elf/elf++.hh"
#include "shared/struct_layout.pb.h"
struct DwarfParams {
  std::string elf_name;
  std::string target_struct_name;
};

class DwarfParser {
 public:
  explicit DwarfParser(const DwarfParams &params);
  void Parse(const dwarf::die &root);
  auto DumpTreeOut(bool debugPrint = true) -> std::vector<struct_layout::StructLayout>;
  void WriteBinary(const struct_layout::StructLayout &layout, const std::string &suffix);
  ~DwarfParser();
  auto GetTypeMap() const -> const std::map<uint64_t, struct_layout::FieldType> & { return type_map_; }
  auto GetInfoMap() const -> const std::unordered_map<dwarf::section_offset, dwarf::die> & { return info_map_; }

 private:
  std::string target_struct_name_;
  bool layout_limit_;
  uint64_t target_struct_offset_;
  std::map<uint64_t, struct_layout::FieldType> type_map_;
  std::unordered_map<dwarf::section_offset, dwarf::die> info_map_;
  std::map<std::string, uint64_t> struct_offsets_;
  dwarf::die struct_node_;
  struct_layout::StructLayout layout_;
  std::vector<struct_layout::StructLayout> all_layouts_;
  int lfd_ = -1;
  void ProcessBaseType(const dwarf::die &node);
  void MapTypeByTag(const dwarf::die &node);
  void BaseTypeMap(const dwarf::die &node, int depth = 0);
  void CollectDwarfInfo(const dwarf::die &node);
  void CollectStructOffest(const dwarf::die &node, dwarf::section_offset offset);
  void ProcessStruct(const dwarf::die &node, struct_layout::StructLayout *layout, dwarf::DW_AT attr_type,
                     const dwarf::value &attr_value, const std::string &name);
  void ProcessBasicTypeField(struct_layout::StructField *field, const dwarf::die &member_node);
  void ProcessArrayNode(struct_layout::StructField *field, const dwarf::die &array_node,
                        struct_layout::StructField *nested_field, uint64_t array_upper, bool *nameflag);
  void ProcessArrayTypeField(struct_layout::StructField *field, const dwarf::die &member_node,
                             struct_layout::StructField *nested_field);
  void ProcessSpecialTypeField(struct_layout::StructField *field, const dwarf::die &member_node);
  void StoreProtoFile(const dwarf::die &node, struct_layout::StructLayout *layout,
                      std::pair<dwarf::DW_AT, dwarf::value> const &attr, struct_layout::StructField *field,
                      const std::string &name);
  auto StructTreeOut(uint64_t offset) -> dwarf::die;
  void DumpTree(const dwarf::die &node, struct_layout::StructLayout *layout, struct_layout::StructField *field,
                bool debugPrint, const std::string &name, int depth = 0);
};

#endif  // DWARFPARSER_H_
