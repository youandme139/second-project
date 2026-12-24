//#include "view.h"
#include "service.h"
#include <graphics.h>
#include <windows.h>
#include <mmsystem.h>
//因为时间有点来不及了所以没有分view.h了，主函数先写这里面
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
const int PAGEIMAGE_COUNT = 7;
IMAGE n_pageimage[]; //下标记得对应service里的页面数组里的下标

IMAGE n_cardimage[CARD_COUNT];   //不用数组是因为只加载当前存在的手牌

const wchar_t* PAGE_FILE[PAGEIMAGE_COUNT] = {
};                              //页面素材路径(记得用宽字符)

const wchar_t* MUSIC_FILE = L"";  //音乐素材路径
int n_battlemusicstate = 0;       //0:未播放  1:正在播放

//====================
//基础画图封装
//====================
struct rect {
	int x, y, w, h;
};

rect makerect(int x, int y, int w, int h) {
 /*
 
 
 功能：创建一个矩形
 */
}

bool inside(const rect& r, int x,int y) {
/*

功能：判断鼠标是否落在矩形里
*/
}

void setfont(int size, bool bold =false) {
/*


功能：设置字号与粗细：封装settextstyle，统一文字样式
*/


}

void drawFrame(const rect& r,COLORREF color) {
/*

功能：画高亮边框
*/
}

//解决outtextxy一次只画一行,遇到 \n 不会自动换行
//打印单行文字
void drawtext(int x,int y,wstring& text,int size,COLORREF color,bool bold = false){
/*


功能：画单行文字(先设置字体和颜色，再计算)
*/
}

//打印多行文字
void drawlines(int x,int y,wstring& text, int size,int lineHeight, COLORREF color, bool bold = false) {
/*


功能：画多行文字
*/
}

//打印角色状态(重写虚函数)
void drawCharacterStatus(const Character& character, int x, int y, int lineHeight) {
/*


功能：打印角色状态
  用 const Character& 调用虚函数 statusline()，
  再交给 drawlines()
  配合屏幕刷新体现其数值的动态性
*/
}

//打印按钮上的文字
void drawbutton(const rect& r,wstring& text,int size) {
/*


功能：打印按钮上的字
*/
}


//==================
//图片加载
//==================
bool Loadimages() {
/*



功能：将7张背景图数组和8张卡牌图数组中写入图片地址
*/

}



//===================
//战斗音乐
//===================

bool startbattlemusic(wstring& path) {
/*

功能：打开音乐，设置音量并循环播放（进入战斗时按当时的n_volume设置音乐音量）
*/
}

void stopbattlemusic() {
/*

功能：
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
wchar_t* stagekindname(Stagetype type) {
/*

 功能：辅助画三选一
       只返回文字
*/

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

返回false则退出程序,其余都为true
功能；根据当前页面n_page和鼠标坐标判断用户点
      中了哪个按钮或手牌，然后调用对应的service函数
      以此来修改n_page,n_card....
*/
};



int main() {
/*大致思路：利用, initgraph, serviceinit初始化资源
  在while循环中，先用handleclick判断是否点了退出，没点就往下走，点了直接返回
  然后不管点到哪里，都去执行drawpage，当然这样肯定会闪烁强烈
  所以用批量绘制去解决闪烁



*/






    return 0;
}
