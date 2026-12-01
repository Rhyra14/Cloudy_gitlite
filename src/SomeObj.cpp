#include "../include/SomeObj.h"
#include "../include/Commit.h"
#include "../include/Index.h"
#include "../include/ObjectStore.h"
#include "../include/Refs.h"
#include "../include/Repository.h"
#include "../include/Utils.h"
#include "../include/Ignore.h"
#include "../include/Diff.h"

#include <ctime>
#include <cstdio>
#include <algorithm>

SomeObj::SomeObj() {}

// ---------------- Subtask 1：init / add / commit / rm ----------------

void SomeObj::init() {
    // 创建 .gitlite 目录、initial commit 与 master 分支
    // 若已存在报错
    if(Utils::isDirectory(Repository::getGitliteDir())) {
        Utils::exitWithMessage("A Gitlite version-control system already exists in the current directory.");
    }

    Repository repo;

    // 构造初始提交
    Commit initial;
    initial.timestamp = 0;
    initial.message = "initial commit";

    // 得到initial commit对应的id
    const std::string id = repo.store.WriteCommit(initial);

    // 构建master分支 让HEAD指向master
    repo.refs.SetBranchID("master", id);
    repo.refs.SetHEAD("master");

    // 创建空暂存区
    repo.index.Clear();
}

void SomeObj::add(const std::string& file) {
    //将文件的当前内容加入暂存区

    // 先判断file是否存在
    if(!Utils::isFile(file)) {
        Utils::exitWithMessage("File does not exist.");
    }

    Repository repo;

    // 若存在, 取出HEAD里的内容, 
    // 获得HEAD指向的分支指向的提交id & 提交
    const std::string headID = repo.refs.GetHeadCommitID();
    Commit HEADcommit = repo.store.ReadCommit(headID);

    if(!(HEADcommit.files.count(file) > 0) && !repo.index.HasAdd(file) && repo.ignore.ifIgnored(file)) {
        return ;
    }

    // 看id是否改变
    const std::string content = Utils::readContentsAsString(file);
    const std::string blobID = repo.store.WriteBlob(content);

    auto it = HEADcommit.files.find(file);
    // 若没做任何改动(id不变) 就去掉暂存区里有关file的add和remove
    if(it != HEADcommit.files.end() && it -> second == blobID) {
        repo.index.Unstage(file);
        return ;
    }
    repo.index.Add(file, blobID);
}

void SomeObj::commit(const std::string& message) {
    // 将暂存区保存为新提交，并推进当前分支
    // 看 message 是否为空 & index是否为空
    // 若否 构造新id 把当前分支指向新id 

    if(message.empty()) {
        Utils::exitWithMessage("Please enter a commit message.");
    }

    Repository repo;
    if(repo.index.IsEmpty()) {
        Utils::exitWithMessage("No changes added to the commit.");
    }

    // 依次构造父提交/timestamp/message
    const std::string headID = repo.refs.GetHeadCommitID();
    Commit HEADcommit = repo.store.ReadCommit(headID);

    Commit newCommit;
    newCommit.files = HEADcommit.files;

    // 加上add 去掉remove
    const auto& adds = repo.index.GetAdds();
    for(auto it = adds.begin(); it != adds.end(); ++it) {
        newCommit.files[it->first] = it->second;
    }
    
    const auto& removes = repo.index.GetRemoves();
    for(auto it = removes.begin(); it != removes.end(); ++it) {
        newCommit.files.erase(*it);
    }

    newCommit.parents.push_back(headID);
    newCommit.timestamp = static_cast<long long>(std::time(nullptr));
    newCommit.message = message;

    // 让当前HEAD对应的branch指向新提交id
    const std::string newID = repo.store.WriteCommit(newCommit);
    repo.refs.SetBranchID(repo.refs.GetHEAD(), newID);
    // 清空暂存区
    repo.index.Clear();
}

void SomeObj::rm(const std::string& file) {
    // 将文件取消暂存，或标记为待删除

    // 看HEAD是否跟踪file:
    // 若不跟踪 看是否有add 有的话二者unstage; 若无add 报错
    // 若跟踪 执行remove 

    Repository repo;

    const std::string headID = repo.refs.GetHeadCommitID();
    Commit HEADcommit = repo.store.ReadCommit(headID);

    bool tracked = HEADcommit.files.count(file) > 0;
    if(!tracked) {
        if(repo.index.HasAdd(file)) {
            repo.index.Unstage(file);
            return ;
        } else {
            Utils::exitWithMessage("No reason to remove the file.");
        }
    } else {
        repo.index.Remove(file);
        if(Utils::isFile(file)) {
            Utils::restrictedDelete(file);
        }
    }
}

