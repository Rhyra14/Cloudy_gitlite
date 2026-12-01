#include "../include/Repository.h"
#include "../include/Ignore.h"
#include "../include/Utils.h"
#include "../include/Diff.h"

#include <cstdio>
#include <ctime>
#include <iostream>
#include <queue>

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

// 输出status
void Repository::PrintStatus() const {
    const std::string branch = refs.GetHEAD();
    const std::map<std::string, std::string> adds = index.GetAdds();
    const std::set<std::string> removes = index.GetRemoves();
    const Commit HEADcommit = store.ReadCommit(refs.GetHeadCommitID());

    std::cout << "=== Branches ===" << "\n";
    for(const auto& it : refs.ListBranches()) {
        if(it.first == branch) std::cout << "*";
        std::cout << it.first << "\n";
    }
    std::cout << "\n";

    std::cout << "=== Staged Files ===" << "\n";
    for(const auto& it : index.GetAdds()) std::cout << it.first << "\n";
    std::cout << "\n";

    std::cout << "=== Removed Files ===" << "\n";
    for(const auto& it : index.GetRemoves()) std::cout << it << "\n";
    std::cout << "\n";

    std::cout << "=== Modifications Not Staged For Commit ===" << "\n";
    std::set<std::string> modified;
    // 先看当前提交跟踪的files符合要求的部分
    for(const auto& it : HEADcommit.files) {
        const std::string& name = it.first;
        if(adds.count(name) > 0 || removes.count(name) > 0) continue ;
        if(!Utils::isFile(name)) {
            modified.insert(name + " (deleted)");
            continue ;
        }
        if(Utils::sha1(Utils::readContentsAsString(name)) != it.second) {
            modified.insert(name + " (modified)");
            continue ;
        }
    }
    // 再看index: adds中的
    for(const auto& it : adds) {
        const std::string& name = it.first;
        if(!Utils::isFile(name)) {
            modified.insert(name + " (deleted)");
            continue ;
        }
        if(Utils::sha1(Utils::readContentsAsString(name)) != it.second) {
            modified.insert(name + " (modified)");
            continue ;
        }
    }
    
    for(const auto& it : modified) std::cout << it << "\n";
    std::cout << "\n";

    std::cout << "=== Untracked Files ===" << "\n";
    for(const auto& name : Utils::plainFilenamesIn(".")) {
        if(adds.count(name) > 0) continue ;
        if(HEADcommit.files.count(name) > 0) {
            if(removes.count(name) > 0) std::cout << name << "\n";
            continue ;
        }
        if(!ignore.ifIgnored(name)) std::cout << name << "\n";
    }
    std::cout << "\n";
}

// 把commit里的files同步到工作区
void Repository::CheckoutCommit(const Commit& commit) {
    // 获取当前HEAD对应的commit, 来判断哪些文件是tracked
    const Commit HEADcommit = store.ReadCommit(refs.GetHeadCommitID());

    // 目标里有, 当前commit没有, 就是要被新建的部分
    // 反之, 应该被覆盖(包括ignore的部分)
    // 若工作区有同名文件, 不允许覆盖掉
    for(const auto& it : commit.files) {
        const std::string& name = it.first;
        if(HEADcommit.files.count(name) > 0) continue ;
        if(!Utils::isFile(name)) continue ;
        if(ignore.ifIgnored(name)) continue ;
        Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
    }

    // 当前commit有, 目标没有, 从工作区删掉
    for(const auto& it : HEADcommit.files) {
        if(commit.files.count(it.first) == 0)
            Utils::restrictedDelete(it.first);
    }

    // 把内容写入files
    for(const auto& it : commit.files) 
        Utils::writeContents(it.first, store.ReadBlob(it.second));

    // 清空暂存区(HEAD要换, 之前的add/remove无效)
    index.Clear();
}

// 获取到祖先的distance(bfs)
std::map<std::string, int> Repository::GetAncestors(const std::string& id) const {
    std::map<std::string, int> dist;
    if(id.empty()) return dist;

    std::queue<std::string> q;
    dist[id] = 0;
    q.push(id);
    while(!q.empty()) {
        const std::string cur = q.front();
        q.pop();
        
        const Commit commit = store.ReadCommit(cur);
        for(const std::string& parent : commit.parents) {
            if(dist.count(parent) > 0) continue;
            dist[parent] = dist[cur] + 1;
            q.push(parent);
        }
    }
    
    return dist;
}

// 找最近公共祖先(的commit id)
Commit Repository::SplitPoint(const std::string& a, const std::string& b) const {
    std::map<std::string, int> distA = GetAncestors(a);
    std::map<std::string, int> distB = GetAncestors(b);

    std::string SplitPointID;
    int MinDist = 0;
    long long SplitPointTime = -1;

    for(const auto& A : distA) {
        auto B = distB.find(A.first);
        if(B == distB.end()) continue ; // 并不是公共祖先

        const int TotalDist = A.second + B->second;
        const long long TimeStamp = store.ReadCommit(A.first).timestamp;

        if(SplitPointID.empty() || TotalDist < MinDist || (TotalDist == MinDist && TimeStamp > SplitPointTime)) {
            SplitPointID = A.first;
            MinDist = TotalDist;
            SplitPointTime = TimeStamp;
        }
    }

    return store.ReadCommit(SplitPointID);
}

// 判断a是不是b的祖先
bool Repository::IsAncestor(const std::string& a, const std::string& b) const {
    const std::map<std::string, int> dist = GetAncestors(b);
    return dist.count(a) > 0;
}

std::string Repository::BlobOf(const Commit& commit, const std::string& name) {
    auto it = commit.files.find(name);
    if(it == commit.files.end()) return "";
    return it->second;
}

std::string Repository::PrintConflicts(const std::string& currentContent, const std::string& givenContent) const {
    std::string out = "<<<<<<< HEAD\n";
    out += currentContent;
    if(!currentContent.empty() && currentContent.back() != '\n') out += '\n';
    out += "=======\n";
    out += givenContent;
    if(!givenContent.empty() && givenContent.back() != '\n') out += '\n';
    out += ">>>>>>>\n";
    return out;
}

void Repository::PrintDiff(const Commit& oldCommit, const Commit& newCommit) const {
    std::set<std::string> names;
    for(const auto& it : oldCommit.files) names.insert(it.first);
    for(const auto& it : newCommit.files) names.insert(it.first);

    for(const auto& name : names) {
        const auto a = oldCommit.files.find(name);
        const auto b = oldCommit.files.find(name);

        const bool hasOld = (a != oldCommit.files.end());
        const bool hasNew = (b != newCommit.files.end());

        std::string oldContent = "";
        std::string newContent = "";
        if(hasOld) oldContent = store.ReadBlob(a->second);
        if(hasNew) newContent = store.ReadBlob(b->second);

        std::cout << Diff::DiffFile(name, hasOld, oldContent, hasNew, newContent);
    }
}