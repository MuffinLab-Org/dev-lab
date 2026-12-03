
## 本次改动点

| 位置 | 改动 |
|---|---|
| 头部 | 版本 v0.2 → v0.3，状态改为"决策全部确认，进入编码" |
| 第一节 | 加一行：v3 跨平台实现**不作为基础**，仅作思路参考 |
| 第三节 | 系统调用层明确返回值 `(returncode, output)` |
| 第七节 | 新增 **7.5 系统调用层返回值约定**（这是 v3 最大的坑） |
| 新增第十一节 | **代码风格约定**（吸收你 v1/v2 风格，明确 AI 风格取舍） |
| 第十节 | 待办勾掉已确认项 |

---

# muffinsd 技术框架

> 版本：v0.3（决策全部确认，进入编码）
> 定位：Windows 定时关机 CLI 工具
> 最终形态：Python 原型 → 转 C 版 exe
> 状态：所有架构决策已拍板，开始写 `muffinsd.py`

---

## 一、项目定位

**核心场景**：无人值守任务（下载、渲染、编译、扫描）完成后，按用户预估的时间自动关机。用户在离开前设一个"够用的时长"，到点关机。

**核心身份**：定时关机（`sd` = shutdown / power action，不特指某一个电源动作，为未来扩展休眠/重启预留语义）。

**明确不做的事**（防止范围蔓延）：

| 不做 | 理由 |
|---|---|
| `schtasks` 长延时调度 | 场景画像延时都在 1–8 小时，`shutdown /t` 足够；引入第二套引擎会显著拉高复杂度 |
| 图形化窗口 / GUI | 用户对象为懂命令行的人，CLI 体验优先 |
| 完整交互菜单 | 唯一职责是"双击不闪退"，用状态+帮助提示替代 |
| PyInstaller 打包 | 最终目标是 C exe，不在 Python 打包上花过渡成本 |
| 跨平台 | Windows only，命令、返回码、WMI 都绑定 Windows |

**关于历史版本 v3 的定位**：`shutdownTool.py`（v3）是跨平台三套实现（Windows/Linux/macOS + systemd-run），与本文档方向冲突。**它不作为代码基础**，仅作思路参考（`[INFO]/[WARN]` 标签、直白英文文案、`subprocess` 异常捕获思路可继承；`run_cmd` 的 `bool` 返回、跨平台分支、菜单层不继承）。

---

## 二、命令语法

| 输入 | 含义 | 解析规则 |
|---|---|---|
| `muffinsd 30` | 30 分钟后 | 纯数字 → 分钟 |
| `muffinsd 30m` | 30 分钟后 | 显式分钟 |
| `muffinsd 30s` | 30 秒后 | 显式秒（调试常用） |
| `muffinsd 1h30m` | 1.5 小时后 | 带单位后缀 → 时长（支持 `h`/`m`/`s`） |
| `muffinsd 1h30m15s` | 1 小时 30 分 15 秒后 | 复合时长 |
| `muffinsd 24h` | 24 小时后（阈值边界） | 时长，等于 `MAX_MINUTES` |
| `muffinsd 25h` | 拒绝 | 超阈值 |
| `muffinsd 23:00` | 今天 23:00（已过则明天） | 带冒号 → 时间点 |
| `muffinsd cancel` | 取消计划关机 | 子命令 |
| `muffinsd` | 显示当前状态 + 帮助提示 | 无参数落点 |
| `muffinsd -h` | 显示完整帮助 | 标准选项 |

**解析优先级**：带冒号 → 时间点；带字母 → 时长；纯数字 → 分钟。三种形态互不重叠，无歧义。

**目前暂不支持 `d` 单位**：阈值定在 24 小时，`d` 单位没有用。若将来要提高阈值，`d` 单位与阈值必须同步调整。

**`parse_time_input` 解析正则**：

```python
# 时间点：HH:MM
re.fullmatch(r"(\d{1,2}):(\d{2})", text)

# 时长：h/m/s 任意组合
re.fullmatch(r"(?:(\d+)h)?(?:(\d+)m)?(?:(\d+)s)?", text)

# 纯数字：分钟
text.isdigit()
```

**跨天处理**：时间点已过 → 自动视为明天，并**明确提示**用户（`[INFO] 23:00 has passed, scheduling for tomorrow.`）。

**长延时阈值**：`shutdown /t` 可靠性在数小时尺度最好。设定阈值 **24 小时**（`MAX_MINUTES = 1440`），超过则拒绝并提示：

