#pragma once
#include "service.h"
#include <graphics.h>
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <string>
//======================
//一些文字颜色（可以再改）
//======================
extern const COLORREF text;
extern const COLORREF textdim;
extern const COLORREF textshin;

//=====================
//页面背景和卡牌背景
//=====================
extern const int PAGEIMAGE_COUNT;
extern IMAGE n_pageimage[];

extern IMAGE n_cardimage[CARD_COUNT];

extern const wchar_t* PAGE_FILE[];

extern const wchar_t* MUSIC_FILE;
extern int n_battlemusicstate;
struct rect {
	int x, y, w, h;
};

rect makerect(int x, int y, int w, int h);

bool inside(const rect& r, int x, int y);

void setfont(int size, bool bold = false);

void drawFrame(const rect& r, COLORREF color);

void drawtext(int x, int y, std::wstring& text, int size, COLORREF color, bool bold = false);

void drawlines(int x, int y, std::wstring& text, int size, int lineHeight, COLORREF color, bool bold = false);

void drawCharacterStatus(const Character& character, int x, int y, int lineHeight);

void drawbutton(const rect& r, std::wstring& text, int size);

bool Loadimages();

bool startbattlemusic(std::wstring& path);

void stopbattlemusic();

void judgebattlemusic();

wchar_t* stagekindname(Stagetype type);

void drawmenu();

void drawclasspage();

void drawchoicepage();

void drawvolumepage();

void drawbattlepage();

void drawdefeatpage();

void drawpage();

bool handleclick(int x, int y);

//【新增】键盘入口：Esc 暂停/返回、Enter 确认、空格结束回合、数字键出牌/选路。
// 返回 false 表示要 main 退出（在退出结束页 E2 触发）；返回 true 继续游戏。
bool handleKeyDown(int keyCode);
