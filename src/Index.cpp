#include "../include/Index.h"
#include "../include/GitliteException.h"
#include "../include/Utils.h"

namespace {
    // 工具函数(i):获取名字字节数对应的数字
    std::size_t GetNameSize(const std::string& s, std::size_t& pos) {
        std::size_t start = pos;
        std::size_t value = 0;
        while(pos < s.size() && (s[pos] >= '0' && s[pos] <= '9')) {
            value = value*10 + static_cast<std::size_t>(s[pos] - '0');
            pos ++;
        }
        if(pos == start) {
            throw GitliteException("Index: expect a number");
        }
        return value;
    }

    // 工具函数(ii):看开头的type
    std::string ReadType(const std::string& s, std::size_t& pos) {
        std::string type = "";
        while(pos < s.size() && s[pos] != ' ') {
            type += s[pos];
            pos ++;
        }
        return type;
    }
}

Index::Index(std::string Dir) : dir(Dir) {
    Load();
}

// 路径为dir + "/index"
std::string Index::IndexPath() const {
    return Utils::join(dir, "index");
}

// 查询函数
bool Index::IsEmpty() const {
    return (adds.empty() && removes.empty());
}

bool Index::HasAdd(const std::string& file) const {
    return adds.count(file) > 0;
}

bool Index::HasRemove(const std::string& file) const {
    return removes.count(file) > 0;
}

std::string Index::GetAddID(const std::string& file) const {
    auto it = adds.find(file);
    if(it == adds.end()) {
        return "";
    }
    return it->second;
}

const std::map<std::string, std::string>& Index::GetAdds() const {
    return adds;
}

const std::set<std::string>& Index::GetRemoves() const {
    return removes;
}

// Add & Remove 条目的构造
void Index::Add(const std::string& file, const std::string& id) {
    removes.erase(file);
    adds[file] = id;
    Save();
}

void Index::Remove(const std::string& file) {
    adds.erase(file);
    removes.insert(file);
    Save();
}

// Unstage & Clear
void Index::Unstage(const std::string& file) {
    adds.erase(file);
    removes.erase(file);
    Save();
}

void Index::Clear() {
    adds.clear();
    removes.clear();
    Save();
}

// 最基本的Load和Save
void Index::Load() {
    const std::string path = IndexPath();
    if(!Utils::isFile(path)) {
        return ;
    }
    const std::string content = Utils::readContentsAsString(path);
    std::size_t pos = 0;
    while(pos < content.size()) {
        if(content[pos] == '\n') {
            pos ++;
            continue;
        }

        const std::string type = ReadType(content, pos);
        if(pos < content.size()) pos ++; // skip 空格
        const std::size_t nameSize = GetNameSize(content, pos);
        pos ++; // skip 空格

        if(content.size() - pos < nameSize) {
            throw GitliteException("Index: name length out of range");
        }

        const std::string name = content.substr(pos, nameSize);
        pos += nameSize;

        if(type == "add") {
            pos ++;
            if(content.size() - pos < 40) {
                throw GitliteException("Index: truncated id");
            }
            adds[name] = content.substr(pos, 40);
            pos += 40;
        } else if(type == "remove") { // "remove"
            removes.insert(name);
        } else {
            throw GitliteException("Index: Unknown entry type: " + type);
        }
        pos ++; // skip '\n'
    }
}

void Index::Save() const {
    std::string out;
    for(auto it = adds.begin(); it != adds.end(); ++it) {
        out += "add " + std::to_string(it->first.size()) + " " + it->first + " " + it->second + '\n';
    }
    for(auto it = removes.begin(); it != removes.end(); ++it) {
        out += "remove " + std::to_string(it->size()) + " " + *it + '\n';
    }
    Utils::writeContents(IndexPath(), out);
}