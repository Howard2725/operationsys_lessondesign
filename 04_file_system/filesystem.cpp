#include "filesystem.h"
#include <sstream>
#include <iomanip>

using namespace std;

/* ============================================================
 * 构造函数: 初始化文件系统
 * ============================================================ */
SimFileSystem::SimFileSystem() {
    // ---- 初始化超级块 ----
    superBlock.totalBlocks    = TOTAL_BLOCKS;
    superBlock.totalInodes    = MAX_INODES;
    superBlock.freeBlocks     = TOTAL_BLOCKS;
    superBlock.freeInodes     = MAX_INODES;
    superBlock.inodeBitmapStart = 0; // 简化为逻辑区块 (不占数据块)
    superBlock.dataBitmapStart  = 0;
    superBlock.inodeRegionStart = 0;
    superBlock.dataRegionStart  = 0;

    // ---- 初始化位图 ----
    inodeBitmap.resize(MAX_INODES, false);
    blockBitmap.resize(TOTAL_BLOCKS, false);

    // ---- 初始化 inode 表 ----
    inodes.resize(MAX_INODES);

    // ---- 初始化数据块 ----
    dataBlocks.resize(TOTAL_BLOCKS);
    for (auto &block : dataBlocks) {
        block.resize(BLOCK_SIZE, 0);
    }

    // ---- 创建根目录 ----
    int rootInode = allocInode();
    if (rootInode != ROOT_INODE) {
        cerr << "错误: 根目录 inode 号不正确!" << endl;
    }
    inodes[rootInode].type = FT_DIRECTORY;
    inodes[rootInode].linkCount = 1;
    inodes[rootInode].createTime = time(nullptr);
    inodes[rootInode].modifyTime = time(nullptr);

    // 为新目录创建 "." 和 ".." 项
    vector<DirEntry> entries;
    entries.emplace_back(".", rootInode);
    entries.emplace_back("..", rootInode);
    writeDirEntries(rootInode, entries);

    cout << "文件系统已初始化。总块数: " << TOTAL_BLOCKS
         << ", 块大小: " << BLOCK_SIZE << "B, 最大文件数: " << MAX_INODES << endl;
}

/* ============================================================
 * inode 分配与回收
 * ============================================================ */
int SimFileSystem::allocInode() {
    for (int i = 0; i < MAX_INODES; i++) {
        if (!inodeBitmap[i]) {
            inodeBitmap[i] = true;
            superBlock.freeInodes--;
            inodes[i] = Inode(); // 重置
            inodes[i].inodeNum = i;
            inodes[i].createTime = time(nullptr);
            inodes[i].modifyTime = time(nullptr);
            return i;
        }
    }
    return -1; // 无空闲 inode
}

void SimFileSystem::freeInode(int inodeNum) {
    if (inodeNum < 0 || inodeNum >= MAX_INODES) return;
    if (!inodeBitmap[inodeNum]) return;

    // 释放该 inode 的所有数据块
    for (int i = 0; i < DIRECT_PTRS; i++) {
        if (inodes[inodeNum].blocks[i] != -1) {
            freeBlock(inodes[inodeNum].blocks[i]);
            inodes[inodeNum].blocks[i] = -1;
        }
    }

    inodeBitmap[inodeNum] = false;
    superBlock.freeInodes++;
}

/* ============================================================
 * 数据块分配与回收
 * ============================================================ */
int SimFileSystem::allocBlock() {
    for (int i = 0; i < TOTAL_BLOCKS; i++) {
        if (!blockBitmap[i]) {
            blockBitmap[i] = true;
            superBlock.freeBlocks--;
            fill(dataBlocks[i].begin(), dataBlocks[i].end(), 0);
            return i;
        }
    }
    return -1; // 无空闲块
}

void SimFileSystem::freeBlock(int blockNum) {
    if (blockNum < 0 || blockNum >= TOTAL_BLOCKS) return;
    if (!blockBitmap[blockNum]) return;
    blockBitmap[blockNum] = false;
    superBlock.freeBlocks++;
}

/* ============================================================
 * 路径工具
 * ============================================================ */
vector<string> SimFileSystem::splitPath(const string &path) {
    vector<string> parts;
    if (path.empty()) return parts;

    stringstream ss(path);
    string part;
    while (getline(ss, part, '/')) {
        if (!part.empty()) parts.push_back(part);
    }
    return parts;
}

