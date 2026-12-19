// 全局槽表：编译期把全局名 intern 成整数 id，运行期是一个**固定容量**的 Value 数组。
//
// 为什么容量必须固定：tier2 把 `GETGLOBAL x` 编成 `ldr x0,[x_globals,#id*8]`，
// x_globals 是函数入口时从 VM 取出的 slots.data()。一旦这个 vector 在运行中扩容，
// 所有已编译代码里的基址全部失效——而且是**静默错值**，不是崩溃。
// 所以这里预分配到底、永不 realloc；超出容量直接报错而不是偷偷增长。
#ifndef LUMEN_SRC_GLOBALS_HPP_
#define LUMEN_SRC_GLOBALS_HPP_

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "value.hpp"

namespace lumen {

struct GlobalTable {
  static constexpr uint32_t kCapacity = 4096;

  GlobalTable() {
    slots.resize(kCapacity, kNil);
    names.resize(kCapacity, std::string());
  }

  // 返回 id；名字没见过就分配一个。容量用尽返回 kBadId。
  uint32_t Intern(const std::string& name) {
    auto it = ids.find(name);
    if (it != ids.end()) return it->second;
    if (count >= kCapacity) return kBadId;
    uint32_t id = count++;
    names[id] = name;
    slots[id] = kNil;
    ids.emplace(name, id);
    return id;
  }

  // 只查不建。
  int32_t Find(const std::string& name) const {
    auto it = ids.find(name);
    return it == ids.end() ? -1 : static_cast<int32_t>(it->second);
  }

  Value Get(uint32_t id) const { return id < count ? slots[id] : kNil; }
  void Set(uint32_t id, Value v) {
    if (id < count) slots[id] = v;
  }
  const std::string& Name(uint32_t id) const { return names[id]; }
  uint32_t size() const { return count; }

  std::vector<Value> slots;
  std::vector<std::string> names;
  uint32_t count = 0;

  static constexpr uint32_t kBadId = 0xffff'ffffu;

 private:
  std::unordered_map<std::string, uint32_t> ids;
};

}  // namespace lumen

#endif  // LUMEN_SRC_GLOBALS_HPP_
