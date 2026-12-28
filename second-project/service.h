#pragma once
#include <string>
#include <vector>

/* 整个项目架构分层（github shh-framework 原有）：
      service ---- 战斗规则、数据、章节流程、页面状态
      view ------- 加载背景、绘制界面、鼠标命中判定，通过判定调用 service 函数
      main ------- 主循环、退出等

   可玩版本在原有架构上扩展；带【新增】标记的内容是为“完整可玩”新增的，
   不是从 GitHub 架构里原有的。
 */

// -------------------- 原有全局常量 --------------------
inline const int CLASS_COUNT = 3; // 职业数量（暂定三个）
inline const int CARD_COUNT = 15; //【新增】由 8 扩到 15：加入原型里的挥剑、守护之剑、月下护符、勇气等
inline const int ENEMY_COUNT = 5; // 怪物数量（4个小怪+1个boss）
inline const int HAND_COUNT = 8;  // 手牌上限
inline const int HAND_INIT = 8;   // 初始牌组（暂定八张；实际开局牌组见 RunState.deck）
inline const int STAGE_COUNT = 9;
inline const int MAX_BLESSINGS = 3;      //【新增】原型的“祝福栏 2/3”上限
inline const int SHOP_ITEM_COUNT = 4;    //【新增】村口杂货铺四个商品
inline const int WITCH_UPGRADE_COUNT = 4;//【新增】女巫夜摊四项基础属性升级
inline const int SMITH_OPTION_COUNT = 3; //【新增】铁匠铺三张可升级卡

// -------------------- 页面状态（原架构只有7页；本行起为原型新增并重排） --------------------
//【新增/重排】GitHub 原架构的 Page 只有 7 个枚举名：PAGE_MENU、PAGE_CLASS、PAGE_CHOICE、
// PAGE_BATTLE、PAGE_VOLUME、PAGE_MESSAGE、PAGE_DEFEAT。本地 21 页原型重排了编号并新增了
// PAGE_SHOP/PAGE_BLESSING/.../PAGE_EXIT_END 等页面；这些不是原架构里的枚举。
// 前 21 项对应原型 P1~P18、D1、D2、E2；PAGE_CLASS / PAGE_MESSAGE 是旧版骨架残留，不进流程。
enum Page {
    PAGE_MENU = 0,          // 原架构已有页面名（编号沿用）
    PAGE_CHOICE,            // 原架构已有页面名（编号被原型重排）
    PAGE_BATTLE,            // 原架构已有页面名（编号被重排）
    PAGE_VOLUME,            // 原架构已有页面名（编号被重排）
    PAGE_DEFEAT,            // 原架构已有页面名（编号被重排）
    PAGE_SHOP,              //【新增页面】P4 村口杂货铺
    PAGE_BLESSING,          //【新增页面】P5 森林精灵的祝福
    PAGE_CHEST,             //【新增页面】P6 宝箱 · 只有1张卡
    PAGE_WITCH,             //【新增页面】P7 女巫的夜摊
    PAGE_CARDPACK,          //【新增页面】P8 森林卡包（仅保留枚举位给 PAGE_FILE，本版无此界面、不会进入）
    PAGE_HELP,              //【新增页面】P10 游戏帮助
    PAGE_TEAM,              //【新增页面】P11 团队介绍
    PAGE_LEVELUP,           //【新增页面】P12 升级奖励
    PAGE_HEALPOOL,          //【新增页面】P13 回血池
    PAGE_BANDAGE,           //【新增页面】P14 绷带 · 单独事件
    PAGE_VICTORY,           //【新增页面】P15 战斗胜利
    PAGE_PANDORA,           //【新增页面】P17 潘多拉魔盒
    PAGE_SMITH,             //【新增页面】P18 铁匠铺
    PAGE_PAUSE,             //【新增页面】D1 暂停弹窗
    PAGE_EXIT_CONFIRM,      //【新增页面】D2 退出确认弹窗
    PAGE_EXIT_END,          //【新增页面】E2 退出游戏 · 结束态
    PAGE_CLASS,             // 原架构已有页面名（旧原型保底页，不进本版流程）
    PAGE_MESSAGE            // 原架构已有页面名（旧原型保底页，不进本版流程）
};

// -------------------- 原有数据枚举（保留以兼容旧接口） --------------------
enum Stagetype {
    STAGE_SMALL = 0,  // 小怪关
    STAGE_BOSS,       // boss关
    STAGE_SHOP,       // 商店关
    STAGE_REWARD      // 奖励关
};

//【新增】卡牌类型。用于决定卡面配色、是否吃“第一张攻击牌”和“第一张技能牌”的祝福。
enum class CardKind { Attack, Skill, Power, Curse };

