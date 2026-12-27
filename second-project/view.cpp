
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
IMAGE n_pageimage[7]; //下标记得对应service里的页面数组里的下标

IMAGE n_cardimage[CARD_COUNT];

extern const wchar_t* PAGE_FILE[7] = {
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
    功能：将7张背景图数组和8张卡牌图数组中写入图片地址
    注意：由于到时候卡牌地址直接写成\\cards\\i.png 进行存，所以可以直接for循环，不用再开一个数组存地址
    */
    return true;
}



//===================
//战斗音乐
//===================


//负责人：科莫多俊汐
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
    wchar_t* a = NULL;
    /*
    
     功能：辅助画三选一
           只返回文字
    */
    return a;
}

void drawmenu() {
    /*

    功能：画菜单界面的所有文字
    */
}

void drawclasspage() {
    /*


    功能：画选角界面的所有文字
    */
}

void drawchoicepage() {
    /*

    功能：画三选一框的所有文字
    */
}

void drawvolumepage() {
    /*


    功能：画音量界面的所有文字
    */
}

void drawbattlepage() {
    /*


    画战斗界面的所有文字（注意：取记录日志的数组最后五条画到日志面板上）
    */
}



void drawdefeatpage() {
    /*


    功能：画失败弹窗
    */
}

void drawpage() {
    /*


    功能：先清屏,贴当前页背景图再
          根据n_page调用对应页面文字函数
    */

}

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




