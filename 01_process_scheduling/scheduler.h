#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <queue>
#include <climits>

/* ============================================================
 * 处理机调度模拟 —— 进程控制块 (PCB)
 * ============================================================ */
struct Process {
    int pid;            // 进程标识
    int arrivalTime;    // 到达时间
    int burstTime;      // 服务时间 (CPU 区间)
    int remainingTime;  // 剩余执行时间 (RR 专用)
    int priority;       // 优先级 (数值越小优先级越高)
    int startTime;      // 开始执行时间
    int finishTime;     // 完成时间
    int waitingTime;    // 等待时间
    int turnaroundTime; // 周转时间

    Process() : pid(0), arrivalTime(0), burstTime(0), remainingTime(0),
                priority(0), startTime(-1), finishTime(0),
                waitingTime(0), turnaroundTime(0) {}

    Process(int id, int at, int bt, int pri = 0)
        : pid(id), arrivalTime(at), burstTime(bt), remainingTime(bt),
          priority(pri), startTime(-1), finishTime(0),
          waitingTime(0), turnaroundTime(0) {}
};

/* ============================================================
 * 调度结果统计
 * ============================================================ */
struct ScheduleResult {
    std::string algorithmName;
    std::vector<Process> processes;
    std::vector<std::pair<int, int>> ganttChart;  // (pid, 运行时长)
    double avgTurnaroundTime;
    double avgWaitingTime;
    double cpuUtilization;
};

/* ============================================================
 * 调度器基类
 * ============================================================ */
class Scheduler {
public:
    virtual ~Scheduler() = default;
    virtual ScheduleResult schedule(std::vector<Process> procs) = 0;

    // ---- 工具函数 ----
    static void printProcesses(const std::vector<Process> &procs);
    static void printResult(const ScheduleResult &res);
    static void printGanttChart(const ScheduleResult &res);
};

/* ============================================================
 * 1. 先来先服务 (FCFS)
 * ============================================================ */
class FCFS_Scheduler : public Scheduler {
public:
    ScheduleResult schedule(std::vector<Process> procs) override;
};

/* ============================================================
 * 2. 短作业优先 (SJF) — 非抢占
 * ============================================================ */
class SJF_Scheduler : public Scheduler {
public:
    ScheduleResult schedule(std::vector<Process> procs) override;
};

/* ============================================================
 * 3. 时间片轮转 (RR)
 * ============================================================ */
class RR_Scheduler : public Scheduler {
    int timeQuantum;
public:
    explicit RR_Scheduler(int tq) : timeQuantum(tq) {}
    ScheduleResult schedule(std::vector<Process> procs) override;
};

/* ============================================================
 * 4. 优先级调度 — 非抢占 (数值越小优先级越高)
 * ============================================================ */
class Priority_Scheduler : public Scheduler {
public:
    ScheduleResult schedule(std::vector<Process> procs) override;
};

#endif // SCHEDULER_H
