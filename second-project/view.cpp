// 让链接器自动链接 Windows 多媒体库，mciSendStringW 在 winmm.lib 中
#pragma comment(lib, "winmm.lib")
//  mci为windows多媒体的多媒体播放接口
#include "view.h"
#include "service.h"
#include <graphics.h>
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <string>
static const wchar_t *PAGE_DIR = L"setpicture\\stages\\";
static const wchar_t *CARD_DIR = L"setpicture\\cards\\";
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
IMAGE n_enemyimage[ENEMY_COUNT];
IMAGE n_enemymask[ENEMY_COUNT];
IMAGE n_treeShopImage;
static IMAGE n_storyImages[STORY_PAGE_COUNT];
static const wchar_t *ENEMY_FILES[ENEMY_COUNT] = {
    L"enemy0.png", // 小木匠
    L"enemy1.png", // 巡逻兵
    L"enemy2.png", // 伐木工
    L"enemy3.png", // 荆棘骑士
    L"enemy4.png" // 墓场鬼魂
};
static const wchar_t *ENEMY_MASK_FILES[ENEMY_COUNT] = {L"enemy0_mask.png", L"enemy1_mask.png", L"enemy2_mask.png", L"enemy3_mask.png",
                                                       L"enemy4_mask.png"};
static const wchar_t *CARD_FILES[CARD_COUNT] = {
    L"card3.png", // 0 普通攻击
    L"card3.png", // 1 普通攻击
    L"card3.png", // 2 普通攻击
    L"card3.png", // 3 普通攻击
    L"card3.png", // 4 普通攻击
    L"card1.png", // 5 圆盾
    L"card2.png", // 6 神圣攻击
    L"card0.png", // 7 穿刺攻击（刺伤）
    L"card4.png" // 8 迅捷攻击
};
const wchar_t *PAGE_FILE[PAGE_COUNT] = {
    L"menu.png",    L"class.png",
    L"choice.png", //三选一界面
    L"battle.png", //战斗界面
    L"volume.png", //音量设置界面
    L"message.png", //战斗日志
    L"shop.png",    L"blessing.png", L"witch.png",   L"smith.png",
    L"pandora.png", L"healpool.png", L"bandage.png", L"gift.png",
    L"win.png", // 如果是普通战斗胜利页
   L"team.png",    L"defeat.png",   L"help.png",    L"pause.png",
    L"story.png"
}; //页面素材路径(记得用宽字符)

const wchar_t *MUSIC_FILE = L"setpicture\\music\\battle_music.mp3"; //音乐素材路径
int n_battlemusicstate = 0; //0:未播放  1:正在播放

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
    r.x = x, r.y = y, r.w = w, r.h = h;
    return r;
}

