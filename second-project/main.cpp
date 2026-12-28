#define NOMINMAX  //防止命名冲突min、max
#ifndef WINVER
#define WINVER 0x0A00  // 按windows10的规则提供函数
#endif                  // 防止重复设置
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif



#include "view.h"
#include "service.h"
#include <graphics.h>
#include <windows.h>

int main() {
    /*大致思路：利用, initgraph, serviceinit初始化资源
      在while循环中，先用handleclick判断是否点了退出，没点就往下走，点了直接返回
      然后不管点到哪里，都去执行drawpage，当然这样肯定会闪烁强烈
      所以用批量绘制去解决闪烁
     

    */
   
    //让程序自己处理高 DPI，否则 150 % 缩放时 1800×900 的窗口会被系统限制。
        SetProcessDPIAware();

    initgraph(1800, 900);
    SetWindowTextW(GetHWnd(), L"明羽找妈妈 · 月圆之夜");
    setbkmode(TRANSPARENT);

    Loadimages();
    serviceInit();
    BeginBatchDraw(); // 批量绘制

    ExMessage msg;
    bool running = true;
    while (running && IsWindow(GetHWnd())) {
        while (peekmessage(&msg, EX_MOUSE | EX_KEY)) {
            if (msg.message == WM_LBUTTONDOWN) {
                if (!handleclick(msg.x, msg.y)) {
                    running = false;
                    break;
                }
            }
            else if (msg.message == WM_KEYDOWN && msg.vkcode == VK_ESCAPE) {
                running = false;
                break;
            }
        }
        if (!running) break;
        drawpage();
        Sleep(16);
    }

    EndBatchDraw();
    closegraph();
    return 0;
}