```
[WARN] Delays over 24 hours are not recommended with shutdown /t.
       Please use Windows Task Scheduler for longer delays.
```

> 注：原代码的 `MAX_MINUTES = 5256000`（10 年）是 `/t` 参数的技术上限，不是可靠性上限。可靠性阈值单独设。

---

## 三、架构分层

```
┌─────────────────────────────────────┐
│  表现层（有 IO）                      │
│  run_cli / 无参数落点 / -h           │
│  职责：解析参数、打印结果、处理交互    │
└──────────────┬──────────────────────┘
               │ 调用（只传值，不传 IO）
┌──────────────▼──────────────────────┐
│  核心层（无 IO）                      │
│  schedule / replace_schedule         │
│  cancel / get_status                 │
│  职责：拼命令、调系统、解释返回码      │
│  返回 (status, message)，绝不 print   │
└──────────────┬──────────────────────┘
               │ 调用
┌──────────────▼──────────────────────┐
│  系统调用层                          │
│  run_shutdown(args)                 │
│    → 返回 (returncode, output)       │
│  query_shutdown_time()              │
│    → 返回 (datetime | None, output)  │
│  职责：封装 subprocess，统一编码处理   │
│       保留原始返回码，不做成败抽象     │
└─────────────────────────────────────┘
```

**分层的意义**：核心层不碰 `input()` / `print()`，菜单（若保留）和 CLI 可以共享同一套核心逻辑；这也是 C 版移植的天然边界——核心层就是"规格书"。

**系统调用层的职责边界**：只负责"跑命令 + 拿回原始返回码 + 统一编码处理"，**不做 `True/False` 成败判断**。成败语义属于核心层，因为只有核心层知道 1190 和 1116 分别意味着什么。

---

## 四、核心层接口（C 版移植契约）

这是整个框架最关键的产物。**这四个函数的签名和行为，就是交给 AI 写 C 版时的规格**。

```python
# 状态常量
OK                 = "ok"
ALREADY_SCHEDULED  = "already_scheduled"
NOTHING_TO_CANCEL  = "nothing_to_cancel"
ERROR              = "error"
ACTIVE             = "active"
INACTIVE           = "inactive"


def schedule(target: datetime) -> tuple[str, str]:
    """
    调度关机到 target 时间。
    返回 (status, message)：
        - (OK, "Shutdown scheduled at ...")            成功
        - (ALREADY_SCHEDULED, "...")                   已有计划（返回码 1190）
        - (ERROR, "<系统原始输出>")                    其他失败
    """


def replace_schedule(target: datetime) -> tuple[str, str]:
    """
    先取消已有计划，再设新的。
    返回 (status, message)：
        - 取消失败 → (ERROR, "Could not cancel old schedule: ...")
        - 取消成功 → 返回 schedule(target) 的结果
    """


def cancel() -> tuple[str, str]:
    """
    取消计划关机。
    返回 (status, message)：
        - (OK, "Shutdown canceled.")
        - (NOTHING_TO_CANCEL, "No shutdown is scheduled.")   返回码 1116
        - (ERROR, "<系统原始输出>")                          其他失败
    """


def get_status() -> tuple[str, str]:
    """
    查询当前计划关机状态。
    返回 (status, message)：
        - (ACTIVE, "Shutdown scheduled at 15:30, in 42 minutes.")
        - (INACTIVE, "No shutdown is scheduled.")
        - (ERROR, "<原始错误>")
    """
```

---

## 五、状态查询方案

**采用 WMI `Win32_OperatingSystem.ShutDownTime`，放弃自己记账和解析文本。**

**实现路径**：

```
query_shutdown_time()
  → subprocess 调用: wmic os get shutdowntime /value
  → 解析输出中的 ShutDownTime= 行
  → 空值 → 无计划
  → 有值（如 20240520153000.000000+480）→ 解析为 datetime
```

**`get_status()` 逻辑**：

1. 调 `query_shutdown_time()` 拿到目标时间。
2. 若为空 → `(INACTIVE, "No shutdown is scheduled.")`。
3. 若有值 → 计算 `target - now`：
   - 剩余为正 → `(ACTIVE, "Shutdown scheduled at HH:MM, in N minutes.")`
   - 剩余为负或零（计划刚过期）→ 视为 `INACTIVE`。

**已知限制**：

