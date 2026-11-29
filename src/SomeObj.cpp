#include "../include/SomeObj.h"
#include "../include/Commit.h"
#include "../include/Index.h"
#include "../include/ObjectStore.h"
#include "../include/Refs.h"
#include "../include/Repository.h"
#include "../include/Utils.h"
#include "../include/Ignore.h"

#include <ctime>

SomeObj::SomeObj() {}

// ---------------- Subtask 1：init / add / commit / rm ----------------

void SomeObj::init() {
    // 创建 .gitlite 目录、initial commit 与 master 分支
    // 若已存在报错
    if(Utils::isDirectory(Repository::getGitliteDir())) {
        Utils::exitWithMessage("A Gitlite version-control system already exists in the current directory.");
    }

    // 构造初始提交
    Commit initial;
    initial.timestamp = 0;
    initial.message = "initial commit";

    // 得到initial commit对应的id
    ObjectStore store;
    const std::string id = store.WriteCommit(initial);

    // 构建master分支 让HEAD指向master
    Refs refs;
    refs.SetBranchID("master", id);
    refs.SetHEAD("master");

    // 创建空暂存区
    Index index;
    index.Clear();
}

void SomeObj::add(const std::string& file) {
    //将文件的当前内容加入暂存区

    // 先判断file是否存在
    if(!Utils::isFile(file)) {
        Utils::exitWithMessage("File does not exist.");
    }

    Index index;
    // 若存在, 取出HEAD里的内容, 
    Refs refs;
    // 获得HEAD指向的分支指向的提交id & 提交
    const std::string headID = refs.GetHeadCommitID();
    ObjectStore store;
    Commit HEADcommit = store.ReadCommit(headID);

    Ignore ignore;
    if(!(HEADcommit.files.count(file) > 0) && !index.HasAdd(file) && ignore.ifIgnored(file)) {
        return ;
    }

    // 看id是否改变
    const std::string content = Utils::readContentsAsString(file);
    const std::string blobID = store.WriteBlob(content);

    auto it = HEADcommit.files.find(file);
    // 若没做任何改动(id不变) 就去掉暂存区里有关file的add和remove
    if(it != HEADcommit.files.end() && it -> second == blobID) {
        index.Unstage(file);
        return ;
    }
    index.Add(file, blobID);
}

void SomeObj::commit(const std::string& message) {
    // 将暂存区保存为新提交，并推进当前分支
    // 看 message 是否为空 & index是否为空
    // 若否 构造新id 把当前分支指向新id 

    if(message.empty()) {
        Utils::exitWithMessage("Please enter a commit message.");
    }

    Index index;
    if(index.IsEmpty()) {
        Utils::exitWithMessage("No changes added to the commit.");
    }

    // 依次构造父提交/timestamp/message
    Refs refs;
    const std::string headID = refs.GetHeadCommitID();
    ObjectStore store;
    Commit HEADcommit = store.ReadCommit(headID);

    Commit newCommit;
    newCommit.files = HEADcommit.files;

    // 加上add 去掉remove
    const auto& adds = index.GetAdds();
    for(auto it = adds.begin(); it != adds.end(); ++it) {
        newCommit.files[it->first] = it->second;
    }
    
    const auto& removes = index.GetRemoves();
    for(auto it = removes.begin(); it != removes.end(); ++it) {
        newCommit.files.erase(*it);
    }

    newCommit.parents.push_back(headID);
    newCommit.timestamp = static_cast<long long>(std::time(nullptr));
    newCommit.message = message;

    // 让当前HEAD对应的branch指向新提交id
    const std::string newID = store.WriteCommit(newCommit);
    refs.SetBranchID(refs.GetHEAD(), newID);
    // 清空暂存区
    index.Clear();
}

void SomeObj::rm(const std::string& file) {
    // 将文件取消暂存，或标记为待删除

    // 看HEAD是否跟踪file:
    // 若不跟踪 看是否有add 有的话二者unstage; 若无add 报错
    // 若跟踪 执行remove 

    Refs refs;
    const std::string headID = refs.GetHeadCommitID();
    ObjectStore store;
    Commit HEADcommit = store.ReadCommit(headID);
    Index index;

    bool tracked = HEADcommit.files.count(file) > 0;
    if(!tracked) {
        if(index.HasAdd(file)) {
            index.Unstage(file);
            return ;
        } else {
            Utils::exitWithMessage("No reason to remove the file.");
        }
    } else {
        index.Remove(file);
        if(Utils::isFile(file)) {
            Utils::restrictedDelete(file);
        }
    }
}

// ---------------- Subtask 2：log / global-log / tag ----------------

void SomeObj::log() {
    // TODO: 从当前提交沿第一个父提交打印日志
}

void SomeObj::globalLog() {
    // TODO: 从所有本地分支、远程跟踪分支和标签出发，输出全部可达提交并按规范排序
}

void SomeObj::listTags() {
    // TODO: 按字典序打印所有标签及其目标提交 id
}

void SomeObj::tag(const std::string&) {
    // TODO: 为当前提交创建轻量标签
}

void SomeObj::tag(const std::string&, const std::string&) {
    // TODO: 为指定提交或标签所指提交创建轻量标签
}

// ---------------- Subtask 3：status / branch / rm-branch ----------------

void SomeObj::status() {
    // TODO: 显示分支、暂存区、未暂存修改与未跟踪文件
}

void SomeObj::branch(const std::string&) {
    // TODO: 新建指向当前提交的分支，不切换
}

void SomeObj::rmBranch(const std::string&) {
    // TODO: 删除分支指针，不删除其提交
}

// ---------------- Subtask 4：checkout / reset ----------------

void SomeObj::checkoutBranch(const std::string&) {
    // TODO: 切换到指定分支
}

void SomeObj::checkoutFile(const std::string&) {
    // TODO: 用当前提交中的版本覆盖工作目录中的文件
}

void SomeObj::checkoutFileInCommit(const std::string&, const std::string&) {
    // TODO: 用指定 revision 的版本覆盖工作文件，支持标签与 id 缩写
}

void SomeObj::reset(const std::string&) {
    // TODO: 解析 revision，检出指定提交并移动当前分支头
}

// ---------------- Subtask 5：merge ----------------

void SomeObj::merge(const std::string&) {
    // TODO: 将指定分支合并到当前分支
}

// ---------------- Bonus-1：add-remote / rm-remote / push / fetch / pull ----------------

void SomeObj::addRemote(const std::string&, const std::string&) {
    // TODO: 保存远程仓库地址
}

void SomeObj::rmRemote(const std::string&) {
    // TODO: 删除远程仓库信息
}

void SomeObj::push(const std::string&, const std::string&) {
    // TODO: 将当前分支的提交推送到远程分支
}

void SomeObj::fetch(const std::string&, const std::string&) {
    // TODO: 将远程分支的提交与 blob 复制到本地
}

void SomeObj::pull(const std::string&, const std::string&) {
    // TODO: fetch 后将取回的分支合并到当前分支
}

// ---------------- Bonus-2：diff / show ----------------

void SomeObj::diff() {
    // TODO: 比较当前提交与工作目录并输出差异，无差异时不输出
}

void SomeObj::diffWithCommit(const std::string&) {
    // TODO: 解析 revision，比较指定提交与工作目录，无差异时不输出
}

void SomeObj::diffBetween(const std::string&, const std::string&) {
    // TODO: 解析两个 revision 并比较对应提交，无差异时不输出
}

void SomeObj::show() {
    // TODO: 显示当前提交及其相对第一父提交的差异
}

void SomeObj::show(const std::string&) {
    // TODO: 显示指定提交或标签及其相对第一父提交的差异
}
