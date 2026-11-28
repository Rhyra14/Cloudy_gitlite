#include "../include/Refs.h"
#include "../include/Utils.h"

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

// 在HEAD路径里写内容"branch + '\n'"
void Refs::SetHEAD(const std::string& branch) {
    Utils::writeContents(HeadPath(), branch + '\n');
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