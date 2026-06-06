#include "scheduler.h"
#include <cmath>

using namespace std;

/* ============================================================
 * 公共工具函数
 * ============================================================ */
void Scheduler::printProcesses(const vector<Process> &procs) {
    cout << "\n" << string(65, '=') << endl;
    cout << "进程信息表" << endl;
    cout << string(65, '=') << endl;
    cout << left << setw(8) << "PID"
         << setw(12) << "到达时间"
         << setw(12) << "服务时间"
         << setw(12) << "优先级" << endl;
    cout << string(65, '-') << endl;
    for (const auto &p : procs) {
        cout << left << setw(8) << p.pid
             << setw(12) << p.arrivalTime
             << setw(12) << p.burstTime
             << setw(12) << p.priority << endl;
    }
    cout << string(65, '=') << endl;
}

void Scheduler::printGanttChart(const ScheduleResult &res) {
    cout << "\n甘特图 (Gantt Chart):" << endl;
    cout << string(40, '-') << endl;

    // 顶部边框
    for (size_t i = 0; i < res.ganttChart.size(); i++) {
        cout << "+------";
    }
    cout << "+" << endl;

    // PID 行
    for (const auto &seg : res.ganttChart) {
        cout << "| P" << setw(3) << seg.first << " ";
    }
    cout << "|" << endl;

    // 底部边框
    for (size_t i = 0; i < res.ganttChart.size(); i++) {
        cout << "+------";
    }
    cout << "+" << endl;

    // 时间刻度 (简略)
    int t = 0;
    cout << t;
    for (const auto &seg : res.ganttChart) {
        t += seg.second;
        cout << setw(7) << right << t;
    }
    cout << endl;
}

void Scheduler::printResult(const ScheduleResult &res) {
    cout << "\n" << string(70, '=') << endl;
    cout << "调度算法: " << res.algorithmName << endl;
    cout << string(70, '=') << endl;

    cout << left << setw(8) << "PID"
         << setw(12) << "到达时间"
         << setw(12) << "服务时间"
         << setw(12) << "开始时间"
         << setw(12) << "完成时间"
         << setw(14) << "周转时间"
         << setw(12) << "等待时间" << endl;
    cout << string(70, '-') << endl;

    double sumTT = 0, sumWT = 0;
    for (const auto &p : res.processes) {
        cout << left << setw(8) << p.pid
             << setw(12) << p.arrivalTime
             << setw(12) << p.burstTime
             << setw(12) << p.startTime
             << setw(12) << p.finishTime
             << setw(14) << p.turnaroundTime
             << setw(12) << p.waitingTime << endl;
        sumTT += p.turnaroundTime;
        sumWT += p.waitingTime;
    }
    cout << string(70, '-') << endl;

    int n = res.processes.size();
    cout << fixed << setprecision(2);
    cout << "平均周转时间: " << sumTT / n << endl;
    cout << "平均等待时间: " << sumWT / n << endl;

    // 打印甘特图
    printGanttChart(res);
    cout << endl;
}

/* ============================================================
 * 1. FCFS 先来先服务
 * 思想: 按到达时间排序,先到达的先执行
 * 特点: 实现简单,平均等待时间较长,无抢占
 * ============================================================ */
ScheduleResult FCFS_Scheduler::schedule(vector<Process> procs) {
    ScheduleResult res;
    res.algorithmName = "先来先服务 (FCFS)";

    // 按到达时间排序 (相同到达时间按 PID)
    sort(procs.begin(), procs.end(), [](const Process &a, const Process &b) {
        if (a.arrivalTime != b.arrivalTime)
            return a.arrivalTime < b.arrivalTime;
        return a.pid < b.pid;
    });

    int currentTime = 0;
    for (auto &p : procs) {
        // 若当前时间早于到达时间,CPU 空闲等待
        if (currentTime < p.arrivalTime) {
            res.ganttChart.push_back({-1, p.arrivalTime - currentTime}); // -1 = idle
            currentTime = p.arrivalTime;
        }
        p.startTime = currentTime;
        p.finishTime = currentTime + p.burstTime;
        p.turnaroundTime = p.finishTime - p.arrivalTime;
        p.waitingTime = p.startTime - p.arrivalTime;

        res.ganttChart.push_back({p.pid, p.burstTime});
        currentTime = p.finishTime;
    }

    res.processes = procs;
    double sumTT = 0, sumWT = 0;
    for (const auto &p : procs) {
        sumTT += p.turnaroundTime;
        sumWT += p.waitingTime;
    }
    int n = procs.size();
    res.avgTurnaroundTime = sumTT / n;
    res.avgWaitingTime = sumWT / n;
    return res;
}

