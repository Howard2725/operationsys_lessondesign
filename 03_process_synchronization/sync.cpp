#include "sync.h"

std::mutex printMutex; // 全局输出互斥锁

using namespace std;

/* ============================================================
 * 1. 生产者-消费者
 *
 * 场景: 有界缓冲区, 生产者放入物品, 消费者取出物品
 * 同步条件:
 *   - 缓冲区满时生产者等待 (notFull)
 *   - 缓冲区空时消费者等待 (notEmpty)
 *   - 互斥访问缓冲区 (mtx)
 * ============================================================ */
ProducerConsumer::ProducerConsumer(int bufSize)
    : maxSize(bufSize), stop(false), producedCount(0), consumedCount(0) {}

void ProducerConsumer::producer(int id, int itemsToProduce) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(100, 500); // 随机生产耗时 ms

    for (int i = 0; i < itemsToProduce; i++) {
        if (stop) break;

        // 模拟生产耗时
        this_thread::sleep_for(chrono::milliseconds(dis(gen)));

        int item = producedCount.fetch_add(1) + 1;

        unique_lock<mutex> lock(mtx);

        // 等待缓冲区非满
        notFull.wait(lock, [this] { return (int)buffer.size() < maxSize || stop; });
        if (stop) break;

        buffer.push(item);
        stringstream ss;
        ss << "[生产者 P" << id << "] 生产物品 " << item
           << " -> 缓冲区 [" << buffer.size() << "/" << maxSize << "]";
        safePrint(ss.str());

        lock.unlock();
        notEmpty.notify_one();
    }
    safePrint("[生产者 P" + to_string(id) + "] 结束");
}

void ProducerConsumer::consumer(int id) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(200, 600); // 随机消费耗时 ms

    while (!stop) {
        unique_lock<mutex> lock(mtx);

        // 等待缓冲区非空
        notEmpty.wait(lock, [this] { return !buffer.empty() || stop; });
        if (stop && buffer.empty()) break;

        int item = buffer.front();
        buffer.pop();
        stringstream ss;
        ss << "[消费者 C" << id << "] 消费物品 " << item
           << " <- 缓冲区 [" << buffer.size() << "/" << maxSize << "]";
        safePrint(ss.str());

        lock.unlock();
        notFull.notify_one();

        // 模拟消费耗时
        this_thread::sleep_for(chrono::milliseconds(dis(gen)));
    }
    safePrint("[消费者 C" + to_string(id) + "] 结束");
}

void ProducerConsumer::demo(int numProducers, int numConsumers, int itemsPerProducer) {
    stop = false;
    producedCount = 0;
    consumedCount = 0;

    safePrint("\n========== 生产者-消费者问题 (有界缓冲区) ==========");
    stringstream ss;
    ss << "配置: " << numProducers << " 个生产者, " << numConsumers
       << " 个消费者, 缓冲区大小 " << maxSize
       << ", 每个生产者生产 " << itemsPerProducer << " 个物品";
    safePrint(ss.str());
    safePrint(string(60, '-'));

    vector<thread> producers;
    vector<thread> consumers;

    // 启动生产者
    for (int i = 0; i < numProducers; i++) {
        producers.emplace_back(&ProducerConsumer::producer, this, i + 1, itemsPerProducer);
    }
    // 启动消费者
    for (int i = 0; i < numConsumers; i++) {
        consumers.emplace_back(&ProducerConsumer::consumer, this, i + 1);
    }

    // 等待生产者结束
    for (auto &t : producers) t.join();

    // 等待消费完剩余物品
    this_thread::sleep_for(chrono::seconds(2));
    stop = true;
    notEmpty.notify_all();
    notFull.notify_all();

    for (auto &t : consumers) t.join();

    safePrint("\n生产者-消费者演示完成!");
    safePrint("分析: 使用互斥锁保证缓冲区互斥访问, 条件变量实现同步等待。");
    safePrint("      缓冲区空时消费者阻塞, 满时生产者阻塞, 避免了数据竞争。\n");
}

