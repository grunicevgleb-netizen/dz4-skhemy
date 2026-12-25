#include <cassert>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

struct Signals {
  bool reg_write, mem_read, mem_write, alu_src, branch;
};
struct Instruction {
  std::string name;
  Signals s;
};
Instruction decode(std::uint32_t w) {
  auto op = w & 127u, f3 = (w >> 12) & 7u, f7 = (w >> 25) & 127u;
  if (op == 0x33) {
    if (f3 == 0 && f7 == 0)
      return {"ADD", {1, 0, 0, 0, 0}};
    if (f3 == 0 && f7 == 0x20)
      return {"SUB", {1, 0, 0, 0, 0}};
    if (f3 == 7 && f7 == 0)
      return {"AND", {1, 0, 0, 0, 0}};
    if (f3 == 6 && f7 == 0)
      return {"OR", {1, 0, 0, 0, 0}};
  }
  if (op == 0x13 && f3 == 0)
    return {"ADDI", {1, 0, 0, 1, 0}};
  if (op == 0x03 && f3 == 2)
    return {"LW", {1, 1, 0, 1, 0}};
  if (op == 0x23 && f3 == 2)
    return {"SW", {0, 0, 1, 1, 0}};
  if (op == 0x63 && f3 == 0)
    return {"BEQ", {0, 0, 0, 0, 1}};
  throw std::invalid_argument("instruction is outside the table");
}
Signals lut(std::uint32_t w) {
  bool a = (w >> 6) & 1, b = (w >> 5) & 1, c = (w >> 4) & 1;
  return {!a && (c || !b), !a && !b && !c, !a && b && !c, !a && (!b || !c), a};
}
bool same(Signals a, Signals b) {
  return a.reg_write == b.reg_write && a.mem_read == b.mem_read &&
         a.mem_write == b.mem_write && a.alu_src == b.alu_src &&
         a.branch == b.branch;
}
void test() {
  std::uint32_t cases[] = {0x00000033, 0x40000033, 0x00007033, 0x00006033,
                           0x00000013, 0x00002003, 0x00002023, 0x00000063};
  const char *names[] = {"ADD", "SUB", "AND", "OR", "ADDI", "LW", "SW", "BEQ"};
  for (int i = 0; i < 8; i++) {
    auto d = decode(cases[i]);
    if (d.name != names[i] || !same(d.s, lut(cases[i])))
      throw std::runtime_error("test failed");
  }
  auto d = decode(0x00832283);
  if (d.name != "LW" || ((0x00832283 >> 7) & 31) != 5 ||
      ((0x00832283 >> 15) & 31) != 6 || (0x00832283 >> 20) != 8)
    throw std::runtime_error("LW test failed");
  bool rejected = false;
  try {
    decode(0xffffffff);
  } catch (const std::invalid_argument &) {
    rejected = true;
  }
  if (!rejected)
    throw std::runtime_error("invalid instruction accepted");
  std::cout << "All tests passed\n";
}
int main(int argc, char **argv) {
  try {
    if (argc == 2 && std::string(argv[1]) == "--test") {
      test();
      return 0;
    }
    if (argc != 2) {
      std::cerr << "Usage: decoder <32-bit word, e.g. 0x00832283> | --test\n";
      return 2;
    }
    std::size_t end = 0;
    auto v = std::stoull(argv[1], &end, 0);
    if (end != std::string(argv[1]).size() || v > 0xffffffffULL)
      throw std::invalid_argument("expected a 32-bit integer");
    auto w = static_cast<std::uint32_t>(v);
    auto d = decode(w);
    auto s = d.s;
    std::cout << d.name << " opcode=" << (w & 127u)
              << " funct3=" << ((w >> 12) & 7u) << " rs1=" << ((w >> 15) & 31u);
    if (d.name == "ADD" || d.name == "SUB" || d.name == "AND" || d.name == "OR")
      std::cout << " rs2=" << ((w >> 20) & 31u)
                << " funct7=" << ((w >> 25) & 127u);
    if (d.name != "SW" && d.name != "BEQ")
      std::cout << " rd=" << ((w >> 7) & 31u);
    if (d.name == "ADDI" || d.name == "LW") {
      int imm = static_cast<int>(w >> 20);
      if (imm & 2048)
        imm -= 4096;
      std::cout << " imm=" << imm;
    }
    std::cout << "\nRegWrite=" << s.reg_write << " MemRead=" << s.mem_read
              << " MemWrite=" << s.mem_write << " ALUSrc=" << s.alu_src
              << " Branch=" << s.branch << '\n';
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
