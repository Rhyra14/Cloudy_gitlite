#include "../include/Repository.h"

#include <cstdio>
#include <ctime>
#include <iostream>

// main.cpp 的 checkCWD 依赖此方法，请保留。
std::string Repository::getGitliteDir() {
    return ".gitlite";
}

Repository::Repository() {}

// 让时间符合格式
std::string Repository::FormatTime(long long timestamp) const {
    std::time_t t = static_cast<std::time_t>(timestamp);
    std::tm local = *std::localtime(&t);
    char buf[50];
    std::strftime(buf, sizeof(buf), "%a %b %d %H:%M:%S %Y %z", &local);
    return static_cast<std::string>(buf);
}

// 解析revision: revison -> commit id
std::string Repository::ParseRevision(const std::string& revision) const {
    if(revision.empty()) return "";

    // 优先看是不是tag
    const std::string tagID = refs.GetTag(revision);
    if(!tagID.empty()) return tagID;

    // 再看是不是commit id
    if(revision.size() == 40) {
        for(const std::string& id : store.AllCommitID()) {
            if(id == revision) return revision;
        }
    }

    // 若都不是 就要按照commit id前缀匹配
    for(const std::string& id : store.AllCommitID()) {
        if(id.compare(0, revision.size(), revision) == 0) {
            return id;
        }
    }

    return "";
}

// 输出tag
void Repository::PrintTag(const std::string& id, const Commit& commit) const {
    std::cout << "===\n";
    std::cout << "commit " << id << '\n';

    if(commit.parents.size() > 1) {
        std::cout << "Merge: " << commit.parents[0].substr(0, 7) << " " << commit.parents[1].substr(0, 7) << '\n';
    }

    std::cout << "Date: " << FormatTime(commit.timestamp) << '\n';
    std::cout << commit.message << "\n\n";
}