| 情况 | 行为 | 说明 |
|---|---|---|
| 通过 `shutdown /t` 设的计划 | ✅ 准确反映 | 主场景 |
| 通过 `schtasks` 设的计划 | ❌ 查不到 | 已在"不做"清单，可接受 |
| 计划刚执行完 | 空值 | 正常 |
| `wmic` 在新版 Windows 被弃用 | 需备用方案 | 见下 |

**⚠️ `wmic` 的兼容性风险**：微软已宣布 `wmic` 逐步弃用，新版 Windows 11 可能默认不安装。**备用方案**（实现时二选一或都支持）：

```powershell
# 备选：PowerShell 查询
powershell -Command "(Get-CimInstance Win32_OperatingSystem).ShutDownTime"
```

建议实现时**先试 `wmic`，失败则回退 `powershell`**，两者输出格式不同，解析逻辑要分开写。这是 C 版移植时需要特别注意的一处——C 里调 PowerShell 比调 wmic 更重，可能要单独封装。

---

## 六、文件结构

```
muffinsd/
├── muffinsd.py              # 单文件，内部分区：
│   ├── [import 区]           # os, subprocess, sys, re, datetime
│   ├── [常量区]              # 状态常量、MAX_MINUTES、WMI 命令模板
│   ├── [时间解析区]          # parse_time_input() —— 纯函数，可单测
│   ├── [系统调用层]          # run_shutdown(), query_shutdown_time()
│   ├── [核心层]              # schedule/replace_schedule/cancel/get_status
│   ├── [表现层]              # run_cli(), show_status_and_help()
│   └── [入口]                # main() 按 sys.argv 分流
├── test_timeparse.py         # parse_time_input 单元测试
├── muffinsd.bat              # 开发期包装器
└── README.md                 # 用法 + 语法 + "sd=电源动作"说明
```

**单文件**：代码规模在几百行，拆模块是过度设计；C 版移植时对照单文件最方便。核心层和表现层用**注释分区**隔开即可。

---

## 七、关键实现约定

### 7.1 编码安全

所有 `subprocess.run` 统一加 `errors="replace"`，防止系统编码不匹配崩溃：

```python
subprocess.run([...], capture_output=True, text=True, errors="replace")
```

### 7.2 返回码判断

**返回码优先，文本匹配兜底**：

```python
if result.returncode == 1190 or "1190" in msg:
    ...
```

理由：返回码是权威来源，但某些包装场景下返回码可能被吞，文本兜底提高鲁棒性。

### 7.3 错误码语义表

| 返回码 | 含义 | 处理 |
|---|---|---|
| 0 | 成功 | 正常 |
| 1116 | 无计划可取消 | `NOTHING_TO_CANCEL` |
| 1190 | 已有计划 | `ALREADY_SCHEDULED` |
| 5 | 拒绝访问 | `ERROR`，提示可能需要管理员权限 |
| 其他 | 未知 | `ERROR`，透传原始输出 |

### 7.4 无参数落点（双击场景）

```python
def show_status_and_help():
    status, msg = get_status()
    print(f"[{'INFO' if status != ERROR else 'WARN'}] {msg}")
    print()
    print("Usage:")
    print("  muffinsd 30        30 minutes later")
    print("  muffinsd 30s       30 seconds later")
    print("  muffinsd 1h30m     1 hour 30 minutes later")
    print("  muffinsd 23:00     at 23:00 (tomorrow if passed)")
    print("  muffinsd cancel    cancel scheduled shutdown")
    print()
    input("Press Enter to exit...")
```

帮助文本可抽成 `HELP_TEXT` 常量，与 `-h` 共用，避免两处维护。

### 7.5 系统调用层返回值约定

**这是对 v3 `run_cmd` 的关键修正。** v3 的 `run_cmd` 返回 `(bool, output)`，把 `returncode` 吞成了 `True/False`，导致上层拿不到 1190 / 1116 等具体错误码，只能笼统报"失败"。新代码必须改：

```python
def run_shutdown(args):
    """
    跑 shutdown 命令，返回 (returncode, output)。
    绝不把 returncode 抽象成 bool，成败判断留给核心层。
    """
    try:
        result = subprocess.run(
            ["shutdown"] + args,
            capture_output=True,
            text=True,
            errors="replace",
        )
    except FileNotFoundError:
        return -1, "command not found: shutdown"
    output = (result.stdout + result.stderr).strip()
    return result.returncode, output
```

**约定**：

