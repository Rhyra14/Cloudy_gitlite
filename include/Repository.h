#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <string>
#include "Commit.h"
#include "Index.h"
#include "ObjectStore.h"
#include "Refs.h"
#include "Ignore.h"

// 建议类：抽象仓库的持久化状态，包括 HEAD、分支、标签、暂存区与对象库；
// 可自由扩充或重新设计。
// 注意：main.cpp 的 checkCWD 依赖 getGitliteDir()，请保留该方法。
class Repository {
public:
    // 元数据目录名，即 ".gitlite"
    static std::string getGitliteDir();

    Repository();

    // 让时间符合格式
    std::string FormatTime(long long timestamp) const;

    // 解析revision: revison -> commit id
    std::string ParseRevision(const std::string& revision) const;

    // 输出tag
    void PrintTag(const std::string& id, const Commit& commit) const;
    // 输出status
    void PrintStatus() const ;

    // 把工作目录变成commit的快照
    void CheckoutCommit(const Commit& commit) ;

    // 找最近公共祖先
    Commit SplitPoint(const std::string& a, const std::string& b) const ;
    // 祖先id -> 距离
    std::map<std::string, int> GetAncestors(const std::string& id) const ;
    // 判断是否为祖先
    bool IsAncestor(const std::string& a, const std::string& b) const ;

    // 获取某个commit里面某个file的id
    std::string BlobOf(const Commit& commit, const std::string& name) ;

    // 输出merge时冲突
    std::string PrintConflicts(const std::string& currentContent, const std::string& givenContent) const ;

    // Diff的输出
    void PrintDiff(const Commit& oldCommit, const Commit& newCommit) const ;

    ObjectStore store;
    Refs refs;
    Index index;
    Ignore ignore;
};

#endif