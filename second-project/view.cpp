
#include "view.h"
#include "service.h"
#include <graphics.h>
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <string>
static const wchar_t* PAGE_DIR = L"setpicture\\stages\\";
static const wchar_t* CARD_DIR = L"setpicture\\cards\\";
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
IMAGE n_pageimage[PAGE_COUNT]; //下标记得对应service里的页面数组里的下标

IMAGE n_cardimage[CARD_COUNT];
IMAGE n_enemyimage;
static const wchar_t* CARD_FILES[CARD_COUNT] = {
    L"card0.png",   // 0 普通攻击/刺伤
    L"card1.png",   // 1 圆盾
    L"card2.png",   // 2 神圣攻击
    L"card3.png",   // 3 穿刺攻击
    L"card4.png",   // 4
    L"card5.png",   // 5
    L"card6.png",   // 6 
    L"card7.png",   // 7
};
const wchar_t* PAGE_FILE[PAGE_COUNT] = {
L"menu.png",
L"class.png",
L"choice.png",   //三选一界面
L"battle.png" ,  //战斗界面
L"volume.png" , //音量设置界面
L"message.png",  //战斗日志
L"shop.png",
L"blessing.png",
L"witch.png",
L"smith.png",
L"pandora.png",
L"healpool.png",
L"bandage.png",
 L"gift.png",  
L"win.png",  // 如果是普通战斗胜利页
L"team.png",
L"defeat.png"
};                        //页面素材路径(记得用宽字符)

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

