#pragma once
#include <string>
#include <vector>

/*整个项目架构分层：
   service-----战斗规则，数据，章节流程，页面状态
      view-----加载背景，卡牌等图片，绘制界面，鼠标命中判定,通过判定调用service函数等
      main-----主循环，退出等
 */



 //作用：声明数据，战斗规则，章节流程，页面状态
 //--------------------service-------------------------------
 //全局变量(inline防止重复包含)
inline const int CLASS_COUNT = 3; //职业数量（暂定三个）
inline const int CARD_COUNT = 8;  //卡牌设计数量（暂定八个）
inline const int ENEMY_COUNT = 5; //怪物数量（暂定4个小怪+1个boss）
inline const int HAND_COUNT = 8;  //手牌上限（暂定八张）
inline const int HAND_INIT = 8;   //初始牌组（暂定八张）
inline const int STAGE_COUNT = 15;
//枚举当前界面名称类型 0,1,2,3,4,5,6
enum Page {
    PAGE_MENU = 0,   //主菜单   
    PAGE_CLASS,      //选角界面
    PAGE_CHOICE,     //三选一界面
    PAGE_BATTLE,     //战斗界面
    PAGE_VOLUME,     //音量设置界面

    PAGE_MESSAGE,    //boss战胜利弹框
    PAGE_SHOP,        //商店
    PAGE_BLESSING,    //祝福
    PAGE_WITCH,       //女巫
    PAGE_SMITH,       //铁匠铺
    PAGE_PANDORA,     //潘多拉
    PAGE_HEALPOOL,    //回血池
    PAGE_BANDAGE,     //绷带
    PAGE_GIFT,        //旧木箱
    PAGE_VICTORY,    // 战斗胜利
    PAGE_TEAM,      //团队展示
    PAGE_DEFEAT,      //失败界面
    PAGE_HELP,       //帮助界面
    PAGE_PAUSE,      //暂停界面
    PAGE_COUNT       // 页面总数

};

//枚举关卡类型 0,1,2,3
enum Stagetype {
    STAGE_SMALL = 0,  //小怪关
    STAGE_BOSS,       //boss关(结束后不跳三选一界面而是返回主菜单)
    STAGE_SHOP,       //商店关
    STAGE_REWARD,      //奖励关(可祝福or奖励)
    STAGE_WITCH,
    STAGE_SMITH,
    STAGE_PANDORA,
    STAGE_HEALPOOL,
    STAGE_BANDAGE,
    STAGE_GIFT,      //旧木箱
};

//单个职业描述
struct CLASSinfo {
    //用宽字符串用来打印信息
    const wchar_t* name;  //职业名称
    const wchar_t* tag;   //职业标签
    const wchar_t* description; //职业描述
    int maxHP;            //最大血量
    int maxAP;            //最大行动力
};

//单个卡牌描述
struct CARDinfo {
    const wchar_t* name;       //卡牌名称
    const wchar_t* description;//卡牌描述
    int cost;                  //花费行动力
    int damage;                //伤害
    int block;                 //护甲
    int heal;                  //回复生命值
    int draw;                  //打出后是否可额外抽牌
};

//敌方单个招式
struct MoveInfo {
    const wchar_t* name;      //招式名
    int damage;               //造成伤害
    int block;                //获得护甲
};

//单个敌人说明
struct Enemyinfo {
    const wchar_t* name;    //敌人名称
    int maxHP;              //最大生命值
    int movecount;          //实际有多少招式
    MoveInfo moves[5];      //招式数组
};

//(三选一时用)单个关卡介绍
struct Stageinfo {
    const wchar_t* name;
    const wchar_t* description;
    Stagetype type;
    int enemyIndex;  //看这是第几关的怪来判断是否到达boss关(商店与奖励关不用此变量（改为0就行）)
};




//管理战斗中的角色对象
class Character {
public:
    //有参构造对象
       //"wstring用来创建宽字符串对象"
    Character(const std::wstring& name = L"", int maxHP = 0);
    //纯虚析构(防止基类指针不释放派生类对象)
    virtual ~Character() = 0;
    //---------获取信息----------
    //返回名称
    const std::wstring& name() const {
        return m_name;
    }
    //返回当前血量
    int hp() const {
        return m_hp;
    }
    //返回最大血量
    int maxHp() const {
        return m_maxHP;
    }
    //返回护盾值
    int block() const {
        return m_block;
    }
    //判断
    bool isDead() const {
        return m_hp <= 0;
    }
    //----------获得效果接口-------------
    int heal(int num);
    void gainBlock(int num);
    int takeDamage(int num);


