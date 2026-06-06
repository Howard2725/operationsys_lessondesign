#include "memory.h"
#include <sstream>

using namespace std;

/* ============================================================
 * 页面置换 - 工具函数
 * ============================================================ */
void PageReplacement::printMemoryState(const vector<int> &frames, int pageFault) {
    cout << "帧内容: [";
    for (size_t i = 0; i < frames.size(); i++) {
        if (frames[i] == -1)
            cout << " -";
        else
            cout << " " << frames[i];
        if (i < frames.size() - 1) cout << " |";
    }
    cout << " ]";
    if (pageFault > 0)
        cout << "  ← 缺页!";
    cout << endl;
}

void PageReplacement::printResult(const PageResult &res) {
    cout << "\n" << string(60, '=') << endl;
    cout << "页面置换算法: " << res.algorithmName << endl;
    cout << string(60, '=') << endl;

    // 打印每步详情
    for (const auto &step : res.steps) {
        cout << step << endl;
    }

    cout << "\n" << string(60, '-') << endl;
    cout << "总引用次数: " << res.totalReferences << endl;
    cout << "缺页次数:   " << res.pageFaults << endl;
    cout << fixed << setprecision(2);
    cout << "缺页率:     " << res.pageFaultRate * 100 << "%" << endl;
    cout << "命中率:     " << (1.0 - res.pageFaultRate) * 100 << "%" << endl;
    cout << string(60, '=') << endl;
}

/* ============================================================
 * FIFO 页面置换
 * ============================================================ */
PageResult FIFO_PageReplacement::simulate(const PageConfig &config) {
    PageResult res;
    res.algorithmName = "FIFO (先进先出)";
    res.totalReferences = config.referenceString.size();
    res.pageFaults = 0;

    vector<int> frames(config.frameCount, -1);  // -1 = 空
    queue<int> fifoQueue;                        // 记录入队顺序
    unordered_set<int> inMemory;                 // 快速判断页面是否在内存

    for (size_t t = 0; t < config.referenceString.size(); t++) {
        int page = config.referenceString[t];
        stringstream ss;
        ss << "时刻 " << setw(2) << t << "  引用页面 " << page << "  ";

        bool pageFault = false;
        if (inMemory.count(page) == 0) {
            // 缺页
            res.pageFaults++;
            pageFault = true;

            if (inMemory.size() < (size_t)config.frameCount) {
                // 有空闲帧,直接装入
                for (int i = 0; i < config.frameCount; i++) {
                    if (frames[i] == -1) {
                        frames[i] = page;
                        break;
                    }
                }
                fifoQueue.push(page);
                inMemory.insert(page);
                ss << "装入页面 " << page << " (有空闲帧)";
            } else {
                // 淘汰队首页面
                int victim = fifoQueue.front();
                fifoQueue.pop();
                inMemory.erase(victim);

                // 在帧中找到并替换
                for (int i = 0; i < config.frameCount; i++) {
                    if (frames[i] == victim) {
                        frames[i] = page;
                        break;
                    }
                }
                fifoQueue.push(page);
                inMemory.insert(page);
                ss << "淘汰页面 " << victim << ", 装入页面 " << page;
            }
        } else {
            ss << "页面 " << page << " 已在内存中 (命中)";
        }

        ss << "  ";
        res.steps.push_back(ss.str());

        // 打印内存状态
        cout << ss.str();
        printMemoryState(frames, pageFault ? 1 : 0);
    }

    res.pageFaultRate = (double)res.pageFaults / res.totalReferences;
    return res;
}

/* ============================================================
 * LRU 页面置换
 * 使用时间戳数组记录每个页面最近被访问的时间
 * ============================================================ */