bool inside(const rect &r, int x, int y) {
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

void drawFrame(const rect &r, COLORREF color) {
    /*
功能：画高亮边框
*/
    setlinecolor(color); // 设置边框颜色
    setlinestyle(PS_SOLID, 3); // 设置为 3 像素宽的实线
    rectangle(r.x, r.y, r.x + r.w, r.y + r.h); // 只画空心边框，不遮挡内部内容
    setlinestyle(PS_SOLID, 1); // 画完恢复默认线宽，避免影响后续其他图形
}

//解决outtextxy一次只画一行,遇到 \n 不会自动换行
//打印单行文字
void drawtext(int x, int y, std::wstring &text, int size, COLORREF color, bool bold) {
    /*
功能：画单行文字(先设置字体和颜色，再计算)
*/
    setfont(size, bold);
    settextcolor(color);
    outtextxy(x, y, text.c_str());
}

//打印多行文字
void drawlines(int x, int y, std::wstring &text, int size, int lineHeight, COLORREF color, bool bold) {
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

//打印角色状态
void drawCharacterStatus(const Character &character, int x, int y, int lineHeight) {
    /*
功能：打印角色状态
  用 const Character& 调用虚函数 statusline()，
  再交给 drawlines()
  配合屏幕刷新体现其数值的动态性
*/
    std::wstring status = const_cast<Character &>(character).statusline();
    int fontSize = 20; //到时候看需不需要改
    drawlines(x, y, status, fontSize, lineHeight, text, false);
}

//打印按钮上的文字
void drawbutton(const rect &r, std::wstring &text, int size) {
    /*
功能：打印按钮上的字
*/
    setfont(size, false);
    int tw = textwidth(text.c_str()); // 文字总宽度
    int th = textheight(text.c_str()); // 文字总高度
    int tx = r.x + (r.w - tw) / 2; // 居中后的左上角 x
    int ty = r.y + (r.h - th) / 2; // 居中后的左上角 y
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
   
    */
    for (int i = 0; i < PAGE_COUNT; ++i) {
        std::wstring path = L"setpicture\\stages\\" + std::wstring(PAGE_FILE[i]);
        loadimage(&(n_pageimage[i]), path.c_str());
    }
    for (int i = 0; i < CARD_COUNT; ++i) {
        std::wstring path = L"setpicture\\cards\\" + std::wstring(CARD_FILES[i]);
        loadimage(&(n_cardimage[i]), path.c_str(), 160, 246, true);
    }
    for (int i = 0; i < ENEMY_COUNT; ++i) {
        std::wstring path = L"setpicture\\stages\\" + std::wstring(ENEMY_FILES[i]);
        loadimage(&(n_enemyimage[i]), path.c_str(), 220, 440, true);

        std::wstring maskPath = L"setpicture\\stages\\" + std::wstring(ENEMY_MASK_FILES[i]);
        loadimage(&(n_enemymask[i]), maskPath.c_str(), 220, 440, true);
    }
    loadimage(&n_treeShopImage, L"setpicture\\stages\\tree_shop.png");
    return true;
}

//===================
//战斗音乐
//===================

//zjay

//      给要播放的音乐起一个别名battle_music_bgm
const wchar_t *BATTLE_MUSIC = L"battle_music_bgm";

//      MCI 打开失败时保持 false
bool g_battleMusicOpen = false;

// 记录上一次成功设置给 MCI 的音量，-1 表示还没有设置过
int g_battleMusicVolume = -1;

// 设置音量
void applyBattleMusicVolume(int volume) {
    int safeVolume = volume; // 上一次成功设置的音乐
    if (safeVolume < 0)
        safeVolume = 0;
    if (safeVolume > 100)
        safeVolume = 100; // 游戏中的音效是0~100而mci中的音乐是0到1000我们设置
    // 避免重复发送没有必要的mci指令
    if (!g_battleMusicOpen || g_battleMusicVolume == safeVolume)
        return;
    //
    std::wstring command = //       设置打开命令
        L"setaudio " + std::wstring(BATTLE_MUSIC) + // 设置音量参数 用宽字符拼接
        L" volume to " + std::to_wstring(safeVolume * 10); // 设置音量大小
    //播放音乐函数先转换成c风格的字符串传入，
    if (mciSendStringW(command.c_str(), nullptr, 0, nullptr) == 0) { // 这里不返回文字不设置文字长度 不需要回调
        g_battleMusicVolume = safeVolume; // 0表示设置成功
    }
}

/* 调用时机：进入战斗时调用一次，或者交给 updateBattleMusic 自动判断。重复调用时会先关闭上一次的
 *         战斗音乐，避免同一首音乐叠着播放
 */
bool playBattleMusic(const std::wstring &path, int volume) {
    // 先关掉上一次打开的战斗音乐，保证同一时间只有一份 BGM
    stopBattleMusic();

    // 路径不存在时直接返回，避免把无效路径交给 MCI

    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
        return false;

    // 把相对路径转成绝对路径，MCI 的命令中路径要放在双引号里。
    wchar_t fullPath[4096]; // 建立一个宽字符的数组
    DWORD length = GetFullPathNameW(path.c_str(), 4096, fullPath, nullptr); //把文件的路径放进字符数组中
    if (length == 0 || length >= 4096)
        return false;

    std::wstring command = //设置接受命令
        L"open \"" + std::wstring(fullPath) + L"\" type mpegvideo alias " + BATTLE_MUSIC; // 以mpeg类型的设备来打开
    if (mciSendStringW(command.c_str(), nullptr, 0, nullptr) != 0)
        return false; // 发送打开命令

    g_battleMusicOpen = true;
    g_battleMusicVolume = -1; //一开始没有设置打开音量
    applyBattleMusicVolume(volume); // 设置音量大小

    //    发送重复播放命令
    command = L"play " + std::wstring(BATTLE_MUSIC) + L" repeat";
    if (mciSendStringW(command.c_str(), nullptr, 0, nullptr) != 0) {
        stopBattleMusic();
        return false;
    }
    return true;
}

//调用时机：离开战斗页面、退出游戏或需要停止音乐时都可以调用。即使当前没有音乐，函数也会安全返回

void stopBattleMusic() {
    if (!g_battleMusicOpen)
        return;
    //发送接受命令
    std::wstring command = L"stop " + std::wstring(BATTLE_MUSIC);
    mciSendStringW(command.c_str(), nullptr, 0, nullptr); //接受发送命令

    command = L"close " + std::wstring(BATTLE_MUSIC); // 关闭当前设备
    mciSendStringW(command.c_str(), nullptr, 0, nullptr);

    g_battleMusicOpen = false;
    g_battleMusicVolume = -1;
}

//音量等弹窗是否保留音乐，
//   如果希望暂停时音乐继续，暂停页也应传 true。

void updateBattleMusic(bool inBattle, const std::wstring &path, int volume) { // 这个参数表示当前也是否为战斗页面
    if (inBattle) {
        if (!g_battleMusicOpen) {
            //根据 inBattle 的值自动管理战斗音乐。inBattle 为 true 时，如果音乐还没开始就调用
            //    playBattleMusic 打开并循环；如果已经在播放，就只同步音量，不会每一帧都重新开始
            //    inBattle 为 false 时，如果音乐正在播放就调用 stopBattleMusic 停止
            playBattleMusic(path, volume);
        } else {
            applyBattleMusicVolume(volume);
        }
    } else if (g_battleMusicOpen) {
        stopBattleMusic();
    } //调用时机：每个页面变化点或主循环里调用一次即可，不需要在各页面手动记“现在有没有音乐”。
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/////////////
//出牌音效和受击音效
////////////
// 出牌音效和受击音效使用独立别名，二者可以同时播放，也不会打断战斗音乐
static const wchar_t *SFX_CARD_ALIAS = L"sfx_card_play";
static const wchar_t *SFX_HIT_ALIAS = L"sfx_hit";
static const wchar_t *SFX_CLICK_ALIAS = L"sfx_button_click";
static const wchar_t *SFX_CARD_FILE = L"setpicture\\music\\sfx_card_play.wav";
static const wchar_t *SFX_HIT_FILE = L"setpicture\\music\\sfx_button_click.wav"; // 暂用短促的点击音作为受击音效
static const wchar_t *SFX_CLICK_FILE = L"setpicture\\music\\sfx_button_click.wav";
// 负责人：散落

// 播放一次短音效；失败时只返回 false，不影响游戏流程
static bool playSfx(const wchar_t *alias, const wchar_t *path, int volume) {
    if (alias == nullptr || path == nullptr) {
        return false;
    }
    //GetFileAttributesW() 用来检查这个路径有没有对应的文件。
    //如果文件不存在、路径无效，就返回 INVALID_FILE_ATTRIBUTES，函数直接返回 false。
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) {
        return false;
    }
    //因为调用时可能传的是相对路径，所以这里先把它转换成完整的绝对路径，保存在 fullPath 这个宽字符数组里。
    //GetFullPathNameW 是 Windows 的宽字符版本，路径按 Unicode 处理。
    //4096 是缓冲区能放的最大字符数。
    //length == 0 表示转换失败。
    //length >= 4096 表示缓冲区不够大，也视为失败，避免路径被截断。
    wchar_t fullPath[4096];
    DWORD length = GetFullPathNameW(path, 4096, fullPath, nullptr); //typedef unsigned long       DWORD;
    if (length == 0 || length >= 4096) {
        return false;
    }

    // 同名音效可能还在播放，先关闭上一次打开的设备，再从开头播放本次音效
    //因为 MCI 的设备用别名管理。
    // 假如上一次的出牌音效还在播放，
    // 就用同一个别名再次 open，会冲突。
    // 先关闭旧设备，再重新打开，就能实现“再次点击时从头播放”。
    std::wstring command = L"close " + std::wstring(alias); //close sfx_card_play
    mciSendStringW(command.c_str(), nullptr, 0, nullptr);

    //open "C:\...\assets\audio\sfx_card_play.wav" type mpegvideo alias sfx_card_play
    command = L"open \"" + std::wstring(fullPath) + L"\" type mpegvideo alias " + alias;
    //mciSendStringW() 返回 0 表示成功，非 0 表示失败。例如文件损坏、格式不支持、设备无法打开时，这里直接返回 false。
    if (mciSendStringW(command.c_str(), nullptr, 0, nullptr) != 0) {
        return false;
    }
    //限制音量并转换成 MCI 的音量范围
    //游戏里的音量 n_volume 是 0～100，但 MCI 的音量范围是 0～1000，所以要乘以 10。
    //代码写成 (std::max)(...) 和 (std::min)(...) 加括号，是为了避开 <windows.h> 里的 max/min 宏。
    // Windows 的宏会让 std::max(...) 编译出错，加括号后就不会被当成宏。
    int safeVolume = (std::max)(0, (std::min)(volume, 100));
    command = L"setaudio " + std::wstring(alias) + L" volume to " + std::to_wstring(safeVolume * 10);
    mciSendStringW(command.c_str(), nullptr, 0, nullptr);

    command = L"play " + std::wstring(alias);
    if (mciSendStringW(command.c_str(), nullptr, 0, nullptr) != 0) {
        command = L"close " + std::wstring(alias);
        mciSendStringW(command.c_str(), nullptr, 0, nullptr);
        return false;
    }
    return true;
} // 负责人：散落

// 播放出牌音效
static void playCardSfx() {
    playSfx(SFX_CARD_ALIAS, SFX_CARD_FILE, n_volume);
} // 负责人：散落

// 播放受击音效
static void playHitSfx() {
    playSfx(SFX_HIT_ALIAS, SFX_HIT_FILE, n_volume);
}

// 播放界面按钮音效
static void playButtonSfx() {
    playSfx(SFX_CLICK_ALIAS, SFX_CLICK_FILE, n_volume);
} /////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////// 负责人：散落

//=======================
//绘制页面文字
//=======================
//负责人：组长,zjay
wchar_t *stagekindname(Stagetype type) {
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
    case STAGE_SMALL:
        return smallname;
    case STAGE_REWARD:
        return rewardname;
    case STAGE_BOSS:
        return bossname;
    case STAGE_SHOP:
        return shopname;
    case STAGE_WITCH:
        return witchname;
    case STAGE_SMITH:
        return smithname;
    case STAGE_PANDORA:
        return pandoraname;
    case STAGE_HEALPOOL:
        return healname;
    case STAGE_BANDAGE:
        return bandagename;
    case STAGE_GIFT:
        return giftname;
    default:
        return none;
    }
}

bool imagetrue(IMAGE &img) {
    return img.getwidth() > 0 && img.getheight() > 0;
}

// 把当前是哪个页面的背景图贴出来
void showPrototypePage(Page page) {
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
    const int w = 160;
    const int h = 246;
    const int step = 140;

    int total = w + (count - 1) * step;
    if (count <= 0)
        total = 0;

    int start = (1800 - total) / 2;
    return makerect(start + i * step, 600, w, h);
}

rect messageokrect() {
    /*



功能：返回 Boss胜利弹窗中“返回主菜单”按钮的矩形

*/

    return makerect(800, 540, 200, 60);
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
    std::wstring availableEvents = L"非怪物关卡目前只完成了：祭坛、泉眼、枯木、铁匠铺";
    drawtext(600, 153, availableEvents, 20, textshin, false);
    const bool hasBg = imagetrue(n_pageimage[PAGE_CHOICE]);

    // 三个路线卡外框 { x, y, w, h }（按 1800x900 估算，对齐 choice.png 时只改这三行）
    rect cards[3] = {makerect(72, 194, 530, 328), makerect(635, 194, 530, 328), makerect(1198, 194, 530, 328)};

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

        const Stageinfo &st = n_stages[stageIdx];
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
            if (ch == L'\r')
                continue;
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
    } else if (n_classIndex >= 0 && n_classIndex < CLASS_COUNT) {
        curHp = n_classes[n_classIndex].maxHP;
        maxHp = n_classes[n_classIndex].maxHP;
        curAp = n_classes[n_classIndex].maxAP;
        maxAp = n_classes[n_classIndex].maxAP;
    }

    int deckCount = runDeckCount();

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

        std::wstring labels[6] = {L"生命", L"行动力", L"金币", L"牌组", L"等级", L"祝福"};
        int labelX[6] = {165, 472, 760, 999, 1264, 1526};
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
    int playerMaxHp = n_battle.player.maxHp();
    int playerHp = n_battle.player.hp();
    std::wstring playerName = n_battle.player.name();
    std::wstring classTag = n_classes[n_classIndex].tag ? n_classes[n_classIndex].tag : L"";
    std::wstring hpText = std::to_wstring(playerHp) + L" / " + std::to_wstring(playerMaxHp);
    std::wstring shieldText = L"护盾 " + std::to_wstring(n_battle.player.block());
    std::wstring turnText = L"第 " + std::to_wstring(n_battle.turn) + L" 回合";
    std::wstring endText = L"结束回合";

    drawtext(160, 32, playerName, 32, textshin, true);
    if (!classTag.empty()) {
        drawtext(450, 40, classTag, 20, text, false);
    }
    drawtext(450, 68, hpText, 28, text, true);
    drawtext(160, 98, shieldText, 18, text, false);

    if (playerMaxHp > 0) {
        int barWidth = 260;
        int fillWidth = barWidth * playerHp / playerMaxHp;
        setfillcolor(RGB(210, 185, 130));
        solidrectangle(160, 71, 160 + fillWidth, 84);
    }

    drawtext(820, 46, turnText, 26, textshin, true);

    rect enemyRect = makerect(1060, 140, 300, 100);
    (void)enemyRect;
    drawCharacterStatus(n_battle.enemy, 1060, 130, 30);

    int enemyIndex = 0;
    if (currentstage >= 0 && currentstage < STAGE_COUNT) {
        enemyIndex = n_stages[currentstage].enemyIndex;
    }
    if (enemyIndex < 0 || enemyIndex >= ENEMY_COUNT) {
        enemyIndex = 0;
    }
    if (!imagetrue(n_enemyimage[enemyIndex]) || !imagetrue(n_enemymask[enemyIndex])) {
        enemyIndex = 0;
    }
    if (imagetrue(n_enemyimage[enemyIndex]) && imagetrue(n_enemymask[enemyIndex])) {
        putimage(1320, 150, &n_enemymask[enemyIndex], SRCAND);
        putimage(1320, 150, &n_enemyimage[enemyIndex], SRCPAINT);
    }
    std::wstring apLabel = L"行动力";
    std::wstring apText = std::to_wstring(n_battle.player.ap()) + L"/" + std::to_wstring(n_battle.player.maxAP());
    drawtext(80, 772, apLabel, 18, text, false);
    drawtext(88, 800, apText, 26, text, true);

    std::wstring deckText = L"牌库 " + std::to_wstring(cardsdeck.size());
    std::wstring discardText = L"弃牌 " + std::to_wstring(discard.size());
    drawtext(205, 801, deckText, 18, text, false);
    drawtext(1610, 812, discardText, 18, text, false);

    drawbutton(makerect(1500, 730, 220, 70), endText, 24);

    for (int i = 0; i < n_battle.handcount; ++i) {
        int cardIndex = n_battle.hand[i];
        if (cardIndex < 0 || cardIndex >= CARD_COUNT)
            continue;
        rect r = cardrect(i, n_battle.handcount);
        putimage(r.x, r.y, &n_cardimage[cardIndex]);
    }
}
void drawmessagepage() {
    /*
功能：
绘制整个PAGE_MESSAGE弹窗页面(打完boss后的弹窗)
*/
    showPrototypePage(PAGE_BATTLE);

    setfillcolor(RGB(15, 30, 40));
    solidrectangle(500, 240, 1300, 660);
    setlinecolor(textshin);
    setlinestyle(PS_SOLID, 3);
    rectangle(500, 240, 1300, 660);

    std::wstring title = n_messageTitle.empty() ? L"提示" : n_messageTitle;
    std::wstring body = n_messageText.empty() ? L"" : n_messageText;
    std::wstring ok = L"返回主菜单";
    drawbutton(makerect(500, 280, 800, 70), title, 40);
    if (!body.empty()) {
        drawbutton(makerect(540, 365, 720, 90), body, 24);
    }
    drawbutton(messageokrect(), ok, 24);
}

