//--------------实现service.h函数------------------
//   1。 数据表：职业、卡牌、敌人、关卡
//   2. 战斗：抽牌、出牌、敌人回合、胜负
//   3. 流程：三选框、Boss 出现、失败重试、弹窗内容


#include "service.h"
#include <algorithm>
#include <ctime>
#include <cstdlib>
#include <random>

// (问ai搞出来的：用来洗牌时可以不断利用stl中的shuffle)全局/文件内准备一个随机引擎，只创建一次
static std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));
//--------------------------------------
//Character及其派生类中函数的实现
//--------------------------------------


//Character基类以及派生类里的各函数实现
/*
负责人：zjay

*/
Character::Character(const std::wstring& name, int maxHp) : m_name(name), m_hp(std::max(1, maxHp)), m_maxHP(std::max(1, maxHp)), m_block(0) {}

void Character::gainBlock(int n) {}

int Character::takeDamage(int n) {}

int Character::heal(int n) {}



Player::Player() : Character(), m_ap(0), m_maxAP(1) {}

Player::Player(const std::wstring& name, int maxHp, int maxAp) : Character(name, maxHp),m_ap(std::max(1, maxAp)),m_maxAP(std::max(1, maxAp)) {}

void Player::addAP(int n) {}

void Player::spendAP(int n) {}

std::wstring Player::statusline(){}



Enemy::Enemy():Character(), m_info{}, m_moveindex(0) {}

Enemy::Enemy(const Enemyinfo& info):Character(info.name, info.maxHP), m_info(info), m_moveindex(0) {}

const MoveInfo& Enemy::currentMove(){}

void Enemy::advanceMove() {}

std::wstring Enemy::statusline(){}


//---------------------------------
//静态数据表
//---------------------------------
//负责人：zjay
const CLASSinfo n_classes[CLASS_COUNT] = {};
const CARDinfo n_cards[CARD_COUNT] = {};
const Enemyinfo n_enemies[ENEMY_COUNT] = {};
const Stageinfo n_stages[STAGE_COUNT] = {}; //注意顺序
const int startCards[CLASS_COUNT][HAND_INIT] = {}; //记录每个职业的初始牌组：卡牌下标(n_cards数组)



//--------------------------------
//动态数据
//--------------------------------
Page n_page = PAGE_MENU; //菜单变量
int n_classIndex = 0;//职业索引
int n_volume = 50;   //音量默认50
int n_defeated = 0;  //击败怪物数
int n_choiceStages[3] = {/*写stages数组中的下标 */ }; //三选一界面（初始化）
std::wstring n_messageTitle; //弹窗标题
std::wstring n_messageText;  //弹窗正文
Page n_messageBack = PAGE_MENU; //此界面结束后将要返回的界面
Battlestatus n_battle;  //战斗状态

std::vector<int>cardsdeck; //牌库
std::vector<int>discard;   //弃牌堆
int currentstage = -1; //当前关卡
int lastshop = -1;  //记录上一次出现的商店的下标
int lastreward = -1; //记录上一次出现的奖励的下标

//----------------------------------------
//静态函数（不用与界面建立联系的）
//----------------------------------------


//负责人：组长 
//战斗日志追加
static void addlog(const std::wstring* text) {
/*
  

*/
}

//从手牌中删掉第index张牌
static void removehandcard(int index) {
/*
  
 
*/
}

//从牌库中抽n张牌(回合结束时洗牌堆)
static void pickcards(int n) {
/*
  
*/
}

//重新抽三选框（注意不要重复）
static void refreshchoices() {
/*
  

*/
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
/*
  

*/
}

// 战斗结束后切页面：小怪 -> 三选框,Boss -> 通关弹窗,失败 -> 失败页
static void finishbattle() {
/*
  

*/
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
    std::srand(static_cast<unsigned>(std::time(nullptr)));
	n_page = PAGE_MENU;
    n_classIndex = 0;
    n_volume = 50;
    n_defeated = 0;
	n_battle = Battlestatus{};

}

//将当前页面切换为选角页 PAGE_CLASS
void showClassPage() {
/*


*/
    n_page = PAGE_CLASS;
}

//将当前页面切换为音量页 PAGE_VOLUME
void showVolumePage() {
/*

	
*/
	n_page = PAGE_VOLUME;
}

//将当前页面切换为主菜单 PAGE_MENU
void showMenu() {
/*

* 
 功能：只切换页面，不重置已击败小怪数、商店和
       奖励变体等进度

*/
    n_page = PAGE_MENU;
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
    }
    else {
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
    }
    else if ((n_volume + d) < 0) {
        n_volume = 0;
    }
    else {
        n_volume += d;
    }
}

