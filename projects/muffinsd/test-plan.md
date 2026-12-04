# muffinsd 测试方案

> 版本：v0.1　日期：2026-12-04
> 被测代码：`muffinsd.py`（171 行，解析层与查询层已实现，调度层及以下仍是 `pass`）
> 原则：先测纯函数，再测系统调用；每一条会真正排定关机的用例，结束必须取消。

---

## 一、范围

| 层 | 现状 | 本方案怎么测 |
| :-- | :-- | :-- |
| 时间解析层 `parse_time_input` | 已实现 | 单元测试，覆盖合法/边界/非法输入 |
| 系统调用层 `query_shutdown_time` | 已实现 | 真实查询 + 模拟输出（含 wmic 分支） |
| 核心调度层 `schedule` / `replace_schedule` / `cancel` / `get_status` | 仍是 `pass` | **暂不可测**，等实现后再补 |
| 表现层 `run_cli` / `show_status_and_help` / `main` | 仍是 `pass` | **暂不可测**，现在运行脚本没有任何输出，属正常 |

> 注意：现在 `python muffinsd.py` 不会有任何反应（`main()` 是 `pass`），不要把它当成 bug。

## 二、测试环境

| 项 | 本机实测值 |
| :-- | :-- |
| 系统 | Windows 11 家庭版 中文版 10.0.26200 |
| Python | 3.14.8 |
| `wmic` | **不存在**（Win11 24H2 起默认移除） |
| PowerShell | 5.1，`Get-CimInstance Win32_OperatingSystem` 可用 |
| 权限 | 普通用户即可，`shutdown /s` 不需要管理员 |
| 无计划时 `(Get-CimInstance Win32_OperatingSystem).ShutDownTime` | 空字符串 `''` |

**这条很关键**：本机没有 `wmic`，所以真实运行永远走 PowerShell 回退分支；`wmic` 分支只能用模拟输出测。

## 三、安全规则（开始前先读）

1. **每次真实排定关机后，立刻 `shutdown /a`**，并在最后再查一次 `query_shutdown_time()` 确认为空。
2. **禁止用 `/t 0`**：立即关机，没有撤销窗口。
3. 24 小时这类长时长**不要真等**，只验证“已排定”然后取消。
4. `shutdown /a` 会取消**所有**计划（包括别人设的），在共享机器上测试前先问一声。
5. 涉及真实关机的用例（8.2、Q-02）建议在虚拟机或备用机上跑。
6. 测试期间不要把 `shutdown /s /t` 设成小于 60 秒，除非你确定手边能立刻取消。

## 四、单元测试：`parse_time_input`

### 4.1 时间基准问题

函数内部调用 `datetime.now()`，所以“30 分钟后”的绝对时间每次都不一样。两种处理：

- **推荐（简单）**：不断言绝对时间，断言 `target - now` 的秒数，容差 ±2 秒。
- 需要精确验证“今天/明天”时，再 patch 掉 `datetime.now()`。

### 4.2 用例表

| 编号 | 输入 | 期望 |
| :-- | :-- | :-- |
| P-01 | `30` | 约 1800 秒后 |
| P-02 | `30m` | 约 1800 秒后 |
| P-03 | `30s` | 约 30 秒后 |
| P-04 | `1h30m` | 约 5400 秒后 |
| P-05 | `1h30m15s` | 约 5415 秒后 |
| P-06 | `24h` | 约 86400 秒后（阈值边界，应通过） |
| P-07 | `25h` | `None` |
| P-08 | `1s` | 约 1 秒后 |
| P-09 | `0` | `None` |
| P-10 | `0s` | `None` |
| P-11 | `-5` | `None` |
| P-12 | `abc` | `None` |
| P-13 | 空字符串 `""` | `None` |
| P-14 | ` 30M `（前后空格 + 大写） | 约 1800 秒后 |
| P-15 | `24:00` | `None`（小时越界，不是“午夜”） |
| P-16 | `23:60` | `None` |
| P-17 | `99:99` | `None` |
| P-18 | `7:05` | 今天或明天 07:05 |
| P-19 | `1h 30m`（中间有空格） | `None`（当前实现不支持） |
| P-20 | `030`（前导零） | 约 1800 秒后 |
| P-21 | patch now = 22:00，输入 `23:00` | 今天 23:00 |
| P-22 | patch now = 23:30，输入 `23:00` | 明天 23:00，且输出含 `tomorrow` |
| P-23 | patch now = 23:00:00，输入 `23:00` | 明天 23:00（`target <= now` 的边界） |

### 4.3 可复制的测试骨架

