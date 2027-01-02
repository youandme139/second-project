//--------------实现service.h函数------------------
//   1。 数据表：职业、卡牌、敌人、关卡
//   2. 战斗：抽牌、出牌、敌人回合、胜负
//   3. 流程：三选框、Boss 出现、失败重试、弹窗内容

#include "service.h"
#include <algorithm>
#include <ctime>
#include <cstdlib>
#include <random>

// 洗牌和随机事件共用的随机数引擎，只创建一次
static std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));
//--------------------------------------
//Character及其派生类中函数的实现
//--------------------------------------

//Character基类以及派生类里的各函数实现
/*
负责人：zjay

*/
Character::Character(const std::wstring &name, int maxHp)
    : m_name(name), m_hp(std::max(1, maxHp)), m_maxHP(std::max(1, maxHp)), m_block(0) {
}

void Character::gainBlock(int n) {
    m_block += n;
}
// 加护盾
// 收到伤害先扣护盾，当护盾扣完再扣血 返回实际扣的血量
int Character::takeDamage(int n) {
    if (isDead())
        return 0;
    int absorbe = 0;
    if (n > m_block)
        absorbe = m_block;
    else
        absorbe = n;
    m_block -= absorbe;
    // 计算超出护盾的伤害
    int loss = n - absorbe;
    m_hp -= loss;
    return loss;
} // 扣血   返回实际治疗血量

int Character::heal(int n) {
    if (isDead())
        return 0;
    int t = 0;
    if (n + m_hp > m_maxHP)
        t = (m_maxHP - m_hp);
    else
        t = n;
    m_hp += t;

    return t;
}

Character::~Character() = default;

Player::Player() : Character(), m_ap(0), m_maxAP(1) {
} // 这俩个ap是行动力 当前行动力和最大行动力

Player::Player(const std::wstring &name, int maxHp, int maxAp)
    : Character(name, maxHp), m_ap(std::max(1, maxAp)), m_maxAP(std::max(1, maxAp)) {
}
// 增加行动力，不能超过玩家最大行动力的上限，当有卡牌或者祝福的效果为增加行动力时可以调用
void Player::addAP(int n) {
    int t = 0;
    if (n + m_ap > m_maxAP)
        t = m_maxAP - m_ap;
    else
        t = n;
    m_ap += t;
}

void Player::spendAP(int n) {
    int t = (m_ap - n);
    if (t < 0)
        m_ap = 0;
    else
        m_ap -= n;
}
// 玩家状态显示：职业    生命值 护盾 行动力。
std::wstring Player::statusline() {
    return m_name + L"\n生命：" + std::to_wstring(m_hp) + L"/" + std::to_wstring(m_maxHP) + L"    护盾：" + std::to_wstring(m_block) +
           L"\n行动力：" + std::to_wstring(m_ap) + L"/" + std::to_wstring(m_maxAP);
}

// 参数：      敌人的消息：名字 最大血量 招式数量
//          当前招式的下标
Enemy::Enemy() : Character(L"敌人", 1), m_info{}, m_moveindex(0) {
}

Enemy::Enemy(const Enemyinfo &info) : Character(info.name, info.maxHP), m_info(info), m_moveindex(0) {
}
//敌人招式
const MoveInfo &Enemy::currentMove() {
    return m_info.moves[m_moveindex];
}
//  敌人的下一招 当敌人招数用完时要把招数下标置为0
void Enemy::advanceMove() {
    if (m_info.movecount <= 0) {
        m_moveindex = 0;
        return;
    }
    m_moveindex = (m_moveindex + 1) % m_info.movecount;
}
//敌人的状态栏 ：生命护盾和下一步该怎么做
std::wstring Enemy::statusline() {
    std::wstring text =
        m_name + L"\n生命：" + std::to_wstring(m_hp) + L"/" + std::to_wstring(m_maxHP) + L"    护盾：" + std::to_wstring(m_block);
    if (m_info.movecount > 0) {
        const MoveInfo &next = currentMove();
        text += L"\n下一招：" + std::wstring(next.name != nullptr ? next.name : L"无");
        if (next.damage > 0) {
            text += L"  伤害：" + std::to_wstring(next.damage);
        }
        if (next.block > 0) {
            text += L"  护盾：" + std::to_wstring(next.block);
        }
    }
    return text;
    // 如果敌人有招式的话
}

