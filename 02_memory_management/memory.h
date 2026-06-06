#ifndef MEMORY_H
#define MEMORY_H

#include <iostream>
#include <vector>
#include <string>
#include <list>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <iomanip>
#include <climits>
#include <queue>

/* ============================================================
 * 第一部分: 页面置换算法
 * ============================================================ */

// 页面引用序列与帧数配置
struct PageConfig {
    std::vector<int> referenceString;  // 页面引用序列
    int frameCount;                    // 物理帧数
};

// 页面置换结果
struct PageResult {
    std::string algorithmName;
    int pageFaults;                    // 缺页次数
    int totalReferences;               // 总引用次数
    double pageFaultRate;              // 缺页率
    std::vector<std::string> steps;    // 每步状态描述
};

/* ============================================================
 * 页面置换算法基类
 * ============================================================ */
class PageReplacement {
public:
    virtual ~PageReplacement() = default;
    virtual PageResult simulate(const PageConfig &config) = 0;

    static void printResult(const PageResult &res);
    static void printMemoryState(const std::vector<int> &frames, int pageFault);
};

/* ============================================================
 * 1. FIFO 页面置换
 * 思想: 淘汰最先进入内存的页面
 * 特点: 实现简单,但可能有 Belady 异常
 * ============================================================ */
class FIFO_PageReplacement : public PageReplacement {
public:
    PageResult simulate(const PageConfig &config) override;
};

/* ============================================================
 * 2. LRU 页面置换
 * 思想: 淘汰最长时间未被访问的页面
 * 特点: 性能好,接近最优,实现较复杂
 * ============================================================ */
class LRU_PageReplacement : public PageReplacement {
public:
    PageResult simulate(const PageConfig &config) override;
};


/* ============================================================
 * 第二部分: 动态分区管理
 * ============================================================ */

// 内存分区描述
struct Partition {
    int startAddr;      // 起始地址
    int size;           // 分区大小
    bool isFree;        // 是否空闲
    int processId;      // 占用进程 ID (-1 表示空闲)
};

// 分配/回收操作
struct AllocationOp {
    enum OpType { ALLOC, FREE };
    OpType type;
    int processId;
    int size;           // ALLOC 时有效
    std::string label;  // 操作描述
};

// 分配结果
struct AllocationResult {
    std::string algorithmName;
    std::vector<std::string> log;           // 操作日志
    int totalMemory;                        // 总内存
    int externalFragmentation;              // 外部碎片
    bool success;
};

/* ============================================================
 * 动态分区分配算法基类
 * ============================================================ */
class DynamicAllocator {
protected:
    std::list<Partition> partitions;  // 分区链表
    int totalMemorySize;

public:
    explicit DynamicAllocator(int totalSize);
    virtual ~DynamicAllocator() = default;

    // 初始化分区
    void initMemory();

    // 显示当前内存状态
    void printMemoryState();

    // 分配内存 (返回分配的首地址, -1 表示失败)
    virtual int allocate(int processId, int size) = 0;

    // 回收内存
    virtual bool free(int processId);

    // 获取外部碎片总量
    int getExternalFragmentation();

    // 运行一系列操作
    AllocationResult runOperations(const std::vector<AllocationOp> &ops);

    static void printResult(const AllocationResult &res);
};

/* ============================================================
 * 3. 首次适应 (First Fit)
 * 思想: 选择第一个足够大的空闲分区
 * 特点: 速度快,倾向于在低地址留下小碎片
 * ============================================================ */
class FirstFitAllocator : public DynamicAllocator {
public:
    explicit FirstFitAllocator(int totalSize) : DynamicAllocator(totalSize) {}
    int allocate(int processId, int size) override;
};

/* ============================================================
 * 4. 最佳适应 (Best Fit)
 * 思想: 选择大小最接近需求的空闲分区
 * 特点: 减少浪费,但产生更小的碎片,查找慢
 * ============================================================ */
class BestFitAllocator : public DynamicAllocator {
public:
    explicit BestFitAllocator(int totalSize) : DynamicAllocator(totalSize) {}
    int allocate(int processId, int size) override;
};

#endif // MEMORY_H
