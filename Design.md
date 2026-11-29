先打项目基础:(以下列举按项目推进顺序设计)

Commit の 格式:

gitlite-commit
time <秒数>
message <消息字节数>
<消息内容>
parents <父提交个数>
<父提交id>
files <文件个数>
<文件名の字节数> <文件名> <blob id>

Blob の 格式
<文件的所有字节>

--------------------------------------
已经做好: 内存里对象 <--> 序列化后的结果

再做：序列化后的结果 <--> 存放的文件
--------------------------------------
ObjectStore:
即就是 Blob/Commit <-> id 的互相获取

四个公开接口: Read Blob/Commit ; Write Blob/Commit

约定对象文件路径是 <dir>/objects/<id(sha)>
--------------------------------------
Refs:(暂时留出 /tags & /remote部分)
名字->提交id的映射
结构：
.gitlite/
(HEAD指向文件位置)
refs/
|---heads/
|---tags/
|---remotes/
--------------------------------------
Index(暂存区)
即记录下一次提交的内容

.gitlite/index
两种内容:
(i) "add <名字字节数> <名字> <blob id>"
(ii) "remove <名字字节数> <名字>"
若index为空就对应空文件
Attention: add & remove 均按名字升序排列(便于查看)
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
设计思路:把命令串chaicheng有类型的字符: literal(general, 普通字符), star(*, 任意长度字符), any(?, 任意一个字符)

Subtask1 完结
--------------------------------------
再写Subtask2