// ---------------- Subtask 2：log / global-log / tag ----------------

void SomeObj::log() {
    // 从当前提交沿第一个父提交打印日志
    Repository repo;
    // 最终要: 提交id, (Merge 如果有), Date(Format后), message
    std::string id = repo.refs.GetHeadCommitID();
    while(!id.empty()) {
        const Commit commit = repo.store.ReadCommit(id);
        repo.PrintTag(id, commit);

        if(commit.parents.empty()) id = "";
        else id = commit.parents[0];
    }
}

void SomeObj::globalLog() {
    // 从所有本地分支、远程跟踪分支和标签出发，输出全部可达提交并按规范排序
    Repository repo;

    // 收集起点: 所有分支 + 标签
    std::vector<std::string> starts;
    for(const auto& it : repo.refs.ListBranches()) starts.push_back(it.second);
    for(const auto& it : repo.refs.ListTags()) starts.push_back(it.second);

    // 沿parents遍历并去重
    std::set<std::string> visit;
    while(!starts.empty()) {
        const std::string id = starts.back();
        starts.pop_back();

        if(id.empty() || visit.count(id) > 0) continue;
        visit.insert(id);

        const Commit commit = repo.store.ReadCommit(id);
        for(const std::string& it : commit.parents) starts.push_back(it);
    }

    // 排序: 时间 & 字典序
    std::vector<std::pair<std::string, Commit>> list;
    for(const std::string& id : visit) list.push_back(std::make_pair(id, repo.store.ReadCommit(id)));

    std::sort(list.begin(), list.end(), 
    [](const std::pair<std::string, Commit>& a, const std::pair<std::string, Commit>& b) {
        if(a.second.timestamp != b.second.timestamp) return a.second.timestamp > b.second.timestamp;
        return a.first < b.first;
    });

    for(const auto& it : list) repo.PrintTag(it.first, it.second);
}

void SomeObj::listTags() {
    // 按字典序打印所有标签及其目标提交 id
    Repository repo;
    for(const auto& it : repo.refs.ListTags()) {
        std::cout << it.first << " " << it.second << '\n';
    }
}

void SomeObj::tag(const std::string& name) {
    // 为当前提交创建轻量标签
    Repository repo;
    if(!repo.refs.GetTag(name).empty()) {
        Utils::exitWithMessage("A tag with that name already exists.");
    }
    repo.refs.SetTag(name, repo.refs.GetHeadCommitID());
}

void SomeObj::tag(const std::string& name, const std::string& revision) {
    // 为指定提交或标签所指提交创建轻量标签
    Repository repo;

    if(!repo.refs.GetTag(name).empty()) {
        Utils::exitWithMessage("A tag with that name already exists.");
    }

    const std::string& id = repo.ParseRevision(revision);
    if(id.empty()) {
        Utils::exitWithMessage("No commit with that id exists.");
    }
    repo.refs.SetTag(name, id);
}

// ---------------- Subtask 3：status / branch / rm-branch ----------------

void SomeObj::status() {
    // 显示分支、暂存区、未暂存修改与未跟踪文件
    Repository repo;
    repo.PrintStatus();
}

void SomeObj::branch(const std::string& Branch) {
    // 新建指向当前提交的分支，不切换
    Repository repo;

    if(!repo.refs.GetBranchID(Branch).empty()) {
        Utils::exitWithMessage("A branch with that name already exists.");
    }
    repo.refs.SetBranchID(Branch, repo.refs.GetHeadCommitID());
}

void SomeObj::rmBranch(const std::string& Branch) {
    // 删除分支指针，不删除其提交
    Repository repo;

    if(repo.refs.GetBranchID(Branch).empty()) {
        Utils::exitWithMessage("A branch with that name does not exist.");
    }

    if(Branch == repo.refs.GetHEAD()) {
        Utils::exitWithMessage("Cannot remove the current branch.");
    }

    repo.refs.DeleteBranch(Branch);
}

// ---------------- Subtask 4：checkout / reset ----------------

void SomeObj::checkoutBranch(const std::string& Branch) {
    // 切换到指定分支
    Repository repo;

    if(repo.refs.GetBranchID(Branch).empty()) {
        Utils::exitWithMessage("No such branch exists.");
    }

    if(Branch == repo.refs.GetHEAD()) {
        Utils::exitWithMessage("No need to checkout the current branch.");
    }

    repo.CheckoutCommit(repo.store.ReadCommit(repo.refs.GetBranchID(Branch)));
    repo.refs.SetHEAD(Branch);
}

