# Lumen 语言规范（SPEC）

Lumen 是一门 **Lua 风味的动态脚本语言**，存在的目的是演示「一门动态语言怎样被 JIT 加速」。
它刻意比 Lua 小得多：没有通用 table、没有 metatable、没有 GC、没有协程。
每一处削减都对应 JIT 侧的一个具体困难，削减的理由写在 ARCHITECTURE.md。

## 1. 词法

```
标识符    [A-Za-z_][A-Za-z0-9_]*
整数      123  0x1F            -- 落进 int32 就是整数，否则按 double
浮点      1.5  1e3  .5 不合法（小数点前必须有数字）
字符串    "abc\n"  转义：\n \t \r \0 \xNN \\ \"
注释      -- 到行尾            /* 块注释，可嵌套 */
```

> 行注释用 `--`（Lua 原生写法）而**不是** `//`：`//` 要留给整除运算符。
> 这条最初写成 `//`，结果词法器把 `a // 2` 整行吃成注释——两个用途不能共用一个记号。

关键字：`let fn if elseif else while for return break continue true false nil and or not`
`and/or/not` 也接受 `&&/||/!`。语句之间可以用 `;` 分隔，换行天然分隔。

## 2. 类型

| 类型 | 说明 | 装箱表示 |
|---|---|---|
| number | **双表示**：int32 与 double | int32 内联在盒子低位；double 就是 IEEE754 位形 |
| bool | `true` / `false` | 装箱单值 |
| nil | 只有一个值 | 装箱单值 |
| string | 不可变、8 位干净、编译期驻留 | handle（32 位竞技场偏移） |
| array | 有序、可增删、下标 0 起 | handle |
| function | 闭包（含内建 C 函数） | handle |

只有 `nil` 与 `false` 为假——`0`、`0.0`、`""` 都是真（Lua 语义）。

### 2.1 数字的双表示

* 整数字面量若落进 int32 就是整数；算术溢出时**提升为 double**（LuaJIT 同款规则）。
  `2147483647 + 1` → `2147483648.0`
* 真除法 `/` 恒得 double（`4 / 2` → `2.0`）；`//` 是**截断**整除，`%` 的符号跟随被除数。
  > 与 Lua 的偏差：Lua 用 floor 语义。选截断是因为它对应一条 `sdiv`+`msub`，
  > 而 floor 需要额外的符号修正分支。这是「实现反过来影响语言定义」的真实例子。
* 整值浮点在求值时会**归一化成整数**（`NormNum`），使 `2.0 + 0` 回到 int 表示，
  但 `/`、`sqrt` 等运算的结果不归一，以保留「这里是浮点」的信息。
* 打印时整值浮点带 `.0` 后缀，用来和整数区分。

### 2.2 NaN 的强制归一

装箱空间征用了「负 qNaN」区段，因此不变式是：**任何写进 Value 的 double，其位形必须
小于 0xfff8'0000'0000'0000**。所有产生 NaN 的运算（`0/0`、`inf-inf`、`sqrt(-1)`）
一律归一成正 qNaN `kPosNaN`。JIT 的浮点快速路径同样要在存回前做这个检查
（一条 `cmp` + 一条分支，慢块里换成 `kPosNaN`）。

### 2.3 相等

`==` 对数值做跨表示比较（`3 == 3.0` 为真），对字符串比较字节（驻留后多数情况是
handle 相等），对 array/function 比较身份。不同类型一律不等。`NaN ~= NaN`。

## 3. 语法

```
program   := stmt*
stmt      := "let" IDENT "=" expr
           | "fn" IDENT "(" params? ")" block
           | "if" expr block ("elseif" expr block)* ("else" block)?
           | "while" expr block
           | "for" IDENT "=" expr "," expr ("," expr)? block
           | "return" expr?  |  "break"  |  "continue"
           | lvalue "=" expr
           | expr
expr      := 优先级爬升，见下
block     := "{" stmt* "}"
```

优先级（低→高）：`or` ｜ `and` ｜ `== != < <= > >=` ｜ `..`（右结合）｜ `+ -` ｜
`* / // %` ｜ 一元 `- ! not #` ｜ `^`（右结合）｜ 后缀 `(...) [...]`

比较只用两条 opcode 实现：`a > b` ⟺ `!(a < b)`，`a >= b` ⟺ `!(b <= a)`——
解析期交换操作数并追加一次取反，省掉两条 opcode 与三处代码生成。

## 4. 语义要点

* **块作用域**，`let` 必须先声明再使用。引用一个没声明过的名字得到 `nil`
  （它是个全局），**赋值**给未声明的名字也是写全局——和 Lua 一样，这是便利也是 footgun。
* `for i = a, b, step` 的上下界**inclusive**，step 为 0 报错，step 可为负。
  循环状态占 4 个连续隐藏槽（idx/limit/step/可见变量）。
* 闭包按引用捕获外层变量。被捕获的变量住在 upvalue 单元里，**单元在函数入口就建好**，
  所以「先创建闭包、后赋值」也能看到后续写入。
  > 已知偏差：单元与帧同寿命。内层块里反复复用的槽、以及 `for` 的循环变量，
  > 在整个帧内共享同一个单元，因此多次迭代创建的闭包会共享变量——
  > Lua 5.4 是「每迭代一个新变量」。这是为省掉 open-upvalue 链与 CLOSE 语义而付的代价。
* 数组下标 0 起（不是 1）。越界**读**返回 `nil`（Lua 风格）；越界**写**在
  `len` 处等价于追加，更远则报错；负下标报错。
* 参数个数不匹配不报错：少了补 `nil`，多了忽略。
* 无多返回值、无 varargs、无 `goto`、无 metatable、无字符串库（除 `tostring`/`#`）。

## 5. 内建函数

`print(...)` `type(v)` `tostring(v)` `tonum(v)` `len(v)` `push(a, v...)` `pop(a)`
`get(a,i)` `set(a,i,v)` `floor(x)` `ceil(x)` `abs(x)` `sqrt(x)` `ln(x)`
`min(...)` `max(...)` `error(msg)` `assert(v, msg?)`

它们都是**普通全局槽里的 C 闭包**，没有任何语法特权。这是刻意的：让 `GETGLOBAL`
走真实的内联缓存路径，演示才有意义。

## 6. 错误

运行期错误立即中止当前帧并报告行列。错误值用 `kBad` 哨兵表示，
helper 一律「返回 kBad 即为出错」，详细消息留在 `Vm::error`。
不用 C++ 异常跨 JIT 帧——机器码里没有 unwind 表，异常穿过编译代码是未定义行为。
