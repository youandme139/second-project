// ============================================================================
//  明羽找妈妈 —— view 层：21 张原型背景 + 动态数值 / 手牌 / 事件选项
// ----------------------------------------------------------------------------
//  按 github shh-framework 的分层：service 负责“算什么、改什么”，
//  view 负责“画什么、点到了什么”。这里新增的每个 helper 都标了【新增】。
//  所有坐标、字号都直接是 1800×900 画布上的实际像素，不再在代码里做 1280×720
//  到 1800×900 的运行时换算。页面和素材文件本身已经统一为 1800×900。
// ============================================================================

#define NOMINMAX // 阻止 windows.h 的 min/max 宏抢走 std::min/std::max
#include "view.h"
#include "service.h"
#include <graphics.h>
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

// ------------------------------ 原有全局颜色 ------------------------------
const COLORREF text = RGB(240, 230, 210);
const COLORREF textdim = RGB(130, 110, 100);
const COLORREF textshin = RGB(230, 205, 140);

// ------------------------------ 页面图片（原架构有同名变量；21页页面表是原型的新增） ------------------------------
const int PAGEIMAGE_COUNT = 23; //【新增】原架构固定 7 页；这里扩为 23 个槽位，21 张原型页 + 2 个废弃保底页
IMAGE n_pageimage[PAGEIMAGE_COUNT];
IMAGE n_cardimage[CARD_COUNT]; // 原有变量；CARD_COUNT 由原架构 8 扩到 15 张牌，其中三张加载 1800×900 透明底原画

//【新增】PAGE_FILE 的 21 项实际路径表：原架构已有同名数组但只有 7 个空项。
const wchar_t* PAGE_FILE[PAGEIMAGE_COUNT] = {
    L"assets/page/P1.png",   // PAGE_MENU
    L"assets/page/P2.png",   // PAGE_CHOICE
    L"assets/page/P3.png",   // PAGE_BATTLE
    L"assets/page/P9.png",   // PAGE_VOLUME
    L"assets/page/P16.png",  // PAGE_DEFEAT
    L"assets/page/P4.png",   // PAGE_SHOP
    L"assets/page/P5.png",   // PAGE_BLESSING
    L"assets/page/P6.png",   // PAGE_CHEST
    L"assets/page/P7.png",   // PAGE_WITCH
    L"assets/page/P8.png",   // PAGE_CARDPACK
    L"assets/page/P10.png",  // PAGE_HELP
    L"assets/page/P11.png",  // PAGE_TEAM
    L"assets/page/P12.png",  // PAGE_LEVELUP
    L"assets/page/P13.png",  // PAGE_HEALPOOL
    L"assets/page/P14.png",  // PAGE_BANDAGE
    L"assets/page/P15.png",  // PAGE_VICTORY
    L"assets/page/P17.png",  // PAGE_PANDORA
    L"assets/page/P18.png",  // PAGE_SMITH
    L"assets/page/D1.png",   // PAGE_PAUSE
    L"assets/page/D2.png",   // PAGE_EXIT_CONFIRM
    L"assets/page/E2.png",   // PAGE_EXIT_END
    nullptr,                 // PAGE_CLASS（旧版遗留）
    nullptr                  // PAGE_MESSAGE（旧版遗留）
};

const wchar_t* MUSIC_FILE = L"";
int n_battlemusicstate = 0;

namespace {
    // --------------------【新增】小的通用常量与色板 --------------------
    const int WIN_W = 1800;       // 窗口宽
    const int WIN_H = 900;        // 窗口高
    const COLORREF kInk = RGB(241, 229, 202);       // 主要文字：暖白
    const COLORREF kDim = RGB(183, 202, 199);       // 次要文字：亮一点的灰青，小屏压缩后仍然清楚
    const COLORREF kGold = RGB(204, 166, 106);      // 金边
    const COLORREF kGoldHi = RGB(255, 226, 146);    // 高亮金
    const COLORREF kPanel = RGB(22, 38, 50);        // 原型面板底色（和 PNG 里一致）
    const COLORREF kPanelDark = RGB(10, 20, 31);    // 更深的面板
    const COLORREF kGreen = RGB(92, 220, 176);      // 生命/治疗
    const COLORREF kRed = RGB(255, 131, 123);       // 伤害/危险
    const COLORREF kBlue = RGB(119, 199, 255);      // 护盾/思绪
    const COLORREF kPurple = RGB(202, 161, 255);    // 强化
    const COLORREF kCyan = RGB(123, 233, 221);      // 技能

    //【新增】hitRect1800：直接在 1800×900 画布上判断一个点是否在矩形内（四边都含）。
    // 参数就是画好的实际像素边界；不再经过任何 1280×720 到 1800×900 的换算。
    bool hitRect1800(int mx, int my, int left, int top, int right, int bottom)
    {
        return mx >= left && mx <= right && my >= top && my <= bottom;
    }

    //【新增】hasImage：判断一张页面图/卡图是否真的加载成功（宽高都 > 0）。
    bool hasImage(IMAGE& img) { return img.getwidth() > 0 && img.getheight() > 0; }
    //【新增】clickIn：普通 1800×900 像素矩形点击判定（左上角 + 宽高，闭区间）。
    bool clickIn(int x, int y, int l, int t, int w, int h)
    { return x >= l && x <= l + w && y >= t && y <= t + h; }

    //【新增】返回来源页面：这 4 个变量不在 GitHub 原架构里，是本地 21 页原型为了
    // “暂停/设置/帮助/退出确认”弹窗能返回原页面而新增的，不是原架构原有变量。
    Page g_pauseReturn = PAGE_CHOICE;   //【新增】暂停弹窗的返回页
    Page g_settingsReturn = PAGE_MENU; //【新增】设置页的返回页
    Page g_helpReturn = PAGE_MENU;     //【新增】帮助页的返回页
    Page g_exitReturn = PAGE_MENU;     //【新增】退出确认弹窗的返回页

    //【新增】提示条（toast）的小状态：发现 g_noticeSerial 变了就把新 message 弹 2.8 秒。
    int g_seenNotice = 0;          //【新增】view 上一次已经显示过的提示序号
    std::wstring g_toast;          //【新增】当前正在显示的提示文字
    ULONGLONG g_toastUntil = 0;    //【新增】提示过期时间（GetTickCount 毫秒）

    // --------------------【新增】字体 / 文字绘制工具 --------------------
    //【新增】uiFont：与原来 setfont 相似，但可指定字体名；中文用“微软雅黑”，风雅标题用“楷体”。
    void uiFont(int px, bool bold = false, const wchar_t* face = L"微软雅黑")
    {
        settextstyle(px, 0, face, 0, 0, bold ? FW_BOLD : FW_NORMAL, false, false, false);
        setbkmode(TRANSPARENT);
    }

    //【新增】textLeft：在 (x, top) 画一行左对齐文字，返回文字宽度。
    int textLeft(int x, int top, const std::wstring& s, int px, COLORREF color,
                 bool bold = false, const wchar_t* face = L"微软雅黑")
    {
        if (s.empty()) return 0;
        uiFont(px, bold, face);
        settextcolor(color);
        outtextxy(x, top, s.c_str());
        return textwidth(s.c_str());
    }

    //【新增】textCenter：以 cx 为中心横排一行文字。
    void textCenter(int cx, int top, const std::wstring& s, int px, COLORREF color,
                    bool bold = false, const wchar_t* face = L"微软雅黑")
    {
        if (s.empty()) return;
        uiFont(px, bold, face);
        settextcolor(color);
        outtextxy(cx - textwidth(s.c_str()) / 2, top, s.c_str());
    }

    //【新增】textRight：文字右边对齐到 right。
    void textRight(int right, int top, const std::wstring& s, int px, COLORREF color,
                   bool bold = false, const wchar_t* face = L"微软雅黑")
    {
        if (s.empty()) return;
        uiFont(px, bold, face);
        settextcolor(color);
        outtextxy(right - textwidth(s.c_str()), top, s.c_str());
    }

    //【新增】textBaseline：按 1800×900 上的实际像素基线落字（对齐坐标已是实际像素）。
    // EasyX 的 outtextxy 用文字顶部 y；这里用 textheight 把“基线 y”换回顶部 y。
    // align：0=左对齐，1=居中，2=右对齐；px 是 1800×900 画布下的实际字号。
    void textBaseline(int left, int baseline, int px, const std::wstring& s,
                      COLORREF color, bool bold = false, const wchar_t* face = L"微软雅黑",
                      int align = 0)
    {
        if (s.empty()) return;
        uiFont(px, bold, face);
        settextcolor(color);
        const int tw = textwidth(s.c_str());
        if (align == 1) left -= tw / 2;
        else if (align == 2) left -= tw;
        outtextxy(left, baseline - textheight(s.c_str()), s.c_str());
    }

