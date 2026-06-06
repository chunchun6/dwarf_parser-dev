# DWARF Parser

解析ELF文件的`.debug`段信息，获取目标结构体的完整布局及符号表信息，并使用Protobuf或JSON格式存储。

---

## 功能
- **结构体布局解析**：通过DWARF解析ELF文件的`.debug`段，提取目标结构体的完整内存布局信息。
- **符号表记录**：完整记录ELF文件的符号表信息。
- **格式化输出**：支持Protobuf二进制格式和JSON文本格式存储解析结果。
- **命令行参数配置**： -t 解析的elf文件的路径; -s 解析的结构体名称,*代表所有结构体; -o 输出的形式，proto或json或both。
- **终端输出**：可选择将结构体布局信息打印到终端（将DwarfParser下的DumpTreeOut方法的参数设置为true）。

---

## 使用方法示例

```bash
./build/x64_Release/bin/dwarf_parser -t dwarf_test -s ComplexStruct -o json  
./build/x64_Release/bin/dwarf_parser -t dwarf_test -s * -o both  