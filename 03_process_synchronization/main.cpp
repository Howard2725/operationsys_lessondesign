#include "sync.h"
#include <iostream>
#include <limits>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

/* ============================================================
 * 进程同步与并发控制 - 交互式主程序
 * 支持: 生产者-消费者, 读者-写者, 哲学家进餐
 * ============================================================ */

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    cout << string(60, '=') << endl;
    cout << "       操作系统进程同步与并发控制模拟" << endl;
    cout << "  生产者-消费者 | 读者-写者 | 哲学家进餐" << endl;
    cout << string(60, '=') << endl;

    while (true) {
        cout << "\n主菜单:" << endl;
        cout << "  1. 生产者-消费者问题" << endl;
        cout << "  2. 读者-写者问题" << endl;
        cout << "  3. 哲学家进餐问题" << endl;
        cout << "  0. 退出" << endl;
        cout << "请选择 [0-3]: ";

        int choice;
        cin >> choice;

        if (choice == 0) break;

        switch (choice) {
        case 1: {
            int bufSize, numProd, numCons, items;
            cout << "\n--- 生产者-消费者问题 ---" << endl;
            cout << "缓冲区大小: ";
            cin >> bufSize;
            cout << "生产者数量: ";
            cin >> numProd;
            cout << "消费者数量: ";
            cin >> numCons;
            cout << "每个生产者生产物品数: ";
            cin >> items;

            ProducerConsumer pc(bufSize);
            pc.demo(numProd, numCons, items);
            break;
        }
        case 2: {
            int numReaders, numWriters, ops;
            cout << "\n--- 读者-写者问题 (读者优先) ---" << endl;
            cout << "读者数量: ";
            cin >> numReaders;
            cout << "写者数量: ";
            cin >> numWriters;
            cout << "每人操作次数: ";
            cin >> ops;

            ReaderWriter rw;
            rw.demo(numReaders, numWriters, ops);
            break;
        }
        case 3: {
            int numPhil, eats;
            cout << "\n--- 哲学家进餐问题 ---" << endl;
            cout << "哲学家数量 (≥2): ";
            cin >> numPhil;
            if (numPhil < 2) {
                cout << "哲学家数量至少为 2!" << endl;
                break;
            }
            cout << "每人进餐次数: ";
            cin >> eats;

            DiningPhilosophers dp(numPhil);
            dp.demo(eats);
            break;
        }
        default:
            cout << "无效选择!" << endl;
        }
    }

    cout << "\n感谢使用! 程序退出。" << endl;
    return 0;
}