    //【新增】多行居中说明：先试原字号，太宽就自动缩小到放得下，避免爆出卡片。
    void textBlockCenter(int cx, int top, int maxW, const std::wstring& s,
                         int startPx, int lineHeight, COLORREF color,
                         bool bold = false, const wchar_t* face = L"微软雅黑")
    {
        std::vector<std::wstring> lines;
        std::wstring cur;
        for (wchar_t ch : s) {
            if (ch == L'\r') continue;
            if (ch == L'\n') { lines.push_back(cur); cur.clear(); }
            else cur += ch;
        }
        if (!cur.empty()) lines.push_back(cur);
        int px = startPx;
        for (; px > 11; --px) {
            uiFont(px, bold, face);
            bool fits = true;
            for (auto& line : lines)
                if (textwidth(line.c_str()) > maxW) { fits = false; break; }
            if (fits) break;
        }
        uiFont(px, bold, face);
        settextcolor(color);
        for (auto& line : lines) {
            outtextxy(cx - textwidth(line.c_str()) / 2, top, line.c_str());
            top += lineHeight;
        }
    }

    //【新增】圆角面板：实心圆角矩形 + 金色描边。
    // EasyX 的 solidroundrect(left,top,right,bottom,椭圆宽,椭圆高) 填充无边框，
    // 再用 roundrect 补边框；line 宽统一设置后立刻恢复成 1。
    void panel(int l, int t, int r, int b, int corner, COLORREF fill = kPanel,
               COLORREF border = kGold)
    {
        setfillcolor(fill);
        solidroundrect(l, t, r, b, corner, corner);
        setlinecolor(border);
        setlinestyle(PS_SOLID, 2);
        roundrect(l, t, r, b, corner, corner);
        setlinestyle(PS_SOLID, 1);
    }

    //【新增】进度条：比例宽度按 cur/max 计算，最少 0 最多满条。
    void bar(int l, int t, int w, int h, int cur, int max, COLORREF fill)
    {
        setfillcolor(RGB(10, 22, 34));
        solidrectangle(l, t, l + w, t + h);
        if (max > 0 && cur > 0) {
            int fw = static_cast<int>((static_cast<long long>(w - 4) * std::min(cur, max)) / max);
            if (fw > 0) {
                setfillcolor(fill);
                solidrectangle(l + 2, t + 2, l + 2 + fw, t + h - 2);
            }
        }
        setlinecolor(kGold);
        rectangle(l, t, l + w, t + h);
    }

    //【新增】自绘按钮：原图没有按钮文字/按钮被清空的事件页用。
    void drawButtonBox(int l, int t, int r, int b, const std::wstring& label, int px,
                       bool primary = false)
    {
        if (primary) { setfillcolor(RGB(193, 137, 63)); setlinecolor(kGoldHi); }
        else { setfillcolor(kPanel); setlinecolor(kGold); }
        fillroundrect(l, t, r, b, 24, 24);
        setlinestyle(PS_SOLID, 2);
        roundrect(l, t, r, b, 24, 24);
        setlinestyle(PS_SOLID, 1);
        uiFont(px, true);
        settextcolor(primary ? RGB(38, 26, 16) : kInk);
        outtextxy((l + r - textwidth(label.c_str())) / 2,
                  (t + b - textheight(label.c_str())) / 2, label.c_str());
    }

    //【新增】redrawPill：用直接的 1800×900 像素边界重画右上角“金币 xx”/“祝福栏 x/3”胶囊。
    // 原图挖空了数字，或者 P8 还保留示例 86，所以整颗胶囊都重画，避免旧数字留在画面上。
    // 参数全部是实际像素：left/top/right/bottom 是胶囊外框，baseline 是文字基线，px 是字号。
    void redrawPill(int left, int top, int right, int bottom,
                    const std::wstring& text, int baseline, int px, COLORREF color = kGoldHi)
    {
        panel(left, top, right, bottom, 22, kPanel, kGold);
        textBaseline((left + right) / 2, baseline, px, text, color, false, L"微软雅黑", 1);
    }

    //【新增】DrawToast：底部一条短提示，2.8 秒后消失，不阻挡点击。
    void drawToast()
    {
        if (g_seenNotice != g_noticeSerial) {
            g_seenNotice = g_noticeSerial;
            g_toast = g_noticeText;
            g_toastUntil = static_cast<ULONGLONG>(GetTickCount()) + 2800;
        }
        if (g_toast.empty() || static_cast<ULONGLONG>(GetTickCount()) >= g_toastUntil) return;
        uiFont(26, true);
        const int tw = textwidth(g_toast.c_str());
        const int l = std::max(20, 900 - tw / 2 - 26);
        const int r = std::min(WIN_W - 20, 900 + tw / 2 + 26);
        panel(l, 832, r, 884, 22, RGB(10, 24, 36), kGold);
        textCenter(900, 841, g_toast, 26, kInk, true);
    }

    // --------------------【新增】P2 路线页动态内容 --------------------
    //【新增】eventAccent：给每种路线事件一个能区分的徽标颜色。
    COLORREF eventAccent(EventKind k)
    {
        switch (k) {
        case EventKind::Battle: return kRed;
        case EventKind::Boss: return RGB(255, 110, 169);
        case EventKind::Blessing: return kGreen;
        case EventKind::HealPool: return kCyan;
        case EventKind::Witch: return kPurple;
        case EventKind::Pandora: return RGB(255, 154, 207);
        case EventKind::Smith: return RGB(255, 171, 105);
        default: return kGoldHi;
        }
    }

    //【新增】eventGlyph：路线卡空白插画区里的大字徽记。
    const wchar_t* eventGlyph(EventKind k)
    {
        switch (k) {
        case EventKind::Shop: return L"铺";
        case EventKind::Blessing: return L"灵";
        case EventKind::Chest: return L"箱";
        case EventKind::Witch: return L"巫";
        case EventKind::HealPool: return L"泉";
        case EventKind::Bandage: return L"绷";
        case EventKind::Pandora: return L"盒";
        case EventKind::Smith: return L"铁";
        case EventKind::Battle: return L"战";
        case EventKind::Boss: return L"王";
        }
        return L"路";
    }

    //【新增】drawChoiceOverlay：P2 的路线标题、说明、徽记和底部六项真实数值。
    void drawChoiceOverlay()
    {
        static const int cx[3] = { 75, 640, 1197 };      // 1800×900 画布上的卡片左边界
        static const int cy[3] = { 186, 188, 186 };      // 卡片上边界
        static const int cw[3] = { 527, 520, 527 };      // 卡片宽
        static const int ch[3] = { 334, 330, 334 };      // 卡片高
        static const int tx[3] = { 110, 671, 1232 };     // 标题/说明的左起点
        static const int tagx[3] = { 520, 1081, 1643 };  // 右上角标签的中心 x
        static const int badgeY[3] = { 324, 325, 324 }; // 空格子里文字的中心高度
        for (int i = 0; i < 3 && i < static_cast<int>(g_routeOffers.size()); ++i) {
            const RouteOption& o = g_routeOffers[i];
            const int mid = cx[i] + cw[i] / 2;
            const int icy = badgeY[i];
            COLORREF ac = eventAccent(o.event);
            setfillcolor(RGB(27, 45, 61));
            solidcircle(mid, icy, 52);
            setlinecolor(ac); setlinestyle(PS_SOLID, 2);
            circle(mid, icy, 52); circle(mid, icy, 46);
            setlinestyle(PS_SOLID, 1);
            textCenter(mid, icy - 31, eventGlyph(o.event), 48, ac, true, L"楷体");
            textBaseline(tagx[i], 234, 23, GetRouteTag(o), kGoldHi, true, L"微软雅黑", 1);
            textBaseline(tx[i], 431, 38, GetRouteTitle(o), kInk, true, L"微软雅黑", 0);
            textBaseline(tx[i], 473, 30, GetRouteDescription(o), kInk, false, L"微软雅黑", 0);
        }
        // 走到最后，前面的路都被选完时，空着的路线框里给一句安静的提示，而不是留白。
        for (int i = static_cast<int>(g_routeOffers.size()); i < 3; ++i) {
            const int mid = cx[i] + cw[i] / 2;
            textCenter(mid, badgeY[i] - 20, L"月光照着最后的路", 22, kDim, false, L"楷体");
            textCenter(mid, badgeY[i] + 6, L"没有新的路牌了", 16, kDim);
        }
        // 底部“基础属性”六个数值（本来原型上是空格）
        textBaseline(172, 820, 39, std::to_wstring(g_run.hp) + L" / " + std::to_wstring(g_run.maxHp), kInk, true);
        textBaseline(470, 820, 35, std::to_wstring(g_run.battleMaxAp) + L" / " + std::to_wstring(g_run.battleMaxAp), kBlue, true);
        textBaseline(737, 820, 39, std::to_wstring(g_run.gold), kGoldHi, true);
        textBaseline(976, 820, 38, std::to_wstring(g_run.deck.size()) + L" 张", kInk, true);
        textBaseline(1235, 820, 36, L"Lv." + std::to_wstring(g_run.level), kPurple, true);
        textBaseline(1505, 820, 39, std::to_wstring(GetBlessingCount()) + L" / 3", kGreen, true);
    }

