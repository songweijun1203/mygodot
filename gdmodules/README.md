# gdmodules

`gdmodules` 是直接编译进 Godot 的纯 C++ 游戏模块。

目录职责：

```text
gdmodules/
├── register_types.h/.cpp    模块初始化与类型注册
├── runtime/                 主循环接入和游戏运行时
├── game/                    游戏根节点与流程
│   ├── entities/            玩家、敌人等游戏实体
│   └── systems/             输入、物理、动画等游戏系统
├── ui/                      纯 C++ UI 节点
└── tests/                   模块测试
```

调试启动链：

```text
MainLoopPhaseCallbackBus
└── GdRuntime::on_start()
    └── GdGameRoot
        └── NOTIFICATION_READY
            └── 纯 C++ 创建测试界面
```

构建并运行：

```sh
make build-gdmodules-debug
make run-gdmodules-debug
```

对象文件统一生成到工作区的 `.spx-build/gdmodules/obj/`，不会写入
`gdmodules` 源码目录。
