#include "dwarfParser.h"

DwarfParser::DwarfParser(const DwarfParams &params) {
  target_struct_name_ = params.target_struct_name;
  layout_limit_ = false;
  target_struct_offset_ = 0;
  lfd_ = open(params.elf_name.c_str(), O_RDONLY);
  if (lfd_ < 0) {
    throw std::runtime_error(params.elf_name + ": " + strerror(errno));
  }
  elf::elf ef_t(elf::create_mmap_loader(lfd_));
  dwarf::dwarf dw_t(dwarf::elf::create_loader(ef_t));  // 解析和访问ELF文件中的.debug段信息
  for (const auto &cu_t : dw_t.compilation_units()) {
    Parse(cu_t.root());
  }
}

void DwarfParser::Parse(const dwarf::die &root) {
  BaseTypeMap(root);
  CollectDwarfInfo(root);
  if (target_struct_offset_ == 0 && struct_offsets_.empty()) {
    throw std::runtime_error("Target Struct Not Found!\n");
  }
  if (target_struct_name_ != "build") {
    printf("Target Struct Found at Offset: %lu\n", target_struct_offset_);
  } else {
    printf("Find All Struct's Offset successfully\n");
  }
}

auto DwarfParser::DumpTreeOut(bool debugPrint) -> std::vector<struct_layout::StructLayout> {
  if (target_struct_name_ != "build") {
    struct_node_ = StructTreeOut(target_struct_offset_);
    struct_layout::StructField *field = layout_.add_fields();
    DumpTree(struct_node_, &layout_, field, debugPrint, target_struct_name_);
    all_layouts_.push_back(layout_);
  } else {
    for (const auto &entry : struct_offsets_) {
      std::string s_name = entry.first;
      printf("Target Struct (%s) Found at Offset: %lu\n", s_name.c_str(), entry.second);
      dwarf::die struct_node = StructTreeOut(entry.second);
      struct_layout::StructLayout current_layout;
      struct_layout::StructField *current_field = current_layout.add_fields();
      DumpTree(struct_node, &current_layout, current_field, debugPrint, s_name);
      all_layouts_.push_back(current_layout);
    }
  }
  return all_layouts_;
}

void DwarfParser::ProcessBaseType(const dwarf::die &node) {
  auto key = static_cast<uint64_t>(node.get_section_offset());
  std::string type_name;

  for (const auto &attr : node.attributes()) {
    if (attr.first == dwarf::DW_AT::name) {
      type_name = to_string(attr.second);
      break;
    }
  }

  if (type_name == "long unsigned int" || type_name == "long long unsigned int") {
    type_map_[key] = struct_layout::UINT64;
  } else if (type_name == "unsigned int") {
    type_map_[key] = struct_layout::UINT32;
  } else if (type_name == "unsigned char") {
    type_map_[key] = struct_layout::UINT8;
  } else if (type_name == "short unsigned int") {
    type_map_[key] = struct_layout::UINT16;
  } else if (type_name == "signed char") {
    type_map_[key] = struct_layout::INT8;
  } else if (type_name == "short int") {
    type_map_[key] = struct_layout::INT16;
  } else if (type_name == "int") {
    type_map_[key] = struct_layout::INT32;
  } else if (type_name == "long int" || type_name == "long long int") {
    type_map_[key] = struct_layout::INT64;
  } else if (type_name == "char") {
    type_map_[key] = struct_layout::CHAR;
  } else if (type_name == "double") {
    type_map_[key] = struct_layout::DOUBLE;
  } else if (type_name == "float") {
    type_map_[key] = struct_layout::FLOAT;
  } else if (type_name == "_Bool") {
    type_map_[key] = struct_layout::BOOL;
  } else {
    type_map_[key] = struct_layout::UNKNOWN;
  }
}