    // --------------------【新增】P4 村口杂货铺动态内容 --------------------
    void drawShopOverlay()
    {
        static const int xs[4] = { 481, 792, 1103, 1413 };       // 四张商品卡文字左边界（1800×900）
        static const int typeXs[4] = { 528, 839, 1150, 1460 };   // 四个商品类型标签的左边界
        static const int centers[4] = { 605, 915, 1226, 1537 }; // 四张商品卡按钮中心
        static const wchar_t* types[4] = { L"消耗品", L"攻击牌", L"遗物", L"服务" };
        static const wchar_t* names[4] = { L"疗伤药水", L"裂石斩", L"旧铜护符", L"忘忧剪" };
        static const wchar_t* desc1[4] = { L"恢复 8 点生命。", L"造成 12 点伤害，", L"每场战斗首次", L"从牌组中" };
        static const wchar_t* desc2[4] = { L"（战斗内外均可使用）", L"并施加 2 层「裂痕」。", L"受到的伤害 -2。", L"永久移除 1 张挥剑。" };
        static const int prices[4] = { 30, 45, 38, 40 };
        redrawPill(1471, 144, 1679, 191, L"金币 " + std::to_wstring(g_run.gold), 176, 25);
        for (int i = 0; i < 4; ++i) {
            textBaseline(typeXs[i], 317, 20, types[i], kDim);
            textBaseline(xs[i], 531, 32, names[i], kInk, true);
            textBaseline(xs[i], 566, 22, desc1[i], kInk);
            textBaseline(xs[i], 597, 22, desc2[i], kInk);
            if (g_run.shopSold[i]) {
                textBaseline(centers[i], 671, 28, L"已售出", kDim, false, L"微软雅黑", 1);
            } else {
                const bool afford = g_run.gold >= prices[i];
                textBaseline(centers[i], 671, 31, std::to_wstring(prices[i]) + L" 金币",
                           afford ? kGoldHi : kDim, true, L"微软雅黑", 1);
            }
        }
    }

    // --------------------【新增】P5 森林精灵的祝福动态内容 --------------------
    void drawBlessingOverlay()
    {
        static const int cxs[3] = { 387, 900, 1413 }; // 三张祝福卡的中心 x（1800×900 实际像素）
        static const wchar_t* titles[3] = { L"萤火引路", L"古树的呼吸", L"月光的庇佑" };
        static const wchar_t* line1[3] = { L"每场战斗的第一张攻击牌，", L"最大生命 +8，", L"每回合打出的第一张技能牌，" };
        static const wchar_t* line2[3] = { L"伤害 +3。", L"并立刻回复 8 点生命。", L"行动力消耗 -1。" };
        static const wchar_t* tags[3] = { L"进攻 · 常驻", L"生存 · 即刻", L"节奏 · 常驻" };
        static const wchar_t* glyphs[3] = { L"萤", L"木", L"月" };
        static const COLORREF accents[3] = { RGB(255, 212, 113), kGreen, kBlue };
        redrawPill(1451, 140, 1713, 188,
                   L"祝福栏 " + std::to_wstring(GetBlessingCount()) + L" / 3", 172, 25);
        textBaseline(900, 244, 18, L"推荐", kGoldHi, false, L"微软雅黑", 1);
        for (int i = 0; i < 3; ++i) {
            const int cx = cxs[i];
            const int cy = 379;
            setfillcolor(RGB(17, 37, 51)); solidcircle(cx, cy, 67);
            setlinecolor(accents[i]); setlinestyle(PS_SOLID, 2);
            circle(cx, cy, 67); circle(cx, cy, 53);
            setlinestyle(PS_SOLID, 1);
            textCenter(cx, cy - 36, glyphs[i], 55, accents[i], true, L"楷体");
            textBaseline(cxs[i], 506, 41, titles[i], kInk, true, L"微软雅黑", 1);
            textBaseline(cxs[i], 564, 28, line1[i], kInk, false, L"微软雅黑", 1);
            textBaseline(cxs[i], 600, 28, line2[i], kInk, false, L"微软雅黑", 1);
            textBaseline(cxs[i], 651, 21, tags[i], accents[i], true, L"微软雅黑", 1);
        }
        static const int bx[3] = { 187, 702, 1214 };   // 三个“选择此祝福”按钮的左边界
        static const int bw[3] = { 399, 396, 399 };   // 三个按钮的宽
        for (int i = 0; i < 3; ++i)
            drawButtonBox(bx[i], 673, bx[i] + bw[i], 731,
                          L"选择此祝福", 25, i == 1);
    }

    // --------------------【新增】P7 女巫夜摊动态内容 --------------------
    void drawWitchOverlay()
    {
        redrawPill(1454, 140, 1721, 188, L"金币 " + std::to_wstring(g_run.gold), 173, 25);
        // 左侧空白处放一个简单的夜摊徽记，免得面板空得发慌。
        const int cx = 256, cy = 475;
        setfillcolor(RGB(29, 24, 52)); solidcircle(cx, cy, 82);
        setlinecolor(kPurple); setlinestyle(PS_SOLID, 2); circle(cx, cy, 82); circle(cx, cy, 69); setlinestyle(PS_SOLID, 1);
        textCenter(cx, cy - 53, L"巫", 85, kPurple, true, L"楷体");
        textCenter(cx, cy + 106, L"只收金币，也收故事。", 21, kDim, false, L"楷体");

        static const int descY[4] = { 313, 444, 575, 706 };   // 四行效果说明的基线 y（实际像素）
        static const int buttonBaseY[4] = { 294, 425, 556, 687 }; // 四个升级按钮上的文字基线
        static const int prices[4] = { 30, 45, 35, 55 };
        const std::wstring lines[4] = {
            L"最大生命 " + std::to_wstring(g_run.maxHp) + L" → " + std::to_wstring(g_run.maxHp + 5) + L"，并回复 5 点生命。",
            L"战斗初始行动力 " + std::to_wstring(g_run.battleMaxAp) + L" → " + std::to_wstring(g_run.battleMaxAp + 1) + L"。",
            L"每场战斗开局额外获得 2 点护盾（当前 " + std::to_wstring(g_run.startBlock) + L"）。",
            L"每场战斗第一回合多抽 1 张牌（当前额外 +" + std::to_wstring(g_run.openingDrawBonus) + L"）。"
        };
        for (int i = 0; i < 4; ++i) {
            textBaseline(613, descY[i], 25, lines[i], kInk);
            const std::wstring label = g_run.witchSold[i] ? L"已升级" : L"花 " + std::to_wstring(prices[i]) + L" 金币";
            textBaseline(1585, buttonBaseY[i], 28, label,
                       g_run.witchSold[i] ? kDim : (g_run.gold >= prices[i] ? kGoldHi : kDim),
                       false, L"微软雅黑", 1);
        }
    }

    // --------------------【新增】P18 铁匠铺三张升级卡 --------------------
    void drawSmithOverlay()
    {
        redrawPill(1479, 140, 1676, 188, L"金币 " + std::to_wstring(g_run.gold), 173, 25);
        static const int lefts[3] = { 512, 925, 1339 };    // 三张升级卡左边界（实际像素）
        static const int rights[3] = { 894, 1308, 1721 };  // 三张升级卡右边界
        static const int bx[3] = { 534, 946, 1360 };       // 三个“花 xx 金币”按钮左边界
        static const int bxRight[3] = { 872, 1287, 1700 }; // 三个按钮右边界
        static const int ids[3] = { 0, 1, 4 };
        static const int prices[3] = { 30, 35, 40 };
        static const wchar_t* glyphs[3] = { L"剑", L"盾", L"勇" };
        static const wchar_t* l1[3] = { L"伤害 6 → 9。", L"护盾 8 → 11。", L"下一张攻击牌 +4 → +6。" };
        static const wchar_t* l2[3] = { L"费用不变，仍是 1 点行动力。", L"抽牌效果不变。", L"获得的行动力不变。" };
        static const COLORREF accents[3] = { kRed, kCyan, kGoldHi };
        for (int i = 0; i < 3; ++i) {
            const int l = lefts[i], r = rights[i];
            const int cx = (l + r) / 2;
            const int top = 235;
            const bool sold = g_run.smithSold[i] || g_run.cardLevels[ids[i]] >= 1;
            const bool afford = g_run.gold >= prices[i];
            textCenter(cx, top + 18, sold ? L"已升级" : L"可升级", 22, sold ? kDim : accents[i]);
            const int cy = top + 112;
            setfillcolor(RGB(20, 34, 49)); solidcircle(cx, cy, 52);
            setlinecolor(accents[i]); setlinestyle(PS_SOLID, 2); circle(cx, cy, 52); circle(cx, cy, 43); setlinestyle(PS_SOLID, 1);
            textCenter(cx, cy - 31, glyphs[i], 46, accents[i], true, L"楷体");
            textCenter(cx, top + 185, n_cards[ids[i]].name, 34, kInk, true, L"微软雅黑");
            textCenter(cx, top + 239, L"Lv.1 → Lv.2", 22, kPurple, true);
            textCenter(cx, top + 280, l1[i], 22, kInk);
            textCenter(cx, top + 310, l2[i], 19, kInk);
            std::wstring label = sold ? L"已升级" : (afford ? L"花 " + std::to_wstring(prices[i]) + L" 金币" : L"金币不足");
            drawButtonBox(bx[i], 644, bxRight[i], 703, label, 24, !sold && afford);
        }
    }