- 正常执行 → 返回系统原始 `returncode`（0 / 1116 / 1190 / 5 / ...）。
- 命令不存在 → 返回 `-1`（自定义哨兵值，避开 Windows 真实返回码），核心层统一当 `ERROR` 处理。
- `query_shutdown_time()` 返回 `(datetime | None, output)`：有值为 `datetime`，无计划为 `None`，查询失败时 `datetime` 为 `None` 且 `output` 带错误信息——核心层需区分"无计划"和"查询失败"，实现时用额外标志或抛出，**编码阶段再定**。

---

## 八、测试策略

### 8.1 单元测试（纯函数，不碰系统）

`parse_time_input` 覆盖：

| 输入 | 期望 |
|---|---|
| `30` | 30 分钟后 |
| `30m` | 30 分钟后 |
| `30s` | 30 秒后 |
| `10s` | 10 秒后（调试场景） |
| `1h30m` | 1.5 小时后 |
| `1h30m15s` | 1 小时 30 分 15 秒后 |
| `24h` | 24 小时后（阈值边界，通过） |
| `25h` | `None`（超阈值 + 提示） |
| `23:00` | 今天或明天 23:00 |
| `0` / `0s` / `-5` / `99:99` / `abc` | `None` |

### 8.2 手动验证清单（系统调用，每次改动核心层后跑）

| 操作 | 期望 |
|---|---|
| 设 30 分钟 | 成功 |
| 设 10 秒（调试） | 成功，10 秒后关机 |
| 已有计划再设 | 提示已存在 |
| `cancel` | 成功 |
| 无计划时 `cancel` | `Nothing to cancel` |
| 无参数 | 显示状态 + 帮助 |
| `-h` | 完整帮助 |

**这份清单同时是 C 版移植的验收基准**——C 版必须通过同样的输入/输出对照。

---

## 九、演进路线

| 阶段 | 内容 | 状态 |
|---|---|---|
| **阶段 1** | 单文件 + 纯标准库 + CLI + 状态查询，跑通手动清单 | 待开发 |
| **阶段 2** | `parse_time_input` 单测，核心层接口锁定 | 待开发 |
| **阶段 3** | 核心层接口 + 测试用例交 AI 写 C 版，重点审查返回码/句柄/错误路径 | 远期 |

**C 版移植范围**： `schedule/cancel/get_status` 的**返回码判断逻辑必须一致**——这是审查重点。

---

## 十、待办清单（进入编码前）

- [x] 确认长延时阈值（24 小时 / 1440 分钟）
- [x] 确认 `wmic` vs PowerShell 的查询优先级（wmic 优先，失败回退）
- [x] 确认命令名最终为 `muffinsd`
- [x] 确认放弃跨平台，v3 仅作参考
- [x] 确认 `run_shutdown` 返回 `(returncode, output)`，不做 bool 抽象
- [ ] `git init`，建仓库
- [ ] 按本文档第六节结构，开始写 `muffinsd.py` 骨架

---

## 十一、代码风格约定

新代码**以用户 v1/v2 风格为准**，AI 风格部分保留/剔除明确如下：

### 保留（原开发者风格）

- **标签前缀**：`[INPUT]` / `[INFO]` / `[WARN]` / `[ERROR]`，方括号 + 全大写。
- **英文文案、直白表达**，不堆修辞。
- **变量名朴素**：`user_input`、`minutes`、`seconds`、`output`、`choice`。
- **无类型注解**（核心层接口的 `tuple[str, str]` 注解是给 C 版看的规格，可保留；其余函数不加）。
- **少注释**，函数名即说明。
**新代码统一成有空格** `[INPUT] Enter`（有空格）。

### 保留（AI 风格中对维护有利的部分）

- **分区注释**：`# ===== 时间解析区 =====` 等。对 C 版移植有导航价值，**保留**。
- **核心层 docstring**：四个接口的 docstring 是 C 版契约，**必须保留**。
- **系统调用层 docstring**：`run_shutdown`、`query_shutdown_time` 简短说明一行即可。

### 剔除（AI 风格中与项目不符的部分）

- **`run_cmd` 的 `(bool, output)` 抽象** → 改为 `(returncode, output)`（见 7.5）。
- **跨平台三分支**（Windows/Linux/macOS 分区）→ 全删，只留 Windows。
- **`run_sudo` / systemd-run / `SHUTDOWN_UNIT_PREFIX`** → 全删。
- **菜单层**（`main_menu` / `clear_screen` / `pause`）→ 全删。
- **过度 PEP8 排版**（如 `[INPUT] Enter` 强行加空格）→ 沿用你原来的 `[INPUT]Enter` 紧凑写法。

---
