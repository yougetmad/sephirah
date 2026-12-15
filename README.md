# sephirah · 第一人称动作检定训练场

这个单机原型验证玩家能否靠实际视角动作发现、施放并掌握回旋斩。动作决定施放资格，执行器用独立空间区域计算伤害。剑模型无需碰到傀儡。

## 编译和启动

Windows x64，Unreal Engine **5.8.4**，Visual Studio 2022 的 C++ 游戏开发工具及 Windows SDK。本机使用 MSVC 14.44。以下 PowerShell 命令在项目根目录运行。其他机器请调整项目目录和引擎路径。先关闭占用本项目 DLL 的编辑器。

```powershell
Set-Location 'D:\UE5\sephirah'
New-Item -ItemType Directory -Force Saved/Logs | Out-Null
& 'G:\UE_5.8\Engine\Build\BatchFiles\Build.bat' sephirahEditor Win64 Development '-Project=D:\UE5\sephirah\sephirah.uproject' -WaitMutex '-Log=D:\UE5\sephirah\Saved\Logs\P4-EditorBuild.txt'
$LASTEXITCODE
```

确认退出码 0 和 Succeeded，再双击 `sephirah.uproject`。需要 IDE 工程时可右键生成 Visual Studio 项目文件。默认编辑器地图和游戏地图都是 `/Game/FirstPerson/Lvl_ActionCheckTraining`。若编辑器恢复了其他地图，在内容浏览器打开 FirstPerson → Lvl_ActionCheckTraining。点击 Play 并点击视口获取焦点。也可直接启动独立训练场。

```powershell
& 'G:\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' "$PWD\sephirah.uproject" /Game/FirstPerson/Lvl_ActionCheckTraining -game -windowed -ResX=1280 -ResY=720
```

## 从第一次轻点到掌握

1. WASD 移动，鼠标观察。出生点距傀儡约 3 m。走近至约 1.5 m，面对傀儡轻点左键，HP 应从 100 降至 90。按住左键明显挥动后释放也能普通斩，方向取按下时视线。
2. 找好鼠标活动空间，看准一个标记。按住左键，约 0.8 秒向同一侧水平转身，标记回到准星时松开。两种旋向都行。成功会看到橙色圆环和一次发现提示，近身再扣 30 HP。空挥也能发现。
3. 到出生方向左前方的圆柱 2 m 内按 E。看到训练进度后可离开。再成功施放两次，两次释放间隔建议超过 1 秒。空挥计次，冷却、虚招与失败均不计次。掌握提示出现后试一次 1.5 秒整转，短按仍为普通斩。退出重开会重置。
4. F3 开关诊断。左侧看时间、有效点、原始计数和拟合图，右侧看进度、冷却和最近实际施放。Last failure 保留最近失败，成功后可以仍有旧记录。冷却拦截会保留上次施放 ID。Esc 取消捕获，PIE 下还可能结束游戏，独立窗口可直接关闭。

**操作建议**　实机俯仰限制 −70° 至 +80°。先平视，保持俯仰稳定。水平圆半径为 100 cos(pitch) cm。85° 仅为离线样本，接近垂直时整转也可能太短。高 DPI 或高灵敏度下用更短的鼠标行程。按实际转身角度校准，原始计数会影响短按。低帧率下放慢至档位时间内并检查有效点数。屏幕像素不参与判定。推荐 960×540 或更大窗口。

## 检定与效果

未发现、已发现、训练中均为 Strict。掌握后才使用 Lenient，仍须同时满足所有条件。下表和[完整参数对照](Docs/P4.md)使用厘米、度和秒。

| 条件 | Strict | Lenient |
|---|---:|---:|
| 时间 | 0.30–1.35 | 0.25–1.60 |
| 最短路径 / 最少有效点 | 50 / 10 | 40 / 8 |
| 最小净转角绝对值 / 最大闭合比 | 320° / 0.22 | 300° / 0.32 |
| 最小方向一致性 / 最大半径变异系数 | 0.88 / 0.15 | 0.75 / 0.28 |
| 最大长短边比 / 最大平面误差 | 1.35 / 0.08 | 1.65 / 0.16 |

普通斩为 200 cm、±50°、10 伤害、冷却 0.25 秒。回旋斩为 250 cm 全方向、30 伤害、冷却 1 秒。冷却独立。傀儡归零后约 1.5 秒恢复 100 HP。

## 重跑测试

先完成上面的标准构建。独立测试另需 PATH 中的 g++（C++17）。UE 测试每项启动一个有渲染的独立进程。截图和日志写入 Saved/Logs。每次检查进程退出码和对应测试的成功记录。

```powershell
g++ -std=c++17 -Wall -Wextra Tests/GestureTests.cpp Source/sephirah/Gestures/Gesture.cpp -o Saved/P4Gesture.exe
if ($LASTEXITCODE) { throw 'Compile failed' }
& .\Saved\P4Gesture.exe
if ($LASTEXITCODE) { throw 'Gesture tests failed' }
foreach ($test in 'Sephirah.P1.TrainingRoomInput','Sephirah.P21.Combat','Sephirah.P3.Progress') {
    $log = "$PWD\Saved\Logs\P4-$test.log"
    & 'G:\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' "$PWD\sephirah.uproject" /Game/FirstPerson/Lvl_ActionCheckTraining -game -RenderOffscreen -windowed -unattended -nosound -ResX=960 -ResY=540 "-ShaderWorkingDir=$PWD\Intermediate\ArenaShaders" -DDC=InstalledNoZenLocalFallback "-LocalDataCachePath=$PWD\DerivedDataCache" "-ExecCmds=Automation RunTests $test" '-TestExit=Automation Test Queue Empty' "-abslog=$log" *> "$log.console.txt"
    "$test EXIT=$LASTEXITCODE"
    Select-String $log -Pattern 'Test Completed|AutomationController: Error|Fatal error'
}
```

模拟输入不能证明实体键鼠可用。[P4 报告和人工清单](Docs/P4.md) · [设计](Docs/ActionCheckPrototypeSpec.md) · [输入](Docs/P1.md) · [战斗](Docs/P2.1.md) · [进度](Docs/P3.md)