    // --------------------【新增】P17 潘多拉魔盒动态说明 --------------------
    void drawPandoraOverlay()
    {
        static const int rowTitleY[3] = { 278, 453, 628 }; // 三条契约标题的基线 y（实际像素）
        static const int rowEffectY[3] = { 315, 490, 665 }; // 三条祝福说明的基线 y
        static const wchar_t* limits[3] = {
            L"限制：最大生命上限 -5", L"限制：每回合少抽 1 张牌", L"限制：不能使用治疗药水"
        };
        static const wchar_t* gifts[3] = {
            L"→ 获得祝福：每场战斗第一张攻击牌伤害 +2。",
            L"→ 获得祝福：每回合额外获得 1 点行动力。",
            L"→ 获得祝福：每回合首次受到的伤害 -2。"
        };
        // 原图保留了不带数值的旧标题（如“限制：最大生命上限”），先盖掉再重写完整契约文字。
        static const int coverTop[3] = { 235, 410, 585 };
        static const int coverBottom[3] = { 348, 523, 698 };
        setfillcolor(kPanel);
        for (int i = 0; i < 3; ++i)
            solidrectangle(605, coverTop[i], 1457, coverBottom[i]);
        for (int i = 0; i < 3; ++i) {
            textBaseline(627, rowTitleY[i], 33, limits[i], kInk, true, L"微软雅黑");
            textBaseline(627, rowEffectY[i], 26, gifts[i], kInk);
        }
    }

    // --------------------【新增】P13 回血池动态数值 --------------------
    void drawHealPoolOverlay()
    {
        // P13 的 PNG 里还烤着示例 “48 / 62” 和 “泡一次：48 → ……”；
        // 先在同一块面板底色上盖住这两段旧字，再写当前真实生命，避免出现重影。
        setfillcolor(kPanel);
        solidrectangle(1153, 373, 1617, 433);
        solidrectangle(1058, 476, 1716, 525);
        textBaseline(1167, 415, 43, std::to_wstring(g_run.hp) + L" / " + std::to_wstring(g_run.maxHp), kInk, true);
        bar(1066, 438, 613, 25, g_run.hp, g_run.maxHp, kGreen);
        textBaseline(1066, 506, 23,
                   L"泡一次：" + std::to_wstring(g_run.hp) + L" → " + std::to_wstring(g_run.maxHp)
                   + L" / " + std::to_wstring(g_run.maxHp) + L"（生命直接回满）", kInk);
    }

    // --------------------【新增】P14 绷带动态数值 --------------------
    void drawBandageOverlay()
    {
        textBaseline(1122, 415, 43, std::to_wstring(g_run.hp) + L" / " + std::to_wstring(g_run.maxHp), kInk, true);
        bar(1021, 435, 658, 25, g_run.hp, g_run.maxHp, kGreen);
        const int after = std::min(g_run.maxHp, g_run.hp + 10);
        textBaseline(1021, 496, 22,
                   L"使用后：" + std::to_wstring(g_run.hp) + L" → " + std::to_wstring(after)
                   + L" / " + std::to_wstring(g_run.maxHp) + L"（消耗 1 次使用次数）", kInk);
        // 原图还留着一行静态的“可使用次数：”，用面板底色盖掉后写当前剩余次数。
        setfillcolor(kPanel);
        solidrectangle(1104, 533, 1589, 579);
        textBaseline(1111, 563, 26,
                   L"可使用次数：" + std::to_wstring(g_run.bandageUses) + L" 次（最高 2 次）", kGreen);
    }

    // --------------------【新增】P15 战斗胜利奖励数字 --------------------
    void drawVictoryOverlay()
    {
        textBaseline(766, 613, 38, L"+" + std::to_wstring(g_battleExtra.rewardGold), kGoldHi, true, L"微软雅黑", 1);
        textBaseline(1034, 613, 38, L"+" + std::to_wstring(g_battleExtra.rewardXp), kBlue, true, L"微软雅黑", 1);
    }

    // --------------------【新增】通关结局（复用 P15 位置，完全重画） --------------------
    void drawEndingScreen()
    {
        setfillcolor(RGB(8, 15, 25)); solidrectangle(0, 0, WIN_W - 1, WIN_H - 1);
        for (int i = 0; i < 110; ++i) {
            int x = (i * 541 + 137) % WIN_W;
            int y = (i * 239 + 61) % 530;
            int r = (i % 7 == 0) ? 2 : 1;
            setfillcolor(i % 5 == 0 ? kGold : RGB(90, 116, 142));
            solidcircle(x, y, r);
        }
        // 月牙：先画亮圆，再用夜色圆盖掉一角。
        setfillcolor(RGB(247, 219, 145)); solidcircle(1420, 155, 76);
        setfillcolor(RGB(8, 15, 25)); solidcircle(1452, 130, 72);
        panel(260, 35, 1540, 858, 36, RGB(15, 28, 42), kGold);
        textCenter(900, 74, L"月 圆 之 夜 · 结 局", 25, kGold, false, L"微软雅黑");
        textCenter(900, 120, L"月圆重逢", 76, kGoldHi, true, L"楷体");
        setlinecolor(kGold); setlinestyle(PS_SOLID, 2);
        line(700, 225, 1100, 225); setlinestyle(PS_SOLID, 1);
        const wchar_t* story[] = {
            L"长夜终于走到了尽头。",
            L"雾散开的时候，小屋的灯还亮着。",
            L"妈妈站在门口，像从前每一个月圆之夜那样。",
            L"“明宇，回家吧。”"
        };
        int y = 260;
        for (auto lineText : story) { textCenter(900, y, lineText, 30, kInk, false, L"楷体"); y += 55; }
        textCenter(900, 505, L"— 感谢游玩《明羽找妈妈》 —", 24, kGold, false, L"楷体");
        panel(470, 562, 1330, 652, 24, RGB(11, 23, 36), kGold);
        textCenter(900, 585, L"最终等级  Lv." + std::to_wstring(g_run.level)
            + L"   ·   金币 " + std::to_wstring(g_run.gold)
            + L"   ·   击败敌人 " + std::to_wstring(g_run.battlesWon)
            + L"   ·   牌组 " + std::to_wstring(g_run.deck.size()) + L" 张",
            25, kInk, true);
        drawButtonBox(700, 704, 1100, 776, L"回到主菜单", 30, true);
        textCenter(900, 801, L"妈妈，我找到你了。", 21, kDim, false, L"楷体");
    }

    // --------------------【新增】P3 战斗：手牌矩形与卡面 --------------------
    //【新增】handCardRect：手牌从左到右排一行，可用宽度 1200，张数多时自动缩窄。
    bool handCardRect(int index, int count, int& l, int& t, int& r, int& b)
    {
        if (count <= 0 || index < 0 || index >= count || count > HAND_COUNT) return false;
        const int areaL = 295, areaR = 1495, gap = 10, top = 590, bottom = 886;
        int w = (areaR - areaL - gap * (count - 1)) / count;
        if (w > 232) w = 232;
        const int total = w * count + gap * (count - 1);
        const int start = areaL + (areaR - areaL - total) / 2;
        l = start + index * (w + gap); r = l + w; t = top; b = bottom;
        return true;
    }

