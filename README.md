# 操作系统课程设计 — C++ 模拟实现

本仓库包含操作系统核心机制的 C++ 模拟实现，涵盖处理机调度、内存管理、进程同步与文件系统四大模块。

## 项目结构

```
operationsys/
├── 01_process_scheduling/    # 处理机调度
│   ├── scheduler.h           # 调度器头文件 (PCB、调度器接口)
│   ├── scheduler.cpp         # 调度器实现 (FCFS/SJF/RR/Priority)
│   ├── main.cpp              # 交互式主程序
│   └── Makefile
├── 02_memory_management/     # 内存管理
│   ├── memory.h              # 内存管理头文件
│   ├── memory.cpp            # 页面置换 + 动态分区实现
│   ├── main.cpp              # 交互式主程序
│   └── Makefile
├── 03_process_synchronization/ # 进程同步
│   ├── sync.h                # 同步问题头文件 (信号量、锁)
│   ├── sync.cpp              # 三种同步问题实现
│   ├── main.cpp              # 交互式主程序
│   └── Makefile
├── 04_file_system/           # 文件系统
│   ├── filesystem.h          # 文件系统头文件 (inode、超级块)
│   ├── filesystem.cpp        # 类 Unix 文件系统实现
│   ├── main.cpp              # 交互式主程序
│   └── Makefile
└── README.md
```

## 快速开始

### 编译要求
- **编译器**: g++ (支持 C++17) 或 MSVC / Clang
- **系统**: Linux / macOS / Windows (MinGW / WSL)
- **依赖**: C++ 标准库 + pthread (Linux)

### 编译运行

```bash
# 模块1: 处理机调度
cd 01_process_scheduling && make && ./scheduler

# 模块2: 内存管理
cd 02_memory_management && make && ./memory

# 模块3: 进程同步
cd 03_process_synchronization && make && ./sync

# 模块4: 文件系统
cd 04_file_system && make && ./filesystem
```

Windows 下使用 MSYS2/MinGW:
```bash
g++ -std=c++17 -O2 main.cpp scheduler.cpp -o scheduler.exe
```

## 各模块说明

### 1. 处理机调度 (Processor Scheduling)

实现了 **FCFS、SJF、RR、Priority** 四种调度算法。

| 算法 | 特点 |
|------|------|
| **FCFS** | 先来先服务，公平但平均等待时间长，可能"护航效应" |
| **SJF** | 短作业优先，理论平均等待最优，需预知服务时间 |
| **RR** | 时间片轮转，响应时间好，适合分时系统 |
| **Priority** | 优先级调度，灵活但低优先级可能饥饿 |

**功能**:
- 动态输入进程参数（到达时间、服务时间、优先级）
- 输出甘特图、周转时间、等待时间
- 四种算法性能对比分析

### 2. 内存管理 (Memory Management)

**页面置换**:
- **FIFO**: 先进先出，实现简单但存在 Belady 异常
- **LRU**: 最近最久未使用，利用局部性原理，性能接近最优

**动态分区分配**:
- **First Fit (首次适应)**: 选第一块足够大的，速度快
- **Best Fit (最佳适应)**: 选最接近需求大小的，减少浪费但产生小碎片

**功能**:
- 展示缺页过程、统计缺页率和命中率
- 展示内存分配/回收过程、分区合并
- 外部碎片统计

### 3. 进程同步与并发控制 (Process Synchronization)

使用 C++ `std::thread` + `std::mutex` + `std::condition_variable` 实现:

| 问题 | 同步机制 | 关键设计 |
|------|---------|---------|
| **生产者-消费者** | mutex + 条件变量 | 有界缓冲区，满/空条件等待 |
| **读者-写者** | 读写锁 (读者优先) | 多读者并发，写者独占 |
| **哲学家进餐** | 资源分级排序 | 打破环路等待，避免死锁 |

**功能**:
- 多线程并发执行，真实模拟竞态条件
- 线程安全输出，清晰展示执行过程
- 死锁避免策略说明

### 4. 文件系统 (File System)

类 Unix 文件系统设计，基于 **inode** + **位图空闲空间管理**:

**磁盘布局**:
```
[超级块] [inode位图] [数据块位图] [inode区] [数据块区]
```

**功能**:
- `createFile` / `createDirectory` — 创建文件和目录
- `writeFile` / `readFile` — 文件的读写
- `deleteFile` — 删除文件/空目录
- `listDirectory` — 列目录内容
- `showFreeSpace` — 空闲空间统计（位图可视化）
- `showDiskLayout` — 磁盘布局概览

**设计参数**:
- 块大小: 512B，总块数: 256
- 最大文件数: 64
- 每个 inode 8 个直接指针，最大文件 4KB

## 学习要点

1. **处理机调度**: 理解不同调度策略对系统性能的影响，掌握周转时间、等待时间、响应时间等指标
2. **内存管理**: 理解分页与分段、虚拟存储的核心思想，掌握页面置换算法和动态分区算法
3. **进程同步**: 掌握互斥锁、信号量、条件变量的正确使用，理解死锁的四个必要条件及避免方法
4. **文件系统**: 理解文件组织方式、inode 索引结构、空闲空间管理机制

## 许可

本项目仅用于教学目的。