void setfont(int size, bool bold) {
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
void drawtext(int x,int y,std::wstring& text,int size,COLORREF color,bool bold){
/*
功能：画单行文字(先设置字体和颜色，再计算)
*/
	setfont(size, bold);
	settextcolor(color);
	outtextxy(x, y, text.c_str());
}

//打印多行文字
void drawlines(int x,int y,std::wstring& text, int size,int lineHeight, COLORREF color, bool bold) {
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
    for (int i = 0;i < PAGE_COUNT; ++i) {
        std::wstring path = L"setpicture\\stages\\" + std::wstring(PAGE_FILE[i]);
		loadimage(&(n_pageimage[i]), path.c_str());
	}
    for (int i = 0; i < CARD_COUNT;++i) {
		std::wstring path = L"setpicture\\cards\\" + std::wstring(CARD_FILES[i]);
		loadimage(&(n_cardimage[i]), path.c_str());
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
    static wchar_t smallname[] = L"小怪";
    static wchar_t shopname[] = L"商店";
    static wchar_t bossname[] = L"Boss";
    static wchar_t rewardname[] = L"祝福";
    static wchar_t witchname[] = L"女巫";
    static wchar_t smithname[] = L"铁匠铺";
    static wchar_t pandoraname[] = L"潘多拉";
    static wchar_t healname[] = L"回血池";
    static wchar_t bandagename[] = L"绷带";
    static wchar_t giftname[] = L"宝箱";
    
    
    static wchar_t none[] = L"无";
    
    switch (type) {
       case STAGE_SMALL: return smallname;
      case STAGE_REWARD: return rewardname;
      case STAGE_BOSS: return bossname;
      case STAGE_SHOP: return shopname;
      case STAGE_WITCH: return witchname;
      case STAGE_SMITH: return smithname;
      case STAGE_PANDORA: return pandoraname;
      case STAGE_HEALPOOL: return healname;
      case STAGE_BANDAGE: return bandagename;
      case STAGE_GIFT: return giftname;
    default: return none;
    }
}

bool imagetrue(IMAGE& img) {
    return img.getwidth() > 0 && img.getheight() > 0;
}

// 把当前是哪个页面的背景图贴出来
void showPrototypePage(Page page)
{
    int idx = (int)page;
    if (idx >= 0 && idx < PAGE_COUNT && imagetrue(n_pageimage[idx])) {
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
    showPrototypePage(PAGE_CLASS);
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

void drawvictorypage() {
    showPrototypePage(PAGE_VICTORY);
}
void drawteampage() {
    showPrototypePage(PAGE_TEAM);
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



//------------
//辅助函数
rect cardrect(int i, int count) {
 /*
 
 功能：根据当前手牌总数 count,计算第i张手牌在屏幕上的矩形位置
       count为手牌总数
    用在：
    drawBattleOverlay()绘制卡牌；
    handleclick()判断点中了哪张手牌；
 */
    rect a;
    return a;
}

rect messageokrect() {
/*



功能：返回 Boss胜利弹窗中“返回主菜单”按钮的矩形

*/
    rect a;
    return a;
}

//------------


// 需要新加界面的动态函数
void drawChoiceOverlay() {
/*
功能：
在三个卡牌位置画上：
关卡名字
关卡类型（商店、祝福、小怪等）
关卡描述
*/
	setbkmode(TRANSPARENT);
	const bool hasBg = imagetrue(n_pageimage[PAGE_CHOICE]);

	// 三个路线卡外框 { x, y, w, h }（按 1800x900 估算，对齐 choice.png 时只改这三行）
	rect cards[3] = {
		makerect(72, 194, 530, 328),
		makerect(635, 194, 530, 328),
		makerect(1198, 194, 530, 328)
	};

	for (int i = 0; i < 3; ++i) {
		rect r = cards[i];

		if (!hasBg) {
			setfillcolor(RGB(38, 30, 26));
			solidrectangle(r.x, r.y, r.x + r.w, r.y + r.h);
			drawFrame(r, textshin);
		}

		int stageIdx = n_choiceStages[i];
		if (stageIdx < 0 || stageIdx >= STAGE_COUNT) {
			continue;
		}

		const Stageinfo& st = n_stages[stageIdx];
		if (st.name == nullptr && st.description == nullptr) {
			continue;
		}

		// 1. 关卡类型（右上角圆角小框居中）
		rect typeBox = makerect(r.x + 362, r.y + 22, 142, 40);
		std::wstring typeText = stagekindname(st.type);
		drawbutton(typeBox, typeText, 20);

		// 2. 关卡名字
		std::wstring nameText = (st.name != nullptr) ? st.name : L"";
		drawtext(r.x + 48, r.y + 92, nameText, 28, textshin, true);

		// 3. 关卡描述（按虚线框宽度自动换行）
		std::wstring rawDesc = (st.description != nullptr) ? st.description : L"";
		std::wstring descText;
		std::wstring curLine;
		setfont(20, false);
		for (wchar_t ch : rawDesc) {
			if (ch == L'\r') continue;
			if (ch == L'\n') {
				descText += curLine + L'\n';
				curLine.clear();
				continue;
			}
			std::wstring test = curLine + ch;
			if (!curLine.empty() && textwidth(test.c_str()) > r.w - 96) {
				descText += curLine + L'\n';
				curLine.clear();
			}
			curLine.push_back(ch);
		}
		descText += curLine;

		if (!descText.empty()) {
			drawlines(r.x + 48, r.y + 136, descText, 20, 28, text, false);
		}
	}

	// 4. 底部“基础属性”栏
	// 刚开局未打完第一场时从职业表读初始值，打过战斗后从 n_battle / 牌堆读实时值
	bool hasRunBattle = (n_defeated > 0 && n_battle.turn > 0);

	int curHp = 0, maxHp = 0;
	int curAp = 0, maxAp = 0;
	if (hasRunBattle) {
		curHp = n_battle.player.hp();
		maxHp = n_battle.player.maxHp();
		curAp = n_battle.player.maxAP(); 
		maxAp = n_battle.player.maxAP();
	}
	else if (n_classIndex >= 0 && n_classIndex < CLASS_COUNT) {
		curHp = n_classes[n_classIndex].maxHP;
		maxHp = n_classes[n_classIndex].maxHP;
		curAp = n_classes[n_classIndex].maxAP;
		maxAp = n_classes[n_classIndex].maxAP;
	}

	int deckCount = hasRunBattle
		? (static_cast<int>(cardsdeck.size() + discard.size()) + n_battle.handcount)
		: HAND_INIT;

	std::wstring hpText = std::to_wstring(curHp) + L" / " + std::to_wstring(maxHp);
	std::wstring apText = std::to_wstring(curAp) + L" / " + std::to_wstring(maxAp);
	std::wstring goldText = L"--"; // service.h 暂无金币变量，先占位
	std::wstring deckText = std::to_wstring(deckCount) + L"张";
	std::wstring lvText = L"--"; // service.h 暂无等级变量，先占位
	std::wstring blessText = L"--"; // service.h 暂无祝福变量，先占位

	// 6 列数值的左上角坐标（按 1800x900 估算，对齐各列标签正下方、图标右侧）
	const int statY = 796;
	if (!hasBg) {
		rect bar = makerect(72, 748, 1656, 108);
		setfillcolor(RGB(34, 28, 25));
		solidrectangle(bar.x, bar.y, bar.x + bar.w, bar.y + bar.h);
		drawFrame(bar, textdim);

		std::wstring labels[6] = { L"生命", L"行动力", L"金币", L"牌组", L"等级", L"祝福" };
		int labelX[6] = { 165, 472, 760, 999, 1264, 1526 };
		for (int i = 0; i < 6; ++i) {
			drawtext(labelX[i], 762, labels[i], 18, textdim, false);
		}
	}

	drawtext(165, statY, hpText, 24, text, true);
	drawtext(472, statY, apText, 24, text, true);
	drawtext(760, statY, goldText, 24, text, true);
	drawtext(999, statY, deckText, 24, text, true);
	drawtext(1264, statY, lvText, 24, text, true);
	drawtext(1526, statY, blessText, 24, text, true);
}
void drawBattleOverlay() {
/*
* 功能：
画玩家名字、职业、HP、护盾；
HP 血条填充；
敌人状态（名字、HP、护盾、下一招）；
怪物贴图；
当前回合；
行动力；
牌库数量、弃牌数量；
“结束回合”按钮文字；
 手牌卡图；


*/
}
void drawmessagepage() {
/*
功能：
绘制整个PAGE_MESSAGE弹窗页面(打完boss后的弹窗)
*/
}


//=======================
// 各事件页面：素材中已有文字，先保留空覆盖
//=======================
void drawShopOverlay() {}
void drawBlessingOverlay() {}
void drawWitchOverlay() {}
void drawSmithOverlay() {}
void drawPandoraOverlay() {}
void drawHealPoolOverlay() {}
void drawBandageOverlay() {}
void drawVictoryOverlay() {}

// 需要新加界面的动态函数
void drawChoiceOverlay() ;
void drawBattleOverlay();
void drawShopOverlay() ;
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


//====================
//鼠标点击---》service调用
//====================
bool handleclick(int x, int y) {
    switch (n_page) {
    case PAGE_MENU:
        if (inside(makerect(1050, 220, 630, 92), x, y)) {
            startGame();
            return true;
        }
        if (inside(makerect(1050, 320, 630, 64), x, y)) {
            startGame(); //读档
            return true;
        }
        if (inside(makerect(1365, 392, 315, 64), x, y)) {
            showTeampage();
            return true;
        }
        if (inside(makerect(1050, 474, 310, 64), x, y)) {
            showVolumePage();
            return true;
        }
        if (inside(makerect(1050, 604, 630, 80), x, y)) {
            return false;
        }
        return true;
    case PAGE_CLASS:
        return true;
    case PAGE_CHOICE:
        for (int i = 0; i < 3; ++i) {
            if (inside(makerect(80 + i * 558, 188, 520, 328), x, y)) {
                chooseStage(i);
                return true;
            }
        }
        return true;
    case PAGE_VOLUME:
        if (inside(makerect(64, 32, 168, 56), x, y)) {
            showMenu();
            return true;
        }
        if (inside(makerect(1250, 736, 180, 60), x, y)) {
            showMenu();
            return true;
        }
        return true;
    case PAGE_BATTLE:
        for (int i = n_battle.handcount - 1; i >= 0; --i) {
            if (inside(cardrect(i, n_battle.handcount), x, y)) {
                playCard(i);
                return true;
            }
        }
        if (inside(makerect(1500, 730, 220, 70), x, y)) {
            endTurn();
            return true;
        }
        return true;
    case PAGE_MESSAGE:
        if (inside(messageokrect(), x, y)) {
            dismissMessage();
            return true;
        }
        return true;
    case PAGE_VICTORY:
        if (inside(makerect(596, 645, 610, 70), x, y)) {
            continueaftervictory();
            return true;
        }
        if (inside(makerect(596, 733, 610, 60), x, y)) {
            showMenu();
            return true;
        }
        return true;
    case PAGE_DEFEAT:
        if (inside(makerect(600, 504, 600, 70), x, y)) {
            retryBattle();
            return true;
        }
        if (inside(makerect(600, 593, 600, 60), x, y)) {
            showMenu();
            return true;
        }
        return true;
    case PAGE_TEAM:
        if (inside(makerect(64, 32, 168, 56), x, y)) {
            showMenu();
            return true;
        }
        return true;
    case PAGE_SHOP:
    case PAGE_BLESSING:
    case PAGE_WITCH:
    case PAGE_SMITH:
    case PAGE_PANDORA:
    case PAGE_HEALPOOL:
    case PAGE_BANDAGE:
    case PAGE_GIFT:
        if (inside(makerect(64, 32, 168, 56), x, y)) {
            showChoicepage();
            return true;
        }
        return true;
    default:
        return true;
    }
};



