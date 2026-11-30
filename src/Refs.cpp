#include "../include/Refs.h"
#include "../include/Utils.h"

#include <cstdio>

namespace {
    // 工具函数:去掉末尾的空白
    std::string TrimEnd(const std::string& s) {
        std::string r = s;
        while(!r.empty() && (r.back() == ' ' || r.back() == '\n' || r.back() == '\t' || r.back() == '\r'))
            r.pop_back();
        return r;
    }
}

// 初始化
Refs::Refs(std::string Dir) : dir(Dir) {}

// 路径格式为 dir + "/HEAD"
std::string Refs::HeadPath() const {
    return Utils::join(dir, "HEAD");
}

// dir + "/refs/tags" + tag
std::string Refs::TagPath(const std::string& tag) const {
    return Utils::join(dir, "refs/tags", tag);
}

// 当前分支的路径
std::string Refs::BranchPath(const std::string& branch) const {
    return Utils::join(dir, "refs/heads", branch);
}

// 读HEAD路径里的内容
std::string Refs::GetHEAD() const {
    if(!Utils::isFile(HeadPath())) {
        return "";
    }
    return TrimEnd(Utils::readContentsAsString(HeadPath()));
}

// 读tag里的内容(commit id)
std::string Refs::GetTag(const std::string& tag) const {
    if(!Utils::isFile(TagPath(tag))) {
        return "";
    }
    return TrimEnd(Utils::readContentsAsString(TagPath(tag)));
}

// 在HEAD路径里写内容"branch + '\n'"
void Refs::SetHEAD(const std::string& branch) {
    Utils::writeContents(HeadPath(), branch + '\n');
}

// 把tag指向id
void Refs::SetTag(const std::string& tag, const std::string& id) {
    Utils::writeContents(TagPath(tag), id + '\n');
}

// 读该branch指向的提交id(其内容)
std::string Refs::GetBranchID(const std::string& branch) const {
    const std::string path = BranchPath(branch);
    if(!Utils::isFile(path)) {
        return "";
    }
    return TrimEnd(Utils::readContentsAsString(path));
}

// 把branch的路径指向id
void Refs::SetBranchID(const std::string& branch, const std::string& id) {
    Utils::writeContents(BranchPath(branch), id + '\n');    
}

std::string Refs::GetHeadCommitID() const {
    return GetBranchID(GetHEAD());
}

// 列举出所有tag
std::map<std::string, std::string> Refs::ListTags() const {
    std::map<std::string, std::string> list;
    const std::string tagsDir = Utils::join(dir, "refs/tags");
    for(const std::string& name : Utils::plainFilenamesIn(tagsDir)) {
        const std::string path = Utils::join(tagsDir, name);
        if(Utils::isFile(path)) {
            list[name] = TrimEnd(Utils::readContentsAsString(path));
        }
    }
    return list;
}

// 列举所有branch
std::map<std::string, std::string> Refs::ListBranches() const {
    std::map<std::string, std::string> list;
    const std::string headsDIr = Utils::join(dir, "refs/heads");
    for(const std::string& name : Utils::plainFilenamesIn(headsDIr)) {
        const std::string path = Utils::join(headsDIr, name);
        if(Utils::isFile(path)) {
            list[name] = TrimEnd(Utils::readContentsAsString(path));
        }
    }
    return list;
}

// 删除branch的引用, 不删它指向的commit
void Refs::DeleteBranch(const std::string& branch) {
    std::remove(BranchPath(branch).c_str());
}