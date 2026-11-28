#ifndef INDEX_H
#define INDEX_H

#include <string>
#include <set>
#include <map>

class Index {
    public:
        explicit Index(std::string Dir = ".gitlite") ;

        // Add条目
        void Add(const std::string& file, const std::string& id) ;
        // Remove条目
        void Remove(const std::string& file) ;

        // 取消暂存标记
        void Unstage(const std::string& file) ;
        // 清空Index
        void Clear() ;

        // 辅助函数:判断暂存区是不是空的
        bool IsEmpty() const ;
        // 判断是否进入暂存区 Add or Remove
        bool HasAdd(const std::string& file) const ;
        bool HasRemove(const std::string& file) const ;

        // 获取Add里对应的id
        std::string GetAddID(const std::string& file) const ;

        // 遍历暂存区(方便起见用有序的STL)
        const std::map<std::string, std::string>& GetAdds() const ;
        const std::set<std::string>& GetRemoves() const ;
    private:
        std::string dir;

        std::map<std::string, std::string> adds;
        std::set<std::string> removes;

        std::string IndexPath() const ;
        
        // 从IndexPath()读入内存
        void Load() ;
        // 把内存写回IndexPath()
        void Save() const ;
};

#endif // INDEX_H