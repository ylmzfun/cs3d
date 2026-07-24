# CS3D — 第一人称射击游戏

基于 **OpenGL + GLFW + GLM** 的 CS 风格 3D FPS 游戏原型。

## 技术栈

| 组件 | 技术 |
|------|------|
| 窗口/输入 | GLFW 3.4 |
| 数学库 | GLM 1.0.1 |
| 3D 渲染 | OpenGL 2.1 |
| 语言 | C++17 |
| 构建 | CMake 3.16+ |
| 平台 | macOS |

## 快速开始

```bash
# 1. 配置 & 编译（自动下载依赖）
mkdir build && cd build
cmake ..
cmake --build . --config Release

# 2. 运行
open CS3D.app
# 或
./CS3D.app/Contents/MacOS/CS3D
```

## 操作

| 按键 | 功能 |
|------|------|
| `W A S D` | 移动 |
| `鼠标` | 视角旋转 |
| `鼠标左键` | 射击 |
| `Shift` | 冲刺 |
| `R` | 换弹 |
| `1 / 2 / 3` | 切换武器（手枪/步枪/霰弹枪） |
| `Q / E` | 上一个/下一个武器 |
| `空格` | 死亡后重新开始 |
| `ESC` | 退出 |

## 武器

| 武器 | 伤害 | 弹匣 | 射速 | 特点 |
|------|------|------|------|------|
| 手枪 | 20 | 12 | 中 | 半自动，精准 |
| 步枪 | 26 | 30 | 快 | 全自动，连发 |
| 霰弹枪 | 8×5 | 8 | 慢 | 散射，近战爆发 |

> 爆头 ×3 伤害

## 项目结构

```
cs3d/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── Core/
│   │   ├── App.h / App.mm      # GLFW 窗口 + macOS 激活
│   │   └── Game.h / Game.cpp    # 主循环 + 地图 + 渲染
│   ├── Player/
│   │   └── FPSController.h/cpp  # 第一人称相机 + 移动
│   ├── Weapons/
│   │   └── WeaponSystem.h/cpp   # 射击 + 枪模 + 弹药
│   ├── Enemy/
│   │   └── EnemyAI.h/cpp        # AI 状态机 + 人形模型
│   ├── UI/
│   │   └── GameHUD.h/cpp        # 准星 / 血条 / 击杀提示
│   └── Renderer/
│       ├── Renderer.h/cpp       # AABB + Ray + Material
│       └── MeshBuilder.h/cpp    # 程序化几何体
└── build/                       # 编译输出
```

## 依赖

所有依赖通过 CMake `FetchContent` 自动下载编译，无需手动安装：

- [GLFW](https://github.com/glfw/glfw) — 窗口与输入
- [GLM](https://github.com/g-truc/glm) — 数学库
- OpenGL — macOS 系统自带