//【新增】路线事件的类型。P2 的三张路线卡会展示不同的名字、标签与说明。
enum class EventKind {
    Shop,      // P4 村口杂货铺
    Blessing,  // P5 森林精灵的祝福
    Chest,     // P6 宝箱
    Witch,     // P7 女巫的夜摊
    HealPool,  // P13 回血池
    Bandage,   // P14 绷带
    Pandora,   // P17 潘多拉魔盒
    Smith,     // P18 铁匠铺
    Battle,    // 普通战斗
    Boss       // 首领战
};

// -------------------- 原有职业、卡牌、敌人、关卡数据描述 --------------------
// 单个职业描述
struct CLASSinfo {
    const wchar_t* name;        // 职业名称
    const wchar_t* tag;         // 职业标签
    const wchar_t* description; // 职业描述
    int maxHP;                  // 最大血量
    int maxAP;                  // 最大行动力
};

// 单个卡牌描述
//【新增字段说明】原有 7 个字段保持不变，只在其后追加；原代码按顺序列出 7 个值的初始化仍合法（新字段用默认值）。
struct CARDinfo {
    const wchar_t* name;        // 卡牌名称
    const wchar_t* description; // 卡牌描述（牌面说明，不含升级后的数值时可被动态说明替换）
    int cost;                   // 花费行动力
    int damage;                 // 伤害（0 表示不造成伤害）
    int block;                  // 护盾（0 表示不获得护盾）
    int heal;                   // 回复生命值
    int draw;                   // 打出后抽几张牌
    // ----【新增】以下字段用于让卡牌效果可以真实结算 ----
    CardKind kind = CardKind::Attack; //【新增】卡牌类型：攻击 / 技能 / 装备 / 诅咒
    int rarity = 0;                   //【新增】稀有度：0=普通，1=稀有，2=特殊（这里主要给颜色提示留用）
    int rift = 0;                     //【新增】命中后给敌人施加的「裂痕」层数
    int nextAttackBonus = 0;          //【新增】勇气：本回合下一张攻击牌加多少伤害
    int gainAp = 0;                   //【新增】打出后立刻获得几点行动力
    int ward = 0;                     //【新增】本回合首次受伤减免多少
    int perTurnBlock = 0;             //【新增】圆盾：以后每个回合开始额外获得多少护盾
    bool exhaust = false;             //【新增】打出后是否进入消耗堆（不回到弃牌堆）
    bool pierce = false;              //【新增】是否无视护盾（穿刺伤害）
};

// 敌方单个招式
struct MoveInfo {
    const wchar_t* name; // 招式名
    int damage;          // 造成伤害
    int block;           // 获得护甲
};

// 单个敌人说明
struct Enemyinfo {
    const wchar_t* name; // 敌人名称
    int maxHP;           // 最大生命值
    int movecount;       // 实际有多少招式
    MoveInfo moves[5];   // 招式数组
};

// (三选一时用)单个关卡介绍（保留旧版接口与数据，新路线系统使用 RouteOption）
struct Stageinfo {
    const wchar_t* name;
    const wchar_t* description;
    Stagetype type;
    int enemyIndex;
};

// -------------------- 原有角色类（可玩版本补全了部分方法） --------------------
// 管理战斗中的角色对象
class Character {
public:
    Character(const std::wstring& name = L"", int maxHP = 0); // 有参构造
    virtual ~Character() = 0; // 纯虚析构，让基类能安全析构派生类
    const std::wstring& name() const { return m_name; }
    int hp() const { return m_hp; }
    int maxHp() const { return m_maxHP; }
    int block() const { return m_block; }
    bool isDead() const { return m_hp <= 0; }

    int heal(int num);          // 回复生命，返回实际回复量（不超过最大生命）
    void gainBlock(int num);    // 增加护盾
    int takeDamage(int num);    // 受伤：护盾先吸收，返回实际扣除的生命
    // ----【新增】战斗效果需要的辅助方法 ----
    void clearBlock();          // 回合开始时把护盾清空（不改变血量）
    int takePiercingDamage(int num); // 穿刺伤害：绕过护盾，直接扣血

    virtual std::wstring statusline() = 0; // 状态文字

protected:
    std::wstring m_name;
    int m_hp;
    int m_maxHP;
    int m_block;
};

// 玩家类（在 Character 上增加行动力）
class Player : public Character {
public:
    Player();
    Player(const std::wstring& name, int maxHp, int maxAP);
    int ap() const { return m_ap; }
    int maxAP() const { return m_maxAP; }
    void addAP(int num);   // 增加行动力，最多到行动力上限
    void spendAP(int num); // 扣除行动力，不会低于0
    // ----【新增】战斗循环要用的方法 ----
    void refillAP();       // 回合开始时把行动力恢复到上限
    void grantAP(int num); // 额外获得行动力（可以超过本回合上限，用于祝福/卡牌奖励）

    std::wstring statusline();

private:
    int m_ap;
    int m_maxAP;
};

