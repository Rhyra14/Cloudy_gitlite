gitlite 设计文档: 按实现顺序记录, 从地基到各命令

先打项目基础:(以下列举按项目推进顺序设计)

Commit 格式:(序列化按这样拼)

gitlite-commit
time <秒数>
message <消息字节数>
<消息内容>
parents <父提交个数>
<父提交id>
files <文件个数>
<文件名の字节数> <文件名> <blob id>

Blob 格式
<文件的所有字节>

说明: blob 就是原始字节, 没有任何头部; commit 用第一行 "gitlite-commit" 当header来区分(二者都在/objects中)
files 用 std::map 保存, 遍历顺序固定.

--------------------------------------
已经做好: 内存里对象 <--> 序列化后的结果

再做：序列化后的结果 <--> 存放的文件
--------------------------------------
ObjectStore:
即就是 Blob/Commit <-> id 的互相获取

四个公开接口: Read Blob/Commit ; Write Blob/Commit
约定对象文件路径是 <dir>/objects/<id(sha)>

设计要点:
(1) id = sha1(内容), 取内容直接拼路径去读.
(2) ReadBlob 对不存在的 id 抛异常, 所以调用前要先判断存在(IsCommit / Ifexist).
(3) 另加 AllCommitID: 遍历 objects 目录, 只留 40 位文件名, 再读首行判断是不是提交;

另外, 上述有序的存储对于 revision 的解析也大有裨益
--------------------------------------
Refs:(除了 /heads, 后补了 /tags)
名字->提交id的映射
结构：
.gitlite/
(HEAD指向文件位置)
refs/
|---heads/
|---tags/

设计要点:
(1) HEAD 里存的是分支名(如 "master"), 不含 refs/heads/ 前缀; 分支文件里才是 40 位 id.
(2) 取当前提交: GetHEAD() 拿分支名, GetBranchID拿 commit id; GetHeadCommitID 把这两步合起来(后续方便)
(3) 分支不存在统一用"读出来是空串"表示, 调用方判断空串即可.
(4) branch/tag 只是不同目录, 因此可以同名; commit 只改 heads, tag 只改 tags.
--------------------------------------
Index(暂存区)
即记录下一次提交的内容

.gitlite/index
两种内容:
(i) "add <名字字节数> <名字> <blob id>"
(ii) "remove <名字字节数> <名字>"
若index为空就对应空文件
add & remove 均按名字升序排列(便于查找)

设计要点:
(1) 用 map/set 保存, 保证有序.
(2) add 与 remove 对同一个文件名互斥: Add 时会清掉同名 remove, Remove 时会清掉同名 add,
命令层(SomeObj)不用管
(3) Unstage 同时清掉 add 和 remove
--------------------------------------
现在已经做到:
.gitlite/
├── HEAD
├── refs/heads/master
├── objects/<初始提交 id>
└── index

初步地基已完成:推进Subtask1

依次写 init add rm commit

next 补全.gitliteignore的设计
设计思路:把命令串拆成有类型的字符: literal(general, 普通字符), star(*, 任意长度字符), any(?, 任意一个字符), 再逐行读取去拆解, 就可以解决了 * 的匹配问题

end
--------------------------------------
再写Subtask2: log / global-log / tag

log: 从 HEAD 沿第一个父提交一路打到初始提交

global-log: 起点是所有本地分支 + 所有标签, 沿所有父引用遍历并用 set 去重,

revision 解析(后面 checkout/reset/diff/show 都用到)
--------------------------------------
Subtask3: status / branch / rm-branch

branch: 往 refs/heads 写一个新文件, 内容 = 当前提交 id; HEAD不动(!!!), 工作目录不动.
rm-branch: 只删引用, 不删提交(!!);

status: 五段固定输出, 每段"标题 + 条目 + 一个空行", 最后一段也要那个空行.
Attention:
Modifications Not Staged For Commit:
    四种情况: 已跟踪且内容变了 -> (modified); 已跟踪但工作文件没了 -> (deleted);
    已暂存后又改 -> (modified); 已暂存后又删 -> (deleted). 用 set 保证一个路径只出现一次.
Untracked Files: 工作目录文件 - 已暂存待添加 - 当前提交跟踪 - 被 ignore (同名文件此处有特例)
Attention:
Status比内容直接调Utils::sha1去比
--------------------------------------
Subtask4: checkout / reset (相比于之前操作有反向操作的意味)

四个形式(切分支 / 恢复单个文件 / 从指定提交恢复单个文件 / reset)

由于均需要把提交覆盖到工作区, 单独写了一个 Repository::CheckoutCommit

end
--------------------------------------
Subtask5: merge

注意判定顺序(!!!): 暂存区非空 -> 分支不存在 -> 合并自身 -> given 是 current 的祖先 -> current 是 given 的祖先-> 普通合并.
--------------------------------------
Bonus: diff / show

关键在hunk的处理

核心算法在 Diff.cpp:
(1) 求 LCS: lcs[i][j] 表示两个文件从 i / j 行开始的最长公共子序列长度, 因为递推依赖 i+1/j+1, 所以从后往前填.
(2) 相等就配成上下文; 否则比较 lcs[i+1][j] 和 lcs[i][j+1], (Attention:相等时走"删旧行", 保证输出唯一)
(3) 两段之间未修改行 <=6 就并成一个 hunk.

--------------------------------------
一些约定与取舍

(1) 可见的规范错误一律用 Utils::exitWithMessage
(2) 内部不一致(对象缺失、序列化损坏)抛 GitliteException, 表示程序性错误, 不用于正常错误路径.