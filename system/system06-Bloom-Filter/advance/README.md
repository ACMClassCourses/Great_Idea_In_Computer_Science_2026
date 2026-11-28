# Advance 学生版

学生版包含必做的参数实验，以及两个可选的应用任务（**黑名单预筛**、**本地网络爬虫与动态扩容**）。实验负责实现固定容量 Bloom Filter；两个应用任务**任选其一完成即可**。

## 实验：实现 Bloom Filter

只修改 `experiment/src.hpp`，实现其中的 `BloomFilter` 类。其他文件均由课程提供，不需要修改：

- `memory.hpp`：负责申请、读取和写入字节，并报告实际字节数；
- `hash.hpp`：提供 `hash64` 和 `splitmix64`；
- `main.cpp`：生成固定实验数据并运行全部参数组合；
- `test.py`：检查参数组合、固定数据下的假阳性数量、假阴性和实际字节数。

`BloomFilter` 需要完成：

- 为 `m` 个逻辑位申请 `(m + 7) / 8` 字节；
- 设置和读取单个 bit；
- 按 README 的公式生成 `k` 个哈希位置；
- 实现 `add` 和 `contains`；
- 通过 `storage_bytes()` 返回内存代理实际申请的字节数。

不得使用额外容器保存已插入字符串或另一份位数组。Bloom Filter 的持久化状态必须保存在提供的 `Memory` 中。

## 构建与测试

```sh
cmake -S advance -B build-advance
cmake --build build-advance
ctest --test-dir build-advance -R experiment --output-on-failure
```

如果选择了下文的黑名单预筛应用，可去掉 `-R experiment` 运行全部 CTest 用例。CTest 默认隐藏成功测试的输出，查看完整实验表格可以使用：

```sh
ctest --test-dir build-advance -V
```

也可以在构建后直接运行测试脚本：

```sh
python3 advance/experiment/test.py build-advance/experiment/main
```

初始 `src.hpp` 可以编译，但测试不会通过。完成其中六处简短 TODO 后，测试应输出：

```text
PASS：存储、哈希、9 组参数实验和 4 组饱和实验均正确。
```

## 应用方向一（二选一）：黑名单预筛

只修改 `application/application.hpp`，完成其中一处 TODO。应用会直接复用实验中的 `BloomFilter`。

### 题目要求

你需要实现一个邮箱黑名单预筛器。系统同时维护：

- 完整邮箱地址黑名单；
- 域名黑名单；
- 可信邮箱地址白名单。

邮箱地址和域名中的英文字母不区分大小写。应用使用一个 Bloom Filter，将黑名单内容分别保存为：

```text
address:完整邮箱地址
domain:域名
```

Bloom Filter 固定使用以下参数：

```text
m = max(1, (地址黑名单数量 + 域名黑名单数量) * 8)
k = 4
```

对每个待查询邮箱，必须按以下顺序判断：

1. 如果完整邮箱位于可信白名单，直接判定为 `Not Spam`；
2. 否则分别用 Bloom Filter 查询完整邮箱和域名；
3. 两次查询都是 `false` 时，直接判定为 `Not Spam`；
4. 任意一次查询为 `true` 时，只调用一次 `ExactBlacklist::contains(email, domain)`；
5. 精确查询命中地址黑名单或域名黑名单时判定为 `Spam`，否则判定为 `Not Spam`。

Bloom Filter 只负责预筛。不能把 `MAYBE` 直接当作垃圾邮件，否则假阳性会造成错误封禁。

`ExactBlacklist` 私有保存精确地址和域名集合，并自动记录 `contains` 的调用次数。不要自行维护或输出查询次数，也不要另外保存一份精确黑名单。

### 输入格式

第一行输入三个非负整数 `A D T`，分别表示完整地址黑名单、域名黑名单和可信地址白名单的数量。

接下来的 `A` 行，每行输入一个黑名单邮箱地址。

接下来的 `D` 行，每行输入一个黑名单域名。

接下来的 `T` 行，每行输入一个可信邮箱地址。

随后一行输入非负整数 `Q`，表示待查询邮箱数量。

