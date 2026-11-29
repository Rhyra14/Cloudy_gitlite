#ifndef OBJECTSTORE_H
#define OBJECTSTORE_H

#include <string>
#include "Commit.h"


class ObjectStore {
    public:
        explicit ObjectStore(std::string dir = ".gitlite") ;

        std::string WriteBlob(const std::string& content) ;
        // 存内容返回id
        std::string ReadBlob(const std::string& id) const ;
        // 根据id取出内容
        
        std::string WriteCommit(const Commit& commit) ;
        // 存提交返回id
        Commit ReadCommit(const std::string& id) const ;
        // 根据id取出提交

        // 所有提交id的枚举
        std::vector<std::string> AllCommitID() const ;

    private:
        bool Ifexist(const std::string& id) const ;
        //id是否存在
        std::string Path(const std::string& id) const ;
        //对象位置的路径
        std::string dir;
};

#endif // OBJECTSTORE_H