//---------------------------------
//静态数据表
//---------------------------------
//负责人：zjay
// 职业的资料卡，有三个职业
const CLASSinfo n_classes[CLASS_COUNT] = {
    {L"小明羽", L"战士", L"高生命高攻击，主要打续航和装备流", 30, 1}, // 最大生命值 30，行动力 1
    {}, // 第二个职业暂未填写
    {}, // 第三个职业暂未填写
};
const CARDinfo n_cards[CARD_COUNT] = {
    // 普通攻击按图片数值为1伤；迅捷攻击为5伤抽1
    {L"普通攻击", L"造成1点伤害。", 0, 1, 0, 0, 0},
    {L"普通攻击", L"造成1点伤害。", 0, 1, 0, 0, 0},
    {L"普通攻击", L"造成1点伤害。", 0, 1, 0, 0, 0},
    {L"普通攻击", L"造成1点伤害。", 0, 1, 0, 0, 0},
    {L"普通攻击", L"造成1点伤害。", 0, 1, 0, 0, 0},
    {L"圆盾", L"每回合获得 3 点护盾。", 0, 0, 3, 0, 0},
    {L"神圣攻击", L"造成3点伤害，并回复等量生命。", 1, 3, 0, 3, 0},
    {L"穿刺攻击", L"造成9点伤害", 1, 9, 0, 0, 0},
    {L"迅捷攻击", L"造成5点伤害，抽1张牌。", 1, 5, 0, 0, 1},
};
const Enemyinfo n_enemies[ENEMY_COUNT] = {
    {L"小木匠", 25, 1, {{L"最好的朋友", 0, 4}}}, // 只会防御
    {L"巡逻兵", 25, 2, {{L"呵斥", 4, 0}, {L"掠夺", 0, 4}}}, //造成4点伤害和获得4点生命
    {L"伐木工", 36, 2, {{L"斧攻", 10, 0}, {L"脚踢", 6, 0}}},
    {L"荆棘骑士", 38, 3, {{L"缠绕", 7, 0}, {L"斩击", 12, 0}, {L"风滚草", 0, 7}}},
    {L"墓场鬼魂", 45, 3, {{L"招魂", 8, 0}, {L"幽灵之火", 0, 8}, {L"灵魂侵袭", 8, 0}}},
}; // 敌人的资料 最大生命实际招数

const Stageinfo n_stages[STAGE_COUNT] = {
    {L"儿时秋千", L"面对的第一只敌人,先熟悉游戏玩法", STAGE_SMALL, 0},
    {L"巡逻守卫", L"巡逻兵在这里巡逻", STAGE_SMALL, 1},
    {L"旧货摊", L"未预料到的商店，或许可以补充物资", STAGE_SHOP, 0},
    {L"林间小径", L"伐木工认为你对他的劳动果实别有所图", STAGE_SMALL, 2},
    {L"古树泉眼", L"终于有一个歇脚的地方了，暂时整顿片刻", STAGE_REWARD, 0},
    {L"荆棘之地", L"你来到了荆棘骑士的领地，小心他的斩击！", STAGE_SMALL, 3},
    {L"参天枯木", L"一颗衰败的古树，古树里有会说话猫头在招呼你", STAGE_SHOP, 0},
    {L"月下祭台", L"或许是鬼魂的祭品，不过劳累的你已经顾不得什么了", STAGE_REWARD, 0},
    {L"阴森墓场", L"鬼魂拦住了你并且要你带他去找妈妈", STAGE_BOSS, 4},

    {L"女巫的夜摊", L"女巫在夜里摆摊，出售一些稀奇古怪的东西", STAGE_WITCH, 0},
    {L"铁匠铺", L"花金币，把用顺手的卡牌再打磨一遍", STAGE_SMITH, 0},
    {L"潘多拉魔盒", L"用一部分自己，换一份不属于人的祝福", STAGE_PANDORA, 0},
    {L"回血池", L"月光落在水面上，伤口正一点点合拢", STAGE_HEALPOOL, 0},
    {L"绷带", L"林间小屋里，只找到一条旧绷带", STAGE_BANDAGE, 0},
    {L"藏着一张卡的旧木箱", L"草丛里传来一声轻响，像是有人留了一张卡牌", STAGE_GIFT, 0},
}; //注意顺序
const int startCards[CLASS_COUNT][HAND_INIT] = {
    {8, 0, 0, 0, 0, 5, 6, 7}, // 骑士卡组：迅捷攻击 + 四张普通攻击 + 圆盾/神圣攻击/穿刺攻击
    {8, 0, 0, 0, 0, 5, 6, 7},
    {0, 0, 0, 0, 0, 5, 6, 7},
}; //记录每个职业的初始牌组：卡牌下标(n_cards数组)

