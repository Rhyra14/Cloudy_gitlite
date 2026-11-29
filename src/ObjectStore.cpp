#include "../include/ObjectStore.h"
#include "../include/GitliteException.h"
#include "../include/Utils.h"

ObjectStore::ObjectStore(std::string Dir) : dir(Dir) {}
//初始化

std::string ObjectStore::Path(const std::string& id) const {
    return Utils::join(dir, "objects", id);
}

bool ObjectStore::Ifexist(const std::string& id) const {
    return Utils::exists(Path(id));
}

// Blob's content -> id
std::string ObjectStore::WriteBlob(const std::string& content) {
    std::string id = Utils::sha1(content);
    if(!Ifexist(id)) {
        Utils::writeContents(Path(id), content);
    } // 若content 的 sha1 已经存在就不用重写了
    return id;
}

// Blob's id -> content(string type)
std::string ObjectStore::ReadBlob(const std::string& id) const {
    if(!Ifexist(id)) {
        throw GitliteException("object does not exist: " + id);
    }
    return Utils::readContentsAsString(Path(id));
}

// Commit's content -> id
std::string ObjectStore::WriteCommit(const Commit& commit) {
    return WriteBlob(commit.serialize());
}

// Commit's id -> content -> (Commit type)
Commit ObjectStore::ReadCommit(const std::string& id) const {
    return Commit::parse(ReadBlob(id));
}

// 列举出所有的CommitID
std::vector<std::string> ObjectStore::AllCommitID() const {
    std::vector<std::string> ids;
    const std::string objectsDir = Utils::join(dir, "objects");

    for(const std::string& name : Utils::plainFilenamesIn(objectsDir)) {
        if(name.size() != 40) continue;

        const std::string content = Utils::readContentsAsString(Utils::join(objectsDir, name));
        if(Commit::IsCommit(content)) {
            ids.push_back(name);
        }
    }
    return ids;
}