    //【新增】drawCardArtwork：把已有的 1800×900 透明底卡牌原画缩进手牌槽位。
    // 源文件是 1800×900，只有中间约 580×900 是真正不透明的卡面，其余是透明留白；
    // 所以先按原画的透明包围盒裁切，再等比例缩到手牌高度，中心对齐放到槽位里。
    // 返回 false 表示这张牌没有原画（由 drawHandCard 回退到文字卡面）。
    bool drawCardArtwork(int cardId, int l, int t, int r, int b)
    {
        if (cardId < 0 || cardId >= CARD_COUNT || !hasImage(n_cardimage[cardId])) return false;
        int sxL = 0, sxR = 0; // 原画不透明区域在 1800×900 画布上的左右边界
        switch (cardId) {
        case 5: sxL = 607; sxR = 1193; break;   // 刺伤
        case 6: sxL = 590; sxR = 1210; break;   // 神圣攻击
        case 8: sxL = 613; sxR = 1187; break;   // 圆盾
        default: return false;
        }
        const int sw = sxR - sxL, sh = 900; // 原画高度就是 900
        int dh = b - t, dw = dh * sw / sh;   // 按原比例算等比例缩小的目标宽高
        if (dw > r - l) { dw = r - l; dh = dw * sh / sw; }
        const int dx = l + (r - l - dw) / 2, dy = t + (b - t - dh) / 2;
        const DWORD* src = GetImageBuffer(&n_cardimage[cardId]);
        const DWORD* dst = GetImageBuffer(GetWorkingImage());
        if (!src || !dst) return false;
        // 每个目标像素取源图对应区域做面积平均（颜色先乘 alpha 再平均，避免透明边缘发黑），
        // 最后用 alpha 与现有画布背景混合。缓冲区像素是 0xAARRGGBB，低字节是蓝色。
        for (int y = 0; y < dh; ++y) {
            const int sy0 = y * sh / dh, sy1 = std::max(sy0 + 1, (y + 1) * sh / dh);
            for (int x = 0; x < dw; ++x) {
                const int sx0 = sxL + x * sw / dw;
                const int sx1 = std::min(sxR, std::max(sx0 + 1, sxL + (x + 1) * sw / dw));
                int aSum = 0, rSum = 0, gSum = 0, bSum = 0, cnt = 0;
                for (int sy = sy0; sy < sy1; ++sy) {
                    const DWORD* row = src + sy * 1800;
                    for (int sx = sx0; sx < sx1; ++sx) {
                        const DWORD p = row[sx];
                        const int a = static_cast<int>((p >> 24) & 0xFF);
                        aSum += a;
                        rSum += static_cast<int>((p >> 16) & 0xFF) * a;
                        gSum += static_cast<int>((p >> 8) & 0xFF) * a;
                        bSum += static_cast<int>(p & 0xFF) * a;
                        ++cnt;
                    }
                }
                if (aSum == 0) continue;
                const int alpha = aSum / cnt;
                const int sr = rSum / aSum, sg = gSum / aSum, sb = bSum / aSum;
                const int di = (dy + y) * WIN_W + dx + x;
                const DWORD d = dst[di];
                const int inv = 255 - alpha;
                const int rr = (sr * alpha + static_cast<int>((d >> 16) & 0xFF) * inv) / 255;
                const int gg = (sg * alpha + static_cast<int>((d >> 8) & 0xFF) * inv) / 255;
                const int bb = (sb * alpha + static_cast<int>(d & 0xFF) * inv) / 255;
                const_cast<DWORD*>(dst)[di] = (static_cast<DWORD>(rr) << 16)
                    | (static_cast<DWORD>(gg) << 8) | static_cast<DWORD>(bb);
            }
        }
        return true;
    }

    //【新增】drawHandCard：画一张手牌（类型色、费用圆、卡名、徽记、说明）；文字随牌宽自适应。
    void drawHandCard(int l, int t, int r, int b, int cardId)
    {
        if (cardId < 0 || cardId >= CARD_COUNT) return;
        const CARDinfo& c = n_cards[cardId];
        const int w = r - l, cx = (l + r) / 2;
        COLORREF fill, accent;
        switch (c.kind) {
        case CardKind::Attack: fill = RGB(57, 28, 37); accent = RGB(255, 139, 121); break;
        case CardKind::Skill: fill = RGB(14, 48, 60); accent = kCyan; break;
        case CardKind::Power: fill = RGB(43, 30, 69); accent = kPurple; break;
        case CardKind::Curse: fill = RGB(44, 19, 29); accent = RGB(255, 110, 160); break;
        default: fill = kPanel; accent = kGold; break;
        }
        const int cost = GetCardCost(cardId);
        const bool playable = c.kind != CardKind::Curse && n_battle.player.ap() >= cost && n_battle.result == 0;
        if (drawCardArtwork(cardId, l, t, r, b)) {
            // 这三张是用户给的 1800×900 透明底原画：原画自带牌名、说明、插画，
            // 只额外叠加本作的费用圆和“付不起”的灰色提示，不再重复画一遍文字。
            setfillcolor(playable ? accent : RGB(80, 78, 77));
            solidcircle(l + 29, t + 32, 19);
            setlinecolor(kGoldHi); setlinestyle(PS_SOLID, 2);
            circle(l + 29, t + 32, 19); setlinestyle(PS_SOLID, 1);
            textCenter(l + 29, t + 15, std::to_wstring(cost), 25, RGB(20, 18, 18), true);
            return;
        }
        panel(l + 1, t, r - 1, b, 17, fill, playable ? accent : kDim);
        // 费用：圆形徽章；付不起时变成灰色。
        setfillcolor(playable ? accent : RGB(80, 78, 77));
        solidcircle(l + 29, t + 32, 19);
        setlinecolor(kGoldHi); setlinestyle(PS_SOLID, 2); circle(l + 29, t + 32, 19); setlinestyle(PS_SOLID, 1);
        textCenter(l + 29, t + 15, std::to_wstring(cost), 25, RGB(20, 18, 18), true);
        const int titlePx = (w >= 225) ? 28 : (w >= 205 ? 24 : 22);
        textCenter(cx, t + 14, c.name, titlePx, kInk, true, L"微软雅黑");
        textRight(r - 10, t + 61, GetCardKindName(c.kind), 16, accent, true);
        // 徽记方框 + 职业相关的大字
        const int medTop = t + 88;
        panel(cx - 28, medTop, cx + 28, medTop + 54, 16, RGB(17, 29, 44), accent);
        std::wstring glyph(1, c.name[0]);
        textCenter(cx, medTop + 6, glyph, 35, accent, true, L"楷体");
        const int descPx = (w >= 225) ? 26 : (w >= 205 ? 23 : 21);
        textBlockCenter(cx, t + 151, w - 14, GetCardEffectText(cardId), descPx, 29, kInk, true);
        if (g_run.cardLevels[cardId] >= 1)
            textCenter(cx, b - 31, L"✦ 已打磨 ✦", 18, kGoldHi, true);
        if (!playable && c.kind != CardKind::Curse)
            textCenter(cx, b - 31, L"行动力不足", 18, kRed, true);
    }