//=======================
// 各事件页面：素材中已有文字，先保留空覆盖
//=======================
void drawShopOverlay() {
    if (currentstage >= 0 && currentstage < STAGE_COUNT &&
        std::wstring(n_stages[currentstage].name) == L"参天枯木") {
        putimage(0, 0, &n_treeShopImage);
    }
}
void drawBlessingOverlay() {
}
void drawWitchOverlay() {
}
void drawSmithOverlay() {
}
void drawPandoraOverlay() {
}
void drawHealPoolOverlay() {
}
void drawBandageOverlay() {
}

static int n_loadedStoryStage = -1;
static bool n_loadedStoryEnding = false;

static void loadStoryImagesForStage(int stageIndex, bool ending) {
    if (n_loadedStoryStage == stageIndex && n_loadedStoryEnding == ending) {
        return;
    }
    int count = ending ? storyEndingPageCount(stageIndex) : storyPageCount(stageIndex);
    for (int i = 0; i < count; ++i) {
        std::wstring path = L"setpicture\\story\\story" + std::to_wstring(stageIndex) +
                            (ending ? L"_end_" : L"_") + std::to_wstring(i + 1) + L".png";
        loadimage(&(n_storyImages[i]), path.c_str());
    }
    n_loadedStoryStage = stageIndex;
    n_loadedStoryEnding = ending;
}

