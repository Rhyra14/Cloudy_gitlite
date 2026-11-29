#ifndef IGNORE_H
#define IGNORE_H

#include <vector>
#include <string>
// .gitliteignore 

class Ignore {
    public:
        explicit Ignore(std::string Dir = ".gitliteignore") ;

        bool ifIgnored(const std::string& file) const ;

    private:
        struct Types {
            enum Kind {Literal, Star, Any} kind;
            char ch; // Literal kind 对应的字符
        };

        // 规则: 是否反选 + 是否已经把每个字符加上类型
        struct Rules {
            bool negate; // 是否反选
            std::vector<Types> types;
        };

        std::string dir;
        std::vector<Rules> rules;

        void Load(); // 构造时调用, 逐行解析命令

        static bool Match(const std::vector<Types>& sgn, const std::string& name) ;
        // 判断sgn对应的king和该name是否匹配
};

#endif // IGNORE_H