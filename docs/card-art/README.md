# 明羽找妈妈 · 卡牌与祝福

游戏加载 [cards](../../second-project/assets/cards) 和 [blessings](../../second-project/assets/blessings) 下的无字 PNG，牌名、费用和效果由界面绘制。[examples](examples) 里另有 17 张带字样图，可直接按原型尺寸查看。

## 战斗卡牌

编号对应 [service.h](../../second-project/service.h) 的 `CARD_COUNT = 8`。框架分支的 `n_cards` 还未填充，以下顺序及示例数值取自 [zjay 的卡表 636f2f6](https://github.com/youandme139/second-project/blob/636f2f6362f12b88932cb46940dd463ca3e344e4/second-project/service.cpp)。前五项是同名的普通攻击，以不同武器区分。实际出牌时按手牌中的卡牌 ID 选图，相同 ID 使用同一张图。

| 0 · 剑 | 1 · 箭 | 2 · 斧 | 3 · 匕首 |
|:---:|:---:|:---:|:---:|
| ![普通攻击·剑](examples/cards/0.png) | ![普通攻击·箭](examples/cards/1.png) | ![普通攻击·斧](examples/cards/2.png) | ![普通攻击·匕首](examples/cards/3.png) |
| **4 · 碎石重剑** | **5 · 圆盾** | **6 · 神圣攻击** | **7 · 穿刺攻击** |
| ![普通攻击·重剑](examples/cards/4.png) | ![圆盾](examples/cards/5.png) | ![神圣攻击](examples/cards/6.png) | ![穿刺攻击](examples/cards/7.png) |

## 原型效果

![战斗手牌、商店牌、卡背、森林精灵祝福和魔盒契约](preview.jpg)

原型和开发卡表使用不同的名称与数值。P3 的挥剑、举盾、守护之剑分别使用 `cards/0.png`、`5.png`、`6.png` 的画面。月下护符和勇气用 [prototype](../../second-project/assets/cards/prototype) 里的 `moon.png` 和 `courage.png`。P4 裂石斩使用 `cards/4.png`，费用未注明，样图左上角用星形占位。P6 宝箱和牌库可以共用 [卡背](../../second-project/assets/cards/back.png)。

| 编号 | P5 祝福底板、徽章 | P17 契约图标 |
|---|---|---|
| 0 | 萤火引路 | 荆棘心石，降低生命上限换取首张攻击牌增伤 |
| 1 | 古树的呼吸 | 闪电断牌，减少抽牌换取行动力 |
| 2 | 月光的庇佑 | 锁链药瓶，放弃治疗药水换取减伤 |

## EasyX 贴图

以下路径以 `second-project/`（包含 `.vcxproj` 的目录）为工作目录。按 [view.cpp](../../second-project/view.cpp) 中 `Loadimages()` 的循环命名约定使用复数 `cards`，示例只加载编号牌。

```cpp
for (int id = 0; id < CARD_COUNT; ++id) {
    const std::wstring path = L"assets\\cards\\" + std::to_wstring(id) + L".png";
    loadimage(&n_cardimage[id], path.c_str(), 152, 222, true);
}
```

| 文件 | 源图尺寸 | 原型显示尺寸 | 用法 |
|---|---:|---:|---|
| `assets/cards/0.png` 至 `7.png`、`back.png`、`prototype/*.png` | 304 × 444 | 152 × 222 | RGB 整张贴图 |
| `assets/blessings/0.png` 至 `2.png` | 664 × 824 | 332 × 412 | RGB，包含徽章、标签框和按钮底色 |
| `assets/blessings/icons/0.png` 至 `2.png` | 288 × 288 | 120 × 120 | RGBA，单独展示祝福徽章时使用 |
| `assets/blessings/contracts/0.png` 至 `2.png` | 288 × 288 | 64 × 64 | RGBA，魔盒契约列表使用 |

独立圆形图标的四角透明，绘制时需要按 alpha 混合。下列坐标以显示尺寸的左上角为原点，均为文字中心。绘制前将文字背景设为透明，按字宽、字高居中。

- **手牌**　费用 (21, 20)，牌名 (85, 19)，效果区中心 (76, 182)。牌名建议 18 px，效果 13 px、行距 16 px，最多三行，每行约 9 个汉字。
- **祝福**　标题 (166, 207)，效果两行 (166, 253) 和 (166, 278)，标签 (166, 314)，按钮文字 (166, 370)。按钮热区左上角 (24, 348)，宽 284、高 44。预览中的金色按钮用于示意选中状态。

需要重新构图时，可取用 [16 张无框方形插画](artwork)（512 × 512）和 [ImageGen 提示词](prompts.md)。卡框、徽章外圈及示例文字单独排版，未引用外部游戏贴图。