//--------------------------------
//动态数据
//--------------------------------
Page n_page = PAGE_MENU; //菜单变量
int n_classIndex = 0; //职业索引
int n_volume = 50; //音量默认50
int n_defeated = 0; //击败怪物数
int n_choiceStages[3] = {/*写stages数组中的下标 */ 0, 1, 2}; //三选一界面（初始化）
std::wstring n_messageTitle; //弹窗标题
std::wstring n_messageText; //弹窗正文
Page n_messageBack = PAGE_MENU; //此界面结束后将要返回的界面
Page n_helpBack = PAGE_MENU;
Page n_volumeBack = PAGE_MENU;
Page n_pauseBack = PAGE_MENU;
Battlestatus n_battle; //战斗状态

std::vector<int> cardsdeck; //牌库
std::vector<int> discard; //弃牌堆
int currentstage = -1; //当前关卡(记录当前怪物是第几关)
int lastshop = -1; //记录上一次出现的商店的下标
int lastreward = -1; //记录上一次出现的奖励的下标
static int n_storyIndex = 0; //战斗前剧情当前页
static bool n_storyEnding = false; //是否在播放战斗后的结尾剧情
static Page n_storyReturnPage = PAGE_CHOICE; //剧情结束后返回的页面
static const int n_storyPageCounts[STAGE_COUNT] = {9, 8, 0, 6, 0, 9, 0, 0, 6}; //第一关 9，第二关 8，第三关 6，第四关 9，第五关 6
static const int n_storyEndingPageCounts[STAGE_COUNT] = {0, 0, 0, 0, 0, 8, 0, 0, 10}; //第四关 8 页，第五关 10 页

// 一次冒险中持续生效的祝福和卡牌升级
static int n_maxHpBonus = 0;
static int n_maxApBonus = 0;
static int n_normalAttackBonus = 0;
static int n_cardUpgrade[CARD_COUNT] = {};
static std::vector<int> n_runDeck;

static void resetRunBonuses() {
    n_maxHpBonus = 0;
    n_maxApBonus = 0;
    n_normalAttackBonus = 0;
    for (int &level : n_cardUpgrade) {
        level = 0;
    }
}

static void resetRunDeck() {
    n_runDeck.assign(startCards[n_classIndex], startCards[n_classIndex] + HAND_INIT);
}

//----------------------------------------
//静态函数（不用与界面建立联系的）
//----------------------------------------

//负责人：组长
//战斗日志追加
static void addlog(const std::wstring &text) {
    /*
   首先判断传入的text是否合理
   合理就尾插进logs里面
*/
    if (text.empty())
        return;
    n_battle.logs.push_back(text);
}