int SimFileSystem::resolvePath(const string &path, bool /*createIfMissing*/) {
    if (path == "/") return ROOT_INODE;

    vector<string> parts = splitPath(path);
    if (parts.empty()) return ROOT_INODE;

    int currentInode = ROOT_INODE;
    string targetName = parts.back(); // 最终目标名称

    // 遍历所有中间目录 (除最后一个)
    for (size_t i = 0; i < parts.size() - 1; i++) {
        if (inodes[currentInode].type != FT_DIRECTORY) return -1;

        vector<DirEntry> entries = readDirEntries(currentInode);
        bool found = false;
        for (const auto &e : entries) {
            if (string(e.name) == parts[i]) {
                currentInode = e.inodeNum;
                found = true;
                break;
            }
        }
        if (!found) return -1; // 中间路径不存在
    }

    // 检查目标是否存在
    if (inodes[currentInode].type != FT_DIRECTORY) return -1;
    vector<DirEntry> entries = readDirEntries(currentInode);
    for (const auto &e : entries) {
        if (string(e.name) == targetName) {
            return e.inodeNum; // 目标存在
        }
    }

    return -1; // 目标不存在
}

/* ============================================================
 * 目录项读写
 * ============================================================ */
vector<DirEntry> SimFileSystem::readDirEntries(int dirInode) {
    vector<DirEntry> entries;
    if (dirInode < 0 || dirInode >= MAX_INODES) return entries;
    if (inodes[dirInode].type != FT_DIRECTORY) return entries;

    // 从数据块中读取目录项
    for (int i = 0; i < DIRECT_PTRS; i++) {
        int blockNum = inodes[dirInode].blocks[i];
        if (blockNum == -1) continue;

        const auto &block = dataBlocks[blockNum];
        int numEntries = block.size() / sizeof(DirEntry);
        const DirEntry *rawEntries = reinterpret_cast<const DirEntry *>(block.data());

        for (int j = 0; j < numEntries; j++) {
            if (rawEntries[j].inodeNum != -1) {
                entries.push_back(rawEntries[j]);
            }
        }
    }
    return entries;
}

bool SimFileSystem::writeDirEntries(int dirInode, const vector<DirEntry> &entries) {
    if (dirInode < 0 || dirInode >= MAX_INODES) return false;

    Inode &inode = inodes[dirInode];
    inode.type = FT_DIRECTORY;

    // 计算需要多少块
    int entrySize = sizeof(DirEntry);
    int entriesPerBlock = BLOCK_SIZE / entrySize;
    int totalBytes = entries.size() * entrySize;
    int blocksNeeded = (totalBytes + BLOCK_SIZE - 1) / BLOCK_SIZE;

    if (blocksNeeded > DIRECT_PTRS) {
        cerr << "错误: 目录过大!" << endl;
        return false;
    }

    // 释放多余旧块
    for (int i = blocksNeeded; i < DIRECT_PTRS; i++) {
        if (inode.blocks[i] != -1) {
            freeBlock(inode.blocks[i]);
            inode.blocks[i] = -1;
        }
    }

    // 必要时分配新块
    for (int i = 0; i < blocksNeeded; i++) {
        if (inode.blocks[i] == -1) {
            inode.blocks[i] = allocBlock();
            if (inode.blocks[i] == -1) return false;
        }
    }

    // 写入目录项
    const char *dataPtr = reinterpret_cast<const char *>(entries.data());
    int offset = 0;
    for (int i = 0; i < blocksNeeded; i++) {
        int copySize = min(entrySize * entriesPerBlock, totalBytes - offset);
        auto &block = dataBlocks[inode.blocks[i]];
        fill(block.begin(), block.end(), 0);
        memcpy(block.data(), dataPtr + offset, copySize);
        offset += copySize;
    }

    inode.size = totalBytes;
    inode.modifyTime = time(nullptr);
    return true;
}

/* ============================================================
 * 创建文件 / 目录
 * ============================================================ */