    //【新增】drawBattleOverlay：P3 重画玩家/敌人 HUD、意图、护盾、手牌、牌数与日志。
    void drawBattleOverlay()
    {
        const Player& p = n_battle.player;
        const Enemy& e = n_battle.enemy;

        // ---------- 左上玩家状态（整块重画，遮住原图示例 48/62） ----------
        panel(30, 18, 552, 130, 24, kPanel, kGold);
        setfillcolor(RGB(30, 60, 78)); solidcircle(72, 74, 26);
        setlinecolor(kGold); circle(72, 74, 26);
        textCenter(72, 56, L"月", 29, kGoldHi, true, L"楷体");
        textLeft(108, 28, L"小明宇", 32, kInk, true, L"微软雅黑");
        textLeft(300, 36, L"寻母者  Lv." + std::to_wstring(g_run.level), 22, kInk);
        textRight(532, 64, std::to_wstring(p.hp()) + L" / " + std::to_wstring(p.maxHp()), 28, kInk, true);
        bar(108, 82, 300, 18, p.hp(), p.maxHp(), kGreen);
        textRight(532, 101, L"护盾 " + std::to_wstring(p.block()), 21, kBlue);

        // ---------- 中上回合牌 ----------
        panel(792, 22, 1024, 118, 20, kPanel, kGold);
        textCenter(908, 28, L"第 " + std::to_wstring(n_battle.turn) + L" 回合", 28, kInk, true);
        textCenter(908, 77, L"月圆之夜", 20, kDim);

        // ---------- 右上敌人状态 ----------
        panel(1085, 18, 1685, 130, 24, kPanel, kGold);
        textCenter(1385, 28, e.name(), 28, kInk, true, L"微软雅黑");
        bar(1140, 84, 380, 18, e.hp(), e.maxHp(), kRed);
        textRight(1670, 64, std::to_wstring(e.hp()) + L" / " + std::to_wstring(e.maxHp()), 26, kInk, true);
        std::wstring es = L"";
        if (e.block() > 0) es += L"护盾 " + std::to_wstring(e.block()) + L"   ";
        if (g_battleExtra.enemyRift > 0) es += L"裂痕 ×" + std::to_wstring(g_battleExtra.enemyRift);
        if (!es.empty()) textLeft(1140, 103, es, 20, kRed, true);
        if (g_battleExtra.bossBattle) textRight(1670, 103, L"首领", 20, RGB(255, 110, 169), true);

        // ---------- 敌人意图 ----------
        const MoveInfo& mv = n_battle.enemy.currentMove();
        std::wstring intent = L"意图：" + std::wstring(mv.name);
        if (mv.damage > 0) intent += L"  " + std::to_wstring(mv.damage) + L" 伤害";
        if (mv.block > 0) intent += L"  " + std::to_wstring(mv.block) + L" 护盾";
        if (mv.damage == 0 && mv.block == 0) intent += L"  蓄势";
        panel(1120, 143, 1650, 200, 26, kPanel, kGold);
        textCenter(1385, 152, intent, 26, kGoldHi, true);

        // ---------- 敌人立绘：用圆形徽记 + 名字首字，简洁但有存在感 ----------
        static const COLORREF eAccent[ENEMY_COUNT] = { kGoldHi, kBlue, RGB(255, 163, 115), kPurple, RGB(255, 118, 174) };
        const int idx = std::clamp(g_battleExtra.enemyIndex, 0, ENEMY_COUNT - 1);
        const int ecx = 1385, ecy = 344;
        setfillcolor(RGB(25, 30, 45)); solidcircle(ecx, ecy, 108);
        setlinecolor(eAccent[idx]); setlinestyle(PS_SOLID, 3); circle(ecx, ecy, 108); setlinestyle(PS_SOLID, 1);
        setlinecolor(kGold); circle(ecx, ecy, 95);
        std::wstring eg = e.name().substr(0, 1);
        uiFont(96, true, L"楷体");
        settextcolor(eAccent[idx]);
        outtextxy(ecx - textwidth(eg.c_str()) / 2, ecy - 64, eg.c_str());
        textCenter(ecx, ecy + 124, e.name(), 24, kInk);

        // ---------- 玩家护盾气泡（盖住原图的静态“护盾 8”） ----------
        panel(186, 365, 315, 401, 18, kPanel, kCyan);
        textBaseline(250, 391, 23, L"护盾 " + std::to_wstring(p.block()), kBlue, true, L"微软雅黑", 1);

        // ---------- 左下行动力圆形 + 抽牌/弃牌计数 ----------
        const int acx = 121, acy = 794;
        setfillcolor(kPanel); solidcircle(acx, acy, 66);
        setlinecolor(kGold); setlinestyle(PS_SOLID, 2); circle(acx, acy, 66); circle(acx, acy, 56); setlinestyle(PS_SOLID, 1);
        textCenter(acx, acy - 45, L"行动力", 20, kInk);
        textCenter(acx, acy - 18, std::to_wstring(p.ap()) + L" / " + std::to_wstring(p.maxAP()), 30, kInk, true);
        setfillcolor(RGB(11, 22, 34));
        solidrectangle(228, 779, 444, 840);
        textLeft(239, 785, L"牌库 " + std::to_wstring(cardsdeck.size()), 23, kInk);
        setfillcolor(RGB(11, 22, 34));
        solidrectangle(1592, 790, 1744, 840);
        textLeft(1603, 796, L"弃牌 " + std::to_wstring(discard.size()), 23, kInk);

        // ---------- 最近一条战斗日志 + 操作提示 ----------
        if (!n_battle.logs.empty()) {
            std::wstring last = n_battle.logs.back();
            if (last.size() > 44) last = last.substr(0, 43) + L"…";
            textCenter(900, 537, last, 21, kInk);
        }
        textCenter(900, 565, L"点击手牌出牌  ·  空格结束回合  ·  Esc 暂停", 19, kDim);

        // ---------- 手牌 ----------
        const int cnt = n_battle.handcount;
        for (int i = 0; i < cnt; ++i) {
            int l, t, r, b;
            if (handCardRect(i, cnt, l, t, r, b))
                drawHandCard(l, t, r, b, n_battle.hand[i]);
        }
        if (cnt == 0)
            textCenter(900, 650, L"手牌用完了，按空格结束回合吧。", 26, kDim);
    }
}

// ============================================================================
// 原有基础绘图封装（保留原签名；内部仍给旧接口兼容使用）
// ============================================================================
rect makerect(int x, int y, int w, int h) { return { x, y, w, h }; }
bool inside(const rect& r, int x, int y)
{ return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h; }

void setfont(int size, bool bold)
{
    settextstyle(size, 0, L"微软雅黑", 0, 0, bold ? FW_BOLD : FW_NORMAL, false, false, false);
    setbkmode(TRANSPARENT);
}

void drawFrame(const rect& r, COLORREF color)
{
    setlinecolor(color); setlinestyle(PS_SOLID, 2);
    roundrect(r.x, r.y, r.x + r.w - 1, r.y + r.h - 1, 18, 18);
    setlinestyle(PS_SOLID, 1);
}

void drawtext(int x, int y, std::wstring& s, int size, COLORREF color, bool bold)
{
    setfont(size, bold); settextcolor(color); outtextxy(x, y, s.c_str());
}

void drawlines(int x, int y, std::wstring& s, int size, int lineHeight, COLORREF color, bool bold)
{
    setfont(size, bold); settextcolor(color);
    std::wstring line;
    for (wchar_t ch : s) {
        if (ch == L'\r') continue;
        if (ch == L'\n') { outtextxy(x, y, line.c_str()); line.clear(); y += lineHeight; }
        else line += ch;
    }
    if (!line.empty()) outtextxy(x, y, line.c_str());
}

void drawCharacterStatus(const Character& character, int x, int y, int lineHeight)
{
    std::wstring state = const_cast<Character&>(character).statusline();
    if (state.empty()) {
        state = L"生命 " + std::to_wstring(character.hp()) + L" / "
              + std::to_wstring(character.maxHp()) + L"    护盾 "
              + std::to_wstring(character.block());
    }
    drawlines(x, y, state, 20, lineHeight, text, false);
}

void drawbutton(const rect& r, std::wstring& s, int size)
{
    setfont(size, true); settextcolor(textshin);
    outtextxy(r.x + (r.w - textwidth(s.c_str())) / 2,
              r.y + (r.h - textheight(s.c_str())) / 2, s.c_str());
}

// 原有：从 assets/page/ 加载 21 张 1800×900 原型页（兼容 VS 调试/直接运行 exe 的不同工作目录）。
bool Loadimages()
{
    static const wchar_t* roots[] = {
        L"assets/page/", L"小明找妈妈/assets/page/", L"../assets/page/",
        L"../../小明找妈妈/assets/page/", L"../../../小明找妈妈/assets/page/"
    };
    bool allLoaded = true;
    for (int i = 0; i < PAGEIMAGE_COUNT; ++i) {
        if (PAGE_FILE[i] == nullptr) continue;
        std::wstring full = PAGE_FILE[i];
        const std::size_t slash = full.find_last_of(L"\\/");
        const std::wstring leaf = (slash == std::wstring::npos) ? full : full.substr(slash + 1);
        bool loaded = false;
        for (const wchar_t* root : roots) {
            const std::wstring candidate = std::wstring(root) + leaf;
            loadimage(&n_pageimage[i], candidate.c_str(), 0, 0, false);
            if (hasImage(n_pageimage[i])) { loaded = true; break; }
        }
        if (!loaded) allLoaded = false;
    }
    //【新增】加载三张已有的 1800×900 透明底卡牌原画（刺伤/神圣攻击/圆盾）。
    // 素材本身已经是 1800×900，不需要在运行时先拉伸成别的尺寸；画到手牌槽位时才做裁切显示。
    static const int cardArtIds[3] = { 5, 6, 8 };
    static const wchar_t* cardArtNames[3] = {
        L"刺伤-1800x900-透明底.png",
        L"神圣攻击-1800x900-透明底.png",
        L"圆盾-1800x900-透明底.png"
    };
    static const wchar_t* cardRoots[] = {
        L"assets/card/", L"小明找妈妈/assets/card/", L"../assets/card/",
        L"../../小明找妈妈/assets/card/", L"../../../小明找妈妈/assets/card/"
    };
    for (int i = 0; i < 3; ++i) {
        bool loaded = false;
        for (const wchar_t* root : cardRoots) {
            const std::wstring candidate = std::wstring(root) + cardArtNames[i];
            loadimage(&n_cardimage[cardArtIds[i]], candidate.c_str(), 0, 0, false);
            if (hasImage(n_cardimage[cardArtIds[i]])) { loaded = true; break; }
        }
        if (!loaded) allLoaded = false;
    }
    return allLoaded;
}

// 原有音乐桩（素材未接）：保留函数，稍后可在这里接 PlaySound。
bool startbattlemusic(std::wstring& path) { (void)path; return false; }
void stopbattlemusic() {}
void judgebattlemusic() {}

wchar_t* stagekindname(Stagetype type)
{
    static wchar_t smallName[] = L"小怪";
    static wchar_t bossName[] = L"Boss";
    static wchar_t shopName[] = L"商店";
    static wchar_t rewardName[] = L"奖励";
    static wchar_t unknownName[] = L"未知";
    switch (type) {
    case STAGE_SMALL: return smallName;
    case STAGE_BOSS: return bossName;
    case STAGE_SHOP: return shopName;
    case STAGE_REWARD: return rewardName;
    default: return unknownName;
    }
}

