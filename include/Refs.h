#ifndef REFS_H
#define REFS_H

#include <string>

class Refs {
    public:
        explicit Refs(std::string Dir = ".gitlite") ;

        // 返回当前分支名(来自HEAD)
        std::string GetHEAD() const;

        // 让HEAD指向某个分支 "<branch>\n"
        void SetHEAD(const std::string& branch);

        // 读某个分支指向的提交id
        std::string GetBranchID(const std::string& branch) const;

        // 把某个分支指向指定的提交id, 格式为"<id>\n"
        void SetBranchID(const std::string& branch, const std::string& id) ;

        // 当前分支指向的提交id
        std::string GetHeadCommitID() const ;
    private:
        std::string dir;
        std::string HeadPath() const;

        std::string BranchPath(const std::string& branch) const ;
        //先只实现heads/<branch>
};

#endif // REFS_H