void SomeObj::checkoutFile(const std::string& file) {
    // 用当前提交中的版本覆盖工作目录中的文件
    // 即把file恢复到上一次提交的版本
    Repository repo;
    const Commit HEADcommit = repo.store.ReadCommit(repo.refs.GetHeadCommitID());

    auto it = HEADcommit.files.find(file);
    if(it == HEADcommit.files.end()) {
        Utils::exitWithMessage("File does not exist in that commit.");
    }

    Utils::writeContents(file, repo.store.ReadBlob(it->second));
    repo.index.Unstage(file);
}

void SomeObj::checkoutFileInCommit(const std::string& revision, const std::string& file) {
    // 用指定 revision(对应的commit) 的版本覆盖该file，支持标签与 id 缩写
    Repository repo;
    
    const std::string id = repo.ParseRevision(revision);
    if(id.empty()) {
        Utils::exitWithMessage("No commit with that id exists.");
    }

    const Commit commit = repo.store.ReadCommit(id);
    auto it = commit.files.find(file);
    if(it == commit.files.end()) {
        Utils::exitWithMessage("File does not exist in that commit.");
    }

    Utils::writeContents(file, repo.store.ReadBlob(it->second));
    repo.index.Unstage(file);
}

void SomeObj::reset(const std::string& revision) {
    // 解析 revision，检出指定提交并移动当前分支头
    Repository repo;

    const std::string id = repo.ParseRevision(revision);
    if(id.empty()) {
        Utils::exitWithMessage("No commit with that id exists.");
    }

    repo.CheckoutCommit(repo.store.ReadCommit(id));
    repo.refs.SetBranchID(repo.refs.GetHEAD(), id);
}

// ---------------- Subtask 5：merge ----------------

void SomeObj::merge(const std::string& branch) {
    // 将指定分支合并到当前分支
    Repository repo;

    // index非空
    if(!repo.index.IsEmpty()) {
        Utils::exitWithMessage("You have uncommitted changes.");
    }
    // branch不存在
    if(repo.refs.GetBranchID(branch).empty()) {
        Utils::exitWithMessage("A branch with that name does not exist.");
    }

    // 自合并
    if(repo.refs.GetHEAD() == branch) {
        Utils::exitWithMessage("Cannot merge a branch with itself.");
    }

    // 下先解决特殊情况
    const std::string currentID = repo.refs.GetHeadCommitID();
    const std::string givenID = repo.refs.GetBranchID(branch);

    // given is ancestor of current
    if(repo.IsAncestor(givenID, currentID)) {
        Utils::exitWithMessage("Given branch is an ancestor of the current branch.");
    }
    // current is ancestor of given
    // 不动HEAD, 但把current对应的commit变成given对应的
    if(repo.IsAncestor(currentID, givenID)) {
        repo.CheckoutCommit(repo.store.ReadCommit(givenID));
        repo.refs.SetBranchID(repo.refs.GetHEAD(), givenID);
        std::cout << "Current branch fast-forwarded." << "\n";
        return ;
    }

    // 普通files的合并
    const Commit current = repo.store.ReadCommit(currentID);
    const Commit given = repo.store.ReadCommit(givenID);
    const Commit split = repo.SplitPoint(currentID, givenID);

    std::set<std::string> names; // 所有files去重之后的结果
    for(const auto& it : current.files) names.insert(it.first);
    for(const auto& it : given.files) names.insert(it.first);
    for(const auto& it : split.files) names.insert(it.first);

    std::map<std::string, std::string> merged; // 合并之后的结果 files -> 内容对应的id
    bool conflicts = false;

    for(const std::string& name : names) {
        const std::string currentBlob = repo.BlobOf(current, name);
        const std::string givenBlob = repo.BlobOf(given, name);
        const std::string splitBlob = repo.BlobOf(split, name);

        // 两边结果相同直接采用
        if(currentBlob == givenBlob) {
            if(currentBlob.empty()) continue ;
            merged[name] = currentBlob;
            continue ;
        }

        // split = current, 只有given改过, 采取given
        if(currentBlob == splitBlob) {
            if(givenBlob.empty()) continue ;
            merged[name] = givenBlob;
            continue ;
        }

        // split = given, 只有current改过, 采取current
        if(givenBlob == splitBlob) {
            if(currentBlob.empty()) continue ;
            merged[name] = currentBlob;
            continue ;
        }

        // 二者相对于split都有改动, 且发生冲突
        std::string currentContent;
        std::string givenContent;

        if(!currentBlob.empty()) currentContent = repo.store.ReadBlob(currentBlob);
        if(!givenBlob.empty()) givenContent = repo.store.ReadBlob(givenBlob);

        merged[name] = repo.store.WriteBlob(repo.PrintConflicts(currentContent, givenContent));
        conflicts = true;
    }

    // 检查工作区已有同名文件以防被覆盖(index非空情况已经排除)
    for(const auto& it : merged) {
        if(current.files.count(it.first) > 0) continue ;
        if(!Utils::isFile(it.first)) continue ;
        if(repo.ignore.ifIgnored(it.first)) continue ;
        Utils::exitWithMessage("There is an untracked file in the way; delete it, or add and commit it first.");
    }

    // 若current有 merged没有, 从工作区删掉该文件
    for(const auto& it : current.files) {
        if(merged.count(it.first) == 0) {
            Utils::restrictedDelete(it.first);
        }
    }

    // 写入merge操作产生改变的文件
    for(const auto& it : merged) {
        auto cur = current.files.find(it.first);
        if(cur != current.files.end() && (cur->second == it.second)) continue ;
        Utils::writeContents(it.first, repo.store.ReadBlob(it.second));
    }

    Commit mergeCommit;
    mergeCommit.files = merged;
    mergeCommit.parents.push_back(currentID);
    mergeCommit.parents.push_back(givenID);
    mergeCommit.timestamp = static_cast<long long>(std::time(nullptr));
    mergeCommit.message = "Merged " + branch + " into " + repo.refs.GetHEAD() + ".";

    const std::string mergeID = repo.store.WriteCommit(mergeCommit);
    repo.refs.SetBranchID(repo.refs.GetHEAD(), mergeID);
    
    if(conflicts) {
        std::cout << "Encountered a merge conflict.\n";
    }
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
    // 比较当前提交与工作目录并输出差异，无差异时不输出
    Repository repo;
    const Commit oldCommit = repo.store.ReadCommit(repo.refs.GetHeadCommitID());
    
    for(const auto& it : oldCommit.files) {
        const std::string oldContent = repo.store.ReadBlob(it.second);

        if(Utils::isFile(it.first)) {
            std::cout << Diff::DiffFile(it.first, 1, oldContent, 1, Utils::readContentsAsString(it.first));
        } else {
            std::cout << Diff::DiffFile(it.first, 1, oldContent, 0, "");
        }
    }
}