int SimFileSystem::createFile(const string &path, FileType type) {
    vector<string> parts = splitPath(path);
    if (parts.empty()) {
        cerr << "错误: 无效路径!" << endl;
        return -1;
    }

    string fileName = parts.back();
    if (fileName.length() >= MAX_FILENAME) {
        cerr << "错误: 文件名过长!" << endl;
        return -1;
    }

    // 获取父目录 inode
    int parentInode = ROOT_INODE;
    if (parts.size() > 1) {
        string parentPath = "/";
        for (size_t i = 0; i < parts.size() - 1; i++) {
            parentPath += parts[i];
            if (i < parts.size() - 2) parentPath += "/";
        }
        parentInode = resolvePath(parentPath);
        if (parentInode == -1) {
            cerr << "错误: 父目录不存在!" << endl;
            return -1;
        }
    }

    // 检查是否已存在
    vector<DirEntry> entries = readDirEntries(parentInode);
    for (const auto &e : entries) {
        if (string(e.name) == fileName) {
            cerr << "错误: 文件/目录 '" << fileName << "' 已存在!" << endl;
            return -1;
        }
    }

    // 分配 inode
    int newInode = allocInode();
    if (newInode == -1) {
        cerr << "错误: 无空闲 inode!" << endl;
        return -1;
    }

    inodes[newInode].type = type;

    // 添加到父目录
    entries.emplace_back(fileName, newInode);
    if (!writeDirEntries(parentInode, entries)) {
        freeInode(newInode);
        return -1;
    }

    // 如果是目录,初始化 . 和 ..
    if (type == FT_DIRECTORY) {
        vector<DirEntry> subEntries;
        subEntries.emplace_back(".", newInode);
        subEntries.emplace_back("..", parentInode);
        writeDirEntries(newInode, subEntries);
    }

    cout << "✓ 已创建" << (type == FT_DIRECTORY ? "目录" : "文件")
         << ": " << path << " (inode=" << newInode << ")" << endl;
    return newInode;
}

bool SimFileSystem::createDirectory(const string &path) {
    return createFile(path, FT_DIRECTORY) != -1;
}

/* ============================================================
 * 删除文件 / 目录
 * ============================================================ */
bool SimFileSystem::deleteFile(const string &path) {
    int inodeNum = resolvePath(path);
    if (inodeNum == -1) {
        cerr << "错误: 文件/目录 '" << path << "' 不存在!" << endl;
        return false;
    }
    if (inodeNum == ROOT_INODE) {
        cerr << "错误: 不能删除根目录!" << endl;
        return false;
    }

    // 如果是目录,必须为空
    if (inodes[inodeNum].type == FT_DIRECTORY) {
        vector<DirEntry> entries = readDirEntries(inodeNum);
        // 只有 . 和 ..
        if (entries.size() > 2) {
            cerr << "错误: 目录非空,无法删除!" << endl;
            return false;
        }
    }

    // 从父目录中移除
    vector<string> parts = splitPath(path);
    string fileName = parts.back();
    int parentInode = ROOT_INODE;
    if (parts.size() > 1) {
        string parentPath = "/";
        for (size_t i = 0; i < parts.size() - 1; i++) {
            parentPath += parts[i];
            if (i < parts.size() - 2) parentPath += "/";
        }
        parentInode = resolvePath(parentPath);
    }

    vector<DirEntry> entries = readDirEntries(parentInode);
    entries.erase(remove_if(entries.begin(), entries.end(),
                            [&fileName](const DirEntry &e) {
                                return string(e.name) == fileName;
                            }),
                  entries.end());
    writeDirEntries(parentInode, entries);

    // 释放 inode
    freeInode(inodeNum);
    cout << "✓ 已删除: " << path << " (inode=" << inodeNum << ")" << endl;
    return true;
}

/* ============================================================
 * 写文件
 * ============================================================ */
