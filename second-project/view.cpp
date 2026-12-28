
#include "view.h"
#include "service.h"
#include <graphics.h>
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <string>
//注:1.素材文件统一放的是当前项目下的assets文件夹中，此文件夹中创建一个card和一个page文件夹分别存放背景和卡牌
//    方便写代码的时候，可以写相对路径
//   2.按钮背景可以直接在素材上画出来，然后后面把按钮文字的坐标对应一下就行了

//-------------数据----------------

//======================
//一些文字颜色（可以再改）
//======================
const COLORREF text = RGB(240, 230, 210);
const COLORREF textdim = RGB(130, 110, 100);
const COLORREF textshin = RGB(230, 205, 140);
//=====================
//页面背景和卡牌背景
//=====================
//负责人：珊瑚海
IMAGE n_pageimage[PAGE_EXIT_END + 1]; //下标记得对应service里的页面数组里的下标

IMAGE n_cardimage[CARD_COUNT];

extern const wchar_t* PAGE_FILE[PAGE_EXIT_END + 1] = {
     L"assets/page/P1.png",    // 0  PAGE_MENU         主菜单
    nullptr,                  // 1  PAGE_CLASS        没有图
    L"assets/page/P2.png",    // 2  PAGE_CHOICE       三选一
    L"assets/page/P3.png",    // 3  PAGE_BATTLE       战斗
    L"assets/page/P9.png",    // 4  PAGE_VOLUME       音量
    nullptr,                  // 5  PAGE_MESSAGE      没有图
    L"assets/page/P16.png",   // 6  PAGE_DEFEAT       失败
    L"assets/page/P4.png",    // 7  PAGE_SHOP         杂货铺
    L"assets/page/P5.png",    // 8  PAGE_BLESSING     祝福
    L"assets/page/P6.png",    // 9  PAGE_CHEST        宝箱
    L"assets/page/P7.png",    // 10 PAGE_WITCH        女巫
    L"assets/page/P10.png",   // 11 PAGE_HELP         帮助
    L"assets/page/P11.png",   // 12 PAGE_TEAM         团队
    L"assets/page/P12.png",   // 13 PAGE_LEVELUP      升级奖励
    L"assets/page/P13.png",   // 14 PAGE_HEALPOOL     回血池
    L"assets/page/P14.png",   // 15 PAGE_BANDAGE      绷带
    L"assets/page/P15.png",   // 16 PAGE_VICTORY      战斗胜利
    L"assets/page/P17.png",   // 17 PAGE_PANDORA      魔盒
    L"assets/page/P18.png",   // 18 PAGE_SMITH        铁匠铺
    L"assets/page/D1.png",    // 19 PAGE_PAUSE        暂停
    L"assets/page/D2.png",    // 20 PAGE_EXIT_CONFIRM 退出确认
    L"assets/page/E2.png"     // 21 PAGE_EXIT_END     退出结束
};                              //页面素材路径(记得用宽字符)

extern const wchar_t* MUSIC_FILE = L"";  //音乐素材路径
int n_battlemusicstate = 0;       //0:未播放  1:正在播放

//====================
//基础画图封装
// 画图封装的作用：将文本在x,y处利用outtextxy打印，draw界面时直接调用这些封装和对应想打印的文本text即可打印
//====================
//负责人：组长


rect makerect(int x, int y, int w, int h) {
 /*
 功能：创建一个矩形
 */
	rect r;
	r.x = x,r.y=y,r.w=w,r.h=h;
	return r;
}

bool inside(const rect& r, int x,int y) {
/*
功能：判断鼠标是否落在矩形里
*/
	return x >= r.x && x <= r.x + r.w && y >= r.y && y <= r.y + r.h;
}

void setfont(int size, bool bold =false) {
/*
功能：设置字号与粗细：封装settextstyle，统一文字样式
*/
	LOGFONT f;
	gettextstyle(&f);
	f.lfHeight = size;
	f.lfWeight = bold ? FW_BOLD : FW_NORMAL;
	f.lfQuality = ANTIALIASED_QUALITY;
	wcscpy_s(f.lfFaceName, L"微软雅黑");
	settextstyle(&f);

}

