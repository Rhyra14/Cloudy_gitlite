#include "../include/Ignore.h"
#include "../include/Utils.h"

Ignore::Ignore(std::string Dir) : dir(Dir) {
    Ignore::Load();
} // 初始化dir并解析

// 2个判定函数
bool Ignore::ifIgnored(const std::string& file) const {
    // 注意倒序: 因为以最后一条规则为准
    for(std::size_t i = rules.size(); i > 0; i--) {
        const Rules& rule = rules[i-1];
        if(Ignore::Match(rule.types, file)) {
            return !rules[i-1].negate;
        }
    }
    return false;
}

bool Ignore::Match(const std::vector<Types>& sgn, const std::string& name) {
    std::size_t i = 0; // sgn的下标
    std::size_t j = 0; // name的下标
    std::size_t star = std::string::npos; // 当前最后一个star的位置
    std::size_t star_mark = 0; // 当前处理的star匹配到的name的下标
    
    while(j < name.size()) {
        bool CanMatch;
        if((i < sgn.size()) && ((sgn[i].kind == Types::Any) || (sgn[i].kind == Types::Literal && sgn[i].ch == name[j])))
            CanMatch = true;
        else CanMatch = false;
        if(CanMatch) {
            i ++;
            j ++;
        } else if(i < sgn.size() && sgn[i].kind == Types::Star) {
            star = i;   
            star_mark = j;
            i ++;
        } else if(star != std::string::npos) { 
            // 若往后匹配失败, 试着让最近的star多匹配一个字符尝试是否能成功
            i = star + 1;
            j = ++star_mark;
        } else {
            return false;
        }
    }

    while(i < sgn.size() && sgn[i].kind == Types::Star) {
        i ++;
    } 
    // 最后如果i < sgn.size(), 两种情况
    // 上一个star一直匹配完了所有字符, 若后面的不全是star, 就匹配不了
    // 名字匹配完了, sgn的末尾还多了一些Star, 这是合法的
    return i == sgn.size();
}

// 解析函数: 逐行读取.gitliteignore, 把每一行变成一条Rules
void Ignore::Load() {
    rules.clear();
    if(!Utils::isFile(dir)) {
        return ;
    }

    std::string content = Utils::readContentsAsString(dir);
    std::size_t pos = 0;
    while(pos < content.size()) {
        const std::size_t LineEnd = content.find('\n', pos);
        std::string line; // 裁出的每一行的内容
        if(LineEnd == std::string::npos) {
            line = content.substr(pos);
            pos = content.size();
        } else {
            line = content.substr(pos, LineEnd - pos);
            pos = LineEnd + 1;
        }

        if(!line.empty() && line.back() == '\r') line.pop_back();
        if(line.empty() || line[0] == '#') continue ;
        
        Rules rule;
        rule.negate = false;
        std::size_t i = 0;

        if(line[0] == '!') {
            rule.negate = true;
            i ++;
        }
        if(i < line.size() && line[0] == '/') {
            i ++;
        }

        for(; i < line.size(); i++) {
            const char ch = line[i];
            Types t;
            if(ch =='\\' && i + 1 > line.size()) {
                i ++;
                t.kind = Types::Literal;
                t.ch = line[i];
            } else if(ch == '*') {
                t.kind = Types::Star;
                t.ch = 0;
            } else if(ch == '?') {
                t.kind = Types::Any;
                t.ch = 0;
            } else {
                t.kind = Types::Literal;
                t.ch = line[i];
            }
            rule.types.push_back(t);
        }

        if(!rule.types.empty()) rules.push_back(rule);
    }
}