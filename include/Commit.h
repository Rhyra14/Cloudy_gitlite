#ifndef COMMIT_H
#define COMMIT_H

// 建议类：抽象一次提交（消息、时间戳、父提交、文件快照），可自由设计或删除。
// tag 是指向提交的仓库引用，不属于 Commit 对象自身。

#include <map>
#include <string>
#include <vector>

class Commit {
    public:
        std::map<std::string, std::string> files; // 文件名 & (blob id)
        std::vector<std::string> parents; // id of 父提交
        long long timestamp = 0; // 时间戳
        std::string message; // 消息

        std::string serialize() const; // 序列化
        static Commit parse(const std::string& raw_data); // 反序列化

        static bool IsCommit(const std::string& raw_data) ;
};

#endif // COMMIT_H
