#include "memory.h"
#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

/* ============================================================
 * 内存管理模拟 - 交互式主程序
 * 支持: FIFO/LRU 页面置换, F
 * F/BF 动态分区
 * ============================================================ */

// ---- 页面置换演示 ----
void runPageReplacement() {
    cout << "\n" << string(60, '=') << endl;
    cout << "        页面置换算法演示" << endl;
    cout << string(60, '=') << endl;

    PageConfig config;

    cout << "请输入页面引用序列长度: ";
    int len;
    cin >> len;

    cout << "请输入 " << len << " 个页面号 (如: 7 0 1 2 0 3 ...):" << endl;
    config.referenceString.resize(len);
    for (int i = 0; i < len; i++) {
        cin >> config.referenceString[i];
    }

    cout << "请输入物理帧数: ";
    cin >> config.frameCount;

    cout << "\n选择置换算法:" << endl;
    cout << "  1. FIFO (先进先出)" << endl;
    cout << "  2. LRU  (最近最久未使用)" << endl;
    cout << "请选择 [1-2]: ";
    int choice;
    cin >> choice;

    PageResult result;
    if (choice == 1) {
        FIFO_PageReplacement fifo;
        result = fifo.simulate(config);
    } else if (choice == 2) {
        LRU_PageReplacement lru;
        result = lru.simulate(config);
    } else {
        cout << "无效选择!" << endl;
        return;
    }

    PageReplacement::printResult(result);
}

// ---- 预设页面引用序列对比演示 ----
void comparePageReplacement() {
    cout << "\n" << string(65, '=') << endl;
    cout << "     页面置换算法对比 (经典示例)" << endl;
    cout << string(65, '=') << endl;

    // 经典示例: 7 0 1 2 0 3 0 4 2 3 0 3 2 1 2 0 1 7 0 1
    PageConfig config;
    config.referenceString = {7, 0, 1, 2, 0, 3, 0, 4, 2, 3,
                              0, 3, 2, 1, 2, 0, 1, 7, 0, 1};
    config.frameCount = 3;

    cout << "引用串: ";
    for (int p : config.referenceString) cout << p << " ";
    cout << "\n帧数: " << config.frameCount << endl;

    cout << "\n========== FIFO 模拟 ==========" << endl;
    FIFO_PageReplacement fifo;
    PageResult r1 = fifo.simulate(config);

    cout << "\n========== LRU 模拟 ==========" << endl;
    LRU_PageReplacement lru;
    PageResult r2 = lru.simulate(config);

    cout << "\n" << string(65, '=') << endl;
    cout << "                    对比汇总" << endl;
    cout << string(65, '=') << endl;
    cout << left << setw(16) << "算法"
         << setw(16) << "缺页次数"
         << setw(16) << "缺页率"
         << setw(16) << "命中率" << endl;
    cout << string(65, '-') << endl;
    cout << left << setw(16) << r1.algorithmName
         << setw(16) << r1.pageFaults
         << fixed << setprecision(2)
         << setw(16) << r1.pageFaultRate * 100
         << setw(16) << (1 - r1.pageFaultRate) * 100 << "%" << endl;
    cout << left << setw(16) << r2.algorithmName
         << setw(16) << r2.pageFaults
         << setw(16) << r2.pageFaultRate * 100
         << setw(16) << (1 - r2.pageFaultRate) * 100 << "%" << endl;
    cout << string(65, '=') << endl;

    cout << "\n分析:" << endl;
    cout << "- FIFO: 实现简单但存在 Belady 异常(增加帧数反而缺页增多)" << endl;
    cout << "- LRU: 利用局部性原理,一般优于FIFO,是实际系统常用策略的近似" << endl;
}

// ---- 动态分区演示 ----
void runDynamicPartition() {
    cout << "\n" << string(65, '=') << endl;
    cout << "        动态分区分配算法演示" << endl;
    cout << string(65, '=') << endl;

    int totalMem;
    cout << "请输入总内存大小 (KB, 如 1024): ";
    cin >> totalMem;

    cout << "\n选择分配算法:" << endl;
    cout << "  1. FF (首次适应)" << endl;
    cout << "  2. BF (最佳适应)" << endl;
    cout << "请选择 [1-2]: ";
    int algoChoice;
    cin >> algoChoice;

    DynamicAllocator *allocator = nullptr;
    if (algoChoice == 1) {
        allocator = new FirstFitAllocator(totalMem);
    } else if (algoChoice == 2) {
        allocator = new BestFitAllocator(totalMem);
    } else {
        cout << "无效选择!" << endl;
        return;
    }

    allocator->initMemory();
    allocator->printMemoryState();

    while (true) {
        cout << "\n操作选项:" << endl;
        cout << "  1. 分配内存" << endl;
        cout << "  2. 回收内存" << endl;
        cout << "  3. 显示内存状态" << endl;
        cout << "  0. 返回主菜单" << endl;
        cout << "请选择 [0-3]: ";
        int op;
        cin >> op;

        if (op == 0) break;
        else if (op == 1) {
            int pid, sz;
            cout << "  进程ID: ";
            cin >> pid;
            cout << "  请求大小 (KB): ";
            cin >> sz;
            int addr = allocator->allocate(pid, sz);
            if (addr >= 0) {
                cout << "  ✓ 分配成功! 起始地址: " << addr << " KB" << endl;
            } else {
                cout << "  ✗ 分配失败! 内存不足或碎片过多" << endl;
            }
            allocator->printMemoryState();
        } else if (op == 2) {
            int pid;
            cout << "  回收进程ID: ";
            cin >> pid;
            if (allocator->free(pid)) {
                cout << "  ✓ 回收成功! (相邻空闲分区已合并)" << endl;
            } else {
                cout << "  ✗ 回收失败! 未找到该进程" << endl;
            }
            allocator->printMemoryState();
        } else if (op == 3) {
            allocator->printMemoryState();
        } else {
            cout << "无效选择!" << endl;
        }
    }

    delete allocator;
}