void DwarfParser::MapTypeByTag(const dwarf::die &node) {
  auto key = static_cast<uint64_t>(node.get_section_offset());

  if (node.tag == dwarf::DW_TAG::pointer_type) {
    type_map_[key] = struct_layout::POINTER;
  } else if (node.tag == dwarf::DW_TAG::array_type) {
    type_map_[key] = struct_layout::ARRAY;
  } else if (node.tag == dwarf::DW_TAG::structure_type) {
    type_map_[key] = struct_layout::STRUCT;
  } else if (node.tag == dwarf::DW_TAG::union_type) {
    type_map_[key] = struct_layout::UNION;
  }
}

void DwarfParser::BaseTypeMap(const dwarf::die &node, int depth) {
  std::stack<std::pair<dwarf::die, int>> nodes;
  nodes.emplace(node, depth);
  while (!nodes.empty()) {
    std::pair<dwarf::die, int> current_pair = nodes.top();
    nodes.pop();
    const dwarf::die &current = current_pair.first;
    int current_depth = current_pair.second;
    if (current.tag == dwarf::DW_TAG::base_type) {
      ProcessBaseType(current);
    }
    MapTypeByTag(current);
    for (auto it = current.begin(); it != current.end(); ++it) {
      nodes.emplace(*it, current_depth + 1);
    }
  }
}

void DwarfParser::CollectDwarfInfo(const dwarf::die &node) {
  std::stack<dwarf::die> nodes;
  nodes.push(node);
  while (!nodes.empty()) {
    dwarf::die node = nodes.top();
    nodes.pop();
    dwarf::section_offset offset = node.get_section_offset();
    info_map_.insert({offset, node});

    if (target_struct_name_ != "build") {
      for (const auto &attr : node.attributes()) {
        if (to_string(attr.second) == target_struct_name_ && node.tag == dwarf::DW_TAG::typedef_) {
          target_struct_offset_ = offset;
        }
      }
    } else {
      CollectStructOffest(node, offset);
    }
    for (auto it = node.begin(); it != node.end(); ++it) {
      nodes.push(*it);
    }
  }
}

void DwarfParser::CollectStructOffest(const dwarf::die &node, dwarf::section_offset offset) {
  std::string name;
  for (const auto &attr : node.attributes()) {
    if (node.tag == dwarf::DW_TAG::typedef_ && dwarf::DW_AT::name == attr.first) {
      name = to_string(attr.second);
    }
    if (node.tag == dwarf::DW_TAG::typedef_ && dwarf::DW_AT::decl_file == attr.first) {
      if (attr.second.as_uconstant() == 0x00000001) {
        struct_offsets_[name] = offset;
      }
    }
  }
}

void DwarfParser::ProcessStruct(const dwarf::die &node, struct_layout::StructLayout *layout, dwarf::DW_AT attr_type,
                                const dwarf::value &attr_value, const std::string &name) {
  if (target_struct_name_ != "build") {
    if (attr_type == dwarf::DW_AT::name && to_string(attr_value) == target_struct_name_ &&
        node.tag == dwarf::DW_TAG::typedef_) {
      layout->set_struct_name(dwarf::to_string(attr_value));
      layout_limit_ = true;
    }
    if (attr_type == dwarf::DW_AT::byte_size && node.tag == dwarf::DW_TAG::structure_type && layout_limit_) {
      layout->set_struct_size(attr_value.as_uconstant());
      layout_limit_ = false;
    }
  } else {
    if (node.tag == dwarf::DW_TAG::typedef_ && attr_type == dwarf::DW_AT::name && to_string(attr_value) == name) {
      layout->set_struct_name(dwarf::to_string(attr_value));
      layout_limit_ = true;
    }
    if (attr_type == dwarf::DW_AT::byte_size && node.tag == dwarf::DW_TAG::structure_type && layout_limit_) {
      layout->set_struct_size(attr_value.as_uconstant());
      layout_limit_ = false;
    }
  }
}

