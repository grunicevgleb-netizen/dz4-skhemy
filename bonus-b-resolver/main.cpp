#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using Mask = std::uint64_t;
struct Version {
  std::string name, family;
};
struct Clause {
  int source;
  Mask targets;
  bool conflict;
};
struct Rule {
  std::string name;
  std::vector<Clause> clauses;
};
struct Book {
  std::vector<Version> versions;
  std::vector<Rule> rules;
  Mask required = 0, banned = 0;
};
int find_version(const Book &b, const std::string &n) {
  for (std::size_t i = 0; i < b.versions.size(); ++i)
    if (b.versions[i].name == n)
      return static_cast<int>(i);
  throw std::runtime_error("unknown version: " + n);
}
Book read_book(std::istream &in) {
  Book b;
  std::string line;
  int line_no = 0;
  while (std::getline(in, line)) {
    ++line_no;
    if (line.empty() || line[0] == '#')
      continue;
    std::istringstream s(line);
    std::string op, a, c;
    s >> op;
    if (op.empty())
      continue;
    try {
      if (op == "version") {
        if (!(s >> a >> c))
          throw std::runtime_error("expected name and family");
        if (b.versions.size() >= 24)
          throw std::runtime_error("maximum 24 versions");
        for (auto &v : b.versions)
          if (v.name == a)
            throw std::runtime_error("duplicate version: " + a);
        b.versions.push_back({a, c});
      } else if (op == "require" || op == "ban") {
        if (!(s >> a))
          throw std::runtime_error("expected version");
        Mask bit = Mask(1) << find_version(b, a);
        (op == "require" ? b.required : b.banned) |= bit;
      } else if (op == "rule") {
        if (!(s >> a))
          throw std::runtime_error("expected rule name");
        if (b.rules.size() >= 20)
          throw std::runtime_error("maximum 20 rules");
        for (auto &r : b.rules)
          if (r.name == a)
            throw std::runtime_error("duplicate rule: " + a);
        b.rules.push_back({a, {}});
      } else if (op == "depends" || op == "conflicts") {
        if (b.rules.empty() || !(s >> a))
          throw std::runtime_error("expected rule and source");
        int src = find_version(b, a);
        Mask targets = 0;
        while (s >> c)
          targets |= Mask(1) << find_version(b, c);
        if (!targets)
          throw std::runtime_error("expected targets");
        b.rules.back().clauses.push_back({src, targets, op == "conflicts"});
      } else
        throw std::runtime_error("unknown command: " + op);
    } catch (const std::exception &e) {
      throw std::runtime_error("line " + std::to_string(line_no) + ": " +
                               e.what());
    }
  }
  if (b.versions.empty())
    throw std::runtime_error("no versions");
  for (auto &r : b.rules)
    if (r.clauses.empty())
      throw std::runtime_error("empty rule: " + r.name);
  return b;
}
bool valid(const Book &b, Mask chosen, Mask active) {
  if ((chosen & b.required) != b.required || (chosen & b.banned))
    return false;
  for (std::size_t i = 0; i < b.versions.size(); ++i)
    if (chosen >> i & 1)
      for (std::size_t j = i + 1; j < b.versions.size(); ++j)
        if ((chosen >> j & 1) && b.versions[i].family == b.versions[j].family)
          return false;
  for (std::size_t i = 0; i < b.rules.size(); ++i)
    if (active >> i & 1)
      for (const auto &c : b.rules[i].clauses)
        if (chosen >> c.source & 1) {
          bool hit = (chosen & c.targets) != 0;
          if (c.conflict ? hit : !hit)
            return false;
        }
  return true;
}
int popcount(Mask v) {
  int n = 0;
  while (v) {
    v &= v - 1;
    ++n;
  }
  return n;
}
std::vector<Mask> solve(const Book &b, Mask active) {
  std::vector<Mask> r;
  int best = 100;
  for (Mask m = 0; m < (Mask(1) << b.versions.size()); ++m) {
    int n = popcount(m);
    if (n > best || !valid(b, m, active))
      continue;
    if (n < best) {
      r.clear();
      best = n;
    }
    r.push_back(m);
  }
  return r;
}
int main(int argc, char **argv) {
  try {
    if (argc != 2) {
      std::cerr << "usage: resolver <book.txt>\n";
      return 2;
    }
    std::ifstream in(argv[1]);
    if (!in)
      throw std::runtime_error("cannot open input");
    Book b = read_book(in);
    Mask all = (Mask(1) << b.rules.size()) - 1;
    auto solutions = solve(b, all);
    if (!solutions.empty()) {
      std::cout << "minimum solutions: " << solutions.size() << '\n';
      for (Mask m : solutions) {
        for (std::size_t i = 0; i < b.versions.size(); ++i)
          if (m >> i & 1)
            std::cout << b.versions[i].name << ' ';
        std::cout << '\n';
      }
    } else {
      std::cout << "no solution; minimal rule conflicts:\n";
      for (Mask rules = 0; rules <= all; ++rules) {
        if (!solve(b, rules).empty())
          continue;
        bool minimal = true;
        for (std::size_t i = 0; i < b.rules.size(); ++i)
          if ((rules >> i & 1) && solve(b, rules & ~(Mask(1) << i)).empty())
            minimal = false;
        if (minimal) {
          if (!rules)
            std::cout << "(base requirements already conflict)";
          for (std::size_t i = 0; i < b.rules.size(); ++i)
            if (rules >> i & 1)
              std::cout << b.rules[i].name << ' ';
          std::cout << '\n';
        }
      }
    }
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