//从手牌中删掉第index张牌
static void removehandcard(int index) {
    /*
   先做越界保护,如果下标小于0或者超出当前手牌数量，直接return
*/
    if (index < 0 || index >= n_battle.handcount)
        return;
    //删除：把第index张牌后面的牌全部前移
    for (int i = index; i < n_battle.handcount - 1; i++) {
        n_battle.hand[i] = n_battle.hand[i + 1];
    }
    //更新当前手牌数量
    n_battle.handcount--;
}

//从牌库中抽n张牌(回合结束时洗牌堆)
static void pickcards(int n) {
    /*
  用一个for循环，每次抽牌时先判断当前手牌数量是否超出上限和牌库里面是否还有牌
*/
    for (int i = 0; i < n; i++) {
        //
        if (n_battle.handcount >= HAND_COUNT || cardsdeck.empty())
            break;
        // 取牌库末尾作为牌库顶，放进手牌末尾
        n_battle.hand[n_battle.handcount] = cardsdeck.back();
        n_battle.handcount++;
        cardsdeck.pop_back();
    }
}

//重新抽三选框（注意不要重复）
static void refreshchoices() {
    /*
      三选框由“两个已完成事件关 + 下一只小怪/Boss”组成。
      当前只开放古树泉眼、参天枯木、月下祭台、铁匠铺；
      小怪按 n_defeated 依次推进，4 只小怪打完出 Boss。
    */
    std::vector<int> events;
    std::vector<int> monsters;
    int boss = -1;

    for (int i = 0; i < STAGE_COUNT; ++i) {
        if (n_stages[i].type == STAGE_SMALL) {
            monsters.push_back(i);
        } else if (n_stages[i].type == STAGE_BOSS) {
            boss = i;
        }
    }
    // 当前只开放已经完成的事件关：古树泉眼、参天枯木、月下祭台、铁匠铺
    for (int stageIndex : {4, 6, 7, 10}) {
        events.push_back(stageIndex);
    }

    int first = -1;
    int second = -1;
    if (!events.empty()) {
        std::uniform_int_distribution<int> dist(0, static_cast<int>(events.size()) - 1);
        first = events[dist(rng)];
        if (events.size() > 1) {
            do {
                second = events[dist(rng)];
            } while (second == first);
        } else {
            second = first;
        }
    }
    n_choiceStages[0] = first;
    n_choiceStages[1] = second;
    if (n_defeated < static_cast<int>(monsters.size())) {
        n_choiceStages[2] = monsters[n_defeated];
    } else if (boss >= 0) {
        n_choiceStages[2] = boss;
    } else {
        n_choiceStages[2] = 0;
    }
}

//战斗开始时初始化玩家，敌人，牌库，手牌(较难)
//因为包含洗牌操作，所以引入一下stl中shuffle的定义:
/*
std::shuffle 它是一个函数模板，定义在 <algorithm> 头文件中
函数原型：void shuffle(RandomIt first, RandomIt last, URBG&& g);
first:区间的起始迭代器
last：区间的结束迭代器
g:    随机数引擎(例如：std::mt19937)

*/

//负责人：珊瑚海
static void startBattle(int stageindex) {
    currentstage = stageindex;
    n_battle = Battlestatus();
    const CLASSinfo &cls = n_classes[n_classIndex];
    const Stageinfo &stage = n_stages[stageindex];
    n_battle.result = 0;
    n_battle.turn = 1;
    n_battle.player = Player(std::wstring(cls.name), cls.maxHP + n_maxHpBonus, cls.maxAP + n_maxApBonus);
    n_battle.enemy = Enemy(n_enemies[stage.enemyIndex]);
    n_battle.handcount = 0;
    cardsdeck = n_runDeck;
    discard.clear();
    std::random_device rd;
    std::mt19937 gn(rd());
    std::shuffle(cardsdeck.begin(), cardsdeck.end(), rng);
    pickcards(5);
    addlog(L"战斗开始！");
    addlog(L"第1回合开始");
    n_page = PAGE_BATTLE;
}