/*
 * ============================================================================
 * 【新增】showPrototypePage(Page page)：按 Page 枚举把一张完整的 1800×900 原型页面图
 *          直接贴到当前 1800×900 的窗口上，作为这一帧画面的背景。
 * ----------------------------------------------------------------------------
 * 一、它是干什么的
 *   这个函数只做一件事：“看当前是哪一页，把那一页画好的整张 PNG 背景图贴出来”。
 *   游戏每一帧的主要绘制顺序是：清屏 → showPrototypePage(n_page) 贴整页底图 →
 *   再叠动态数值、路线卡文字、敌人意图、手牌、按钮和提示条。所以它是所有动态内容的
 *   底板：没有它，画面上只剩文字和色块，会很乱；有它，点击框、文字和原型底图才能对齐。
 *   它不负责修改任何游戏规则（血量、金币等都在 service 层），也不负责绘制动态文字。
 *
 * 二、参数、返回值、static 的含义
 *   page：Page 枚举，表示要展示哪一个页面（如 PAGE_MENU、PAGE_CHOICE、PAGE_BATTLE 等）。
 *   返回 void：调用方只关心“图已经贴好”，不需要返回值。static 表示这个函数只在本
 *   view.cpp 文件内部可见，不暴露给其他文件，避免与别的文件里的同名函数冲突。
 *
 * 三、里面的算法和每一步为什么这样写
 *   1. 先用 static_cast<int>(page) 把枚举转为整数 idx，因为 n_pageimage 数组和
 *      PAGE_FILE 数组都用整数下标访问。
 *   2. 做 idx>=0 && idx<PAGEIMAGE_COUNT 的边界检查，防止非法页面值导致数组越界；
 *      PAGEIMAGE_COUNT=23 包含 21 张原型页和 PAGE_CLASS/PAGE_MESSAGE 两个旧版保底槽位。
 *   3. 用 hasImage(n_pageimage[idx]) 判断图片是否已经存在。它的实现是 getwidth()>0
 *      且 getheight()>0，因为 EasyX 的 loadimage 在文件找不到或格式有问题时不会抛异常，
 *      只会留下一张宽高为 0 的空 IMAGE。提前判断可避免贴一张坏图或程序崩溃。
 *   4. 图片有效时执行 putimage(0, 0, &n_pageimage[idx])：把整张 1800×900 页面图按
 *      左上角 (0,0) 原尺寸复制到当前绘图设备。之所以不在这里缩放，是因为页面素材本来
 *      就统一成 1800×900，动态坐标、点击坐标也全部是 1800×900，1 像素对 1 像素最清晰。
 *   5. 图片不是在每帧从硬盘读取的：Loadimages() 已在启动时把 21 张 PNG 读进 n_pageimage。
 *      所以本函数每帧只做一次内存中的位图块拷贝，速度很快，能保持约 60 帧刷新。
 *   6. 若图片没有加载成功（通常是从错误工作目录启动、文件被移走）或页面是旧版的
 *      PAGE_CLASS/PAGE_MESSAGE（PAGE_FILE 里是 nullptr），就进入保底分支：先
 *      cleardevice() 清掉上一帧残影，再 setbkmode(TRANSPARENT) 设透明文字背景，
 *      settextstyle/settextcolor 设字体与颜色，用 outtextxy 显示“页面素材未加载”和
 *      更详细原因。旧版页会提示“七页骨架遗留”，其他页提示检查 assets/page 路径。
 *      这样即使素材缺失，玩家也能知道是文件问题，而不是看到黑屏不知道发生了什么。
 * ============================================================================
 */
static void showPrototypePage(Page page)
{
    const int idx = static_cast<int>(page);
    if (idx >= 0 && idx < PAGEIMAGE_COUNT && hasImage(n_pageimage[idx])) {
        putimage(0, 0, &n_pageimage[idx]);
        return;
    }
    cleardevice();
    setbkmode(TRANSPARENT);
    settextstyle(30, 0, L"微软雅黑", 0, 0, FW_BOLD, false, false, false);
    settextcolor(RGB(239, 224, 189));
    outtextxy(64, 70, L"页面素材未加载");
    settextstyle(22, 0, L"微软雅黑", 0, 0, FW_NORMAL, false, false, false);
    std::wstring detail = (idx == static_cast<int>(PAGE_CLASS) || idx == static_cast<int>(PAGE_MESSAGE))
        ? L"这是旧版七页骨架留下的页面，18页原型中没有这两页。"
        : L"请确认 assets/page/ 的 PNG 位于程序工作目录（或 exe 同级目录）并能被 Loadimages() 找到。";
    outtextxy(64, 135, detail.c_str());
}

// 旧版按函数名分开的入口保留，内部统一回退到背景页（新 main 只调用 drawpage）。
void drawmenu() { showPrototypePage(PAGE_MENU); }
void drawclasspage() { showPrototypePage(PAGE_CLASS); }
void drawchoicepage() { showPrototypePage(PAGE_CHOICE); }
void drawvolumepage() { showPrototypePage(PAGE_VOLUME); }
void drawbattlepage() { showPrototypePage(PAGE_BATTLE); }
void drawdefeatpage() { showPrototypePage(PAGE_DEFEAT); }

// ============================================================================
// drawpage：先铺背景，再按页面叠加动态内容，最后画提示条。
// ============================================================================
void drawpage()
{
    //【本次调整】不再切换到离屏画布，直接在当前 1800×900 窗口上绘制。
    cleardevice();
    if (n_page == PAGE_VICTORY && g_run.finished) {
        drawEndingScreen();
    } else {
        showPrototypePage(n_page);
        switch (n_page) {
        case PAGE_CHOICE: drawChoiceOverlay(); break;
        case PAGE_BATTLE: drawBattleOverlay(); break;
        case PAGE_SHOP: drawShopOverlay(); break;
        case PAGE_BLESSING: drawBlessingOverlay(); break;
        case PAGE_WITCH: drawWitchOverlay(); break;
        case PAGE_SMITH: drawSmithOverlay(); break;
        case PAGE_PANDORA: drawPandoraOverlay(); break;
        case PAGE_HEALPOOL: drawHealPoolOverlay(); break;
        case PAGE_BANDAGE: drawBandageOverlay(); break;
        case PAGE_VICTORY: drawVictoryOverlay(); break;
        default: break;
        }
    }
    drawToast();
    FlushBatchDraw(); // 把本帧直接画到窗口的内容从 EasyX 后备缓冲提交到屏幕
}