void DwarfParser::ProcessBasicTypeField(struct_layout::StructField *field, const dwarf::die &member_node) {  // NOLINT
  for (const auto &attr : member_node.attributes()) {
    if (attr.first == dwarf::DW_AT::byte_size) {
      field->set_size(attr.second.as_uconstant());
    }
    if (attr.first == dwarf::DW_AT::name) {
      field->set_type_name(to_string(attr.second));
    }
    if (attr.first == dwarf::DW_AT::data_member_location) {
      field->set_offset(attr.second.as_uconstant());
    }
  }
}

void DwarfParser::ProcessArrayNode(struct_layout::StructField *field, const dwarf::die &array_node,
                                   struct_layout::StructField *nested_field, uint64_t array_upper, bool *nameflag) {
  for (const auto &attr : array_node.attributes()) {
    if (attr.first == dwarf::DW_AT::byte_size) {
      field->set_array_length(array_upper);
      field->set_size(attr.second.as_uconstant() * array_upper);
      nested_field->set_size(attr.second.as_uconstant());
    }
    if (attr.first == dwarf::DW_AT::name) {
      field->set_type_name(to_string(attr.second) + '[' + std::to_string(array_upper) + ']');
      nested_field->set_type_name(to_string(attr.second));
      *nameflag = false;
    }
    if (attr.first == dwarf::DW_AT::type) {
      uint64_t type_offset = attr.second.as_reference().get_section_offset();
      nested_field->set_type(type_map_[type_offset]);
      dwarf::die str_node = StructTreeOut(type_offset);
      for (const auto &attr : str_node.attributes()) {
        if (attr.first == dwarf::DW_AT::byte_size) {
          field->set_array_length(array_upper);
          field->set_size(attr.second.as_uconstant() * array_upper);
          nested_field->set_size(attr.second.as_uconstant());
        }
      }
    }
    if (*nameflag) {
      field->set_type_name("anonymousStruct[" + std::to_string(array_upper) + ']');
      nested_field->set_type_name("anonymousStruct");
    }
  }
}

void DwarfParser::ProcessArrayTypeField(struct_layout::StructField *field, const dwarf::die &member_node,
                                        struct_layout::StructField *nested_field) {
  for (const auto &attr : member_node.attributes()) {
    if (attr.first == dwarf::DW_AT::type && member_node.tag == dwarf::DW_TAG::array_type) {
      uint64_t type_offset = attr.second.as_reference().get_section_offset();
      uint64_t array_upper = 0;
      bool nameflag = true;
      nested_field->set_type(type_map_[type_offset]);
      for (const auto &child_node : member_node) {
        for (const auto &attr : child_node.attributes()) {
          if (attr.first == dwarf::DW_AT::upper_bound) {
            array_upper = attr.second.as_uconstant() + 1;
            break;
          }
        }
      }
      dwarf::die array_node = StructTreeOut(type_offset);
      ProcessArrayNode(field, array_node, nested_field, array_upper, &nameflag);
    }
  }
}

void DwarfParser::ProcessSpecialTypeField(struct_layout::StructField *field, const dwarf::die &member_node) {
  bool unionflag = true;
  for (const auto &attr : member_node.attributes()) {
    if (attr.first == dwarf::DW_AT::byte_size) {
      field->set_size(attr.second.as_uconstant());
    } else if (attr.first == dwarf::DW_AT::type && member_node.tag == dwarf::DW_TAG::pointer_type) {
      uint64_t type_offset = attr.second.as_reference().get_section_offset();
      dwarf::die array_node = StructTreeOut(type_offset);
      for (const auto &attr : array_node.attributes()) {
        if (attr.first == dwarf::DW_AT::name) {
          field->set_type_name(to_string(attr.second) + " *");
        }
      }
    } else if (member_node.tag == dwarf::DW_TAG::union_type) {
      if (attr.first == dwarf::DW_AT::name) {
        field->set_type_name(to_string(attr.second));
        unionflag = false;
      }
      if (unionflag) {
        field->set_type_name("anonymous_union");
      }
    }
  }
}