// 敌人类（使用 Enemyinfo 的招式表）
class Enemy : public Character {
public:
    Enemy();
    Enemy(const Enemyinfo& info);
    const MoveInfo& currentMove(); // 返回当前招式的数据
    void advanceMove();            // 敌人出完招后切换到下一招
    std::wstring statusline();

private:
    Enemyinfo m_info;
    int m_moveindex;
};

// -------------------- 原有战斗状态结构体（保留字段名） --------------------
struct Battlestatus {
    int result;  // 1=胜利，-1=失败，0=进行中
    int turn;    // 当前第几回合
    Player player;
    Enemy enemy;
    int handcount;
    int hand[HAND_COUNT];       // 手牌里每张牌的卡牌下标（指向 n_cards）
    std::vector<std::wstring> logs; // 战斗日志
};

// --------------------【新增】可玩版本的跑团 / 战斗附加状态 --------------------
//【新增】一局旅程的长期状态。放在全局 g_run 里，主页、商店、奖励都读写它。
struct RunState {
    int hp = 48;                 //【新增】当前生命（初始 48）
    int maxHp = 62;              //【新增】最大生命
    int gold = 86;               //【新增】金币（初始 86）
    int level = 3;               //【新增】等级（初始 Lv.3，第一次胜利升 Lv.4）
    int xp = 0;                  //【新增】当前经验
    int xpToNext = 12;           //【新增】升到下一级所需经验（第一次胜利刚好触发升级）
    int battleMaxAp = 1;         //【新增】战斗每回合的行动力上限：按需求初始只有 1 点
    int startBlock = 0;          //【新增】每场战斗开局额外护盾（女巫夜摊可提升）
    int openingDrawBonus = 0;    //【新增】每场战斗第一回合额外抽牌（女巫夜摊可提升）
    int steps = 0;               //【新增】已走完多少条路线（统计用）
    int battlesWon = 0;          //【新增】已击败多少名敌人（统计用）
    int bandageUses = 2;         //【新增】绷带还能用几次
    bool bossDefeated = false;   //【新增】是否击败最终 Boss
    bool finished = false;       //【新增】是否已通关（显示结局画面）
    bool usedHealPool = false;   //【新增】这一局的回血池是否已使用
    bool pandoraUsed = false;    //【新增】这一局是否已经签过魔盒契约
    bool blessingFirefly = false;//【新增】祝福：每场第一张攻击牌 +3
    bool blessingTree = false;   //【新增】祝福：最大生命 +8 并回复 8（一次性，记录是否拿过）
    bool blessingMoon = false;   //【新增】祝福：每回合第一张技能牌 -1 行动力
    bool pactBlood = false;      //【新增】魔盒契约1：最大生命 -5，换第一张攻击牌 +2
    bool pactDraw = false;       //【新增】魔盒契约2：每回合少抽1张，换每回合 +1 行动力
    bool pactVow = false;        //【新增】魔盒契约3：不能用药水，换每回合首次受伤 -2
    bool relicCopper = false;    //【新增】遗物：每场战斗首次受伤 -2
    bool levelUpPending = false; //【新增】胜利后是否还要进 P12 选升级奖励
    int cardLevels[CARD_COUNT] = {}; //【新增】每张卡的打磨等级（0未升级，1已升级；铁匠铺只升 3 种）
    bool shopSold[SHOP_ITEM_COUNT] = {};     //【新增】杂货铺每件商品本次是否售出
    bool witchSold[WITCH_UPGRADE_COUNT] = {}; //【新增】女巫夜摊每项本次是否买过
    bool smithSold[SMITH_OPTION_COUNT] = {};  //【新增】铁匠铺每张卡是否升级过
    std::vector<int> deck;       //【新增】玩家牌组：保存的是 n_cards 的下标；初始只有 5 张
};

//【新增】一场战斗内部的临时状态（进入新战斗时重置，不带到下一场）。
struct BattleExtra {
    int enemyIndex = -1;       //【新增】当前敌人的 n_enemies 下标，失败重试要用
    bool bossBattle = false;   //【新增】当前是不是 Boss 战
    int enemyRift = 0;         //【新增】敌人身上的裂痕层数（影响挥剑/破晓的伤害）
    int nextAttackBonus = 0;   //【新增】勇气给下一张攻击牌的增伤
    int ward = 0;              //【新增】本回合首次受伤还要减多少
    int perTurnBlock = 0;      //【新增】圆盾给每回合开始时的额外护盾
    bool firstAttackUsed = false;        //【新增】本场战斗是否已经打出过攻击牌
    bool firstSkillUsedThisTurn = false; //【新增】本回合是否已经打过技能牌（月光庇佑用）
    bool copperUsed = false;             //【新增】本场战斗铜护符是否已经挡过一次伤害
    bool vowUsed = false;                //【新增】本回合契约3的减伤是否用过
    int battleStartHp = 0;               //【新增】本场战斗开始时的生命，失败重试时还原
    int rewardGold = 0;                  //【新增】上一场胜利的金币奖励（P15 显示用）
    int rewardXp = 0;                    //【新增】上一场胜利的经验奖励（P15 显示用）
};

