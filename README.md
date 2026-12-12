# 月隐花阵 · Moonveil

在月夜神社里活过八波弹幕。法器自动索敌，角色中心的白点是受击判定。贴着弹幕移动可以积攒灵力和灵晶。第 4 波击破镜湖守卫后，可选择一件持续到本局结束的秘宝。第 8 波必须打完首领的三段符卡才能通关。

## 开始游戏

在 Apple Silicon Mac 上双击 `月隐花阵.app`。自己编译时，构建目录里的包名为 `Moonveil.app`。本地构建使用 C++20、CMake、pkg-config 和 raylib 6.2。游戏在 macOS 上直接读取系统中文字体。若系统没有可用字体，可将支持简体中文的 TrueType 字体放在游戏资源目录下的 `assets/fonts/cjk.ttf`。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
build/Moonveil.app/Contents/MacOS/Moonveil --smoke-test
open build/Moonveil.app
```

`--smoke-test` 会在隐藏窗口实际初始化图形和音频、读取资源并绘制战斗，再自动退出。保留包内英文可执行文件名以兼容 macOS 27.3，外层应用名可改成中文。

新版本的构建目标是 `moonveil`。原游戏仍可从仓库根目录执行 `./build/magic_bullet`。最高分在完成或失败时写入 `~/Library/Application Support/Moonveil/best.txt`。

## 操作

| 场景 | 按键 | 效果 |
| --- | --- | --- |
| 标题 | A / D、W / S、Enter | 切换角色、难度、启程 |
| 战斗 | WASD 或方向键 | 移动，自动攻击 |
| 战斗 | 按住 Shift | 慢速移动，显示擦弹圈并收束扇形射击 |
| 战斗 | 空格 | 消耗 100 灵力，清弹、伤敌、吸取灵晶并短暂无敌 |
| 波间 | 1 到 3 | 领取一项免费赐福或秘宝 |
| 商店 | 1 到 4、Z X C V | 购买、锁定对应位置的商品，支持鼠标左键和右键 |
| 商店 | R、Enter | 付费刷新、进入下一波 |
| 其他 | Esc、F、M、H | 暂停或返回、切换全屏、静音、标题页查看玩法 |

御符师以追月符开局，灵力获取提高 35%。星术师以贯星梭开局，额外获得 18 个百分点的暴击概率，少一点初始生命。初月难度额外提供两点生命、满灵力和更高的波间回复。

每颗敌弹只能擦弹一次。每 3 次擦弹可得 1 灵晶。敌人掉落的青色灵晶靠近即拾取，波末按剩余数量的一半向下取整结算，另有过关奖励。六种法器各占一格，同名自动升阶，最高三阶。锁定的商品保留原价并跨波保留。阵亡后本局所有装备和提升重置。

## 素材与验证

游戏直接读取项目已有的 `assets/character_and_spell.png` 与 `assets/enemies.png`。原图角色与精灵署名为 ZUN / Team Shanghai Alice，玩家图集整理者为 Saigyou R.。背景、法阵、粒子和音效由代码生成。本地版本使用已有素材，未核验公开分发授权。

`tests/moonveil_test.cpp` 对战斗、升级、商店和首领阶段做无窗口测试，并用固定种子、移动和施法输入分别跑完两名角色的初月难度。
