//【本次调整】声明 Windows 目标版本，让 SetProcessDPIAware 的声明可见（必须放在包含 windows.h 之前）。
#ifndef WINVER
#define WINVER 0x0A00
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#define NOMINMAX
#include "view.h"
#include "service.h"
#include <graphics.h>
#include <windows.h>

// ============================================================================
//  main 层：窗口、消息循环、每帧重绘。
//  规则在 service，绘制与命中在 view（沿用 github shh-framework 的分层）。
//  可玩版本的修改都标有【新增】/【修复】，方便对照原架构。
//  【本次调整】不再使用 initViewport 和离屏缩放：
//  窗口固定为设计分辨率 1800×900，所有图形直接画到窗口上，
//  鼠标坐标也直接就是 1800×900 的设计坐标。
// ============================================================================

int main()
{
    //【本次调整】让程序自己处理高 DPI 缩放。
    // 如果不加这一句，当 Windows 显示缩放是 125%/150% 时，系统会先把程序看到的分辨率
    // 虚拟成 1280×720 左右，initgraph(1800, 900) 开不出完整的 1800×900 窗口，
    // 画面右边和下边就会被裁掉。必须在 initgraph 创建窗口之前调用，而且只需调用一次。
    SetProcessDPIAware();

    //【本次调整】固定打开 1800×900 的窗口，不再按屏幕大小改变窗口，也不再缩放画面。
    initgraph(1800, 900);
    SetWindowTextW(GetHWnd(), L"明羽找妈妈 · 月圆之夜");
    setbkmode(TRANSPARENT);

    Loadimages();
    serviceInit();
    BeginBatchDraw(); // 双缓冲：drawpage 末尾会 FlushBatchDraw 提交本帧画面

    ExMessage msg;
    bool running = true;
    while (running && IsWindow(GetHWnd())) {
        while (peekmessage(&msg, EX_MOUSE | EX_KEY)) {
            if (msg.message == WM_LBUTTONDOWN) {
                //【本次调整】窗口固定 1800×900，鼠标坐标直接就是设计坐标，不需要换算。
                if (!handleclick(msg.x, msg.y)) { running = false; break; }
            } else if (msg.message == WM_KEYDOWN) {
                //【新增】Esc 暂停/返回、Enter 确认、空格结束回合、数字键选牌或选路。
                if (!handleKeyDown(msg.vkcode)) { running = false; break; }
            }
        }
        if (!running) break;
        drawpage(); // 直接画到 1800×900 的窗口上，内部末尾提交本帧画面
        Sleep(16);
    }
    EndBatchDraw();
    closegraph();
    return 0;
}