void DwarfParser::StoreProtoFile(const dwarf::die &node, struct_layout::StructLayout *layout,
                                 std::pair<dwarf::DW_AT, dwarf::value> const &attr, struct_layout::StructField *field,
                                 const std::string &name) {
  // 存储结构体名称和大小
  ProcessStruct(node, layout, attr.first, attr.second, name);
  // 存储基本类型的结构体成员信息
  if (node.tag == dwarf::DW_TAG::member) {
    if (attr.first == dwarf::DW_AT::name) {
      field->set_name(to_string(attr.second));
    }
    if (attr.first == dwarf::DW_AT::data_member_location) {
      field->set_offset(attr.second.as_uconstant());
    }
    if (attr.first == dwarf::DW_AT::type) {
      uint64_t member_offset = attr.second.as_reference().get_section_offset();
      field->set_type(type_map_[member_offset]);
      dwarf::die member_node = StructTreeOut(member_offset);
      if (member_node.tag == dwarf::DW_TAG::base_type) {
        ProcessBasicTypeField(field, member_node);
      } else if (member_node.tag == dwarf::DW_TAG::array_type) {
        struct_layout::StructField *nested_field;
        nested_field = field->add_nested_fields();
        ProcessArrayTypeField(field, member_node, nested_field);
      } else {
        ProcessSpecialTypeField(field, member_node);
      }
    }
  }
}

auto DwarfParser::StructTreeOut(uint64_t offset) -> dwarf::die {
  auto itt = info_map_.find(offset);
  if (itt != info_map_.end()) {
    return itt->second;
  }
  throw std::runtime_error("Struct node not found");
}

void DwarfParser::DumpTree(const dwarf::die &node, struct_layout::StructLayout *layout,  // NOLINT
                           struct_layout::StructField *field, bool debugPrint, const std::string &name, int depth) {
  if (debugPrint) {
    printf("%*.s<%" PRIx64 "> %s\n", depth * 2, "", node.get_section_offset(), to_string(node.tag).c_str());
  }
  if (node.tag == dwarf::DW_TAG::member) {
    if (depth == 1) {
      field = layout->add_fields();
    } else if (depth >= 2) {
      field = field->add_nested_fields();
    }
  }

  for (const auto &attr : node.attributes()) {
    if (debugPrint) {
      printf("%*.s      %s %s\n", depth * 2, "", to_string(attr.first).c_str(), to_string(attr.second).c_str());
    }
    StoreProtoFile(node, layout, attr, field, name);
    // 每个member下的type节点读取
    if (attr.first == dwarf::DW_AT::type) {
      uint64_t child_offset = attr.second.as_reference().get_section_offset();
      dwarf::die tmp_node = StructTreeOut(child_offset);
      DumpTree(tmp_node, layout, field, debugPrint, target_struct_name_, depth);
    }
  }

  if (field->SerializeAsString().empty()) {
    layout->mutable_fields()->RemoveLast();
  }  // 删除空field
  for (const auto &child : node) {
    DumpTree(child, layout, field, debugPrint, target_struct_name_, depth + 1);
  }
}

void DwarfParser::WriteBinary(const struct_layout::StructLayout &layout, const std::string &suffix) {  // NOLINT
  const std::string filename = "layout/struct_layout" + suffix + ".bin";
  std::ofstream file(filename, std::ios::binary);
  if (!file.is_open()) {
    std::cerr << "无法打开 BIN 文件: " << filename << '\n';
    return;
  }
  if (!layout.SerializeToOstream(&file)) {
    std::cerr << "序列化失败\n";
    return;
  }
  file.close();
}

DwarfParser::~DwarfParser() {
  if (lfd_ >= 0) {
    close(lfd_);
    lfd_ = -1;  // 避免重复关闭
  }
}
