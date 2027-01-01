#define _WIN32_WINNT 0x0601
#define WINVER 0x0601
#include "view.h"
#include "service.h"
#include <Windows.h>

int main() {
    /*大致思路：利用, initgraph, serviceinit初始化资源
      在while循环中，先用handleclick判断是否点了退出，没点就往下走，点了直接返回
      然后不管点到哪里，都去执行drawpage，当然这样肯定会闪烁强烈
      所以用批量绘制去解决闪烁
      


    */
    SetProcessDPIAware();
    initgraph(1800, 900);
    setbkcolor(RGB(15, 25, 35));
    setbkmode(TRANSPARENT);
    serviceInit();
    Loadimages();
    BeginBatchDraw();
    bool running = true;
    while (running && IsWindow(GetHWnd())) {
        ExMessage msg;
        while (peekmessage(&msg, EX_MOUSE)) {
            if (msg.message == WM_LBUTTONDOWN) {
                if (!handleclick(msg.x, msg.y)) {
                    running = false;
                }
            }
        }
        if (!running)
            break;
        updateBattleMusic(n_page == PAGE_BATTLE, MUSIC_FILE, n_volume);
        drawpage();
        Sleep(200);
    }
    stopBattleMusic();
    EndBatchDraw();
    closegraph();
    return 0;
}