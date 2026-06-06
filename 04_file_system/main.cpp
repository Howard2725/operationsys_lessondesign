#include "filesystem.h"
#include <iostream>
#include <string>
#include <limits>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

/* ============================================================
 * 文件系统模拟 - 交互式主程序
 * 支持: 文件创建/读写/删除, 目录管理, 空闲空间管理
 * ============================================================ */

// ---- 演示预设场景 ----
void runDemo(SimFileSystem &fs) {
    cout << "\n" << string(65, '=') << endl;
    cout << "        文件系统演示" << endl;
    cout << string(65, '=') << endl;

    // 创建目录结构
    fs.createDirectory("/home");
    fs.createDirectory("/usr");
    fs.createDirectory("/etc");
    fs.createDirectory("/home/user1");
    fs.createDirectory("/home/user2");

    // 创建文件
    fs.createFile("/home/user1/hello.txt");
    fs.createFile("/home/user1/notes.txt");
    fs.createFile("/home/user2/blog.txt");
    fs.createFile("/etc/config.ini");
    fs.createFile("/README.txt");

    // 写入文件内容
    fs.writeFile("/home/user1/hello.txt",
        "Hello, World! This is a simulated file system.\n"
        "It supports basic file operations like create, read, write, and delete.\n");
    fs.writeFile("/README.txt",
        "======= SIMULATED FILE SYSTEM =======\n"
        "This file system demonstrates:\n"
        "  - Inode-based file structure\n"
        "  - Block-based storage\n"
        "  - Directory management\n"
        "  - Free space bitmap management\n");

    fs.writeFile("/etc/config.ini",
        "[settings]\n"
        "max_users = 100\n"
        "timeout = 30\n"
        "debug = false\n");

    // 列出目录
    fs.listDirectory("/");
    fs.listDirectory("/home/user1");

    // 读取文件
    cout << "\n读取 /home/user1/hello.txt:" << endl;
    cout << string(40, '-') << endl;
    cout << fs.readFile("/home/user1/hello.txt");
    cout << string(40, '-') << endl;

    // 文件信息
    fs.showFileInfo("/home/user1/hello.txt");

    // 空闲空间
    fs.showFreeSpace();
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    cout << string(60, '=') << endl;
    cout << "        操作系统文件系统模拟" << endl;
    cout << "  类 Unix Inode 设计 | 位图空闲空间管理" << endl;
    cout << string(60, '=') << endl;

    SimFileSystem fs;

    while (true) {
        cout << "\n主菜单:" << endl;
        cout << "  1. 演示预设场景" << endl;
        cout << "  2. 创建文件" << endl;
        cout << "  3. 创建目录" << endl;
        cout << "  4. 写入文件" << endl;
        cout << "  5. 读取文件" << endl;
        cout << "  6. 删除文件/目录" << endl;
        cout << "  7. 列出目录" << endl;
        cout << "  8. 文件详细信息" << endl;
        cout << "  9. 空闲空间统计" << endl;
        cout << " 10. 磁盘布局说明" << endl;
        cout << "  0. 退出" << endl;
        cout << "请选择 [0-10]: ";

        int choice;
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (choice == 0) break;

        string path, data;
        switch (choice) {
        case 1:
            runDemo(fs);
            break;
        case 2:
            cout << "文件路径 (如 /home/file.txt): ";
            getline(cin, path);
            if (!path.empty()) fs.createFile(path);
            break;
        case 3:
            cout << "目录路径 (如 /home/newdir): ";
            getline(cin, path);
            if (!path.empty()) fs.createDirectory(path);
            break;
        case 4:
            cout << "文件路径: ";
            getline(cin, path);
            cout << "输入内容 (以空行结束,或输入单行后按Enter):" << endl;
            getline(cin, data);
            if (!path.empty() && !data.empty())
                fs.writeFile(path, data);
            break;
        case 5: {
            cout << "文件路径: ";
            getline(cin, path);
            string content = fs.readFile(path);
            if (!content.empty()) {
                cout << "\n文件内容:" << endl;
                cout << string(40, '-') << endl;
                cout << content;
                cout << string(40, '-') << endl;
            }
            break;
        }
        case 6:
            cout << "文件/目录路径: ";
            getline(cin, path);
            if (!path.empty()) fs.deleteFile(path);
            break;
        case 7:
            cout << "目录路径 (默认为 /): ";
            getline(cin, path);
            if (path.empty()) path = "/";
            fs.listDirectory(path);
            break;
        case 8:
            cout << "文件路径: ";
            getline(cin, path);
            if (!path.empty()) fs.showFileInfo(path);
            break;
        case 9:
            fs.showFreeSpace();
            break;
        case 10:
            fs.showDiskLayout();
            break;
        default:
            cout << "无效选择!" << endl;
        }
    }

    cout << "\n感谢使用! 程序退出。" << endl;
    return 0;
}