void SomeObj::diffWithCommit(const std::string& revision) {
    // 解析 revision，比较指定提交与工作目录，无差异时不输出
    Repository repo;
    const std::string id = repo.ParseRevision(revision);
    if(id.empty()) {
        Utils::exitWithMessage("No commit with that id exists.");
    }

    const Commit oldCommit = repo.store.ReadCommit(id);
    for(const auto& it : oldCommit.files) {
        const std::string oldContent = repo.store.ReadBlob(it.second);

        if(Utils::isFile(it.first)) {
            std::cout << Diff::DiffFile(it.first, 1, oldContent, 1, Utils::readContentsAsString(it.first));
        } else {
            std::cout << Diff::DiffFile(it.first, 1, oldContent, 0, "");
        }
    }
}

void SomeObj::diffBetween(const std::string& revision1, const std::string& revision2) {
    // 解析两个 revision 并比较对应提交，无差异时不输出
    Repository repo;

    const std::string id1 = repo.ParseRevision(revision1);
    if(id1.empty()) {
        Utils::exitWithMessage("No commit with that id exists.");
    }

    const std::string id2 = repo.ParseRevision(revision2);
    if(id2.empty()) {
        Utils::exitWithMessage("No commit with that id exists.");
    }

    repo.PrintDiff(repo.store.ReadCommit(id1), repo.store.ReadCommit(id2));
}

void SomeObj::show() {
    // 显示当前提交及其相对第一父提交的差异
    Repository repo;
    
    const std::string id = repo.refs.GetHeadCommitID();
    const Commit commit = repo.store.ReadCommit(id);

    repo.PrintTag(id, commit);

    if(!commit.parents.empty()) {
        repo.PrintDiff(repo.store.ReadCommit(commit.parents[0]), commit);
    }
}

void SomeObj::show(const std::string& revision) {
    // 显示指定提交或标签及其相对第一父提交的差异
    Repository repo;

    const std::string id = repo.ParseRevision(revision);
    if(id.empty()) {
        Utils::exitWithMessage("No commit with that id exists.");
    }

    const Commit commit = repo.store.ReadCommit(id);
    repo.PrintTag(id, commit);

    if(!commit.parents.empty()) {
        repo.PrintDiff(repo.store.ReadCommit(commit.parents[0]), commit);
    }
}