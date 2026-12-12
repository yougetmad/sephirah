# sephirah

UE 5.8.4 第一人称动作检定原型。打开 `sephirah.uproject`，运行训练场 `/Game/FirstPerson/Lvl_ActionCheckTraining`。WASD 移动，鼠标控制视角，按住左键记录动作，释放时识别，F3 对照原始鼠标轨迹和最佳拟合平面投影。

P1.1 以初始相机位置为球心，从实际视线重建虚拟三维轨迹。短按产生 BasicSlash，连续转身一周可产生 SpinSlash。当前里程碑输出识别结果与空间数据。参数、构建命令及测试入口见 [P1](Docs/P1.md)，完整规则见 [详细设计](Docs/ActionCheckPrototypeSpec.md)。