接下来的 `Q` 行，每行输入一个待查询邮箱地址。测试数据中的邮箱都恰好包含一个 `@`，并且 `@` 两侧均非空。

### 输出格式

对每个待查询邮箱输出一行：

- 最终位于地址黑名单或域名黑名单时输出 `Spam`；
- 否则输出 `Not Spam`。

处理完所有邮箱后，固定框架会再输出一行：

```text
Exact Queries: x
```

其中 `x` 是 `ExactBlacklist::contains` 的实际调用次数。一封邮箱即使地址和域名都返回 `MAYBE`，也只能计为一次精确查询。

### 样例

#### 输入

```text
0 1 1
badmail.com
Teacher@BadMail.com
3
visitor@BADMAIL.COM
teacher@badmail.com
friend@safe.org
```

#### 输出

```text
Spam
Not Spam
Not Spam
Exact Queries: 1
```

第一封邮件的域名在黑名单中，因此经过一次精确确认后输出 `Spam`。第二封邮件位于可信白名单，第三封邮件被 Bloom Filter 直接排除，因此二者都不增加精确查询次数。

### 需要完成的内容

在 `application/application.hpp` 的 `is_spam` 函数中实现上述单封邮件判断流程。输入、建表、大小写转换、域名提取和统计输出均已提供。

完成后的程序应满足：

- 所有最终判断都与精确黑名单一致；
- 可信邮件不进行精确查询；
- Bloom Filter 返回 `false` 时不进行精确查询；
- Bloom Filter 返回 `true` 时恰好进行一次精确查询。

### 测试应用

查看应用测试的中文统计表：

```sh
ctest --test-dir build-advance -V -R application
python3 advance/application/test.py \
  build-advance/application/bloom_application
```

学生骨架可以编译，但实验和应用测试都需要完成对应 TODO 后才能通过。

## 应用方向二（二选一）：本地网络爬虫与 Bloom Filter 设计

### 任务背景

在网络爬虫中，需要对不断发现的 URL 去重，避免重复抓取同一网页。使用 `std::unordered_set` 需要保存全部完整 URL，内存会随爬取规模持续增长；而使用 Bloom Filter 去重时，不仅需要合理选择位数组大小 `m` 与哈希次数 `k` 来平衡空间、爬出率与查询耗时，还会遇到网页规模未知的问题——一旦实际页面数远超预设容量，固定容量的位数组会迅速饱和、误判率飙升，导致大量未访问的网页被误判为“已访问”而漏爬。

本任务通过本地模拟的网络爬虫场景，综合研究 **Bloom Filter 的基础参数 `(m, k)` 选择与未知规模下的动态扩容问题**。

### 提供的本地模拟组件

课程仅提供单头文件 `crawler/nba_local_web.hpp`（完全独立、无外部依赖，直接 `#include` 即可），其中包含 `Page` 结构体和模拟本地 NBA 主题虚拟网站的 `NBALocalWeb` 类（30 支球队主页、比赛赛况、球员数据、交易与季后赛页面，如 `https://nba.local.web/lakers/home/0`、`https://nba.local.web/nuggets/recap/1024`），无需实现网络请求或 HTML 解析：

```cpp
struct Page {
    std::string url;                 // 当前网页 URL
    std::string content;             // 模拟网页正文内容
    std::vector<std::string> links;  // 当前网页包含的超链接列表
};
```

`NBALocalWeb` 接口：

- `NBALocalWeb web;`：默认构造，每次运行按数量级随机生成 `1000 ~ 200000` 页的未知规模虚拟 NBA 网站；
- `NBALocalWeb web(seed);`：固定随机种子，在 `1000 ~ 200000` 页内确定性随机生成（便于复现与调试）；
- `seed_urls()`：返回若干初始入口 URL（默认返回前 3 支球队主页）；
- `fetch(url)`：抓取指定网页并返回 `Page`；**如果重复抓取同一个 URL 或传入非法 URL，会直接抛出 `std::runtime_error` 报错**；
- `reset()`：清空已抓取记录与计时，方便在同一个随机站点上连续公平对比多种策略；
- `print_report(label)`：打印本次运行的总页数、爬出率和用时（`label` 可省略）；
- 统计查询接口：`fetched_count()`、`coverage()`、`elapsed_ms()`。