/* ============================================================
 * 2. SJF 短作业优先 (非抢占)
 * 思想: 在就绪队列中选择服务时间最短的进程
 * 特点: 平均等待时间最优(证明),但需预知服务时间
 * ============================================================ */
ScheduleResult SJF_Scheduler::schedule(vector<Process> procs) {
    ScheduleResult res;
    res.algorithmName = "短作业优先 (SJF - 非抢占)";

    int n = procs.size();
    int currentTime = 0;
    int completed = 0;

    // 按到达时间排序
    sort(procs.begin(), procs.end(), [](const Process &a, const Process &b) {
        if (a.arrivalTime != b.arrivalTime)
            return a.arrivalTime < b.arrivalTime;
        return a.pid < b.pid;
    });

    vector<bool> isCompleted(n, false);

    while (completed < n) {
        // 找到当前已到达、未完成、且服务时间最短的进程
        int idx = -1;
        int minBurst = INT_MAX;
        for (int i = 0; i < n; i++) {
            if (!isCompleted[i] && procs[i].arrivalTime <= currentTime) {
                if (procs[i].burstTime < minBurst) {
                    minBurst = procs[i].burstTime;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            // 无进程就绪,推进时间到最近到达的进程
            int nextArrival = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (!isCompleted[i] && procs[i].arrivalTime > currentTime) {
                    nextArrival = min(nextArrival, procs[i].arrivalTime);
                }
            }
            res.ganttChart.push_back({-1, nextArrival - currentTime});
            currentTime = nextArrival;
            continue;
        }

        procs[idx].startTime = currentTime;
        procs[idx].finishTime = currentTime + procs[idx].burstTime;
        procs[idx].turnaroundTime = procs[idx].finishTime - procs[idx].arrivalTime;
        procs[idx].waitingTime = procs[idx].startTime - procs[idx].arrivalTime;

        res.ganttChart.push_back({procs[idx].pid, procs[idx].burstTime});
        currentTime = procs[idx].finishTime;
        isCompleted[idx] = true;
        completed++;
    }

    res.processes = procs;
    double sumTT = 0, sumWT = 0;
    for (const auto &p : procs) {
        sumTT += p.turnaroundTime;
        sumWT += p.waitingTime;
    }
    res.avgTurnaroundTime = sumTT / n;
    res.avgWaitingTime = sumWT / n;
    return res;
}

/* ============================================================
 * 3. RR 时间片轮转
 * 思想: 每个进程分配一个时间片,用完后回到队尾
 * 特点: 响应时间好,适合分时系统;时间片大小敏感
 * ============================================================ */
ScheduleResult RR_Scheduler::schedule(vector<Process> procs) {
    ScheduleResult res;
    res.algorithmName = "时间片轮转 (RR, q=" + to_string(timeQuantum) + ")";

    int n = procs.size();

    // 按到达时间排序
    sort(procs.begin(), procs.end(), [](const Process &a, const Process &b) {
        if (a.arrivalTime != b.arrivalTime)
            return a.arrivalTime < b.arrivalTime;
        return a.pid < b.pid;
    });

    // 就绪队列 (存下标)
    queue<int> readyQueue;
    int currentTime = 0;
    int completed = 0;
    int nextProc = 0;         // 下一个可能到达的进程索引
    vector<bool> inQueue(n, false);

    // 初始化: 到达时间为 0 的进程入队
    while (nextProc < n && procs[nextProc].arrivalTime <= currentTime) {
        readyQueue.push(nextProc);
        inQueue[nextProc] = true;
        nextProc++;
    }

    // 若没有进程在时间 0 到达,推进时间
    if (readyQueue.empty() && nextProc < n) {
        currentTime = procs[nextProc].arrivalTime;
        while (nextProc < n && procs[nextProc].arrivalTime <= currentTime) {
            readyQueue.push(nextProc);
            inQueue[nextProc] = true;
            nextProc++;
        }
    }

    // 为甘特图记录合并连续相同 PID
    int lastPid = -1;
    int lastRun = 0;

    auto flushGantt = [&]() {
        if (lastRun > 0) {
            res.ganttChart.push_back({lastPid, lastRun});
            lastRun = 0;
        }
    };

    while (completed < n) {
        if (readyQueue.empty()) {
            // CPU 空闲
            flushGantt();
            if (nextProc < n) {
                res.ganttChart.push_back({-1, procs[nextProc].arrivalTime - currentTime});
                currentTime = procs[nextProc].arrivalTime;
                while (nextProc < n && procs[nextProc].arrivalTime <= currentTime) {
                    readyQueue.push(nextProc);
                    inQueue[nextProc] = true;
                    nextProc++;
                }
            }
            continue;
        }

        int i = readyQueue.front();
        readyQueue.pop();
        inQueue[i] = false;

        // 首次执行记录开始时间
        if (procs[i].startTime == -1) {
            procs[i].startTime = currentTime;
        }

        int execTime = min(timeQuantum, procs[i].remainingTime);
        procs[i].remainingTime -= execTime;

        // 甘特图合并
        if (procs[i].pid == lastPid) {
            lastRun += execTime;
        } else {
            flushGantt();
            lastPid = procs[i].pid;
            lastRun = execTime;
        }

        currentTime += execTime;

        // 新到达的进程入队
        while (nextProc < n && procs[nextProc].arrivalTime <= currentTime) {
            readyQueue.push(nextProc);
            inQueue[nextProc] = true;
            nextProc++;
        }

        if (procs[i].remainingTime > 0) {
            // 未完成,重新入队
            readyQueue.push(i);
            inQueue[i] = true;
        } else {
            // 完成
            procs[i].finishTime = currentTime;
            procs[i].turnaroundTime = procs[i].finishTime - procs[i].arrivalTime;
            procs[i].waitingTime = procs[i].turnaroundTime - procs[i].burstTime;
            completed++;
        }
    }
    flushGantt();

    res.processes = procs;
    double sumTT = 0, sumWT = 0;
    for (const auto &p : procs) {
        sumTT += p.turnaroundTime;
        sumWT += p.waitingTime;
    }
    res.avgTurnaroundTime = sumTT / n;
    res.avgWaitingTime = sumWT / n;
    return res;
}

/* ============================================================
 * 4. 优先级调度 (非抢占,数值越小优先级越高)
 * 思想: 选择优先级最高(数值最小)的进程执行
 * 特点: 低优先级可能饥饿; 可结合老化(Aging)解决
 * ============================================================ */
ScheduleResult Priority_Scheduler::schedule(vector<Process> procs) {
    ScheduleResult res;
    res.algorithmName = "优先级调度 (Priority - 非抢占)";

    int n = procs.size();
    int currentTime = 0;
    int completed = 0;
    vector<bool> isCompleted(n, false);

    while (completed < n) {
        // 找到已到达、未完成、最高优先级(数值最小)的进程
        int idx = -1;
        int bestPriority = INT_MAX;

        for (int i = 0; i < n; i++) {
            if (!isCompleted[i] && procs[i].arrivalTime <= currentTime) {
                if (procs[i].priority < bestPriority) {
                    bestPriority = procs[i].priority;
                    idx = i;
                }
                // 相同优先级: 先到达先服务
                else if (procs[i].priority == bestPriority && idx != -1) {
                    if (procs[i].arrivalTime < procs[idx].arrivalTime) {
                        idx = i;
                    }
                }
            }
        }

        if (idx == -1) {
            // 无就绪进程,推进时间
            int nextArrival = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (!isCompleted[i] && procs[i].arrivalTime > currentTime) {
                    nextArrival = min(nextArrival, procs[i].arrivalTime);
                }
            }
            res.ganttChart.push_back({-1, nextArrival - currentTime});
            currentTime = nextArrival;
            continue;
        }

        procs[idx].startTime = currentTime;
        procs[idx].finishTime = currentTime + procs[idx].burstTime;
        procs[idx].turnaroundTime = procs[idx].finishTime - procs[idx].arrivalTime;
        procs[idx].waitingTime = procs[idx].startTime - procs[idx].arrivalTime;

        res.ganttChart.push_back({procs[idx].pid, procs[idx].burstTime});
        currentTime = procs[idx].finishTime;
        isCompleted[idx] = true;
        completed++;
    }

    res.processes = procs;
    double sumTT = 0, sumWT = 0;
    for (const auto &p : procs) {
        sumTT += p.turnaroundTime;
        sumWT += p.waitingTime;
    }
    res.avgTurnaroundTime = sumTT / n;
    res.avgWaitingTime = sumWT / n;
    return res;
}