void ProducerConsumer::stopAll() {
    stop = true;
    notEmpty.notify_all();
    notFull.notify_all();
}


/* ============================================================
 * 2. 读者-写者问题 (读者优先)
 *
 * 规则:
 *   - 多个读者可以同时读
 *   - 写者必须独占访问
 *   - 读者优先: 有读者在读时, 写者等待; 新读者不需要等待已有读者
 * 实现:
 *   - readerCount 记录当前读者数
 *   - 第一个读者获取写锁, 最后一个读者释放写锁
 * ============================================================ */
ReaderWriter::ReaderWriter() : readerCount(0), sharedData(0), stop(false) {}

void ReaderWriter::reader(int id, int readCount) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(50, 300);

    for (int i = 0; i < readCount; i++) {
        if (stop) break;

        // 进入读者临界区, 更新读者计数
        {
            unique_lock<mutex> lock(readerCountMtx);
            readerCount++;
            if (readerCount == 1) {
                // 第一个读者: 获取写锁 (阻止写者)
                rwMutex.lock();
            }
        }

        // 读取共享数据
        {
            stringstream ss;
            ss << "[读者 R" << id << "] 读取数据 = " << sharedData
               << " (当前有 " << readerCount << " 位读者)";
            safePrint(ss.str());
        }
        this_thread::sleep_for(chrono::milliseconds(dis(gen)));

        // 退出读者临界区
        {
            unique_lock<mutex> lock(readerCountMtx);
            readerCount--;
            if (readerCount == 0) {
                // 最后一个读者: 释放写锁
                rwMutex.unlock();
            }
        }

        this_thread::sleep_for(chrono::milliseconds(100));
    }
    safePrint("[读者 R" + to_string(id) + "] 结束");
}

void ReaderWriter::writer(int id, int writeCount) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> dis(100, 500);

    for (int i = 0; i < writeCount; i++) {
        if (stop) break;

        // 获取写锁 (等待所有读者和写者)
        rwMutex.lock();

        // 写入共享数据
        sharedData++;
        {
            stringstream ss;
            ss << "[写者 W" << id << "] 写入数据 = " << sharedData;
            safePrint(ss.str());
        }
        this_thread::sleep_for(chrono::milliseconds(dis(gen)));

        rwMutex.unlock();

        this_thread::sleep_for(chrono::milliseconds(200));
    }
    safePrint("[写者 W" + to_string(id) + "] 结束");
}

void ReaderWriter::demo(int numReaders, int numWriters, int operations) {
    stop = false;
    readerCount = 0;
    sharedData = 0;

    safePrint("\n========== 读者-写者问题 (读者优先) ==========");
    stringstream ss;
    ss << "配置: " << numReaders << " 个读者, " << numWriters
       << " 个写者, 每人 " << operations << " 次操作";
    safePrint(ss.str());
    safePrint(string(60, '-'));

    vector<thread> readers;
    vector<thread> writers;

    for (int i = 0; i < numReaders; i++) {
        readers.emplace_back(&ReaderWriter::reader, this, i + 1, operations);
    }
    for (int i = 0; i < numWriters; i++) {
        writers.emplace_back(&ReaderWriter::writer, this, i + 1, operations);
    }

    for (auto &t : readers) t.join();
    for (auto &t : writers) t.join();

    safePrint("\n读者-写者演示完成!");
    safePrint("分析: 读者优先策略允许多个读者同时访问, 提高并发度。");
    safePrint("      但写者可能饥饿——持续有读者时写者永远等不到锁。");
    safePrint("      改进方案: 写者优先 或 公平读写锁。\n");
}

void ReaderWriter::stopAll() {
    stop = true;
}


/* ============================================================
 * 3. 哲学家进餐问题
 *
 * 场景: N 个哲学家围坐, N 根筷子, 需要 2 根才能吃饭
 * 死锁条件 (全部拿起左边筷子) → 死锁
 *
 * 解决方案: 资源分级 (Resource Hierarchy)
 *   奇数号哲学家: 先左后右
 *   偶数号哲学家: 先右后左 (打破环路等待条件)
 * ============================================================ */
