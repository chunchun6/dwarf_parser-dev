#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <unordered_map>

#include "dwarfParser.h"
#include "google/protobuf/stubs/strutil.h"
#include "google/protobuf/util/json_util.h"
#include "libelfin/dwarf/dwarf++.hh"
#include "libelfin/elf/elf++.hh"
#include "shared/struct_layout.pb.h"


auto main(int argc, char** argv) -> int {
  std::string elf_filename;
  std::string struct_name;
  std::string output_format = "both";  // 默认输出两种格式
  int opt;
  // 解析命令行参数
  while ((opt = getopt(argc, argv, "t:s:o:")) != -1) {
    switch (opt) {
      case 't':
        elf_filename = optarg;
        break;
      case 's':
        struct_name = optarg;
        break;
      case 'o':
        output_format = optarg;
        if (output_format != "json" && output_format != "proto" && output_format != "both") {
          std::cerr << "Invalid output format. Use json, proto, or both." << std::endl;
          return 2;
        }
        break;
      default:
        std::cerr << "Usage: " << argv[0] << " -t elf-file -s struct-name [-o json|proto|both]" << std::endl;
        return 2;
    }
  }
  if (elf_filename.empty() || struct_name.empty()) {
    std::cerr << "Missing required options -t or -s" << std::endl;
    return 2;
  }
  DwarfParams params{.elf_name = elf_filename, .target_struct_name = struct_name};
  DwarfParser parser(params);
  std::vector<struct_layout::StructLayout> layouts = parser.DumpTreeOut();

  for (size_t i = 0; i < layouts.size(); i++) {
    std::string result;
    struct_layout::StructLayout s_layout = layouts[i];
    std::string index_suffix = layouts.size() > 1 ? "_" + std::to_string(i + 1) : "";
    // 处理输出格式
    if (output_format == "json" || output_format == "both") {
      google::protobuf::util::JsonPrintOptions options;
      options.add_whitespace = true;
      options.preserve_proto_field_names = true;
      options.always_print_primitive_fields = true;
      options.always_print_enums_as_ints = true;
      google::protobuf::util::Status status = google::protobuf::util::MessageToJsonString(s_layout, &result, options);
      if (!status.ok()) {
        std::cerr << "JSON转换失败: " << status.ToString() << std::endl;
        return 1;
      }
      std::string json_filename = "layout/struct_layout" + index_suffix + ".json";
      std::ofstream json_output(json_filename);
      if (json_output.is_open()) {
        json_output << result;
        json_output.close();
      } else {
        std::cerr << "无法打开JSON文件" << std::endl;
        return 1;
      }
    }
    if (output_format == "proto" || output_format == "both") {
      parser.WriteBinary(s_layout, index_suffix);
    }
  }
  return 0;
}
