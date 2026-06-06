#ifndef SYNC_H
#define SYNC_H

#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <vector>
#include <queue>
#include <string>
#include <chrono>
#include <atomic>
#include <iomanip>
#include <sstream>
#include <random>

/* ============================================================
 * 自定义信号量 (兼容 C++11/14/17)
 * ============================================================ */
class Semaphore {
private:
    std::mutex mtx;
    std::condition_variable cv;
    int count;

public:
    explicit Semaphore(int initial = 0) : count(initial) {}

    void wait() {
        std::unique_lock<std::mutex> lock(mtx);
        cv.wait(lock, [this] { return count > 0; });
        count--;
    }

    void signal() {
        std::unique_lock<std::mutex> lock(mtx);
        count++;
        cv.notify_one();
    }

    int getCount() const { return count; } // 仅用于调试
};

/* ============================================================
 * 线程安全输出
 * ============================================================ */
extern std::mutex printMutex;
inline void safePrint(const std::string &msg) {
    std::lock_guard<std::mutex> lock(printMutex);
    std::cout << msg << std::endl;
}

/* ============================================================
 * 1. 生产者-消费者问题 (Bounded Buffer)
 * ============================================================ */
class ProducerConsumer {
private:
    std::queue<int> buffer;
    int maxSize;
    std::mutex mtx;
    std::condition_variable notFull;
    std::condition_variable notEmpty;
    std::atomic<bool> stop;
    std::atomic<int> producedCount;
    std::atomic<int> consumedCount;

public:
    explicit ProducerConsumer(int bufSize);
    void producer(int id, int itemsToProduce);
    void consumer(int id);
    void demo(int numProducers, int numConsumers, int itemsPerProducer);
    void stopAll();
};

/* ============================================================
 * 2. 读者-写者问题 (读者优先)
 * ============================================================ */
class ReaderWriter {
private:
    std::mutex rwMutex;        // 写者互斥
    std::mutex readerCountMtx; // 保护 readerCount
    int readerCount;
    int sharedData;            // 共享数据
    std::atomic<bool> stop;

public:
    ReaderWriter();
    void reader(int id, int readCount);
    void writer(int id, int writeCount);
    void demo(int numReaders, int numWriters, int operations);
    void stopAll();
};

/* ============================================================
 * 3. 哲学家进餐问题
 *    死锁避免策略: 资源分级 + 奇数先左、偶数先右
 * ============================================================ */
class DiningPhilosophers {
private:
    int numPhilosophers;
    std::vector<std::mutex> forks;
    std::vector<std::thread> philosophers;
    std::atomic<bool> stop;

public:
    explicit DiningPhilosophers(int n);
    ~DiningPhilosophers();
    void philosopher(int id, int eatCount);
    void demo(int eatCount);
    void stopAll();
};

#endif // SYNC_H
