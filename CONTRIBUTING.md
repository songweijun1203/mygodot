# 提交规范

本仓库的 Git 提交信息遵循 **Conventional Commits** 标准的中文约定。
目标：历史可扫读、可机器解析（changelog / 版本）、每个提交可独立评审。

## 格式

```
<类型>(<范围>): <描述>
                                ← 空行
正文：为什么改、关键行为变化     ← 空行
页脚（可选）：关联缺陷、破坏性变更
```

## 类型（必填）

| 类型 | 用途 | 示例 |
|---|---|---|
| `feat` | 新增功能/能力 | `feat(gdexample): 新增音频与画笔封装层` |
| `fix` | 修复缺陷（改变运行时行为） | `fix(spx): 修正 play() 衰减参数顺序` |
| `refactor` | 重构（行为不变：改名、挪目录、抽层） | `refactor(gdexample): Gd 句柄接口迁入 gdbase` |
| `docs` | 仅文档/注释（含接口语义注释） | `docs(spx): 补充音频接口句柄语义注释` |
| `chore` | 构建、脚手架、依赖、配置 | `chore(deps): 添加 godot 子模块` |
| `test` | 仅测试代码 | `test(spx): 音频总线池用例` |
| `perf` | 性能优化 | `perf(gdexample): 精灵批量变换合帧` |

## 范围（推荐）

模块或子系统名，取自仓库结构：`spx`（引擎模块）、`spx-api`（绑定层）、
`gdexample`（示例工程）、更细可用 `audio` / `ui` / `pen` / `sprite` / `physics`。
跨多处的杂务（根配置等）可省略范围：`chore: 初始化仓库与 .gitignore`。

## 标题行规则

- 描述用**祈使句**，写"做了什么能力"，不写"改了/更新/修复了"这类过程词；
- 结尾不加句号；中文控制在 30 字内（整行 ≤ 50 可见字符）；
- 禁止无信息词：`update`、`备份`、`tmp`、`fix bug`、单独一个模块名。

## 正文规则

- 与标题之间必须空一行；每行 ≤ 72 字符，中文可适当放宽；
- 回答**为什么**与**边界行为**，不复述 diff 能看到的"改了什么"；
- 一个提交包含多类变化（文件交织无法拆分）时，以主导类型定标题，
  正文用 bullet 分条说明各部分，例如：

```
feat(gdexample): 新增音频与画笔封装层，精灵接口组件化按需创建

- 音频：BGM 经 PlayFollowCamera 挂相机实现固定音量，音效经
  PlayFollowSprite 获得位置衰减；组音量首设时引擎自动迁移专属总线
- 目录分层：Gd 句柄接口迁入 src/gdbase，游戏层接口保留 base
- 修复：OnKeyReleased 补 space 分支；getter 补返回兜底
```

## 拆分原则

1. **一个提交 = 一个逻辑变更**；功能、重构、格式化不混在同一提交；
2. 每个提交检出后**应可编译**（至少不劣化构建）；
3. 顺手修复与主改动同文件交织时并入主提交并在正文注明；
   能分开的一律分开（如独立的一次警告清理）。

## 历史修复与推送安全

- 改写**已推送**历史前，先打备份标签：
  `git tag -a legacy/<日期> master -m "备份"`；
- 覆盖远程只用 `git push --force-with-lease`（禁用裸 `--force`）；
- 改写后提醒其他克隆执行 `git fetch && git reset --hard origin/master`；
- 未推送的本地提交可自由 squash/reword（`git rebase -i`）。

## 反面 → 正面示例（来自本仓库真实历史）

| 原提交 | 规范化后 |
|---|---|
| `update` | `feat(gdexample): 物理碰撞支持` |
| `备份` | `feat(gdexample): UI 监视器节点及文字自适应屏幕` |
| `配置gdexample获取gdot_odules回调` | `feat(spx-api): 接入 SPX 引擎回调 API 与绑定生成工具` |
| `修改配置` | `chore(deps): 添加 godot 与 godot-cpp 子模块及配套测试桩配置` |