// 战斗结束后切页面：小怪 -> 三选框,Boss -> 通关弹窗,失败 -> 失败页
static void finishbattle() {
    if (n_battle.result == 0)
        return;
    if (n_battle.result == -1) {
        n_page = PAGE_DEFEAT;
        return;
    }
    const Stageinfo &stage = n_stages[currentstage];
    if (stage.type == STAGE_BOSS) {
        n_messageText = L"明羽最终找到了妈妈,本章通关！";
        n_messageTitle = L"章节通关";
        n_page = PAGE_MESSAGE;
        n_messageBack = PAGE_MENU;
    } else {
        n_defeated++;
        refreshchoices();
        n_page = PAGE_VICTORY;
    }
}

//=========================================
//对外函数（view层调用）
//=========================================

//负责人：散落
//界面流转
//程序启动时由 main函数调用一次
void serviceInit() {
    /*

* 
 功能：
1.用当前时间设置随机种子:std::srand(static_cast<unsigned>(std::time(nullptr)));
2.初始化页面为 PAGE_MENU
3.职业下标设为 0（女骑士）
4.音量设为 50
5.已击败小怪数设为 0
6.清空战斗状态
  
*/
    std::srand(static_cast<unsigned>(std::time(nullptr))); //选择商店和奖励变体时用
    n_page = PAGE_MENU;
    n_helpBack = PAGE_MENU;
    n_volumeBack = PAGE_MENU;
    n_pauseBack = PAGE_MENU;
    resetRunBonuses();
    n_classIndex = 0;
    resetRunDeck();
    n_storyIndex = 0;
    n_storyEnding = false;
    n_storyReturnPage = PAGE_CHOICE;
    n_volume = 30;
    n_defeated = 0;
    n_battle = Battlestatus{};
    lastreward = -1;
    lastshop = -1;
    currentstage = -1;
}

//将当前页面切换为选角页 PAGE_CLASS
void showClassPage() {
    n_page = PAGE_CLASS;
}

//将当前页面切换为音量页 PAGE_VOLUME
void showVolumePage() {
    if (n_page != PAGE_VOLUME) {
        n_volumeBack = n_page;
    }
    n_page = PAGE_VOLUME;
}

//将当前页面切换为主菜单 PAGE_MENU
void showMenu() {
    n_page = PAGE_MENU;
}

void showTeampage() {
    n_page = PAGE_TEAM;
}

void showChoicepage() {
    n_page = PAGE_CHOICE;
}

//帮助页面++
void showHelpPage() {
    if (n_page != PAGE_HELP) {
        n_helpBack = n_page;
    }
    n_page = PAGE_HELP;
}
void returnFromHelp() {
    if (n_helpBack >= PAGE_MENU && n_helpBack < PAGE_COUNT) {
        n_page = n_helpBack; //也就是说如果n_volumeback没有更新的话就说明在主菜单
    } else {
        n_page = PAGE_MENU;
    }
}

//暂停界面++
void showPausePage() {
    if (n_page == PAGE_BATTLE || n_page == PAGE_CHOICE) {
        n_pauseBack = n_page;
        n_page = PAGE_PAUSE;
    }
}

void resumeGame() {
    if (n_page == PAGE_PAUSE) {
        if (n_pauseBack >= PAGE_MENU && n_pauseBack < PAGE_COUNT) {
            n_page = n_pauseBack;
        } else {
            n_page = PAGE_BATTLE;
        }
    }
}
void returnFromVolume() {
    if (n_volumeBack >= PAGE_MENU && n_volumeBack < PAGE_COUNT) {
        n_page = n_volumeBack; //也就是说如果n_volumeback没有更新的话就说明在主菜单
    } else {
        n_page = PAGE_MENU;
    }
}

//负责人：科莫多俊汐
void selectClass(int index) {
    /*
  负责人：

  功能：index：职业下标，范围 0～2
        合法时保存到 n_classIndex，并返回主菜单
        如果下标越界，则不执行任何操作
*/
    if (index >= 0 && index <= 2) {
        n_classIndex = index;
        showMenu();
    } else {
        return;
    }
}

