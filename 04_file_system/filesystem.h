#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <iomanip>
#include <sstream>
#include <ctime>
#include <cstring>
#include <memory>

/* ============================================================
 * 模拟文件系统 —— 类 Unix inode 设计
 *
 * 磁盘布局:
 *   [超级块] [inode位图] [数据块位图] [inode区] [数据块区]
 *
 * 超级块: 文件系统元信息
 * inode:  每个文件/目录一个,记录大小、类型、数据块指针
 * 数据块: 实际文件内容存储
 * ============================================================ */

// ---- 常量定义 ----
constexpr int BLOCK_SIZE      = 512;      // 每块 512 字节
constexpr int TOTAL_BLOCKS    = 256;      // 总数据块数
constexpr int MAX_INODES      = 64;       // 最大文件/目录数
constexpr int DIRECT_PTRS     = 8;        // 每个 inode 的直接指针数
constexpr int MAX_FILENAME    = 32;       // 文件名最大长度
constexpr int MAX_FILE_SIZE   = DIRECT_PTRS * BLOCK_SIZE; // 最大文件大小

// ---- 文件类型 ----
enum FileType {
    FT_REGULAR = 0,  // 普通文件
    FT_DIRECTORY = 1 // 目录
};

// ---- 索引节点 (inode) ----
struct Inode {
    int inodeNum;                    // inode 编号
    FileType type;                   // 文件类型
    int size;                        // 文件大小 (字节)
    int blocks[DIRECT_PTRS];         // 直接块指针 (-1 = 未使用)
    int linkCount;                   // 硬链接计数
    time_t createTime;               // 创建时间
    time_t modifyTime;               // 修改时间

    Inode() : inodeNum(-1), type(FT_REGULAR), size(0),
              linkCount(1), createTime(0), modifyTime(0) {
        for (int i = 0; i < DIRECT_PTRS; i++) blocks[i] = -1;
    }
};

// ---- 目录项 ----
struct DirEntry {
    char name[MAX_FILENAME];  // 文件名
    int inodeNum;             // 索引节点号

    DirEntry() : inodeNum(-1) { name[0] = '\0'; }
    DirEntry(const std::string &n, int inode) : inodeNum(inode) {
        strncpy(name, n.c_str(), MAX_FILENAME - 1);
        name[MAX_FILENAME - 1] = '\0';
    }
};

// ---- 超级块 ----
struct SuperBlock {
    int totalBlocks;
    int totalInodes;
    int freeBlocks;
    int freeInodes;
    int inodeBitmapStart;    // inode 位图起始块
    int dataBitmapStart;     // 数据块位图起始块
    int inodeRegionStart;    // inode 区域起始块
    int dataRegionStart;     // 数据区域起始块
};

/* ============================================================
 * 模拟文件系统类
 * ============================================================ */
class SimFileSystem {
private:
    // ---- 核心数据结构 ----
    SuperBlock superBlock;

    std::vector<bool> inodeBitmap;     // inode 占用位图
    std::vector<bool> blockBitmap;     // 数据块占用位图
    std::vector<Inode> inodes;         // inode 表
    std::vector<std::vector<char>> dataBlocks; // 数据块存储

    // 根目录 inode 号固定为 0
    static constexpr int ROOT_INODE = 0;

public:
    SimFileSystem();
    ~SimFileSystem() = default;

    // ---- 文件操作 API ----
    int  createFile(const std::string &path, FileType type = FT_REGULAR);
    bool deleteFile(const std::string &path);
    int  writeFile(const std::string &path, const std::string &data, int offset = 0);
    std::string readFile(const std::string &path, int offset = 0, int size = -1);
    bool createDirectory(const std::string &path);
    std::vector<std::string> listDirectory(const std::string &path = "/");
    void showFileInfo(const std::string &path);

    // ---- 空闲空间管理 ----
    void showFreeSpace();
    void showDiskLayout();

    // ---- 工具 ----
    bool exists(const std::string &path);
    int  getFileSize(const std::string &path);

private:
    // ---- 内部实现 ----
    int  allocInode();
    void freeInode(int inodeNum);
    int  allocBlock();
    void freeBlock(int blockNum);

    // 路径解析
    std::vector<std::string> splitPath(const std::string &path);
    int  resolvePath(const std::string &path, bool createIfMissing = false);

    // 目录操作
    std::vector<DirEntry> readDirEntries(int dirInode);
    bool writeDirEntries(int dirInode, const std::vector<DirEntry> &entries);

    // 时间戳
    std::string formatTime(time_t t);

    // 格式化显示
    void printSeparator(int width = 60);
};

#endif // FILESYSTEM_H
