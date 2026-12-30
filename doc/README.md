# doc/ —— 实验报告（正式提交件）

按《26-27-1 数据结构课程设计大作业》「提交材料」要求：**用老师提供的报告模板完成，并在仓库根目录新建 `doc` 目录，把文档放进去。**

所以正式提交的报告文件放在**本目录**（仓库根目录 `doc/`），不是 `gitlet/doc/`。

```
doc/
├── 数据结构课程设计报告-作业一-Gitlet.docx   # 按老师模板完成的最终稿
└── 截图/                                    # 运行截图、目录结构截图、测试结果截图（可选）
```

- 报告模板：飞书文档《26-27-1数据结构课程设计大作业》中附件 `数据结构课程设计报告.docx`（token `T3imbOsPYoBTMRx1mY5cfudSnnh`），不要改模板标题层级。
- 作业内容与代码：`gitlet/`（作业一：实现 Gitlet）。
- 写作分工与章节说明见 [`gitlet/doc/README.md`](../gitlet/doc/README.md)。
- 视频/答辩：智慧树大作业以附件形式提交；三名组员各自在智慧树上提交一次，方便老师统计。

---

## 报告怎么放进这个目录（组员 C = 华心怡 f25011306 / `@hahaaa520` 操作）

**必须用你自己的 GitHub 账号提交**，这样老师按作者筛提交时才能看到「doc 里的报告是华心怡交的」。不要用组长的账号，也不要用组长的电脑提交。

### 方式一：网页上传（不用装 git，推荐）

1. 打开 https://github.com/DianaCheng817/dianachengstructurehomework —— 组长已把你加为协作者（Write 权限），先去右上角通知或邮件里点 **Accept invitation** 接受邀请（链接：https://github.com/DianaCheng817/dianachengstructurehomework/invitations）。
2. 进入 `doc` 目录：https://github.com/DianaCheng817/dianachengstructurehomework/tree/master/doc
3. 右上角 **Add file → Upload files**，把做好的报告拖进去。
4. 文件名按 `数据结构课程设计报告-作业一-Gitlet-华心怡f25011306.docx` 命名（老师要求材料以「学号+姓名+题目」标识）。
5. 页面下方 Commit changes：说明写 `作业一 Gitlet：实验报告（华心怡 f25011306）`，分支保持 **master**（本仓库默认分支是 master，不是 main），点 **Commit changes**。
6. 如果想放运行截图，先在 `doc` 里 **Add file → Create new file**，文件名写 `截图/README.md`，提交后再进 `doc/截图/` 上传图片。

### 方式二：本地 git（你电脑上装了 git 的话）

```bash
git clone https://github.com/DianaCheng817/dianachengstructurehomework.git
cd dianachengstructurehomework
git config user.name "hahaaa520"
git config user.email "你的GitHub邮箱"
# 把报告复制到 doc/ 下，文件名同上
git add doc
git commit -m "作业一 Gitlet：实验报告（华心怡 f25011306）"
git pull --rebase origin master
git push origin master
```

### 常见报错

- **提示 403 / 没有权限**：邀请还没接受（第 1 步），或本地 git 还缓存着别人的 GitHub 凭据（Windows「凭据管理器」里删掉 github.com 那条再推）。
- **推 main 失败**：本仓库默认分支是 `master`，`git push origin master`。
- **网页上传按钮是灰的**：同样是没有接受邀请，或没登录你自己的账号（右上角头像确认是 `hahaaa520`）。