void changeVolume(int d) {
    /*
  负责人：

  功能：
 1.d：音量变化量；View 传入 +5 或 -5
 2.在现有音量上增加d，再把结果限制在 0～100
 3.只改变内存中的 n_volume，不保存到文件
*/
    if ((n_volume + d) > 100) {
        n_volume = 100;
    } else if ((n_volume + d) < 0) {
        n_volume = 0;
    } else {
        n_volume += d;
    }
}

//章节流程
//对应主菜单的“开始游戏”
void startGame() {
    /*
   负责人：

   功能：
       1. 将 n_defeated 清零
       2. 将 lastShop、lastReward 重置
       3. 调用内部 refreshchoices() 重新生成三选框的三张卡
       4. 将页面切换为 PAGE_CHOICE

 */
    n_defeated = 0;
    lastshop = -1;
    lastreward = -1;
    resetRunBonuses();
    resetRunDeck();
    n_storyIndex = 0;
    n_storyEnding = false;
    n_storyReturnPage = PAGE_CHOICE;
    refreshchoices();
    n_page = PAGE_CHOICE;
}
static void finishEvent() {
    n_page = PAGE_CHOICE;
    refreshchoices();
}

void chooseBlessing(int option) {
    if (option < 0 || option >= 3) {
        return;
    }
    if (option == 0) {
        n_maxHpBonus += 5;
    } else if (option == 1) {
        n_maxApBonus += 1;
    } else {
        n_normalAttackBonus += 1;
    }
    finishEvent();
}

bool upgradeCard(int cardId) {
    if (cardId < 0 || cardId >= CARD_COUNT) {
        return false;
    }

    if (cardId >= 0 && cardId <= 4) {
        // 普通攻击有多张不同下标，统一升级整套普通攻击
        if (n_cardUpgrade[0] != 0) {
            return false;
        }
        for (int i = 0; i <= 4; ++i) {
            n_cardUpgrade[i] = 1;
        }
    } else {
        if (n_cardUpgrade[cardId] != 0) {
            return false;
        }
        n_cardUpgrade[cardId] = 1;
    }

    finishEvent();
    return true;
}

bool takeTreeCard(int cardId) {
    if (currentstage < 0 || currentstage >= STAGE_COUNT ||
        std::wstring(n_stages[currentstage].name) != L"参天枯木") {
        return false;
    }
    if (cardId < 0 || cardId >= CARD_COUNT) {
        return false;
    }
    n_runDeck.push_back(cardId);
    finishEvent();
    return true;
}

int runDeckCount() {
    return static_cast<int>(n_runDeck.size());
}

int storyPageCount(int stageIndex) {
    if (stageIndex < 0 || stageIndex >= STAGE_COUNT) {
        return 0;
    }
    return n_storyPageCounts[stageIndex];
}

int storyPageIndex() {
    return n_storyIndex;
}

int storyEndingPageCount(int stageIndex) {
    if (stageIndex < 0 || stageIndex >= STAGE_COUNT) {
        return 0;
    }
    return n_storyEndingPageCounts[stageIndex];
}

bool storyIsEnding() {
    return n_storyEnding;
}

void advanceStory() {
    if (n_page != PAGE_STORY || currentstage < 0 || currentstage >= STAGE_COUNT) {
        return;
    }
    bool ending = n_storyEnding;
    int count = ending ? storyEndingPageCount(currentstage) : storyPageCount(currentstage);
    if (count <= 0) {
        if (ending) {
            n_storyEnding = false;
            n_storyReturnPage = PAGE_CHOICE;
            n_page = PAGE_CHOICE;
        } else {
            startBattle(currentstage);
        }
        return;
    }
    if (n_storyIndex + 1 < count) {
        n_storyIndex++;
    } else if (ending) {
        n_storyEnding = false;
        n_storyIndex = 0;
        if (n_storyReturnPage >= PAGE_MENU && n_storyReturnPage < PAGE_COUNT) {
            n_page = n_storyReturnPage;
        } else {
            n_page = PAGE_CHOICE;
        }
    } else {
        startBattle(currentstage);
    }
}