PageResult LRU_PageReplacement::simulate(const PageConfig &config) {
    PageResult res;
    res.algorithmName = "LRU (最近最久未使用)";
    res.totalReferences = config.referenceString.size();
    res.pageFaults = 0;

    vector<int> frames(config.frameCount, -1);
    vector<int> lastUsed(config.frameCount, -1);  // 每个帧最近被使用的时间
    unordered_map<int, int> pageToFrame;           // 页面 -> 帧索引

    for (size_t t = 0; t < config.referenceString.size(); t++) {
        int page = config.referenceString[t];
        stringstream ss;
        ss << "时刻 " << setw(2) << t << "  引用页面 " << page << "  ";

        bool pageFault = false;
        if (pageToFrame.count(page) == 0) {
            // 缺页
            res.pageFaults++;
            pageFault = true;

            // 查找空闲帧
            int freeFrame = -1;
            for (int i = 0; i < config.frameCount; i++) {
                if (frames[i] == -1) {
                    freeFrame = i;
                    break;
                }
            }

            if (freeFrame != -1) {
                // 有空闲帧
                frames[freeFrame] = page;
                lastUsed[freeFrame] = t;
                pageToFrame[page] = freeFrame;
                ss << "装入页面 " << page << " (有空闲帧)";
            } else {
                // 找最久未使用的帧 (lastUsed 最小)
                int lruFrame = 0;
                for (int i = 1; i < config.frameCount; i++) {
                    if (lastUsed[i] < lastUsed[lruFrame]) {
                        lruFrame = i;
                    }
                }

                int victim = frames[lruFrame];
                pageToFrame.erase(victim);

                frames[lruFrame] = page;
                lastUsed[lruFrame] = t;
                pageToFrame[page] = lruFrame;
                ss << "淘汰页面 " << victim << " (LRU), 装入页面 " << page;
            }
        } else {
            // 命中: 更新访问时间
            int frameIdx = pageToFrame[page];
            lastUsed[frameIdx] = t;
            ss << "页面 " << page << " 已在内存中 (命中, 更新时间戳)";
        }

        ss << "  ";
        res.steps.push_back(ss.str());

        cout << ss.str();
        printMemoryState(frames, pageFault ? 1 : 0);
    }

    res.pageFaultRate = (double)res.pageFaults / res.totalReferences;
    return res;
}


/* ============================================================
 * 动态分区分配 - 基类实现
 * ============================================================ */
DynamicAllocator::DynamicAllocator(int totalSize) : totalMemorySize(totalSize) {}

void DynamicAllocator::initMemory() {
    partitions.clear();
    Partition init;
    init.startAddr = 0;
    init.size = totalMemorySize;
    init.isFree = true;
    init.processId = -1;
    partitions.push_back(init);
}

void DynamicAllocator::printMemoryState() {
    cout << "\n当前内存状态 (总大小: " << totalMemorySize << "):" << endl;
    cout << string(65, '-') << endl;
    cout << left << setw(14) << "起始地址"
         << setw(12) << "大小"
         << setw(10) << "状态"
         << setw(12) << "进程ID" << endl;
    cout << string(65, '-') << endl;

    int totalFree = 0;
    for (const auto &p : partitions) {
        cout << left << setw(14) << p.startAddr
             << setw(12) << p.size
             << setw(10) << (p.isFree ? "空闲" : "已分配")
             << setw(12) << (p.processId == -1 ? "-" : "P" + to_string(p.processId))
             << endl;
        if (p.isFree) totalFree += p.size;
    }
    cout << string(65, '-') << endl;
    cout << "总空闲: " << totalFree
         << "  外部碎片: " << getExternalFragmentation() << endl;
    cout << string(65, '-') << endl;
}

int DynamicAllocator::getExternalFragmentation() {
    int freeCount = 0;
    int maxFreeBlock = 0;
    for (const auto &p : partitions) {
        if (p.isFree) {
            freeCount++;
            if (p.size > maxFreeBlock) maxFreeBlock = p.size;
        }
    }
    // 外部碎片 = 有多个空闲块但总空闲足够时存在的碎片
    // 简化为: 总空闲 - 最大连续空闲块
    int totalFree = 0;
    for (const auto &p : partitions) {
        if (p.isFree) totalFree += p.size;
    }
    return totalFree - maxFreeBlock;
}