DiningPhilosophers::DiningPhilosophers(int n)
    : numPhilosophers(n), forks(n), stop(false) {}

DiningPhilosophers::~DiningPhilosophers() {
    stopAll();
}

void DiningPhilosophers::philosopher(int id, int eatCount) {
    random_device rd;
    mt19937 gen(rd());
    uniform_int_distribution<> thinkTime(200, 800);
    uniform_int_distribution<> eatTime(200, 600);

    // 确定左右筷子编号
    int left = id;
    int right = (id + 1) % numPhilosophers;

    for (int i = 0; i < eatCount; i++) {
        if (stop) break;

        // ---- 思考 ----
        {
            stringstream ss;
            ss << "[哲学家 " << id << "] 正在思考...";
            safePrint(ss.str());
        }
        this_thread::sleep_for(chrono::milliseconds(thinkTime(gen)));

        // ---- 拿筷子 (避免死锁的关键: 资源分级) ----
        // 偶数号: 先拿右边; 奇数号: 先拿左边
        // 打破环路等待条件 —— 并非所有人都先拿左边
        if (id % 2 == 0) {
            // 偶数: 先右后左
            forks[right].lock();
            {
                stringstream ss;
                ss << "[哲学家 " << id << "] 拿起右边筷子 " << right;
                safePrint(ss.str());
            }
            forks[left].lock();
            {
                stringstream ss;
                ss << "[哲学家 " << id << "] 拿起左边筷子 " << left;
                safePrint(ss.str());
            }
        } else {
            // 奇数: 先左后右
            forks[left].lock();
            {
                stringstream ss;
                ss << "[哲学家 " << id << "] 拿起左边筷子 " << left;
                safePrint(ss.str());
            }
            forks[right].lock();
            {
                stringstream ss;
                ss << "[哲学家 " << id << "] 拿起右边筷子 " << right;
                safePrint(ss.str());
            }
        }

        // ---- 进餐 ----
        {
            stringstream ss;
            ss << "[哲学家 " << id << "] ★★★ 正在进餐 (第 " << i + 1 << " 次) ★★★";
            safePrint(ss.str());
        }
        this_thread::sleep_for(chrono::milliseconds(eatTime(gen)));

        // ---- 放下筷子 ----
        forks[left].unlock();
        forks[right].unlock();
        {
            stringstream ss;
            ss << "[哲学家 " << id << "] 放下筷子 " << left << ", " << right << " 继续思考";
            safePrint(ss.str());
        }
    }
    safePrint("[哲学家 " + to_string(id) + "] 结束 (已吃饱)");
}

void DiningPhilosophers::demo(int eatCount) {
    stop = false;

    safePrint("\n========== 哲学家进餐问题 ==========");
    stringstream ss;
    ss << "配置: " << numPhilosophers << " 位哲学家, " << numPhilosophers
       << " 根筷子, 每人进餐 " << eatCount << " 次";
    safePrint(ss.str());
    safePrint("死锁避免策略: 资源分级 (奇数先左后右, 偶数先右后左)");
    safePrint(string(65, '-'));

    for (int i = 0; i < numPhilosophers; i++) {
        philosophers.emplace_back(&DiningPhilosophers::philosopher, this, i, eatCount);
    }

    for (auto &t : philosophers) t.join();
    philosophers.clear();

    safePrint("\n哲学家进餐演示完成!");
    safePrint("分析: 死锁四个必要条件——互斥、持有并等待、不可剥夺、环路等待。");
    safePrint("      资源分级策略打破'环路等待'条件: 偶数哲学家先拿右边筷子,");
    safePrint("      奇数哲学家先拿左边筷子, 形成全序, 避免循环等待。");
    safePrint("      其他解法: 信号量限制最多 N-1 人同时拿筷子; 或使用 try_lock。\n");
}

void DiningPhilosophers::stopAll() {
    stop = true;
    for (auto &t : philosophers) {
        if (t.joinable()) t.join();
    }
}