void chooseStage(int index) {
    /*
  负责人：

  功能：
  1.按照stage类型选择
  2.如果下标越界，则忽略本次操作；
  3. 如果选中的是商店或奖励：
  4. 设置 g_messageTitle、g_messageText；
  5. 将 g_messageBack 设为 PAGE_CHOICE；
  6. 将页面切换为 PAGE_MESSAGE；
  7. 如果选中的是怪物或 Boss：
  8. 调用内部 startBattle()；
  9. 将页面切换为 PAGE_BATTLE
*/
    int stageIndex = n_choiceStages[index];
    const Stageinfo &st = n_stages[stageIndex];

    switch (st.type) {
    case STAGE_SHOP:
        currentstage = stageIndex;
        n_page = PAGE_SHOP;
        break;
    case STAGE_REWARD:
        n_page = PAGE_BLESSING;
        break;
    case STAGE_SMITH:
        n_page = PAGE_SMITH;
        break;
    case STAGE_WITCH:
        n_page = PAGE_WITCH;
        break;
    case STAGE_PANDORA:
        n_page = PAGE_PANDORA;
        break;
    case STAGE_HEALPOOL:
        n_page = PAGE_HEALPOOL;
        break;
    case STAGE_BANDAGE:
        n_page = PAGE_BANDAGE;
        break;
    case STAGE_GIFT:
        n_page = PAGE_GIFT;
        break;
    case STAGE_SMALL:
    case STAGE_BOSS:
        if (storyPageCount(stageIndex) > 0) {
            currentstage = stageIndex;
            n_storyIndex = 0;
            n_storyEnding = false;
            n_storyReturnPage = PAGE_CHOICE;
            n_page = PAGE_STORY;
        } else {
            startBattle(stageIndex);
        }
        break;
    default:
        startBattle(stageIndex);
        break;
    }
}
//对应弹窗的“确定”按钮
void dismissMessage() {
    /*
负责人：

功能：对应弹窗的“确定”按钮
    如果当前是商店或奖励弹窗，则回到 PAGE_CHOICE；
    如果当前是 Boss 通关弹窗，则回到 PAGE_MENU
*/
    if (storyEndingPageCount(currentstage) > 0) {
        n_storyEnding = true;
        n_storyIndex = 0;
        n_storyReturnPage = (n_messageBack >= PAGE_MENU && n_messageBack < PAGE_COUNT) ? n_messageBack : PAGE_MENU;
        n_page = PAGE_STORY;
        return;
    }
    if (n_messageBack >= PAGE_MENU && n_messageBack < PAGE_COUNT) {
        n_page = n_messageBack;
    } else {
        n_page = PAGE_MENU;
    }
}

void continueaftervictory() {
    if (storyEndingPageCount(currentstage) > 0) {
        n_storyEnding = true;
        n_storyIndex = 0;
        n_storyReturnPage = PAGE_CHOICE;
        n_page = PAGE_STORY;
    } else {
        n_storyEnding = false;
        n_page = PAGE_CHOICE;
    }
}

//战斗操作
void retryBattle() {
    /*
 负责人：

 功能：
 1.对应失败页的“重新挑战”按钮
 2.重新开始当前这一关；
 3.将回合数重置为 1；
 4.只有失败页会调用它
*/
    if (currentstage < 0 || currentstage >= STAGE_COUNT) {
        return;
    }
    startBattle(currentstage);
    n_battle.result = 0;
    n_battle.turn = 1;
    n_page = PAGE_BATTLE;
}

static int cardDamageValue(int cardIndex) {
    int value = n_cards[cardIndex].damage;
    if (cardIndex >= 0 && cardIndex <= 4) {
        value += n_normalAttackBonus;
    }
    if (n_cardUpgrade[cardIndex] != 0) {
        value += 1;
    }
    return value;
}

