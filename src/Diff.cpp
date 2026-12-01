#include "../include/Diff.h"

#include <cstddef>

namespace {
    struct Op {
        char type; // ' ' or '+' or '-'
        std::size_t oldIndex; // 对应的旧版下标
        std::size_t newIndex; // 对应的新版下标
    };
    const std::size_t none = static_cast<std::size_t>(-1);
}

std::vector<std::string> Diff::SplitLines(const std::string& content) {
    std::vector<std::string> lines;
    std::size_t pos = 0;

    while(pos < content.size()) {
        std::size_t start = content.find('\n', pos);

        if(start == std::string::npos) {
            lines.push_back(content.substr(pos));
            break ;
        }

        lines.push_back(content.substr(pos, start - pos + 1));
        pos = start + 1;
    }

    return lines;
}

std::string Diff::PrintLine(char sgn, const std::string& line) {
    std::string out = "";
    out += sgn;
    out += line;

    if(line.empty() || line.back() != '\n') {
        out += "\n\\ No newline at end of file\n";
    }

    return out;
}

// 搞定输出部分!
std::string Diff::Unified(const std::vector<std::string>& oldLines, const std::vector<std::string>& newLines) {
    std::size_t n = oldLines.size();
    std::size_t m = newLines.size();

    // 求oldlines与newlines的lcs
    std::vector<std::vector<int>> lcs(n+1, std::vector<int>(m+1, 0));
    for(std::size_t i=n; i>0; i--)
        for(std::size_t j=m; j>0; j--) 
            if(oldLines[i-1] == newLines[j-1]) {
                lcs[i-1][j-1] = lcs[i][j] + 1;
            } else {
                lcs[i-1][j-1] = std::max(lcs[i][j-1], lcs[i-1][j]);
            }
    
    // 输出格式
    std::vector<Op> ops;
    std::size_t i = 0;
    std::size_t j = 0;
    while(i < n && j < m) {
        Op op;
        if(oldLines[i] == newLines[j]) {
            op.type = ' ';
            op.oldIndex = i;
            op.newIndex = j;
            ops.push_back(op);
            i ++;
            j ++;
        } else if(lcs[i+1][j] >= lcs[i][j+1]) { // 如果删掉旧行更优
            op.type = '-';
            op.oldIndex = i;
            op.newIndex = none;
            ops.push_back(op);
            i ++; 
        } else { // 加新行
            op.type = '+';
            op.oldIndex = none;
            op.newIndex = j;
            ops.push_back(op);
            j ++;
        }
    }

    // 剩余的行纳入
    while(i < n) {
        Op op;
        op.type = '-';
        op.oldIndex = i;
        op.newIndex = none;
        ops.push_back(op);
        i ++;
    }
    
    while(j < m) {
        Op op;
        op.type = '+';
        op.oldIndex = none;
        op.newIndex = j;
        ops.push_back(op);
        j ++;
    }

    // 把ops分组得到每一个hunk
    std::string out;
    std::size_t k = 0;

    while(k < ops.size()) {
        if(ops[k].type == ' ') {
            k ++;
            continue;
        }

        std::size_t first = k;
        std::size_t last = k;
        std::size_t next = k + 1;

        while(next < ops.size()) { // 找到本段最后一个变更在哪
            std::size_t t = next;
            while(t < ops.size() && ops[t].type == ' ') t ++;
            if(t == ops.size()) break;
            if(t - last - 1 > 6) break; // 要另起一个hunk
            last = t;
            next = t + 1;
        }

        // 找到一次打包(hunk)输出的界限(包括上下文三行)
        std::size_t begin;
        std::size_t end;
        if(first >= 3) begin = first - 3;
        else begin = 0;
        if(last + 3 < ops.size()) end = last + 3;
        else end = ops.size() - 1;

        // 算@...@中间的内容
        std::size_t oldCount = 0, newCount = 0;
        std::size_t oldStart = 0, newStart = 0;

        // 数新旧占的行数
        for(std::size_t t = begin; t <= end; t++) {
            if(ops[t].type != '+') oldCount ++;
            if(ops[t].type != '-') newCount ++;
        }

        // 找第一条真正属于old/new的
        for(std::size_t t = begin; t <= end; t++)
            if(ops[t].type != '+') {
                oldStart = ops[t].oldIndex + 1;
                break ;
            }
        for(std::size_t t = begin; t <= end; t++) 
            if(ops[t].type != '-') {
                newStart = ops[t].newIndex + 1;
                break ;
            }
        
        out += "@@ -" + std::to_string(oldStart) + "," + std::to_string(oldCount) + " +"
            + std::to_string(newStart) + "," + std::to_string(newCount) + " @@\n";
        
        // 输出该hunk的每一行
        for(std::size_t t = begin; t <= end; t++) {
            const Op& op = ops[t];
            if(op.type == ' ') {
                out += PrintLine(' ', oldLines[op.oldIndex]);
            } else if(ops[t].type == '-') {
                out += PrintLine('-', oldLines[op.oldIndex]);
            } else {
                out += PrintLine('+', newLines[op.newIndex]);
            }
        }

        k = last + 1;
    }
    return out;
}

std::string Diff::DiffFile(const std::string& name, 
                           bool hasOld, const std::string& oldContent, 
                           bool hasNew, const std::string& newContent) {
    if(hasOld && hasNew && oldContent == newContent) {
        return "";
    }

    std::string out = "diff --gitlite a/" + name + " b/" + name + "\n";
    if(hasOld) out += "--- a/" + name + "\n";
    else out += "--- /dev/null\n";
    if(hasNew) out += "+++ b/" + name + "\n";
    else out += "+++ /dev/null\n";

    std::vector<std::string> oldLines;
    std::vector<std::string> newLines;
    
    if(hasOld) oldLines = SplitLines(oldContent);
    else oldLines = std::vector<std::string> ();
    if(hasNew) newLines = SplitLines(newContent);
    else newLines = std::vector<std::string> ();

    out += Unified(oldLines, newLines);

    return out;
}