int SimFileSystem::writeFile(const string &path, const string &data, int offset) {
    int inodeNum = resolvePath(path);
    if (inodeNum == -1) {
        cerr << "错误: 文件 '" << path << "' 不存在!" << endl;
        return -1;
    }
    if (inodes[inodeNum].type != FT_REGULAR) {
        cerr << "错误: '" << path << "' 不是普通文件!" << endl;
        return -1;
    }

    int totalSize = offset + data.size();
    if (totalSize > MAX_FILE_SIZE) {
        cerr << "错误: 文件大小超出最大限制 (" << MAX_FILE_SIZE << " 字节)!" << endl;
        return -1;
    }

    int blocksNeeded = (totalSize + BLOCK_SIZE - 1) / BLOCK_SIZE;
    if (blocksNeeded > DIRECT_PTRS) {
        cerr << "错误: 所需数据块数超出直接指针数!" << endl;
        return -1;
    }

    // 确保有足够的块
    for (int i = 0; i < blocksNeeded; i++) {
        if (inodes[inodeNum].blocks[i] == -1) {
            inodes[inodeNum].blocks[i] = allocBlock();
            if (inodes[inodeNum].blocks[i] == -1) {
                cerr << "错误: 磁盘空间不足!" << endl;
                return -1;
            }
        }
    }

    // 写入数据 (从 offset 开始)
    const char *dataPtr = data.c_str();
    int remaining = data.size();
    int blockIdx = offset / BLOCK_SIZE;
    int blockOff = offset % BLOCK_SIZE;

    while (remaining > 0) {
        if (blockIdx >= DIRECT_PTRS || inodes[inodeNum].blocks[blockIdx] == -1) break;

        auto &block = dataBlocks[inodes[inodeNum].blocks[blockIdx]];
        int space = BLOCK_SIZE - blockOff;
        int toWrite = min(space, remaining);
        memcpy(block.data() + blockOff, dataPtr, toWrite);

        dataPtr += toWrite;
        remaining -= toWrite;
        blockIdx++;
        blockOff = 0;
    }

    inodes[inodeNum].size = max(inodes[inodeNum].size, totalSize);
    inodes[inodeNum].modifyTime = time(nullptr);

    cout << "✓ 已写入 " << data.size() << " 字节到文件: " << path
         << " (总大小: " << inodes[inodeNum].size << " 字节)" << endl;
    return data.size();
}

/* ============================================================
 * 读文件
 * ============================================================ */
string SimFileSystem::readFile(const string &path, int offset, int size) {
    int inodeNum = resolvePath(path);
    if (inodeNum == -1) {
        cerr << "错误: 文件 '" << path << "' 不存在!" << endl;
        return "";
    }
    if (inodes[inodeNum].type != FT_REGULAR) {
        cerr << "错误: '" << path << "' 不是普通文件!" << endl;
        return "";
    }

    int fileSize = inodes[inodeNum].size;
    if (offset >= fileSize) {
        cerr << "错误: 读取偏移超出文件大小!" << endl;
        return "";
    }

    if (size < 0 || offset + size > fileSize) {
        size = fileSize - offset;
    }

    string result;
    result.reserve(size);

    int blockIdx = offset / BLOCK_SIZE;
    int blockOff = offset % BLOCK_SIZE;
    int remaining = size;

    while (remaining > 0 && blockIdx < DIRECT_PTRS) {
        if (inodes[inodeNum].blocks[blockIdx] == -1) break;

        const auto &block = dataBlocks[inodes[inodeNum].blocks[blockIdx]];
        int toRead = min(BLOCK_SIZE - blockOff, remaining);
        result.append(block.data() + blockOff, toRead);

        remaining -= toRead;
        blockIdx++;
        blockOff = 0;
    }

    return result;
}

/* ============================================================
 * 列目录
 * ============================================================ */
vector<string> SimFileSystem::listDirectory(const string &path) {
    vector<string> fileList;
    int inodeNum = resolvePath(path);
    if (path == "/") inodeNum = ROOT_INODE;

    if (inodeNum == -1 || inodes[inodeNum].type != FT_DIRECTORY) {
        cerr << "错误: 目录 '" << path << "' 不存在!" << endl;
        return fileList;
    }

    vector<DirEntry> entries = readDirEntries(inodeNum);

    cout << "\n" << string(65, '=') << endl;
    cout << "目录: " << path << " (inode=" << inodeNum << ")" << endl;
    cout << string(65, '=') << endl;
    cout << left << setw(22) << "名称"
         << setw(8) << "类型"
         << setw(10) << "大小(B)"
         << setw(10) << "inode"
         << setw(20) << "修改时间" << endl;
    cout << string(65, '-') << endl;

    for (const auto &e : entries) {
        if (e.inodeNum < 0 || e.inodeNum >= MAX_INODES) continue;
        const Inode &inode = inodes[e.inodeNum];

        cout << left << setw(22) << string(e.name)
             << setw(8) << (inode.type == FT_DIRECTORY ? "[目录]" : "[文件]")
             << setw(10) << inode.size
             << setw(10) << e.inodeNum
             << setw(20) << formatTime(inode.modifyTime)
             << endl;
        fileList.push_back(string(e.name));
    }
    cout << string(65, '=') << endl;
    cout << "共 " << entries.size() << " 个项目" << endl;
    return fileList;
}

