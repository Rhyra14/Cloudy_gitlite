#include "../include/Commit.h"
#include "../include/GitliteException.h"
#include <cstddef>

// 建议类 Commit 的实现文件，可按需使用或删除。

namespace {
    const std::string header = "gitlite-commit";

    //写一些工具函数

    //(i):从raw_data里面一行一行读 即碰到\n间断
    std::string ReadLine(const std::string& raw_data, std::size_t& pos) {
        std::size_t end = raw_data.find('\n', pos);
        if(end == std::string::npos) {
            throw GitliteException("commit object: unterminated line");
        }
        std::string line = raw_data.substr(pos, end - pos);
        pos = end + 1;
        return line;
    }

    //(ii):从整行内容中提取出 数字 
    long long GetNumber(const std::string& raw_data, std::size_t& pos) {
        std::size_t start = pos;
        long long value = 0;
        while(pos < raw_data.size() && (raw_data[pos] >= '0' && raw_data[pos] <= '9')) {
            value = value * 10 + (raw_data[pos] - '0');
            pos ++;
        }
        if(pos == start) {
            throw GitliteException("commit object: No number");
        }
        return value;
    }

    //(iii):解析 按键 + 数字 的格式
    long long ParseKeyNumber(const std::string& line, const std::string& key) {
        if(line.size() <= key.size() || line.compare(0, key.size(), key) != 0 || line[key.size()] != ' ') {
            throw GitliteException("commit object: need" + key + " <number>");
        } // 输入格式有问题抛异常
        std::size_t pos = key.size() + 1;
        long long value = GetNumber(line, pos);
        if(pos != line.size()) {
            throw GitliteException("commit object: unexpected trailing characters after number: " + key);
        } // 防止数字后面还加了别的东西
        return value;
    }
}

bool Commit::IsCommit(const std::string& raw_data) {
    return raw_data.compare(0, header.size(), header) == 0;
}

// 序列化
std::string Commit::serialize() const {
    std::string out = "";
    out += header + '\n';
    out += "time " + std::to_string(timestamp) + '\n';
    out += "message " + std::to_string(message.size()) + '\n';
    out += message + '\n';
    out += "parents " + std::to_string(parents.size()) + '\n';
    for(std::size_t i=0; i<parents.size(); i++)
        out += parents[i] + '\n';
    out += "files " + std::to_string(files.size()) + '\n';
    for(auto it = files.begin(); it != files.end(); ++it) {
        out += std::to_string(it->first.size()) + ' ' + it->first + ' ' + it->second + '\n';
    }
    return out;
}

// 反序列化
// 即把原始的data变成一个commit对象
Commit Commit::parse(const std::string& raw_data) {
    std::size_t pos = 0;
    if(ReadLine(raw_data, pos) != header) {
        throw GitliteException("wrong header!");
    }
    Commit commit; // 用工具函数依次把数据获取出来
    commit.timestamp = ParseKeyNumber(ReadLine(raw_data, pos), "time");

    long long message_length = ParseKeyNumber(ReadLine(raw_data, pos), "message");
    // pos移到下一行对应的下标了
    if(static_cast<std::size_t>(message_length) + 1 > raw_data.size() - pos) {
        throw GitliteException("commit object: message length is out of range");
    }
    commit.message = raw_data.substr(pos, static_cast<std::size_t>(message_length));
    pos += static_cast<std::size_t>(message_length);
    pos ++; //吞一个换行

    long long parents_count = ParseKeyNumber(ReadLine(raw_data, pos), "parents");
    // pos移到下一行对应的下标了
    for(long long i=0; i<parents_count; i++) {
        std::string id = ReadLine(raw_data, pos);
        if(id.size() != 40) {
            throw GitliteException("commit object: wrong parents id");
        }
        commit.parents.push_back(id);
    }

    long long files_count = ParseKeyNumber(ReadLine(raw_data, pos), "files");
    for(long long i=0; i<files_count; i++) {
        long long name_length = GetNumber(raw_data, pos);
        if(static_cast<std::size_t>(name_length) + 1 > raw_data.size() - pos) {
            throw GitliteException("commit object: name of files is out of length");
        }
        pos ++; // 吞掉空格
        std::string files_name = raw_data.substr(pos, static_cast<std::size_t>(name_length));
        pos += static_cast<std::size_t>(name_length);
        pos ++; // 吞掉空格
        if(raw_data.size() - pos < 40) {
            throw GitliteException("commit object: wrong blob id of files");
        }
        std::string files_id = raw_data.substr(pos, 40);
        commit.files[files_name] = files_id;
        pos += 40;
        pos ++; // 吞掉换行
    }

    if(pos != raw_data.size()) {
        throw GitliteException("commit object: trailing bytes");
    }

    return commit;
}