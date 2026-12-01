#ifndef DIFF_H
#define DIFF_H

#include <string>
#include <vector>

class Diff {
    public: 
        // 按'\n'切行
        static std::vector<std::string> SplitLines(const std::string& content) ;

        // Diff具体操作
        static std::string DiffFile(const std::string& name, 
                                    bool hasOld, const std::string& oldContent,
                                    bool hasNew, const std::string& newContent) ;

    private:
        // hunk部分内容
        static std::string Unified(const std::vector<std::string>& oldLines, const std::vector<std::string>& newLines) ;

        // 单独输出一行
        static std::string PrintLine(char sgn, const std::string& line) ;
};

#endif // DIFF_H