```python
import sys
import unittest
from datetime import datetime
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import muffinsd


class TestParseTimeInput(unittest.TestCase):
    def assert_delta(self, text, seconds, tolerance=2):
        target = muffinsd.parse_time_input(text)
        self.assertIsNotNone(target, text)
        delta = (target - datetime.now()).total_seconds()
        self.assertAlmostEqual(delta, seconds, delta=tolerance)

    def test_minutes(self):
        self.assert_delta("30", 1800)

    def test_duration(self):
        self.assert_delta("1h30m", 5400)

    def test_upper_and_spaces(self):
        self.assert_delta(" 30M ", 1800)

    def test_invalid(self):
        for text in ["0", "0s", "-5", "abc", "", "24:00", "23:60", "99:99"]:
            self.assertIsNone(muffinsd.parse_time_input(text), text)


if __name__ == "__main__":
    unittest.main()
```

运行方式（在 `projects/muffinsd/` 下）：

```bash
python -m unittest discover -s . -p "test_*.py" -v
```

> 断言失败时先看是不是“跨秒”导致的 1 秒误差，容差给 2 秒足够。

## 五、单元测试：`query_shutdown_time`

| 编号 | 做法 | 期望 |
| :-- | :-- | :-- |
| **Q-00** | **先做个真实排定再查询**：`shutdown /s /t 3600` → 查询 → `shutdown /a`。这一步验证 `Win32_OperatingSystem.ShutDownTime` 在排定后到底会不会有值 | 有值，且约等于 now+1h |
| Q-01 | 真实运行，无计划 | `(None, "")` |
| Q-02 | 重复 Q-00，误差放宽到 ±120 秒 | 返回的 datetime 约等于 now+1h |
| Q-03 | 模拟 `subprocess.run` 返回 `ShutDownTime=20240520153000.000000+480` | `2024-05-20 15:30:00` |
| Q-04 | 模拟返回 `2026/12/4 18:00:00` | `2026-12-04 18:00:00` |
| Q-05 | 模拟两次都抛 `FileNotFoundError` | `(None, "neither wmic nor powershell is available")` |
| Q-06 | 模拟 wmic 返回 `ShutDownTime=garbage`（注意值要在 `=` 后面，否则会掉进 PowerShell 分支） | `(None, 含 "unexpected wmic format")` |

> **Q-00 必须先做。** 如果 `ShutDownTime` 在排定后仍是空的，整个「状态查询」方案就得换（比如改用事件日志或自己记状态），后面的 Q-02 也就没有意义。

Q-02 的收尾检查：

```bash
shutdown /a
```

再跑一次 Q-01，确认为 `(None, "")`。

> Q-03/Q-04 需要 patch `muffinsd.subprocess.run`，用一个带 `returncode` / `stdout` / `stderr` 属性的假对象即可，不要真调 wmic。

## 六、手动集成测试（等 `run_cli` / `main` 实现后再跑）

| 编号 | 命令 | 期望 |
| :-- | :-- | :-- |
| M-01 | `python muffinsd.py` | 显示当前状态 + 帮助 + 等待回车 |
| M-02 | `python muffinsd.py -h` | 打印 `HELP_TEXT`，退出码 0 |
| M-03 | `python muffinsd.py 30` | 排定成功，提示几点关机；随后 `cancel` |
| M-04 | `python muffinsd.py 23:00` | 排定到 23:00，已过则提示明天 |
| M-05 | `python muffinsd.py 25h` | 拒绝并提示阈值 |
| M-06 | `python muffinsd.py cancel` | 计划存在时取消成功 |
| M-07 | 无计划时 `python muffinsd.py cancel` | 提示 `Nothing to cancel` |
| M-08 | 已有计划再执行 `30` | 提示已存在（或按设计替换，以 `dev-framework.md` 为准） |
| M-09 | `python muffinsd.py abc` | 提示用法，不崩溃 |

## 七、通过标准

- 第四、五节单元测试全部通过；
- 第六节在实现后全部通过；
- 每次真实排定后都能用 `cancel` 清干净，且 `query_shutdown_time()` 回到 `(None, "")`；
- 没有出现“设了关机却查不到 / 查到了却取消不掉”的情况。

## 八、已知风险与不测项

| 项 | 说明 |
| :-- | :-- |
| 时区 | `wmic` 返回值带 `+480` 偏移，代码目前忽略；中国无夏令时，影响小，但换时区会偏 |
| `wmic` 已移除 | Win11 24H2+ 默认没有 `wmic`，生产环境基本都走 PowerShell，首次调用慢 0.5~1.5 秒 |
| 长时长 | 24 小时不实测，只验证“已排定 + 已取消” |
| 关机的真实行为 | 本节所有用例都不依赖“真的关机”，只有 M-03 之后的自动触发无法在本机安全验证 |
| C 版 | 未开始，本方案暂不覆盖 |

## 九、测试记录（待填）

| 编号 | 实际结果 | 结论 | 测试人 | 日期 |
| :-- | :-- | :-- | :-- | :-- |
| P-01 | | | | |
| P-02 | | | | |
| Q-01 | | | | |
| Q-02 | | | | |
| M-01 | | | | |