/* ============================================================
 * 文件详细信息
 * ============================================================ */
void SimFileSystem::showFileInfo(const string &path) {
    int inodeNum = resolvePath(path);
    if (path == "/") inodeNum = ROOT_INODE;
    if (inodeNum == -1) {
        cerr << "错误: '" << path << "' 不存在!" << endl;
        return;
    }

    const Inode &inode = inodes[inodeNum];
    cout << "\n" << string(50, '=') << endl;
    cout << "文件信息: " << path << endl;
    cout << string(50, '=') << endl;
    cout << "inode 号:     " << inode.inodeNum << endl;
    cout << "类型:         " << (inode.type == FT_DIRECTORY ? "目录" : "普通文件") << endl;
    cout << "大小:         " << inode.size << " 字节" << endl;
    cout << "链接数:       " << inode.linkCount << endl;
    cout << "创建时间:     " << formatTime(inode.createTime) << endl;
    cout << "修改时间:     " << formatTime(inode.modifyTime) << endl;
    cout << "数据块占用:   ";
    for (int i = 0; i < DIRECT_PTRS; i++) {
        if (inode.blocks[i] != -1) cout << inode.blocks[i] << " ";
    }
    cout << endl;
    cout << string(50, '=') << endl;
}

/* ============================================================
 * 空闲空间
 * ============================================================ */
void SimFileSystem::showFreeSpace() {
    cout << "\n" << string(60, '=') << endl;
    cout << "空闲空间统计" << endl;
    cout << string(60, '=') << endl;
    cout << "总数据块:     " << TOTAL_BLOCKS << endl;
    cout << "空闲数据块:   " << superBlock.freeBlocks << endl;
    cout << "已用数据块:   " << (TOTAL_BLOCKS - superBlock.freeBlocks) << endl;
    cout << "总 inode:     " << MAX_INODES << endl;
    cout << "空闲 inode:   " << superBlock.freeInodes << endl;
    cout << "已用 inode:   " << (MAX_INODES - superBlock.freeInodes) << endl;

    // 空闲块位图可视化 (前 32 块)
    cout << "\n数据块位图 (前 64 块, ■=已用 □=空闲):" << endl;
    for (int i = 0; i < min(64, TOTAL_BLOCKS); i++) {
        cout << (blockBitmap[i] ? "■" : "□");
        if ((i + 1) % 32 == 0) cout << endl;
    }
    cout << string(60, '=') << endl;
}

/* ============================================================
 * 磁盘布局
 * ============================================================ */
void SimFileSystem::showDiskLayout() {
    cout << "\n" << string(70, '=') << endl;
    cout << "磁盘布局概览" << endl;
    cout << string(70, '=') << endl;
    cout << "块大小: " << BLOCK_SIZE << " B  |  总块数: " << TOTAL_BLOCKS << endl;
    cout << "最大文件数: " << MAX_INODES
         << "  |  文件最大: " << MAX_FILE_SIZE << " B ("
         << DIRECT_PTRS << " 个直接指针)" << endl;
    cout << "\n逻辑布局:" << endl;
    cout << " ┌──────┬──────────┬──────────┬──────────┬───────────────┐" << endl;
    cout << " │超级块│inode位图 │数据块位图│ inode表  │   数据块区    │" << endl;
    cout << " │ (1)  │  (1)    │   (1)   │  (" << MAX_INODES << "个)"
         << "  │ (" << TOTAL_BLOCKS << " × " << BLOCK_SIZE << "B)" << endl;
    cout << " └──────┴──────────┴──────────┴──────────┴───────────────┘" << endl;
    cout << string(70, '=') << endl;
}

/* ============================================================
 * 辅助函数
 * ============================================================ */
bool SimFileSystem::exists(const string &path) {
    if (path == "/") return true;
    return resolvePath(path) != -1;
}

int SimFileSystem::getFileSize(const string &path) {
    int inodeNum = resolvePath(path);
    if (inodeNum == -1) return -1;
    return inodes[inodeNum].size;
}

string SimFileSystem::formatTime(time_t t) {
    if (t == 0) return "-";
    char buf[64];
    struct tm *tmInfo = localtime(&t);
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tmInfo);
    return string(buf);
}