//章节流程
//对应主菜单的“开始游戏”
void startGame() {
 /*
   负责人：

   功能：
       1. 将 g_defeated 清零
       2. 将 lastShop、lastReward 重置
       3. 调用内部 refreshchoices() 重新生成三选框的三张卡
       4. 将页面切换为 PAGE_CHOICE
}
 */
    n_defeated = 0;
    lastshop = -1;
    lastreward = -1;
    refreshchoices();
    n_page = PAGE_CHOICE;
}
void chooseStage(int index) {
/*
  负责人：

  功能：
  1.index：三选框中的卡片下标，0 = 商店，1 = 奖励，2 = 怪物/Boss；
  2.如果下标越界，则忽略本次操作；
  3. 如果选中的是商店或奖励：
  4. 设置 g_messageTitle、g_messageText；
  5. 将 g_messageBack 设为 PAGE_CHOICE；
  6. 将页面切换为 PAGE_MESSAGE；
  7. 如果选中的是怪物或 Boss：
  8. 调用内部 startBattle()；
  9. 将页面切换为 PAGE_BATTLE
*/

    switch (index) {
    case 0:
        n_messageTitle = L"商店";
        n_messageText = L"欢迎来到商店！";
        n_messageBack = PAGE_CHOICE;
        n_page = PAGE_MESSAGE;
        break;
    case 1:
        n_messageTitle = L"奖励";
        n_messageText = L"请选择你的奖励！";
        n_messageBack = PAGE_CHOICE;
        n_page = PAGE_MESSAGE;
        break;
    case 2: {
        int indexstage = n_choiceStages[index];
        startBattle(indexstage);
        n_page = PAGE_BATTLE;
        break;
    }
    default:
        return;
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
    if (n_messageBack ==PAGE_CHOICE) {
        n_page = PAGE_CHOICE;
    }
    else if (n_battle .result ==1&&n_stages[currentstage ].type ==STAGE_BOSS ) {
        n_page = PAGE_MENU;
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

void playCard(int handIndex) {
/*
  负责人：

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
    int cardIndex = n_battle.hand[handIndex];//定义手牌对应的卡牌编号
    if (cardIndex < 0 || cardIndex  >= CARD_COUNT) {
        return;
    }
    if (n_battle.player.ap() < n_cards[cardIndex].cost) {
        return;
    }
    else {
        removehandcard(handIndex);
        discard.push_back(handIndex);//放入弃牌区

        n_battle.player.spendAP(n_cards [cardIndex ].cost);//扣除行动力

        if (n_cards[cardIndex].damage > 0) {
            n_battle.enemy.takeDamage(n_cards[cardIndex].damage);
        }
        if (n_cards[cardIndex].block > 0) {
            n_battle.player.gainBlock(n_cards[cardIndex].block);
        }
        if (n_cards[cardIndex].heal > 0) {
            n_battle.player.heal(n_cards[cardIndex].heal);
        }
        if (n_cards[cardIndex].draw > 0) {
            pickcards(n_cards[cardIndex].draw);//结算伤害、护甲、治疗、抽牌；
        }
        if (n_battle.enemy.isDead()) {
            finishbattle();
            return;
        }
        if (n_battle.player.isDead()) {
            finishbattle();
            return;//判断敌人是否死亡、玩家是否死亡；
        }
    }
}

void endTurn() {
/*
  负责人：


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
    if (n_battle.result == 1) {//如果战斗已经结束，函数会直接返回
        return;
    }
    MoveInfo currentMove = n_battle.enemy.currentMove();//敌人使用当前招式
    if (currentMove.damage > 0) {
        n_battle.player.takeDamage(currentMove.damage);//对玩家造成伤害
    }
    if (currentMove.block > 0) {
        n_battle.enemy.gainBlock(currentMove.block);//给自己增加护甲
    }
    if (n_battle.player.isDead()) {
        finishbattle();
        return;//如果牌库为空且弃牌堆非空，则把弃牌堆洗回牌库
    }

    n_battle.enemy.advanceMove();//敌人切换到下一招

    if (cardsdeck.empty() && !discard.empty()) {
        cardsdeck.swap(discard);//如果牌库为空且弃牌堆非空，则把弃牌堆洗回牌库
        std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));//洗牌
    }
    n_battle.turn++;//回合数加 1
    n_battle.player.addAP(n_battle.player.maxAP() - n_battle.player.ap());//恢复行动力
    pickcards(2);//抽 2 张牌


}