// ---- 预设对比 ----
void compareDynamicPartition() {
    cout << "\n" << string(65, '=') << endl;
    cout << "   动态分区算法对比 (FF vs BF)" << endl;
    cout << string(65, '=') << endl;

    const int TOTAL = 1024; // 1024 KB 总内存

    // 预定义操作序列
    vector<AllocationOp> ops = {
        {AllocationOp::ALLOC, 1, 200, "P1 申请 200KB"},
        {AllocationOp::ALLOC, 2, 150, "P2 申请 150KB"},
        {AllocationOp::ALLOC, 3, 300, "P3 申请 300KB"},
        {AllocationOp::FREE,  2, 0,   "回收 P2 (150KB)"},
        {AllocationOp::ALLOC, 4, 120, "P4 申请 120KB"},
        {AllocationOp::ALLOC, 5, 250, "P5 申请 250KB"},
        {AllocationOp::FREE,  1, 0,   "回收 P1 (200KB)"},
        {AllocationOp::ALLOC, 6, 180, "P6 申请 180KB"},
    };

    cout << "总内存: " << TOTAL << " KB" << endl;
    cout << "\n操作序列:" << endl;
    for (size_t i = 0; i < ops.size(); i++) {
        cout << "  " << i + 1 << ". " << ops[i].label << endl;
    }

    cout << "\n========== 首次适应 (FF) ==========" << endl;
    FirstFitAllocator ff(TOTAL);
    AllocationResult r1 = ff.runOperations(ops);
    r1.algorithmName = "首次适应 (FF)";
    DynamicAllocator::printResult(r1);

    cout << "\n========== 最佳适应 (BF) ==========" << endl;
    BestFitAllocator bf(TOTAL);
    AllocationResult r2 = bf.runOperations(ops);
    r2.algorithmName = "最佳适应 (BF)";
    DynamicAllocator::printResult(r2);

    cout << "\n" << string(65, '=') << endl;
    cout << "                    对比分析" << endl;
    cout << string(65, '=') << endl;
    cout << left << setw(20) << "算法"
         << setw(25) << "外部碎片 (KB)"
         << setw(20) << "结果" << endl;
    cout << string(65, '-') << endl;
    cout << left << setw(20) << "首次适应 (FF)"
         << setw(25) << r1.externalFragmentation
         << setw(20) << (r1.success ? "全部成功" : "有失败") << endl;
    cout << left << setw(20) << "最佳适应 (BF)"
         << setw(25) << r2.externalFragmentation
         << setw(20) << (r2.success ? "全部成功" : "有失败") << endl;
    cout << string(65, '=') << endl;

    cout << "\n算法特点:" << endl;
    cout << "- 首次适应(FF): 搜索快,低地址区域易产生小碎片" << endl;
    cout << "- 最佳适应(BF): 尽量利用小空闲块,但产生更小碎片,搜索开销大" << endl;
}

/* ============================================================ */
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    cout << string(60, '=') << endl;
    cout << "         操作系统内存管理模拟程序" << endl;
    cout << "   页面置换: FIFO | LRU" << endl;
    cout << "   动态分区: FF   | BF" << endl;
    cout << string(60, '=') << endl;

    while (true) {
        cout << "\n主菜单:" << endl;
        cout << "  1. 页面置换算法 - 交互演示" << endl;
        cout << "  2. 页面置换算法 - 预设对比" << endl;
        cout << "  3. 动态分区分配 - 交互演示" << endl;
        cout << "  4. 动态分区分配 - 预设对比" << endl;
        cout << "  0. 退出" << endl;
        cout << "请选择 [0-4]: ";

        int choice;
        cin >> choice;

        switch (choice) {
            case 0:
                cout << "\n感谢使用! 程序退出。" << endl;
                return 0;
            case 1: runPageReplacement(); break;
            case 2: comparePageReplacement(); break;
            case 3: runDynamicPartition(); break;
            case 4: compareDynamicPartition(); break;
            default:
                cout << "无效选择!" << endl;
        }
    }
    return 0;
}