//【新增】P2 路线上的一张选项卡。就是原型里的“路径一/二/三”。
struct RouteOption {
    EventKind event = EventKind::Battle; //【新增】走这条路会遇到什么事件
    int enemyIndex = -1;                 //【新增】仅 Battle/Boss 有效：对应 n_enemies 的下标
};

// -------------------- 原有全局变量区 --------------------
extern Page n_page;
extern int n_classIndex;          // 当前职业：0 女骑士，1 游侠，2 修女
extern int n_volume;              // 当前音量，0 ~ 100
extern int n_defeated;            // 已击败几个小怪
extern int n_choiceStages[3];     // 三选框的三个关卡下标（旧接口保留；新路线存在 g_routeOffers）
extern std::wstring n_messageTitle; // 弹窗标题
extern std::wstring n_messageText;  // 弹窗内容
extern Page n_messageBack;          // 弹窗点“确定”后回到哪一页
extern Battlestatus n_battle;    // 战斗状态

// 静态数据(辅助view)
extern const CLASSinfo n_classes[CLASS_COUNT];
extern const CARDinfo n_cards[CARD_COUNT];
extern const Enemyinfo n_enemies[ENEMY_COUNT];
extern const Stageinfo n_stages[STAGE_COUNT];
extern const int startCards[CLASS_COUNT][HAND_INIT];
extern std::vector<int> cardsdeck; // 战斗中的牌库（抽牌堆）
extern std::vector<int> discard;   // 战斗中的弃牌堆
extern int currentstage;           // 当前关卡下标（旧接口保留）
extern int lastshop;               // 上一次出现的商店下标（旧接口保留）
extern int lastreward;             // 上一次出现的奖励下标（旧接口保留）

// ----【新增】可玩版本的全局状态 ----
extern RunState g_run;                  // 整局持久状态（血量、金币、牌组、祝福等）
extern BattleExtra g_battleExtra;       // 当前战斗临时状态
extern std::vector<RouteOption> g_routeOffers; //【新增】P2 当前 3 张路线选项（可能少于3张，当牌池用完时）
extern std::wstring g_noticeText;       //【新增】给界面显示的一条提示文字
extern int g_noticeSerial;              //【新增】提示序号每次+1，view 发现序号变化就弹提示

// -------------------- 原有接口 --------------------
void serviceInit();
void showClassPage();
void showVolumePage();
void showMenu();
void selectClass(int index);
void startGame();              // P1 开始游戏：重置整局 → P2
void changeVolume(int d);
void chooseStage(int index);   // P2 选择第 index 张路线卡
void dismissMessage();
void retryBattle();            // P16 从存档重来
void playCard(int handIndex);  // P3 打出第 handIndex 张手牌
void endTurn();                // P3 结束回合

// --------------------【新增】可玩版本 service 接口 --------------------
bool hasSavedGame();                   // 是否存在本机存档
bool continueGame();                   // 读档并回到路线选择
void returnToRoute();                  // 完成事件/回到 P2（同时存档）
void victoryContinue();                // P15 点击“继续赶路”或结局回主菜单
void chooseLevelReward(int index);     // P12 选择升级奖励 (0/1/2)
int GetBlessingCount();                 // 当前已拿到的祝福数量（P5 右上角显示用）
int GetCardCost(int cardId);           // 当前实际要花多少行动力（含月光庇佑折扣）
std::wstring GetCardEffectText(int cardId); // 考虑升级后的牌面说明
const wchar_t* GetCardKindName(CardKind kind); // 攻击/技能/装备/诅咒 文字
const wchar_t* GetRouteTitle(const RouteOption& option); // 路线卡大标题
const wchar_t* GetRouteTag(const RouteOption& option);   // 路线卡右上标签
const wchar_t* GetRouteDescription(const RouteOption& option); // 路线卡短说明

bool buyShopItem(int index);           // P4 买第 index 件商品
bool takeBlessing(int index);          // P5 选第 index 个祝福
bool openChest();                      // P6 打开宝箱
bool useHealPool();                    // P13 回满生命（一次）
bool useBandage();                     // P14 用一次绷带（回复10，最多2次）
bool signPandora(int index);           // P17 签第 index 条契约
bool buyWitchUpgrade(int index);       // P7 买第 index 项基础升级
bool upgradeAtSmith(int index);        // P18 花金币升级第 index 张卡（0挥剑1举盾2勇气）
void notice(const std::wstring& message); // 设置 g_noticeText 并让 view 弹出提示