// ============================================================================
// handleclick：所有可点击区域均直接用 1800×900 实际鼠标坐标。
// 与旧版不同，这里不再在入口二次缩小坐标（旧 main 的 clickDesign + 旧 handleclick 会缩放两次）。
// ============================================================================
bool handleclick(int x, int y)
{
    switch (n_page) {
    case PAGE_MENU:
        if (hitRect1800(x, y, 1058, 229, 1676, 331)) { startGame(); }
        else if (hitRect1800(x, y, 1056, 349, 1678, 418)) { continueGame(); }
        else if (hitRect1800(x, y, 1056, 439, 1358, 508)) { g_helpReturn = PAGE_MENU; n_page = PAGE_HELP; }
        else if (hitRect1800(x, y, 1375, 439, 1678, 508)) { n_page = PAGE_TEAM; }
        else if (hitRect1800(x, y, 1056, 524, 1358, 593)) { g_settingsReturn = PAGE_MENU; n_page = PAGE_VOLUME; }
        else if (hitRect1800(x, y, 1375, 524, 1678, 593)) {
            notice(L"卡牌图鉴：本作共有15种牌；战斗中点击手牌即可查看效果。");
        }
        else if (hitRect1800(x, y, 1056, 651, 1678, 719)) { g_exitReturn = PAGE_MENU; n_page = PAGE_EXIT_CONFIRM; }
        break;

    case PAGE_CHOICE: {
        if (hitRect1800(x, y, 1540, 33, 1731, 90)) { g_pauseReturn = PAGE_CHOICE; n_page = PAGE_PAUSE; break; }
        static const int rx[3] = { 75, 640, 1197 }, ry[3] = { 186, 188, 186 };
        static const int rw[3] = { 527, 520, 527 }, rh[3] = { 334, 330, 334 };
        for (int i = 0; i < static_cast<int>(g_routeOffers.size()); ++i)
            if (hitRect1800(x, y, rx[i], ry[i], rx[i] + rw[i], ry[i] + rh[i])) { chooseStage(i); break; }
        break;
    }

    case PAGE_BATTLE: {
        if (hitRect1800(x, y, 1682, 23, 1766, 138)) { g_pauseReturn = PAGE_BATTLE; n_page = PAGE_PAUSE; break; }
        if (hitRect1800(x, y, 1502, 728, 1727, 805)) { endTurn(); break; }
        for (int i = 0; i < n_battle.handcount; ++i) {
            int l, t, r, b;
            if (handCardRect(i, n_battle.handcount, l, t, r, b)
                && clickIn(x, y, l, t, r - l, b - t)) { playCard(i); break; }
        }
        break;
    }

    case PAGE_SHOP:
        if (hitRect1800(x, y, 63, 36, 224, 90)) returnToRoute();
        else if (hitRect1800(x, y, 480, 701, 731, 758)) buyShopItem(0);
        else if (hitRect1800(x, y, 792, 700, 1041, 758)) buyShopItem(1);
        else if (hitRect1800(x, y, 1101, 701, 1353, 758)) buyShopItem(2);
        else if (hitRect1800(x, y, 1412, 701, 1664, 758)) buyShopItem(3);
        break;

    case PAGE_BLESSING:
        if (hitRect1800(x, y, 63, 36, 224, 90)) returnToRoute();
        else if (hitRect1800(x, y, 187, 673, 586, 731)) takeBlessing(0);
        else if (hitRect1800(x, y, 702, 671, 1098, 731)) takeBlessing(1);
        else if (hitRect1800(x, y, 1214, 673, 1613, 731)) takeBlessing(2);
        break;

    case PAGE_CHEST:
        if (hitRect1800(x, y, 63, 36, 224, 90)) returnToRoute();
        else if (hitRect1800(x, y, 1063, 655, 1358, 728)) openChest();
        else if (hitRect1800(x, y, 1374, 656, 1680, 728)) returnToRoute();
        break;

    case PAGE_WITCH:
        if (hitRect1800(x, y, 63, 36, 224, 90) || hitRect1800(x, y, 1529, 751, 1723, 805)) returnToRoute();
        else if (hitRect1800(x, y, 1479, 253, 1690, 318)) buyWitchUpgrade(0);
        else if (hitRect1800(x, y, 1478, 385, 1692, 449)) buyWitchUpgrade(1);
        else if (hitRect1800(x, y, 1478, 516, 1692, 580)) buyWitchUpgrade(2);
        else if (hitRect1800(x, y, 1478, 648, 1692, 711)) buyWitchUpgrade(3);
        break;

    case PAGE_VOLUME:
        if (hitRect1800(x, y, 63, 36, 224, 90) || hitRect1800(x, y, 1246, 740, 1432, 801))
            n_page = g_settingsReturn;
        break;

    case PAGE_HELP:
        if (hitRect1800(x, y, 63, 36, 224, 90)) n_page = g_helpReturn;
        break;

    case PAGE_TEAM:
        if (hitRect1800(x, y, 63, 36, 224, 90)) n_page = PAGE_MENU;
        break;

    case PAGE_LEVELUP:
        if (hitRect1800(x, y, 159, 661, 572, 715)) chooseLevelReward(0);
        else if (hitRect1800(x, y, 695, 660, 1105, 715)) chooseLevelReward(1);
        else if (hitRect1800(x, y, 1228, 661, 1641, 715)) chooseLevelReward(2);
        break;

    case PAGE_HEALPOOL:
        if (hitRect1800(x, y, 63, 36, 224, 90) || hitRect1800(x, y, 1065, 634, 1680, 690)) returnToRoute();
        else if (hitRect1800(x, y, 1066, 540, 1679, 613)) useHealPool();
        break;

    case PAGE_BANDAGE:
        if (hitRect1800(x, y, 63, 36, 224, 90) || hitRect1800(x, y, 1020, 701, 1680, 758)) returnToRoute();
        else if (hitRect1800(x, y, 1021, 610, 1679, 683)) useBandage();
        break;

    case PAGE_VICTORY:
        if (g_run.finished) {
            if (x >= 700 && x <= 1100 && y >= 704 && y <= 776) showMenu();
        } else if (hitRect1800(x, y, 591, 640, 1209, 713)) victoryContinue();
        else if (hitRect1800(x, y, 589, 729, 1211, 783)) showMenu();
        break;

    case PAGE_DEFEAT:
        if (hitRect1800(x, y, 605, 500, 1195, 573)) retryBattle();
        else if (hitRect1800(x, y, 603, 589, 1197, 645)) showMenu();
        break;

    case PAGE_PANDORA:
        if (hitRect1800(x, y, 63, 36, 224, 90) || hitRect1800(x, y, 1529, 749, 1723, 805)) returnToRoute();
        else if (hitRect1800(x, y, 1477, 269, 1693, 336)) signPandora(0);
        else if (hitRect1800(x, y, 1475, 445, 1695, 511)) signPandora(1);
        else if (hitRect1800(x, y, 1475, 620, 1695, 686)) signPandora(2);
        break;

    case PAGE_SMITH: {
        if (hitRect1800(x, y, 63, 36, 224, 90)) returnToRoute();
        static const int bx[3] = { 534, 946, 1360 }, bxRight[3] = { 872, 1287, 1700 };
        for (int i = 0; i < 3; ++i)
            if (hitRect1800(x, y, bx[i], 644, bxRight[i], 703)) { upgradeAtSmith(i); break; }
        break;
    }

    case PAGE_PAUSE:
        if (hitRect1800(x, y, 627, 398, 1167, 468)) n_page = g_pauseReturn;
        else if (hitRect1800(x, y, 595, 484, 890, 540)) { g_settingsReturn = PAGE_PAUSE; n_page = PAGE_VOLUME; }
        else if (hitRect1800(x, y, 907, 484, 1202, 540)) { g_helpReturn = PAGE_PAUSE; n_page = PAGE_HELP; }
        else if (hitRect1800(x, y, 626, 556, 1169, 613)) showMenu();
        else if (hitRect1800(x, y, 773, 616, 1027, 669)) { g_exitReturn = PAGE_PAUSE; n_page = PAGE_EXIT_CONFIRM; }
        break;

    case PAGE_EXIT_CONFIRM:
        if (hitRect1800(x, y, 600, 499, 879, 560)) n_page = g_exitReturn;
        else if (hitRect1800(x, y, 897, 498, 1201, 560)) n_page = PAGE_EXIT_END;
        break;

    case PAGE_EXIT_END:
        return false; // E2 任意点击都关闭窗口
    default:
        break;
    }
    return true;
}

// ============================================================================
// handleKeyDown（【新增】）：keyboard 也走同一套状态机
//   返回 false 表示请求 main 退出；返回 true 表示继续。
// ============================================================================
bool handleKeyDown(int keyCode)
{
    if (keyCode == VK_ESCAPE) {
        switch (n_page) {
        case PAGE_MENU: g_exitReturn = PAGE_MENU; n_page = PAGE_EXIT_CONFIRM; return true;
        case PAGE_CHOICE:
        case PAGE_BATTLE: g_pauseReturn = n_page; n_page = PAGE_PAUSE; return true;
        case PAGE_PAUSE: n_page = g_pauseReturn; return true;
        case PAGE_VOLUME: n_page = g_settingsReturn; return true;
        case PAGE_HELP: n_page = g_helpReturn; return true;
        case PAGE_EXIT_CONFIRM: n_page = g_exitReturn; return true;
        case PAGE_EXIT_END: return false;
        case PAGE_VICTORY:
            if (g_run.finished) { showMenu(); return true; }
            break;
        case PAGE_LEVELUP: return true;
        case PAGE_DEFEAT: return true; // 失败页只能用按钮“从存档重来/返回主菜单”，Esc 不跳过
        default: returnToRoute(); return true;
        }
        return true;
    }
    if (keyCode == VK_RETURN) {
        if (n_page == PAGE_MENU) startGame();
        else if (n_page == PAGE_VICTORY) victoryContinue();
        else if (n_page == PAGE_DEFEAT) retryBattle(); // 失败页回车 = 从存档重来
        else if (n_page == PAGE_EXIT_CONFIRM) n_page = PAGE_EXIT_END;
        return true;
    }
    if (keyCode == VK_SPACE) {
        if (n_page == PAGE_BATTLE) endTurn();
        else if (n_page == PAGE_PAUSE) n_page = g_pauseReturn;
        else if (n_page == PAGE_VICTORY) victoryContinue();
        return true;
    }
    // 【新增】战斗中按 1~8 直接出对应手牌，不用鼠标也能玩。
    if (n_page == PAGE_BATTLE && keyCode >= '1' && keyCode <= '8') {
        int i = keyCode - '1';
        if (i < n_battle.handcount) playCard(i);
        return true;
    }
    // 【新增】P2 按 1/2/3 直接选路线。
    if (n_page == PAGE_CHOICE && keyCode >= '1' && keyCode <= '3') {
        int i = keyCode - '1';
        if (i < static_cast<int>(g_routeOffers.size())) chooseStage(i);
        return true;
    }
    // 【新增】结局画面按 Enter 返回主菜单已经在上面处理；其他键忽略。
    return true;
}