    //状态显示函数（显示状态到界面）
    virtual std::wstring statusline() = 0;


protected:
    std::wstring m_name;
    int m_hp;
    int m_maxHP;
    int m_block;
};

//玩家类(继承于character基类)
class Player : public Character {
public:
    Player();
    Player(/*引用省空间*/const std::wstring& name, int maxHp, int maxAP);
    int ap() {
        return m_ap;
    }
    int maxAP() const {
        return m_maxAP;
    }
    void addAP(int num);   //添加行动力
    void spendAP(int num); //扣除行动力

    std::wstring statusline(); //状态显示函数（显示状态到界面）

private:
    int m_ap;
    int m_maxAP;
};

//敌人类(继承于character基类)
class Enemy : public Character {
public:
    Enemy();
    //额外传一个敌人表(战斗用)
    Enemy(const Enemyinfo& info);
    const MoveInfo& currentMove();//返回当前这一招的数据
    void advanceMove(); //敌人出完招后，切换到下一招
    std::wstring statusline();//状态显示函数（显示状态到界面）
private:
    Enemyinfo m_info;
    int m_moveindex;
};

//战斗状态结构体定义
struct Battlestatus {
    int result;  // 1;胜利  -1；失败  0；进行中
    int turn;   //当前战斗进行到第几回合
    Player player;
    Enemy enemy;
    int handcount;
    int hand[HAND_COUNT];
    std::vector<std::wstring>logs;//战斗日志管理
};

//-----------全局变量区----------------

//动态数据
extern Page n_page;
extern int n_classIndex;          // 当前职业：0 女骑士，1 游侠，2 修女
extern int n_volume;              // 当前音量，0 ~ 100
extern int n_defeated;            // 已击败几个小怪
extern int n_choiceStages[3];     // 三选框的三个关卡下标：商店、奖励、怪物/Boss
extern std::wstring n_messageTitle; // 弹窗标题
extern std::wstring n_messageText;  // 弹窗内容
extern Page n_messageBack;          // 弹窗点“确定”后回到哪一页
extern Battlestatus n_battle;    //战斗状态

//服务于暂停界面的设置和退出以及帮助页的退出
extern Page n_helpBack;    // 帮助页返回目标
extern Page n_volumeBack;  // 设置页返回目标

//静态数据(辅助view)
extern const CLASSinfo n_classes[CLASS_COUNT];
extern const CARDinfo n_cards[CARD_COUNT];
extern const Enemyinfo n_enemies[ENEMY_COUNT];
extern const Stageinfo n_stages[STAGE_COUNT];
extern const int startCards[CLASS_COUNT][HAND_INIT]; // 每个职业的初始牌组（卡牌下标）
extern std::vector<int> cardsdeck;                   // 牌库
extern std::vector<int> discard;                     // 弃牌堆
extern int currentstage;                             // 当前关卡下标
extern int lastshop;                                 // 上一次出现的商店下标
extern int lastreward;                               // 上一次出现的奖励下标


//-----------主要函数声明--------------

//页面切换函数
void serviceInit();            //程序启动时调用一次,把当前页设为 PAGE_MENU；默认职业设为女骑士（index 0）；音量设为 70；击败数设为 0；清空上一场战斗。
void showClassPage();          //展示角色界面
void showVolumePage();         //展示音量界面
void showMenu();               //展示主菜单界面
//new
void showTeampage();//展示团队页面
void showChoicepage();//展示三选一界面
void selectClass(int index);   // 选中第 index 个职业，回主菜单

//章节流程
void startGame();              // 对应主菜单的“开始游戏”：清空小怪进度、重置商店和奖励变体，重新抽取三张关卡卡，然后切换到三选框
void changeVolume(int d);  // 把音量增加d,然后限制在 0 到 100,View 传入 +5 或 -5
void chooseStage(int index);   // 三选框点击第 index 张卡
void dismissMessage();         // 弹窗点“确定”
void retryBattle();            // 失败后“重新挑战”
//new
void continueaftervictory(); //小怪胜利后的继续赶路
//战斗时函数
void playCard(int handIndex);  //打出手牌下标
void endTurn();                //结束回合




void showHelpPage();       // 打开帮助
void showPausePage();      // 打开暂停
void resumeGame();         // 暂停页“继续游戏”
void returnFromHelp();     // 帮助页返回
void returnFromVolume();   // 设置页返回