void drawFrame(const rect& r,COLORREF color) {
/*
功能：画高亮边框
*/
	setlinecolor(color);                        // 设置边框颜色
	setlinestyle(PS_SOLID, 3);                  // 设置为 3 像素宽的实线
	rectangle(r.x, r.y, r.x + r.w, r.y + r.h);  // 只画空心边框，不遮挡内部内容
	setlinestyle(PS_SOLID, 1);                  // 画完恢复默认线宽，避免影响后续其他图形
}

//解决outtextxy一次只画一行,遇到 \n 不会自动换行
//打印单行文字
void drawtext(int x,int y,std::wstring& text,int size,COLORREF color,bool bold = false){
/*
功能：画单行文字(先设置字体和颜色，再计算)
*/
	setfont(size, bold);
	settextcolor(color);
	outtextxy(x, y, text.c_str());
}

//打印多行文字
void drawlines(int x,int y,std::wstring& text, int size,int lineHeight, COLORREF color, bool bold = false) {
/*
功能：画多行文字
*/
	size_t start = 0;
	int curY = y;

	while (start <= text.size()) {
		size_t pos = text.find(L'\n', start);
		size_t len = (pos == std::wstring::npos) ? std::wstring::npos : (pos - start);
		std::wstring line = text.substr(start, len);
		if (!line.empty() && line.back() == L'\r') {
			line.pop_back();
		}
		// 空行跳过不画，但下方仍会推进 curY，保留空行间距
		if (!line.empty()) {
			drawtext(x, curY, line, size, color, bold);
		}

		if (pos == std::wstring::npos) {
			break;
		}
		curY += lineHeight;
		start = pos + 1;
	}
}

//打印角色状态(重写虚函数)
void drawCharacterStatus(const Character& character, int x, int y, int lineHeight) {
/*
功能：打印角色状态
  用 const Character& 调用虚函数 statusline()，
  再交给 drawlines()
  配合屏幕刷新体现其数值的动态性
*/
	std::wstring status = const_cast<Character&>(character).statusline();       
	int fontSize = 20; //到时候看需不需要改                                   
	drawlines(x, y, status, fontSize, lineHeight, text, false);
}

//打印按钮上的文字
void drawbutton(const rect& r,std::wstring& text,int size) {
/*
功能：打印按钮上的字
*/
	setfont(size, false);                                  
	int tw = textwidth(text.c_str());                      // 文字总宽度
	int th = textheight(text.c_str());                     // 文字总高度
	int tx = r.x + (r.w - tw) / 2;                         // 居中后的左上角 x
	int ty = r.y + (r.h - th) / 2;                         // 居中后的左上角 y
	drawtext(tx, ty, text, size, ::text, false);
}


//==================
//图片加载
//==================
bool Loadimages() {
    /*
    负责人：散落

     逻辑：将地址以wstring变量保存后，依次利用loadimage(&(IMAGE数组),wstring变量,x坐标,y坐标,true
           )进行加载，这样就能用IMAGE数组中的值直接putimage了
    功能：将页面背景图加载进对应的 IMAGE 数组
    注意：PAGE_CLASS 和 PAGE_MESSAGE 没有图，PAGE_FILE 里是 nullptr，要跳过。
    */
    for (int i = 0; i < PAGE_EXIT_END + 1; ++i) {
        if (PAGE_FILE[i] != nullptr) {
            loadimage(&n_pageimage[i], PAGE_FILE[i], 1800, 900, true);
        }
    }
    return true;
}



//===================
//战斗音乐
//===================


//负责人：小卢
bool startbattlemusic(std::wstring& path) {
    /*

    功能：打开音乐，设置音量并循环播放（进入战斗时按当时的n_volume设置音乐音量）
    */
    return 1;
}

void stopbattlemusic() {
    /*

    功能：停止音乐
    */
}

void judgebattlemusic() {
    /*

    功能：根据n_page 决定进入/离开战斗时启动或停止音乐
    */

}

//=======================
//绘制页面文字
//=======================
//负责人：组长,zjay
wchar_t* stagekindname(Stagetype type) {
    /*
     功能：辅助画三选一
           只返回文字
    */
    static wchar_t smallname[] = L"小怪";
    static wchar_t shopname[] = L"商店";
    static wchar_t bossname[] = L"boss";
    static wchar_t rewardname[] = L"奖励";
    static wchar_t wu[] = L"无";

    switch (type) {
    case STAGE_SMALL: return smallname;
    case STAGE_REWARD: return rewardname;
    case STAGE_BOSS: return bossname;
    case STAGE_SHOP: return shopname;
    default: return wu;
    }
}

