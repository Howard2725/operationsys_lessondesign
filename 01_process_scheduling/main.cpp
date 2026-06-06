#include "scheduler.h"
#include <iostream>
#include <vector>
#include <cstdlib>
#include <limits>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

/* ============================================================
 * 处理机调度模拟 - 交互式主程序
 * 支持: FCFS, SJF, RR, Priority
 * ============================================================ */

// ---- 动态输入进程信息 ----
vector<Process> inputProcesses() {
    vector<Process> procs;
    int n;
    cout << "请输入进程数量: ";
    cin >> n;

    for (int i = 0; i < n; i++) {
        int at, bt, pri;
        cout << "\n进程 P" << i + 1 << ":" << endl;
        cout << "  到达时间: ";
        cin >> at;
        cout << "  服务时间: ";
        cin >> bt;
        cout << "  优先级 (数值越小优先级越高, 默认=0): ";
        cin >> pri;

        procs.emplace_back(i + 1, at, bt, pri);
    }
    return procs;
}

// ---- 预设测试用例 ----
vector<Process> presetProcesses() {
    return {
        Process(1, 0, 8, 3),
        Process(2, 1, 4, 1),
        Process(3, 2, 9, 4),
        Process(4, 3, 5, 2),
        Process(5, 4, 2, 5),
    };
}

// ---- 分析比较所有算法 ----
void analyzeAll(const vector<Process> &procs) {
    cout << "\n" << string(75, '=') << endl;
    cout << "                   调度算法性能分析比较" << endl;
    cout << string(75, '=') << endl;

    Scheduler::printProcesses(procs);

    vector<ScheduleResult> results;

    // 运行四种调度算法
    FCFS_Scheduler fcfs;
    results.push_back(fcfs.schedule(procs));

    SJF_Scheduler sjf;
    results.push_back(sjf.schedule(procs));

    RR_Scheduler rr(4);  // 时间片 = 4
    results.push_back(rr.schedule(procs));

    Priority_Scheduler pri;
    results.push_back(pri.schedule(procs));

    // 打印四个结果
    for (const auto &r : results) {
        Scheduler::printResult(r);
    }

    // ---- 性能对比汇总表 ----
    cout << "\n" << string(75, '=') << endl;
    cout << "                    性能对比汇总" << endl;
    cout << string(75, '=') << endl;
    cout << left << setw(28) << "算法"
         << setw(20) << "平均周转时间"
         << setw(20) << "平均等待时间" << endl;
    cout << string(75, '-') << endl;
    for (const auto &r : results) {
        cout << left << setw(28) << r.algorithmName
             << setw(20) << fixed << setprecision(2) << r.avgTurnaroundTime
             << setw(20) << r.avgWaitingTime << endl;
    }
    cout << string(75, '=') << endl;

    // ---- 算法特点分析 ----
    cout << "\n算法特点分析:" << endl;
    cout << string(75, '-') << endl;
    cout << "FCFS: 实现最简单,类似排队买票。对短作业不利,可能出现\"护航效应\"(长作业堵住短作业)。\n"
         << "      无抢占,公平性好,但平均等待时间通常较长。\n\n"
         << "SJF: 理论上平均等待时间最优。但需要预知作业长度(实际中难以准确估计)。\n"
         << "      非抢占式,长作业可能饥饿。\n\n"
         << "RR:  响应时间好,适合分时交互系统。时间片太大退化为FCFS,太小则上下文切换开销大。\n"
         << "      一般经验: 时间片设为 80% 进程服务时间可在一次时间片内完成。\n\n"
         << "优先级: 灵活性高,可体现进程重要程度。低优先级可能长期得不到服务(饥饿)。\n"
         << "        可通过\"老化\"(逐渐提高等待进程的优先级)解决饥饿问题。" << endl;
    cout << string(75, '=') << endl;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    cout << string(60, '=') << endl;
    cout << "         操作系统处理机调度模拟程序" << endl;
    cout << "     FCFS | SJF | RR | Priority" << endl;
    cout << string(60, '=') << endl;

    while (true) {
        cout << "\n菜单选项:" << endl;
        cout << "  1. 使用预设测试数据并分析所有算法" << endl;
        cout << "  2. 动态输入进程参数" << endl;
        cout << "  3. 选择单个算法运行" << endl;
        cout << "  0. 退出" << endl;
        cout << "请选择 [0-3]: ";

        int choice;
        cin >> choice;

        if (choice == 0) break;

        vector<Process> procs;
        if (choice == 1) {
            procs = presetProcesses();
            analyzeAll(procs);
        }
        else if (choice == 2) {
            procs = inputProcesses();
            analyzeAll(procs);
        }
        else if (choice == 3) {
            procs = inputProcesses();
            Scheduler::printProcesses(procs);

            cout << "\n选择调度算法:" << endl;
            cout << "  1. FCFS  2. SJF  3. RR  4. Priority" << endl;
            cout << "请选择 [1-4]: ";
            int algo;
            cin >> algo;

            ScheduleResult result;
            switch (algo) {
                case 1: {
                    FCFS_Scheduler s; result = s.schedule(procs); break;
                }
                case 2: {
                    SJF_Scheduler s; result = s.schedule(procs); break;
                }
                case 3: {
                    int tq;
                    cout << "请输入时间片大小: ";
                    cin >> tq;
                    RR_Scheduler s(tq); result = s.schedule(procs); break;
                }
                case 4: {
                    Priority_Scheduler s; result = s.schedule(procs); break;
                }
                default:
                    cout << "无效选择!" << endl;
                    continue;
            }
            Scheduler::printResult(result);
        }
        else {
            cout << "无效选择,请重新输入!" << endl;
        }

        cout << "\n按 Enter 继续...";
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cin.get();
    }

    cout << "\n感谢使用! 程序退出。" << endl;
    return 0;
}