void drawStoryOverlay() {
    loadStoryImagesForStage(currentstage, storyIsEnding());
    int index = storyPageIndex();
    if (index < 0 || index >= STORY_PAGE_COUNT) {
        return;
    }
    if (imagetrue(n_storyImages[index])) {
        putimage(0, 0, &n_storyImages[index]);
    }
}
void drawVictoryOverlay() {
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
void drawStoryOverlay();
void drawVictoryOverlay();

void drawpage() {
    /*
    功能：先清屏,贴当前页背景图再
          根据n_page调用对应页面文字函数
    */
    cleardevice();
    if (n_page == PAGE_MESSAGE) {
        drawmessagepage();
    } else if (n_page == PAGE_VICTORY) {
        drawvictorypage();
    }

    else {
        showPrototypePage(n_page);
        switch (n_page) {
        case PAGE_CHOICE:
            drawChoiceOverlay();
            break;
        case PAGE_BATTLE:
            drawBattleOverlay();
            break;
        case PAGE_SHOP:
            drawShopOverlay();
            break;
        case PAGE_BLESSING:
            drawBlessingOverlay();
            break;
        case PAGE_WITCH:
            drawWitchOverlay();
            break;
        case PAGE_SMITH:
            drawSmithOverlay();
            break;
        case PAGE_PANDORA:
            drawPandoraOverlay();
            break;
        case PAGE_HEALPOOL:
            drawHealPoolOverlay();
            break;
        case PAGE_BANDAGE:
            drawBandageOverlay();
            break;
        case PAGE_VICTORY:
            drawVictoryOverlay();
            break;
        case PAGE_STORY:
            drawStoryOverlay();
            break;
        default:
            break;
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
            playButtonSfx();
            startGame();
            return true;
        }
        if (inside(makerect(1050, 320, 630, 64), x, y)) {
            playButtonSfx();
            startGame(); //读档
            return true;
        }
        if (inside(makerect(1365, 392, 315, 64), x, y)) {
            playButtonSfx();
            showTeampage();
            return true;
        }
        if (inside(makerect(1050, 500, 310, 64), x, y)) {
            playButtonSfx();
            showVolumePage();
            return true;
        }
        if (inside(makerect(1050, 604, 630, 80), x, y)) {
            playButtonSfx();
            return false;
        }
        if (inside(makerect(1050, 392, 310, 70), x, y)) {
            playButtonSfx();
            showHelpPage();
            return true;
        }
        return true;
    case PAGE_CLASS:
        return true;
    case PAGE_CHOICE:
        if (inside(makerect(1600, 20, 100, 80), x, y)) {
            playButtonSfx();
            showPausePage();
            return true;
        }
        for (int i = 0; i < 3; ++i) {
            if (inside(makerect(80 + i * 558, 188, 520, 328), x, y)) {
                playButtonSfx();
                chooseStage(i);
                return true;
            }
        }
        return true;
    case PAGE_VOLUME:
        if (inside(makerect(64, 32, 168, 56), x, y)) {
            playButtonSfx();
            returnFromVolume();
            return true;
        }
        if (inside(makerect(1250, 736, 180, 60), x, y)) {
            playButtonSfx();
            returnFromVolume();
            return true;
        }
        return true;
    case PAGE_STORY:
        advanceStory();
        return true;
    case PAGE_BATTLE:
        //展示暂停++
        if (inside(makerect(1650, 20, 100, 80), x, y)) {
            showPausePage();
            return true;
        }
        for (int i = n_battle.handcount - 1; i >= 0; --i) {
            if (inside(cardrect(i, n_battle.handcount), x, y)) {
                playCard(i);
                playCardSfx();
                playHitSfx();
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
            playButtonSfx();
            dismissMessage();
            return true;
        }
        return true;
    case PAGE_VICTORY:
        if (inside(makerect(596, 645, 610, 70), x, y)) {
            playButtonSfx();
            continueaftervictory();
            return true;
        }
        if (inside(makerect(596, 733, 610, 60), x, y)) {
            playButtonSfx();
            showMenu();
            return true;
        }
        return true;
    case PAGE_DEFEAT:
        if (inside(makerect(600, 504, 600, 70), x, y)) {
            playButtonSfx();
            retryBattle();
            return true;
        }
        if (inside(makerect(600, 593, 600, 60), x, y)) {
            playButtonSfx();
            showMenu();
            return true;
        }
        return true;

        //++
    case PAGE_PAUSE:
        if (inside(makerect(620, 395, 560, 75), x, y)) {
            playButtonSfx();
            resumeGame();
            return true;
        }
        if (inside(makerect(595, 480, 290, 70), x, y)) {
            playButtonSfx();
            showVolumePage();
            return true;
        }
        if (inside(makerect(905, 480, 295, 70), x, y)) {
            playButtonSfx();
            showHelpPage();
            return true;
        }
        if (inside(makerect(620, 555, 560, 65), x, y)) {
            playButtonSfx();
            showMenu();
            return true;
        }
        if (inside(makerect(750, 625, 300, 50), x, y)) {
            playButtonSfx();
            return false; // 直接退出
        }
        return true;
    case PAGE_TEAM:
        if (inside(makerect(64, 32, 168, 56), x, y)) {
            playButtonSfx();
            showMenu();
            return true;
        }
        return true;

        //全部都还只实现返回按钮
    case PAGE_BLESSING:
        if (inside(makerect(64, 32, 168, 56), x, y)) {
            playButtonSfx();
            showChoicepage();
            return true;
        }
        if (inside(makerect(140, 250, 480, 520), x, y)) {
            playButtonSfx();
            chooseBlessing(0);
            return true;
        }
        if (inside(makerect(660, 250, 480, 520), x, y)) {
            playButtonSfx();
            chooseBlessing(1);
            return true;
        }
        if (inside(makerect(1180, 250, 480, 520), x, y)) {
            playButtonSfx();
            chooseBlessing(2);
            return true;
        }
        return true;
    case PAGE_SMITH:
        if (inside(makerect(64, 32, 168, 56), x, y)) {
            playButtonSfx();
            showChoicepage();
            return true;
        }
        if (inside(makerect(94, 275, 284, 470), x, y)) {
            playButtonSfx();
            upgradeCard(0); // 普通攻击
            return true;
        }
        if (inside(makerect(400, 275, 312, 470), x, y)) {
            playButtonSfx();
            upgradeCard(8); // 迅捷攻击
            return true;
        }
        if (inside(makerect(734, 275, 299, 470), x, y)) {
            playButtonSfx();
            upgradeCard(5); // 圆盾
            return true;
        }
        if (inside(makerect(1055, 275, 323, 470), x, y)) {
            playButtonSfx();
            upgradeCard(6); // 神圣攻击
            return true;
        }
        if (inside(makerect(1400, 275, 306, 470), x, y)) {
            playButtonSfx();
            upgradeCard(7); // 穿刺攻击
            return true;
        }
        return true;
    case PAGE_SHOP:
        if (inside(makerect(64, 32, 168, 56), x, y)) {
            playButtonSfx();
            showChoicepage();
            return true;
        }
        if (currentstage >= 0 && currentstage < STAGE_COUNT &&
            std::wstring(n_stages[currentstage].name) == L"参天枯木") {
            if (inside(makerect(610, 285, 260, 430), x, y)) {
                playButtonSfx();
                takeTreeCard(0);
                return true;
            }
            if (inside(makerect(909, 285, 286, 430), x, y)) {
                playButtonSfx();
                takeTreeCard(8);
                return true;
            }
            if (inside(makerect(1234, 285, 297, 430), x, y)) {
                playButtonSfx();
                takeTreeCard(6);
                return true;
            }
        }
        return true;
    case PAGE_WITCH:
    case PAGE_PANDORA:
    case PAGE_HEALPOOL:

    case PAGE_BANDAGE:
    case PAGE_GIFT:
        if (inside(makerect(64, 32, 168, 56), x, y)) {
            playButtonSfx();
            showChoicepage();
            return true;
        }
        return true;
    //++
    case PAGE_HELP:
        if (inside(makerect(64, 32, 168, 56), x, y)) {
            playButtonSfx();
            returnFromHelp();
            return true;
        }
        return true;
    default:
        return true;
    }
};