// 页面的数量：Page 枚举一共 PAGE_EXIT_END + 1 项
int PAGECOUNT = PAGE_EXIT_END + 1;

bool imagetrue(IMAGE& img) {
    // 判断页面是否加载成功，成功的话宽和高都大于0
    return img.getwidth() > 0 && img.getheight() > 0;
}

// 把当前是哪个页面的背景图贴出来
void showPrototypePage(Page page)
{
    int idx = (int)page;
    if (idx >= 0 && idx < PAGECOUNT && imagetrue(n_pageimage[idx])) {
        putimage(0, 0, &n_pageimage[idx]);
        return; // 加载成功就导入页面
    }
    cleardevice(); // 清空背景图全部变成黑色
    setbkmode(TRANSPARENT); // 文字背景弄成透明的
    // 高30 自适应 粗体
    settextstyle(30, 0, L"微软雅黑", 0, 0, FW_BOLD, false, false, false);
    settextcolor(RGB(239, 224, 189)); // 文字颜色 偏白色
    outtextxy(64, 70, L"页面素材未加载");
}

// 在main函数中调用
void drawmenu() { // 画菜单 贴图
    showPrototypePage(PAGE_MENU);
}

void drawclasspage() { // 这个暂时没有
    /*
    功能：画选角界面的所文字
    */
}

void drawchoicepage() {
    /*
    功能：画三选一框的所有文字
    */
    showPrototypePage(PAGE_CHOICE); // 贴图
}

void drawvolumepage() {
    /*
    功能：画音量界面的所有文字
    */
    showPrototypePage(PAGE_VOLUME); // 贴图
}

void drawbattlepage() {
    /*
    画战斗界面的所有文字（注意：取记录日志的数组最后五条画到日志面板上）
    */
    showPrototypePage(PAGE_BATTLE);
}

void drawdefeatpage() {
    /*
    功能：画失败弹窗
    */
    showPrototypePage(PAGE_DEFEAT);
}

// 游戏结束弹窗 新加的
void drawEndingScreen()
{
    cleardevice();
    setbkmode(TRANSPARENT); // 透明色
    // 3. 设字体：字高80、字宽自动、微软雅黑、粗体
    settextstyle(80, 0, L"微软雅黑", 0, 0, FW_BOLD, false, false, false);
    // 4. 设置文字颜色（米白色）
    settextcolor(RGB(239, 224, 189));
    const wchar_t* title = L"游戏结束";
    int x = (1800 - textwidth(title)) / 2;
    int y = (900 - textheight(title)) / 2;
    outtextxy(x, y, title);
}

// 需要新加界面的动态函数
void drawChoiceOverlay();
void drawBattleOverlay();
void drawShopOverlay();
void drawBlessingOverlay();
void drawWitchOverlay();
void drawSmithOverlay();
void drawPandoraOverlay();
void drawHealPoolOverlay();
void drawBandageOverlay();
void drawVictoryOverlay();

void drawpage() {
    /*
    功能：先清屏,贴当前页背景图再
          根据n_page调用对应页面文字函数
    */
    cleardevice();
    if (n_page == PAGE_VICTORY) {
        drawEndingScreen();
    }
    else {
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
    FlushBatchDraw(); // 把本帧直接画到窗口的内容从 EasyX 后备缓冲提交到屏幕
}

// 各事件界面的动态内容函数先保留空实现，后续再逐个接入。
void drawChoiceOverlay() {}
void drawBattleOverlay() {}
void drawShopOverlay() {}
void drawBlessingOverlay() {}
void drawWitchOverlay() {}
void drawSmithOverlay() {}
void drawPandoraOverlay() {}
void drawHealPoolOverlay() {}
void drawBandageOverlay() {}
void drawVictoryOverlay() {}

//====================
//鼠标点击---》service调用
//====================
bool handleclick(int x, int y) {
    /*
    //负责人：zjay
    返回false则退出程序,其余都为true
    功能；根据当前页面n_page和鼠标坐标判断用户点
          中了哪个按钮或手牌，然后调用对应的service函数
          以此来修改n_page,n_card....
    */
    return true;
};