bool DynamicAllocator::free(int processId) {
    for (auto &p : partitions) {
        if (p.processId == processId && !p.isFree) {
            p.isFree = true;
            p.processId = -1;

            // 合并相邻空闲分区
            auto it = partitions.begin();
            while (it != partitions.end()) {
                auto next = it;
                next++;
                if (next != partitions.end() && it->isFree && next->isFree) {
                    it->size += next->size;
                    partitions.erase(next);
                } else {
                    it++;
                }
            }
            return true;
        }
    }
    return false;
}

AllocationResult DynamicAllocator::runOperations(const vector<AllocationOp> &ops) {
    AllocationResult res;
    res.totalMemory = totalMemorySize;
    res.success = true;

    initMemory();
    res.log.push_back("初始状态: 总内存 " + to_string(totalMemorySize));

    for (const auto &op : ops) {
        string entry;
        if (op.type == AllocationOp::ALLOC) {
            int addr = allocate(op.processId, op.size);
            if (addr >= 0) {
                entry = op.label + " -> P" + to_string(op.processId)
                      + " 分配 " + to_string(op.size) + " KB @地址 " + to_string(addr);
            } else {
                entry = op.label + " -> P" + to_string(op.processId)
                      + " 分配 " + to_string(op.size) + " KB 失败! (内存不足)";
                res.success = false;
            }
        } else {
            bool ok = free(op.processId);
            if (ok) {
                entry = op.label + " -> P" + to_string(op.processId) + " 已回收";
            } else {
                entry = op.label + " -> 回收 P" + to_string(op.processId) + " 失败! (未找到)";
                res.success = false;
            }
        }
        res.log.push_back(entry);
    }

    res.externalFragmentation = getExternalFragmentation();
    return res;
}

void DynamicAllocator::printResult(const AllocationResult &res) {
    cout << "\n" << string(65, '=') << endl;
    cout << "动态分区算法: " << res.algorithmName << endl;
    cout << string(65, '=') << endl;
    for (const auto &l : res.log) {
        cout << "  " << l << endl;
    }
    cout << "\n总外部碎片: " << res.externalFragmentation << " KB" << endl;
    cout << "操作结果: " << (res.success ? "全部成功" : "存在失败") << endl;
    cout << string(65, '=') << endl;
}

/* ============================================================
 * 首次适应 (First Fit)
 * ============================================================ */
int FirstFitAllocator::allocate(int processId, int size) {
    for (auto it = partitions.begin(); it != partitions.end(); it++) {
        if (it->isFree && it->size >= size) {
            int allocAddr = it->startAddr;
            int remaining = it->size - size;

            if (remaining > 0) {
                // 分割分区
                it->isFree = false;
                it->processId = processId;
                it->size = size;

                Partition leftover;
                leftover.startAddr = allocAddr + size;
                leftover.size = remaining;
                leftover.isFree = true;
                leftover.processId = -1;
                partitions.insert(next(it), leftover);
            } else {
                // 完全分配
                it->isFree = false;
                it->processId = processId;
            }
            return allocAddr;
        }
    }
    return -1; // 分配失败
}

/* ============================================================
 * 最佳适应 (Best Fit)
 * ============================================================ */
int BestFitAllocator::allocate(int processId, int size) {
    auto bestIt = partitions.end();
    int bestSize = INT_MAX;

    for (auto it = partitions.begin(); it != partitions.end(); it++) {
        if (it->isFree && it->size >= size && it->size < bestSize) {
            bestSize = it->size;
            bestIt = it;
        }
    }

    if (bestIt == partitions.end()) return -1;

    int allocAddr = bestIt->startAddr;
    int remaining = bestIt->size - size;

    if (remaining > 0) {
        bestIt->isFree = false;
        bestIt->processId = processId;
        bestIt->size = size;

        Partition leftover;
        leftover.startAddr = allocAddr + size;
        leftover.size = remaining;
        leftover.isFree = true;
        leftover.processId = -1;
        partitions.insert(next(bestIt), leftover);
    } else {
        bestIt->isFree = false;
        bestIt->processId = processId;
    }
    return allocAddr;
}