static int cardBlockValue(int cardIndex) {
    return n_cards[cardIndex].block + (n_cardUpgrade[cardIndex] != 0 ? 1 : 0);
}

static int cardHealValue(int cardIndex) {
    return n_cards[cardIndex].heal + (n_cardUpgrade[cardIndex] != 0 ? 1 : 0);
}

void playCard(int handIndex) {
    /*
  

  功能：
  对应点击第index张手牌,函数会处理以下情况：
战斗已经结束（g_battle.result != 0）：直接返回；
手牌下标越界：直接返回；
行动力不足：直接返回；

否则：
1.从手牌中移除这张牌；
2.扣除行动力；
3.结算伤害、护甲、治疗、抽牌；
4.把这张牌放入弃牌堆；
5.判断敌人是否死亡、玩家是否死亡；
6.调用内部 finishBattle() 切换页面；
*/
    if (n_battle.result != 0) {
        return;
    }
    if (handIndex < 0 || handIndex >= HAND_COUNT) {
        return;
    }
    int cardIndex = n_battle.hand[handIndex]; //定义手牌对应的卡牌编号
    if (cardIndex < 0 || cardIndex >= CARD_COUNT) {
        return;
    }
    if (n_battle.player.ap() < n_cards[cardIndex].cost) {
        return;
    } else {
        removehandcard(handIndex);
        discard.push_back(cardIndex); //放入弃牌区

        n_battle.player.spendAP(n_cards[cardIndex].cost); //扣除行动力

        int damage = cardDamageValue(cardIndex);
        int block = cardBlockValue(cardIndex);
        int heal = cardHealValue(cardIndex);
        if (damage > 0) {
            n_battle.enemy.takeDamage(damage);
        }
        if (block > 0) {
            n_battle.player.gainBlock(block);
        }
        if (heal > 0) {
            n_battle.player.heal(heal);
        }
        if (n_cards[cardIndex].draw > 0) {
            pickcards(n_cards[cardIndex].draw); //结算伤害、护甲、治疗、抽牌；
        }
        if (n_battle.enemy.isDead()) {
            n_battle.result = 1;
            finishbattle();
            return;
        }
        if (n_battle.player.isDead()) {
            n_battle.result = -1;
            finishbattle();
            return; //判断敌人是否死亡、玩家是否死亡；
        }
    }
}

void endTurn() {
    /*
  


  功能：对应点击“结束回合”按钮
  1.如果战斗已经结束，函数会直接返回；
  2.敌人使用当前招式：
  3.对玩家造成伤害；
  4.给自己增加护甲；
  5.如果玩家死亡，则进入失败页并返回；
  6.敌人切换到下一招；
  7.如果牌库为空且弃牌堆非空，则把弃牌堆洗回牌库；
  8。回合数加 1；
  9.恢复行动力；
  10.抽 2 张牌



*/
    if (n_battle.result != 0) { //如果战斗已经结束，函数会直接返回
        return;
    }
    MoveInfo currentMove = n_battle.enemy.currentMove(); //敌人使用当前招式
    if (currentMove.damage > 0) {
        n_battle.player.takeDamage(currentMove.damage); //对玩家造成伤害
    }
    if (currentMove.block > 0) {
        n_battle.enemy.gainBlock(currentMove.block); //给自己增加护甲
    }
    if (n_battle.player.isDead()) {
        n_battle.result = -1;
        finishbattle();
        return; //如果牌库为空且弃牌堆非空，则把弃牌堆洗回牌库
    }

    n_battle.enemy.advanceMove(); //敌人切换到下一招

    if (cardsdeck.empty() && !discard.empty()) {
        cardsdeck.swap(discard); //如果牌库为空且弃牌堆非空，则把弃牌堆洗回牌库
        std::mt19937 rng(static_cast<unsigned>(std::time(nullptr))); //洗牌
    }
    n_battle.turn++; //回合数加 1
    n_battle.player.addAP(n_battle.player.maxAP() - n_battle.player.ap()); //恢复行动力
    pickcards(2); //抽 2 张牌
}