> 提示：真实情况的爬虫会在不同规模的站点上运行，网站总页数默认随机生成且对爬虫隐藏，数据结构不应提前假设网页总数。

最小调用示例：

```cpp
#include "nba_local_web.hpp"

NBALocalWeb web;  // 随机生成未知规模的 NBA 虚拟网站
// 用你的 BFS 爬虫从 web.seed_urls() 出发，不断调用 web.fetch(url) 并去重
// 重复抓取会直接抛出异常；爬完后调用 print_report 打印结果
web.print_report("dynamic_bloom");
```

### 需要完成的内容

本任务只与 `crawler/nba_local_web.hpp` 交互，不依赖 `experiment/`，也不限制类设计、文件组织和构建方式，你可以在 `crawler/` 下自由编写独立程序：

1. **实现本地 BFS 爬虫**：从 `web.seed_urls()` 出发，用队列和去重数据结构完成全站爬取。
2. **基础参数 `(m, k)` 实验**：先用固定容量 Bloom Filter 尝试不同的 `m` 和 `k`，观察参数选择对爬出率、空间占用和耗时的影响，以及规模超出容量时的退化现象。
3. **设计并实现动态扩容 Bloom Filter**：结合合理的初始 `(m, k)`，使其在面对 `1000 ~ 200000` 未知规模 URL 时能自动扩容并维持较低误判率。可参考方向（不强制全部实现，鼓励自主设计）：
   - **重建式扩容**：触发扩容时申请更大位数组并重新插入历史元素（思考：历史 URL 从哪里来？扩容开销如何？）；
   - **分层扩容（Scalable Bloom Filter）**：保留旧层、追加更大的新层，查询时逐层检查。
4. **对比实验**：在多个随机规模的 `NBALocalWeb` 上，对比 `std::unordered_set`、不同 `(m, k)` 的固定容量 Bloom Filter 与你的动态扩容方案（同一次运行可用 `web.reset()` 在同一站点上公平对比）。

### 核心思考问题

- **Q1（基础参数 `m, k` 与扩容时机）**：位数组大小 `m`、哈希次数 `k`、填充率 `ρ` 与估算误判率 `p ≈ ρ^k` 之间有什么关系？怎样选择初始 `(m, k)`，又该选什么指标作为扩容触发条件？
- **Q2（怎么扩）**：容量变化后哈希取模结果会改变，不能直接拷贝位数组，如何保证扩容后历史元素不会漏判？
- **Q3（每次扩多大）**：参考 `std::vector` 的几何增长策略，不同扩容倍率（如 2 倍 vs 4 倍）对空间开销、扩容频率和均摊耗时有什么影响？
- **Q4（怎么控误判率）**：如果采用分层存储，多层误判率如何累积？每一层的 `(m, k)` 与误判率预算该如何分配？
- **Q5（代价与权衡）**：动态扩容对插入、查询、空间占用带来什么代价？相比 `unordered_set` 和固定容量方案各有哪些优势与局限？

### 验收与实验建议

- **基本正确性**：全程无重复抓取（不触发 `fetch` 异常），且大规模下 `coverage()` 明显高于固定小容量方案、保持在较高水平。
- **参数与策略对比**：鼓励对比不同的 `(m, k)` 参数组合与扩容策略（如重建式与分层式，或不同的扩容倍率与触发阈值），比较它们在空间、耗时和爬出率上的优劣；并重点分析**参数选择与扩容时机**是否合适（触发太早浪费空间，触发太晚导致漏爬激增）。
- **耗时对比提示**：对比运行时间时建议使用 `-O2` 编译；注意固定容量方案耗时短往往是因为大量页面被误判跳过、实际抓取页数极少，应在同一爬出率量级下比较速度。

### 编译运行示例

```sh
g++ -std=c++11 -O2 your_crawler.cpp -I advance/crawler -o my_crawler
./my_crawler
```
