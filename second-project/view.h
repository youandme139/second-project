#pragma once
#include "service.h"
#include <graphics.h>
#include <windows.h>
#include <mmsystem.h>//多媒体API头文件用来播放声音

#include <algorithm>
#include <string>
//======================
//一些文字颜色（可以再改）
//======================
extern const COLORREF text;    //普通字体
extern const COLORREF textdim; //深字体
extern const COLORREF textshin; //亮字体
//=====================
//页面背景和卡牌背景
//=====================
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

//音乐

// 开始循环播放指定 MP3；volume 为 0~100，直接传游戏的 n_volume 即可
// 成功返回 true；文件不存在、MCI 打开失败或循环命令失败时返回 false
// const 直接传入一个指定的文件路径
bool playBattleMusic(const std::wstring& path, int volume);
// 停止并关闭正在播放的战斗音乐
void stopBattleMusic();
// 根据 当前是否在战斗页面自动播放或停止，并同步音量
// 建议在每次页面变化后或主循环里调用一次，不会每帧重新从头播放
void updateBattleMusic(bool inBattle, const std::wstring& path, int volume);


