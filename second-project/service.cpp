// ============================================================================
//  明羽找妈妈 —— service 层：全部游戏规则都在这里
// ----------------------------------------------------------------------------
//  这份文件在 github shh-framework 的 service.h/service.cpp 架构上继续写：
//    * 原有的 Character / Player / Enemy / 数据表 / 页面接口保留原名字；
//    * 带【新增】前缀的函数、变量、结构体字段，是为“可以完整玩一局”新增的；
//    * 所有新内容都有中文注释，说明它“是什么、为什么需要、什么时候用”。
//  分层约定：service 只算规则、只改状态；它不画图，也不知道鼠标在哪儿。
// ============================================================================

#include "service.h"
#include <algorithm>
#include <ctime>
#include <cstdlib>
#include <random>
#include <fstream>
#include <string>
#include <cstdio>

// ============================================================================
// 一、全局状态（来自原架构的接口变量 + 本次新增的可玩状态）
// ============================================================================

// ---------- 原有全局变量 ----------
Page n_page = PAGE_MENU;                  // 当前页面，枚举值见 service.h 的 Page
int n_classIndex = 0;                     // 当前职业索引
int n_volume = 50;                        // 音量，0~100
int n_defeated = 0;                       // 已击败的敌人数量
int n_choiceStages[3] = { 0, 1, 2 };      // 旧架构的三选框下标（保留，新路线用 g_routeOffers）
std::wstring n_messageTitle;              // 旧弹窗标题
std::wstring n_messageText;               // 旧弹窗文字
Page n_messageBack = PAGE_MENU;           // 旧弹窗关闭后返回页面
Battlestatus n_battle;                    // 当前战斗状态（角色、手牌、回合、结果）

std::vector<int> cardsdeck;               // 战斗中的牌库 = 抽牌堆（每场战斗从 g_run.deck 复制）
std::vector<int> discard;                 // 战斗中的弃牌堆
int currentstage = -1;                    // 旧架构当前关卡下标（保留）
int lastshop = -1;                        // 旧架构：上次的商店
int lastreward = -1;                      // 旧架构：上次的奖励

// ----------【新增】可玩版本的全局变量 ----------
RunState g_run;                           // 【新增】一整局旅程的长期状态（血量/金币/牌组/祝福…）
BattleExtra g_battleExtra;                // 【新增】一场战斗内部的临时状态（回合结束就重置）
std::vector<RouteOption> g_routeOffers;   // 【新增】P2 当前能选的三条路线（可能不足三条，如果牌池用完）
std::wstring g_noticeText;                // 【新增】最近一次要给玩家看的提示
int g_noticeSerial = 0;                   // 【新增】提示序号：每次 notice 自增，view 靠它知道要弹新提示

//【新增】待加入 P2 的新路线队列。初始三条就是原型 P2 的“旧货铺/古树下的精灵/石化的村民”；
// 每选走一条，就从这个队列头补一条。最后的 Boss 在队列末尾：把前面的路都快走完时一定会遇到它。
static std::vector<RouteOption> g_routeQueue;

//【新增】一个只创建一次的随机数引擎：用于洗牌、随机卡牌/奖励等。
// std::mt19937 是 C++ 标准库的 Mersenne Twister 伪随机数算法；用当前时间做种子，每局不一样。
static std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));

//【新增】存档文件名（放当前工作目录）。主菜单“继续游戏”会读它。
static const char* kSaveFile = "mingyu_save.txt";
static const int kSaveVersion = 2; // 存档格式版本：本次调整初始牌组/行动力/移除卡包后升到2，旧存档不会误读

// ============================================================================
// 二、小工具（【新增】）
// ============================================================================

//【新增】notice：给 view 发一条短提示。
// 为什么需要：service 不能直接调用 outtextxy（那是 view 的职责），所以只记录文字与编号，
// view::drawpage() 每帧检查 g_noticeSerial 是否变了，变了就把这条文字画成底部提示条。
void notice(const std::wstring& message)
{
    g_noticeText = message;
    ++g_noticeSerial;
}

//【新增】AddLog：给当前战斗日志加一行，最多保留 30 行。
// 日志数组是原架构 Battlestatus::logs。view 的 P3 会显示最后一条，方便知道刚才发生了什么。
static void AddLog(const std::wstring& line)
{
    n_battle.logs.push_back(line);
    if (n_battle.logs.size() > 30)
        n_battle.logs.erase(n_battle.logs.begin());
}

//【新增】RandomInt：返回 [low, high] 的整数（含两端）。
// std::uniform_int_distribution 是标准库的均匀分布，比 `rand() % n` 分布更均匀。
static int RandomInt(int low, int high)
{
    if (high <= low) return low;
    std::uniform_int_distribution<int> dist(low, high);
    return dist(rng);
}

//【新增·按试玩反馈调整】StarterDeck：返回开局仅 5 张牌（下标指向 n_cards）。
// 就是原型第一场战斗展示的五张：挥剑、举盾、守护之剑、月下护符、勇气。
// 不再给 4 张挥剑/3 张举盾那种重复的大牌组，抽牌更可控，也更容易打组合。
static std::vector<int> StarterDeck()
{
    return { 0, 1, 2, 3, 4 };
}

//【新增】RewardCardPool：宝箱/升级奖励里“随机卡牌”的候选池。
// 不把诅咒和初始牌放进去，避免奖励变成负收益。
static const int kRewardCardPool[] = { 7, 8, 9, 10, 11, 12, 13 };

//【新增】RandomRewardCard：从候选池里等概率拿一张卡牌下标。
static int RandomRewardCard()
{
    return kRewardCardPool[RandomInt(0, static_cast<int>(sizeof(kRewardCardPool) / sizeof(kRewardCardPool[0])) - 1)];
}

//【新增】GetBlessingCount：数一数当前拿了几个祝福（原型右上角的“祝福栏 x/3”）。
int GetBlessingCount()
{
    int count = 0;
    if (g_run.blessingFirefly) ++count;
    if (g_run.blessingTree) ++count;
    if (g_run.blessingMoon) ++count;
    return count;
}

// ============================================================================
// 三、Character / Player / Enemy 的实现（原架构的类；本次补全并修复边界）
// ============================================================================

Character::Character(const std::wstring& name, int maxHp)
    : m_name(name), m_hp(std::max(1, maxHp)), m_maxHP(std::max(1, maxHp)), m_block(0)
{
}

Character::~Character() = default;

//【原有接口·本次补全】获得护盾：负数不作数，护盾只是本场战斗临时吸收伤害。
void Character::gainBlock(int n)
{
    if (n > 0) m_block += n;
}

//【原有接口·本次补全】清空护盾：每个角色自己的回合开始时调用。
void Character::clearBlock()
{
    m_block = 0;
}

//【原有接口·本次补全】受到伤害：先扣护盾，再扣血，血量最低到 0。
// 返回值是“实际扣掉的生命值”，方便日志显示。
int Character::takeDamage(int n)
{
    if (n <= 0 || isDead()) return 0;
    const int absorbed = std::min(m_block, n); // 护盾最多吸收它的全部
    m_block -= absorbed;
    int loss = n - absorbed;
    loss = std::min(loss, m_hp);                // 血量不会变成负数
    m_hp -= loss;
    return loss;
}

//【新增】穿刺伤害：无视护盾（也不消耗护盾），直接扣血，返回实际扣血量。
int Character::takePiercingDamage(int n)
{
    if (n <= 0 || isDead()) return 0;
    const int loss = std::min(n, m_hp);
    m_hp -= loss;
    return loss;
}

//【原有接口·本次补全】治疗：不能超过最大生命，已经死了不能复活，返回实际回复量。
int Character::heal(int n)
{
    if (n <= 0 || isDead()) return 0;
    const int healed = std::min(n, m_maxHP - m_hp);
    m_hp += healed;
    return healed;
}

Player::Player() : Character(), m_ap(0), m_maxAP(1) {}
Player::Player(const std::wstring& name, int maxHp, int maxAp)
    : Character(name, maxHp), m_ap(std::max(1, maxAp)), m_maxAP(std::max(1, maxAp)) {}

//【原有接口·本次补全】增加行动力，但不能超过上限。
void Player::addAP(int n)
{
    if (n <= 0) return;
    m_ap = std::min(m_maxAP, m_ap + n);
}

//【原有接口·本次补全】扣除行动力，最低 0。
void Player::spendAP(int n)
{
    if (n <= 0) return;
    m_ap = std::max(0, m_ap - n);
}

//【新增】refillAP：回合开始把行动力恢复满。
void Player::refillAP()
{
    m_ap = m_maxAP;
}

//【新增】grantAP：额外获得行动力，可以超过上限（例如魔盒契约每回合多 1 点、勇气的奖励）。
void Player::grantAP(int n)
{
    if (n > 0) m_ap += n;
}

//【原有接口·本次补全】玩家状态文字（给旧的 drawCharacterStatus 调用）。
std::wstring Player::statusline()
{
    return m_name + L"\n生命：" + std::to_wstring(m_hp) + L"/" + std::to_wstring(m_maxHP)
        + L"  护盾：" + std::to_wstring(m_block)
        + L"\n行动力：" + std::to_wstring(m_ap) + L"/" + std::to_wstring(m_maxAP);
}

Enemy::Enemy() : Character(L"敌人", 1), m_info{}, m_moveindex(0) {}
Enemy::Enemy(const Enemyinfo& info)
    : Character(info.name, info.maxHP), m_info(info), m_moveindex(0) {}

//【原有接口·本次补全】返回当前招式。招式数量为0时返回一个静态空招式，防止越界。
const MoveInfo& Enemy::currentMove()
{
    static MoveInfo emptyMove{ L"蓄势", 0, 0 };
    if (m_info.movecount <= 0) return emptyMove;
    return m_info.moves[m_moveindex % m_info.movecount];
}

//【原有接口·本次补全】切换到下一招；招式用完后从第 0 招重新开始。
void Enemy::advanceMove()
{
    if (m_info.movecount <= 0) { m_moveindex = 0; return; }
    m_moveindex = (m_moveindex + 1) % m_info.movecount;
}

//【原有接口·本次补全】敌人状态说明。
std::wstring Enemy::statusline()
{
    std::wstring s = m_name + L"\n生命：" + std::to_wstring(m_hp) + L"/" + std::to_wstring(m_maxHP)
        + L"  护盾：" + std::to_wstring(m_block);
    return s;
}

// ============================================================================
// 四、数据表（原架构的 n_classes / n_cards / n_enemies / n_stages）
// ============================================================================

//【原有数据表·本次按原型补全】职业：先做好 1 个可用职业，其余留空。
const CLASSinfo n_classes[CLASS_COUNT] = {
    { L"小明宇", L"寻母者", L"带着妈妈的剑和盾，穿过森林去找她。", 62, 1 },
    { L"", L"", L"", 0, 0 },
    { L"", L"", L"", 0, 0 },
};

//【原有数据表·本次扩为15张并按试玩反馈调费用】卡牌表。字段顺序见 service.h 的 CARDinfo：
// 费用调整：挥剑、举盾、月下护符、勇气、月火、冥想、荆棘甲改为 0 费（不消耗行动力）；
// 每回合初始只有 1 点行动力，守护之剑仍要 2 点——先打 0 费勇气“获得 1 点行动力”就能打出它。
// 名称、描述、费用、伤害、护盾、治疗、抽牌、类型、稀有度、裂痕、下一张攻击加成、得行动力、首次减伤、每回合护盾、消耗、穿刺。
const CARDinfo n_cards[CARD_COUNT] = {
    { L"挥剑", L"造成 6 点伤害。\n有裂痕：再 +3。", 0, 6, 0, 0, 0, CardKind::Attack, 0, 0, 0, 0, 0, 0, false, false },
    { L"举盾", L"获得 8 点护盾，\n抽 1 张牌。", 0, 0, 8, 0, 1, CardKind::Skill, 0, 0, 0, 0, 0, 0, false, false },
    { L"守护之剑", L"造成 14 点伤害。\n施加 2 层裂痕。", 2, 14, 0, 0, 0, CardKind::Attack, 1, 2, 0, 0, 0, 0, false, false },
    { L"月下护符", L"获得 5 点护盾。\n本回合首次受伤 -3。", 0, 0, 5, 0, 0, CardKind::Skill, 1, 0, 0, 0, 3, 0, false, false },
    { L"勇气", L"下一张攻击牌\n伤害 +4。\n获得 1 点行动力。", 0, 0, 0, 0, 0, CardKind::Skill, 0, 0, 4, 1, 0, 0, false, false },
    { L"刺伤", L"造成 9 点穿刺伤害。\n无视护盾。消耗。", 1, 9, 0, 0, 0, CardKind::Attack, 1, 0, 0, 0, 0, 0, true, true },
    { L"神圣攻击", L"造成 3 点伤害。\n回复 3 点生命。", 1, 3, 0, 3, 0, CardKind::Attack, 0, 0, 0, 0, 0, 0, false, false },
    { L"裂石斩", L"造成 12 点伤害。\n施加 2 层裂痕。", 2, 12, 0, 0, 0, CardKind::Attack, 0, 2, 0, 0, 0, 0, false, false },
    { L"圆盾", L"回合开始时\n获得 3 点护盾。\n消耗。", 1, 0, 0, 0, 0, CardKind::Power, 1, 0, 0, 0, 0, 3, true, false },
    { L"月火", L"造成 6 点伤害。\n回复 3 点生命。", 0, 6, 0, 3, 0, CardKind::Attack, 0, 0, 0, 0, 0, 0, false, false },
    { L"星辉护盾", L"获得 10 点护盾。", 1, 0, 10, 0, 0, CardKind::Skill, 0, 0, 0, 0, 0, 0, false, false },
    { L"冥想", L"抽 2 张牌。\n获得 1 点行动力。\n消耗。", 0, 0, 0, 0, 2, CardKind::Skill, 1, 0, 0, 1, 0, 0, true, false },
    { L"荆棘甲", L"获得 6 点护盾。\n本回合首次受伤 -2。", 0, 0, 6, 0, 0, CardKind::Skill, 0, 0, 0, 0, 2, 0, false, false },
    { L"破晓", L"造成 18 点伤害。\n有裂痕：再 +4。", 2, 18, 0, 0, 0, CardKind::Attack, 1, 0, 0, 0, 0, 0, false, false },
    { L"长夜诅咒", L"无法打出。\n只会占住手牌。", 0, 0, 0, 0, 0, CardKind::Curse, 3, 0, 0, 0, 0, 0, false, false },
};

//【原有数据表·本次重新配平并补全】敌人：血量比最初骨架高，能打上几回合。
// 招式由 MoveInfo{名字,伤害,护盾} 组成；敌人每回合只用 currentMove() 这一招。
const Enemyinfo n_enemies[ENEMY_COUNT] = {
    { L"小木匠",   28, 2, { { L"木槌", 5, 0 }, { L"挡一挡", 0, 6 } } },
    { L"巡逻兵",   36, 2, { { L"呵斥", 7, 0 }, { L"列阵", 0, 8 } } },
    { L"伐木工",   48, 2, { { L"斧劈", 10, 0 }, { L"喘息", 0, 7 } } },
    { L"荆棘骑士", 62, 3, { { L"缠绕", 8, 6 }, { L"棘刺", 12, 0 }, { L"铁壁", 0, 12 } } },
    { L"墓场鬼魂", 88, 3, { { L"招魂", 12, 0 }, { L"冥火", 6, 8 }, { L"灵魂收割", 16, 0 } } },
};

//【原有数据表】关卡介绍：保留旧架构的 9 个关卡数据，供旧接口/说明参考。
const Stageinfo n_stages[STAGE_COUNT] = {
    { L"儿时秋千", L"面对的第一只敌人，先熟悉玩法。", STAGE_SMALL, 0 },
    { L"巡逻守卫", L"巡逻兵在这里巡逻。", STAGE_SMALL, 1 },
    { L"旧货摊", L"未预料到的商店，可以补充物资。", STAGE_SHOP, 0 },
    { L"林间小径", L"伐木工守着自己的劳动果实。", STAGE_SMALL, 2 },
    { L"古树泉眼", L"暂时歇脚的地方。", STAGE_REWARD, 0 },
    { L"荆棘之地", L"荆棘骑士的领地，小心斩击。", STAGE_SMALL, 3 },
    { L"参天枯木", L"一棵衰败的古树。", STAGE_SHOP, 0 },
    { L"月下祭台", L"月光照亮了前路。", STAGE_REWARD, 0 },
    { L"阴森墓场", L"最后的鬼魂守在这里。", STAGE_BOSS, 4 },
};

//【原有数据表】每个职业初始 8 张牌（旧接口，保留）；实际开局用 StarterDeck 的 5 张（上方已调整）。
const int startCards[CLASS_COUNT][HAND_INIT] = {
    { 0, 0, 0, 0, 1, 1, 1, 2 },
    { 0, 0, 0, 0, 1, 1, 1, 2 },
    { 0, 0, 0, 0, 1, 1, 1, 2 },
};

// ============================================================================
// 五、卡牌函数（【新增】）与数据帮助
// ============================================================================

//【新增】GetCardCost：牌面显示和真正出牌共用同一套费用逻辑。
// 祝福“月光的庇佑”：每回合第一张技能牌（CardKind::Skill，不含装备/攻击/诅咒）行动力消耗 -1。
int GetCardCost(int cardId)
{
    if (cardId < 0 || cardId >= CARD_COUNT) return 0;
    int cost = n_cards[cardId].cost;
    if (n_cards[cardId].kind == CardKind::Skill && g_run.blessingMoon
        && !g_battleExtra.firstSkillUsedThisTurn)
        cost = std::max(0, cost - 1);
    return cost;
}

//【新增】GetCardEffectText：牌面说明。铁匠铺升级后，把说明里的数字换成升级后的数值。
std::wstring GetCardEffectText(int cardId)
{
    if (cardId < 0 || cardId >= CARD_COUNT) return L"";
    if (g_run.cardLevels[cardId] >= 1) {
        if (cardId == 0) return L"造成 9 点伤害。\n有裂痕：再 +3。";
        if (cardId == 1) return L"获得 11 点护盾，\n抽 1 张牌。";
        if (cardId == 4) return L"下一张攻击牌\n伤害 +6。\n获得 1 点行动力。";
    }
    return n_cards[cardId].description;
}

//【新增】GetCardKindName：P3 卡面顶部显示的“攻击/技能/装备/诅咒”。
const wchar_t* GetCardKindName(CardKind kind)
{
    switch (kind) {
    case CardKind::Attack: return L"攻击";
    case CardKind::Skill: return L"技能";
    case CardKind::Power: return L"装备";
    case CardKind::Curse: return L"诅咒";
    }
    return L"未知";
}

// ============================================================================
// 六、路线显示文字（【新增】）：P2 的路线卡不再用静态图片上的示例文字
// ============================================================================

//【新增】GetRouteTitle：路线卡的大标题。
const wchar_t* GetRouteTitle(const RouteOption& option)
{
    static const wchar_t* battleTitles[ENEMY_COUNT] = {
        L"石化的村民", L"巡夜的守卫", L"枯林的伐木工", L"荆棘骑士", L"墓场鬼魂"
    };
    switch (option.event) {
    case EventKind::Shop: return L"旧货铺";
    case EventKind::Blessing: return L"古树下的精灵";
    case EventKind::Chest: return L"藏着一张卡的旧木箱";
    case EventKind::Witch: return L"女巫的夜摊";
    case EventKind::HealPool: return L"回血池";
    case EventKind::Bandage: return L"旧绷带";
    case EventKind::Pandora: return L"潘多拉魔盒";
    case EventKind::Smith: return L"铁匠铺";
    case EventKind::Battle:
        return (option.enemyIndex >= 0 && option.enemyIndex < ENEMY_COUNT) ? battleTitles[option.enemyIndex] : L"雾林拦路者";
    case EventKind::Boss: return L"墓场鬼魂";
    }
    return L"未知的路";
}

//【新增】GetRouteTag：路线卡右上角小胶囊里的两个字。
const wchar_t* GetRouteTag(const RouteOption& option)
{
    switch (option.event) {
    case EventKind::Shop: return L"商店";
    case EventKind::Blessing: return L"祝福";
    case EventKind::Chest: return L"奇遇";
    case EventKind::Witch: return L"强化";
    case EventKind::HealPool: return L"休整";
    case EventKind::Bandage: return L"治疗";
    case EventKind::Pandora: return L"禁忌";
    case EventKind::Smith: return L"升级";
    case EventKind::Battle: return L"战斗";
    case EventKind::Boss: return L"首领";
    }
    return L"未知";
}

//【新增】GetRouteDescription：路线卡底部小字；战斗路线的文字跟着敌人变化。
const wchar_t* GetRouteDescription(const RouteOption& option)
{
    static const wchar_t* battleDesc[ENEMY_COUNT] = {
        L"石化的村民挡住了去路。", L"巡夜的守卫不肯让路。", L"斧声逼近，快做准备。",
        L"荆棘骑士守在门前。", L"最后一战，带妈妈回家。"
    };
    switch (option.event) {
    case EventKind::Shop: return L"用金币换药水与卡牌。";
    case EventKind::Blessing: return L"三选一祝福，整局生效。";
    case EventKind::Chest: return L"箱里只有一张随机卡牌。";
    case EventKind::Witch: return L"花金币提升基础属性。";
    case EventKind::HealPool: return L"泡一泡，生命直接回满。";
    case EventKind::Bandage: return L"旧绷带还能用两次。";
    case EventKind::Pandora: return L"用代价换一份祝福。";
    case EventKind::Smith: return L"花金币打磨你的卡牌。";
    case EventKind::Battle:
        return (option.enemyIndex >= 0 && option.enemyIndex < ENEMY_COUNT) ? battleDesc[option.enemyIndex] : L"前路有敌人挡着。";
    case EventKind::Boss: return L"最后一战，带妈妈回家。";
    }
    return L"不知道会遇到什么。";
}

// ============================================================================
// 七、路线系统（【新增】）
// ============================================================================

//【新增】InitRouteBoard：给一局新游戏铺第一排路线。
// 初始三张严格对应原型 P2：旧货铺 / 古树下的精灵 / 石化的村民。
// 后续每选走一条就从 g_routeQueue 队列头补一条；“其余两条保留”的规则就自然实现了。
static void InitRouteBoard()
{
    g_routeOffers.clear();
    g_routeQueue.clear();
    g_routeOffers.push_back({ EventKind::Shop, -1 });
    g_routeOffers.push_back({ EventKind::Blessing, -1 });
    g_routeOffers.push_back({ EventKind::Battle, 0 });
    g_routeQueue = {
        { EventKind::Witch, -1 },
        { EventKind::Battle, 1 },
        { EventKind::HealPool, -1 },
        { EventKind::Smith, -1 },
        { EventKind::Pandora, -1 },
        { EventKind::Battle, 2 },
        { EventKind::Bandage, -1 },
        { EventKind::Boss, 4 },
    };
}

// ============================================================================
// 八、存档（【新增】）
// ============================================================================
// 存档采用最简单的文本格式：空格分隔的一串整数。读档只按同样的顺序读回来。
// 为什么不用二进制直接写整个结构体：结构体里有 std::vector（不能直接写文件），
// 用文本一行行写更清楚，也方便以后手动改数值/排查问题。
// 保存时机：开局、每次回到 P2、购买后等稳定状态；战斗打到一半不保存。

static void WriteRoutes(std::ofstream& out, const std::vector<RouteOption>& routes)
{
    out << routes.size();
    for (const RouteOption& r : routes) out << ' ' << static_cast<int>(r.event) << ' ' << r.enemyIndex;
    out << '\n';
}

static bool ReadRoutes(std::ifstream& in, std::vector<RouteOption>& routes)
{
    int n = 0; if (!(in >> n) || n < 0 || n > 32) return false;
    routes.clear();
    for (int i = 0; i < n; ++i) {
        int ev = 0, enemy = -1;
        if (!(in >> ev >> enemy)) return false;
        if (ev < static_cast<int>(EventKind::Shop) || ev > static_cast<int>(EventKind::Boss)) return false;
        routes.push_back({ static_cast<EventKind>(ev), enemy });
    }
    return true;
}

//【新增】SaveGame：把整局状态写入 mingyu_save.txt。
bool SaveGame()
{
    if (g_run.finished) return false; // 已经通关：不写存档，避免“继续游戏”载入结局状态
    std::ofstream out(kSaveFile, std::ios::trunc);
    if (!out) return false;
    out << "MINGYU_SAVE " << kSaveVersion << '\n';
    out << g_run.hp << ' ' << g_run.maxHp << ' ' << g_run.gold << ' ' << g_run.level << ' '
        << g_run.xp << ' ' << g_run.xpToNext << ' ' << g_run.battleMaxAp << ' '
        << g_run.startBlock << ' ' << g_run.openingDrawBonus << ' ' << g_run.steps << ' '
        << g_run.battlesWon << ' ' << g_run.bandageUses << ' ' << g_run.levelUpPending << '\n';
    out << g_run.bossDefeated << ' ' << g_run.finished << ' ' << g_run.usedHealPool << ' '
        << g_run.pandoraUsed << ' ' << g_run.blessingFirefly << ' ' << g_run.blessingTree << ' '
        << g_run.blessingMoon << ' ' << g_run.pactBlood << ' ' << g_run.pactDraw << ' '
        << g_run.pactVow << ' ' << g_run.relicCopper << '\n';
    for (int i = 0; i < CARD_COUNT; ++i) out << g_run.cardLevels[i] << ' ';
    out << '\n';
    for (int i = 0; i < SHOP_ITEM_COUNT; ++i) out << g_run.shopSold[i] << ' ';
    out << '\n';
    for (int i = 0; i < WITCH_UPGRADE_COUNT; ++i) out << g_run.witchSold[i] << ' ';
    out << '\n';
    for (int i = 0; i < SMITH_OPTION_COUNT; ++i) out << g_run.smithSold[i] << ' ';
    out << '\n';
    out << g_run.deck.size();
    for (int id : g_run.deck) out << ' ' << id;
    out << '\n';
    WriteRoutes(out, g_routeOffers);
    WriteRoutes(out, g_routeQueue);
    return true;
}

//【新增】LoadGame：从 mingyu_save.txt 读回整局状态。读到坏数据就整体不采用。
bool LoadGame()
{
    std::ifstream in(kSaveFile);
    if (!in) return false;
    std::string tag; int version = 0;
    if (!(in >> tag >> version) || tag != "MINGYU_SAVE" || version != kSaveVersion) return false;

    RunState loaded;
    int ok = 1;
    ok = ok && static_cast<bool>(in >> loaded.hp >> loaded.maxHp >> loaded.gold >> loaded.level
        >> loaded.xp >> loaded.xpToNext >> loaded.battleMaxAp >> loaded.startBlock
        >> loaded.openingDrawBonus >> loaded.steps >> loaded.battlesWon >> loaded.bandageUses
        >> loaded.levelUpPending);
    ok = ok && static_cast<bool>(in >> loaded.bossDefeated >> loaded.finished >> loaded.usedHealPool
        >> loaded.pandoraUsed >> loaded.blessingFirefly >> loaded.blessingTree >> loaded.blessingMoon
        >> loaded.pactBlood >> loaded.pactDraw >> loaded.pactVow >> loaded.relicCopper);
    for (int i = 0; i < CARD_COUNT && ok; ++i) ok = ok && static_cast<bool>(in >> loaded.cardLevels[i]);
    for (int i = 0; i < SHOP_ITEM_COUNT && ok; ++i) ok = ok && static_cast<bool>(in >> loaded.shopSold[i]);
    for (int i = 0; i < WITCH_UPGRADE_COUNT && ok; ++i) ok = ok && static_cast<bool>(in >> loaded.witchSold[i]);
    for (int i = 0; i < SMITH_OPTION_COUNT && ok; ++i) ok = ok && static_cast<bool>(in >> loaded.smithSold[i]);
    int deckSize = 0; ok = ok && static_cast<bool>(in >> deckSize);
    if (!ok || deckSize < 0 || deckSize > 200) return false;
    loaded.deck.clear();
    for (int i = 0; i < deckSize; ++i) {
        int id = 0; in >> id;
        if (id < 0 || id >= CARD_COUNT) return false;
        loaded.deck.push_back(id);
    }
    std::vector<RouteOption> offers, queue;
    if (!ReadRoutes(in, offers) || !ReadRoutes(in, queue)) return false;
    if (loaded.maxHp <= 0 || loaded.hp < 0 || loaded.battleMaxAp <= 0 || loaded.deck.empty()) return false;

    g_run = loaded;
    g_routeOffers = offers;
    g_routeQueue = queue;
    n_defeated = loaded.battlesWon;
    return true;
}

//【新增】hasSavedGame：只检查有没有可读的存档头，不真正改状态。
bool hasSavedGame()
{
    std::ifstream in(kSaveFile);
    if (!in) return false;
    std::string tag; int version = 0;
    return (in >> tag >> version) && tag == "MINGYU_SAVE" && version == kSaveVersion;
}

// ============================================================================
// 九、战斗辅助函数（【新增】）
// ============================================================================

//【新增】ShuffleDeck：洗牌（std::shuffle）。rng 定义在文件上方，保持长期状态。
static void ShuffleDeck()
{
    std::shuffle(cardsdeck.begin(), cardsdeck.end(), rng);
}

//【新增】DrawCards：从抽牌堆顶抽 n 张加入手牌。
// 抽牌堆空了就把弃牌堆洗回来再抽；手牌满（HAND_COUNT=8）或两堆都空就提前停。
void DrawCards(int n)
{
    for (int i = 0; i < n; ++i) {
        if (n_battle.handcount >= HAND_COUNT) break; // 手牌上限
        if (cardsdeck.empty()) {
            if (discard.empty()) break;              // 没有牌可抽
            cardsdeck.swap(discard);                 // 弃牌堆变成新抽牌堆
            ShuffleDeck();
        }
        n_battle.hand[n_battle.handcount++] = cardsdeck.back();
        cardsdeck.pop_back();
    }
}

//【新增】ApplyDamageToPlayer：敌人对玩家造成原始伤害，并结算所有减伤/护盾。
// 减伤顺序：铜护符（每场一次，-2）→ 契约3（每回合首次，-2）→ 临时 ward（月下护符/荆棘甲）→ 护盾/生命。
// 所有减伤至少把伤害减到 0；负伤害不存在。
static int ApplyDamageToPlayer(int rawDamage)
{
    int dmg = rawDamage;
    if (dmg > 0 && g_run.relicCopper && !g_battleExtra.copperUsed) {
        dmg = std::max(0, dmg - 2);
        g_battleExtra.copperUsed = true;
        AddLog(L"旧铜护符亮了一下，本场首次受伤 -2。");
    }
    if (dmg > 0 && g_run.pactVow && !g_battleExtra.vowUsed) {
        dmg = std::max(0, dmg - 2);
        g_battleExtra.vowUsed = true;
        AddLog(L"契约护住了你：本回合首次受伤 -2。");
    }
    if (dmg > 0 && g_battleExtra.ward > 0) {
        const int cut = std::min(dmg, g_battleExtra.ward);
        dmg -= cut;
        g_battleExtra.ward -= cut;
    }
    const int lost = n_battle.player.takeDamage(dmg);
    g_run.hp = std::max(0, n_battle.player.hp());
    return lost;
}

//【新增】KillEnemy 处理：把胜利奖励发给玩家并切到 P15；或者玩家死亡切到 P16。
// 只处理一次（n_battle.result 已经非0就直接返回），防止同一回合多次触发。
static void FinishBattle(int result)
{
    if (n_battle.result != 0) return;
    n_battle.result = result;
    if (result > 0) {
        g_run.hp = std::max(0, n_battle.player.hp());
        const int idx = std::clamp(g_battleExtra.enemyIndex, 0, ENEMY_COUNT - 1);
        static const int goldReward[ENEMY_COUNT] = { 16, 22, 28, 36, 60 };
        static const int xpReward[ENEMY_COUNT] = { 12, 18, 24, 30, 50 };
        g_battleExtra.rewardGold = goldReward[idx];
        g_battleExtra.rewardXp = xpReward[idx];
        g_run.gold += g_battleExtra.rewardGold;
        g_run.xp += g_battleExtra.rewardXp;
        ++g_run.battlesWon;
        ++n_defeated;
        // 只安排一次升级：初始等级3，第一场胜利后 Lv.3→Lv.4，之后经验封顶不再重复。
        if (g_run.levelUpPending == false && g_run.xp >= g_run.xpToNext && g_run.xpToNext < 100000) {
            g_run.xp -= g_run.xpToNext;
            ++g_run.level;
            g_run.xpToNext = 999999;
            g_run.levelUpPending = true;
        }
        if (g_battleExtra.bossBattle) {
            g_run.bossDefeated = true;
            g_run.finished = true;
            g_run.levelUpPending = false;
            std::remove(kSaveFile); // 通关后清掉本次存档
        }
        n_page = PAGE_VICTORY;
        AddLog(L"敌人倒下了，战斗胜利！");
    } else {
        g_run.hp = 0;
        n_page = PAGE_DEFEAT;
        AddLog(L"你倒下了……");
    }
}

//【新增】StartBattle：开始一场战斗（普通/Boss 都用它）。外部只通过 chooseStage/retryBattle 调用。
static void StartBattle(int enemyIndex, bool bossBattle)
{
    if (enemyIndex < 0 || enemyIndex >= ENEMY_COUNT) enemyIndex = 0;
    g_battleExtra = BattleExtra{}; // 每场战斗的临时状态从零开始
    g_battleExtra.enemyIndex = enemyIndex;
    g_battleExtra.bossBattle = bossBattle;
    g_battleExtra.battleStartHp = std::clamp(g_run.hp, 1, g_run.maxHp);

    n_battle = Battlestatus{}; // 原有战斗状态清零（包括日志、手牌计数）
    n_battle.result = 0;
    n_battle.turn = 1;
    n_battle.handcount = 0;
    // 用当前最大生命和行动力创建一个新 Player。Player 构造函数会把当前血量设为最大，
    // 所以再通过 takeDamage 扣掉 (maxHp - hp) 来还原进战斗前的血量。
    n_battle.player = Player(L"小明宇", g_run.maxHp, g_run.battleMaxAp);
    const int missingHp = g_run.maxHp - g_battleExtra.battleStartHp;
    if (missingHp > 0) n_battle.player.takeDamage(missingHp);
    g_run.hp = g_battleExtra.battleStartHp;
    if (g_run.startBlock > 0) n_battle.player.gainBlock(g_run.startBlock);

    n_battle.enemy = Enemy(n_enemies[enemyIndex]);
    cardsdeck = g_run.deck;      // 每场战斗单独复制牌组，洗牌不会打乱持久牌组的顺序
    discard.clear();
    ShuffleDeck();
    DrawCards(5 + g_run.openingDrawBonus); // 首回合手牌；女巫的初始手牌 +1 在这里生效
    AddLog(L"遭遇了" + std::wstring(n_enemies[enemyIndex].name) + L"。");
    n_page = PAGE_BATTLE;
}

// ============================================================================
// 十、页面/流程接口（原有名字 + 可玩实现）
// ============================================================================

//【原有】启动时调用一次。
void serviceInit()
{
    std::srand(static_cast<unsigned>(std::time(nullptr))); // 旧接口也保留一份 C 风格随机种子
    n_page = PAGE_MENU;
    n_classIndex = 0;
    n_volume = 50;
    n_defeated = 0;
    n_battle = Battlestatus{};
    g_run = RunState{};
    g_battleExtra = BattleExtra{};
    g_routeOffers.clear();
    g_routeQueue.clear();
    g_noticeText.clear();
    ++g_noticeSerial;
}

void showClassPage() { n_page = PAGE_CLASS; }
void showVolumePage() { n_page = PAGE_VOLUME; }
void showMenu() { n_page = PAGE_MENU; }

void selectClass(int index)
{
    if (index >= 0 && index < CLASS_COUNT) n_classIndex = index;
    if (n_page == PAGE_CLASS) n_page = PAGE_MENU;
}

void changeVolume(int d)
{
    n_volume = std::clamp(n_volume + d, 0, 100);
}

//【原有·补全】开始游戏：重置一整局并准备 P2 的三条初始路线。
void startGame()
{
    g_run = RunState{};
    g_run.deck = StarterDeck();
    g_battleExtra = BattleExtra{};
    n_battle = Battlestatus{};
    n_defeated = 0;
    currentstage = -1;
    InitRouteBoard();
    SaveGame(); // 开局就自动存档，主菜单“继续游戏”可用
    notice(L"新的一夜开始。挑一条路，去找妈妈。");
    n_page = PAGE_CHOICE;
}

//【新增】continueGame：读档成功进入 P2；失败给提示并留在原页。
bool continueGame()
{
    if (!LoadGame()) {
        notice(L"还没有存档。点“开始游戏”出发吧。");
        return false;
    }
    g_battleExtra = BattleExtra{};
    n_battle = Battlestatus{};
    n_page = PAGE_CHOICE;
    notice(L"已读取本机存档，继续赶路。");
    return true;
}

//【新增】returnToRoute：事件结束回到 P2，并保存进度。
void returnToRoute()
{
    if (g_run.finished) { showMenu(); return; }
    n_page = PAGE_CHOICE;
    SaveGame();
}

//【原有·补全】chooseStage：P2 选择第 index 张路线卡。
void chooseStage(int index)
{
    if (n_page != PAGE_CHOICE) return;
    if (index < 0 || index >= static_cast<int>(g_routeOffers.size())) return;

    const RouteOption chosen = g_routeOffers[index];
    g_routeOffers.erase(g_routeOffers.begin() + index); // 选中的路线消失
    if (!g_routeQueue.empty()) {                         // 从队列头补一条新路线
        g_routeOffers.push_back(g_routeQueue.front());
        g_routeQueue.erase(g_routeQueue.begin());
    }
    ++g_run.steps;

    switch (chosen.event) {
    case EventKind::Shop:
        for (int i = 0; i < SHOP_ITEM_COUNT; ++i) g_run.shopSold[i] = false;
        n_page = PAGE_SHOP;
        break;
    case EventKind::Blessing:
        n_page = PAGE_BLESSING;
        break;
    case EventKind::Chest:
        n_page = PAGE_CHEST;
        break;
    case EventKind::Witch:
        for (int i = 0; i < WITCH_UPGRADE_COUNT; ++i) g_run.witchSold[i] = false;
        n_page = PAGE_WITCH;
        break;
    case EventKind::HealPool:
        n_page = PAGE_HEALPOOL;
        break;
    case EventKind::Bandage:
        n_page = PAGE_BANDAGE;
        break;
    case EventKind::Pandora:
        n_page = PAGE_PANDORA;
        break;
    case EventKind::Smith:
        n_page = PAGE_SMITH;
        break;
    case EventKind::Battle:
        StartBattle(chosen.enemyIndex, false);
        break;
    case EventKind::Boss:
        StartBattle(chosen.enemyIndex, true);
        break;
    }
}

//【原有·补全】dismissMessage：旧版通用弹窗的“确定”按钮。
void dismissMessage()
{
    if (n_page == PAGE_MESSAGE) n_page = n_messageBack;
}

//【原有·补全】playCard：打出手牌。
void playCard(int handIndex)
{
    if (n_page != PAGE_BATTLE || n_battle.result != 0) return;
    if (handIndex < 0 || handIndex >= n_battle.handcount) return;

    const int cardId = n_battle.hand[handIndex];
    if (cardId < 0 || cardId >= CARD_COUNT) return;
    const CARDinfo& card = n_cards[cardId];
    if (card.kind == CardKind::Curse) {
        notice(L"长夜诅咒无法打出，只能等它被弃掉。");
        return;
    }
    const int cost = GetCardCost(cardId);
    if (n_battle.player.ap() < cost) {
        notice(L"行动力不够，结束回合让行动力恢复吧。");
        return;
    }
    n_battle.player.spendAP(cost);

    // 从手牌里删除第 handIndex 张：后面的牌整体向前挪一格。
    for (int i = handIndex; i + 1 < n_battle.handcount; ++i) n_battle.hand[i] = n_battle.hand[i + 1];
    --n_battle.handcount;

    // 先记住“这是不是本回合第一张技能牌”“这是不是本场第一张攻击牌”。
    const bool isFirstSkill = (card.kind == CardKind::Skill) && !g_battleExtra.firstSkillUsedThisTurn;
    if (isFirstSkill) g_battleExtra.firstSkillUsedThisTurn = true; // 月光庇佑只减第一张
    const bool isFirstAttack = (card.kind == CardKind::Attack) && !g_battleExtra.firstAttackUsed;
    if (isFirstAttack) g_battleExtra.firstAttackUsed = true;

    // —— 算这一张攻击牌的实际伤害 ——
    int damage = card.damage;
    if (cardId == 0 && g_run.cardLevels[0] >= 1) damage = 9; // 挥剑升级
    if (cardId == 0 && g_battleExtra.enemyRift > 0) damage += 3; // 挥剑打带裂痕的目标
    if (cardId == 13 && g_battleExtra.enemyRift > 0) damage += 4; // 破晓打带裂痕的目标
    if (card.kind == CardKind::Attack) {
        if (isFirstAttack) {
            if (g_run.blessingFirefly) damage += 3; // 萤火引路
            if (g_run.pactBlood) damage += 2;       // 魔盒：第一张攻击牌 +2
        }
        damage += g_battleExtra.nextAttackBonus;    // 勇气给下一张攻击牌的加成
        g_battleExtra.nextAttackBonus = 0;          // 用完就清掉
    }

    // —— 伤害 ——
    if (damage > 0) {
        const int dealt = card.pierce ? n_battle.enemy.takePiercingDamage(damage)
                                      : n_battle.enemy.takeDamage(damage);
        AddLog(L"打出「" + std::wstring(card.name) + L"」，对" + n_battle.enemy.name()
            + L"造成 " + std::to_wstring(dealt) + L" 点伤害。");
    }

    // —— 护盾、治疗、裂痕、增益、抽牌、行动力 ——
    if (card.block > 0) {
        const int blockValue = (cardId == 1 && g_run.cardLevels[1] >= 1) ? 11 : card.block;
        n_battle.player.gainBlock(blockValue);
    }
    if (card.heal > 0) {
        const int healed = n_battle.player.heal(card.heal);
        if (healed > 0) g_run.hp = n_battle.player.hp();
    }
    if (card.rift > 0) {
        g_battleExtra.enemyRift += card.rift;
        AddLog(L"目标身上留下了 " + std::to_wstring(g_battleExtra.enemyRift) + L" 层裂痕。");
    }
    if (card.nextAttackBonus > 0) {
        g_battleExtra.nextAttackBonus += (g_run.cardLevels[4] >= 1 && cardId == 4) ? 6 : card.nextAttackBonus;
    }
    if (card.ward > 0) g_battleExtra.ward += card.ward;
    if (card.perTurnBlock > 0) g_battleExtra.perTurnBlock += card.perTurnBlock;
    if (card.gainAp > 0) n_battle.player.grantAP(card.gainAp);
    if (card.draw > 0) DrawCards(card.draw);

    // 非消耗牌进弃牌堆；消耗牌打出后本场战斗不再回来。
    if (!card.exhaust) discard.push_back(cardId);

    if (n_battle.enemy.isDead()) {
        FinishBattle(1);
    }
}

//【原有·补全】endTurn：放弃当前手牌 → 敌人行动 → 进入下一回合。
void endTurn()
{
    if (n_page != PAGE_BATTLE || n_battle.result != 0) return;

    // 手牌全部进弃牌堆
    while (n_battle.handcount > 0) {
        discard.push_back(n_battle.hand[--n_battle.handcount]);
    }

    // 敌人回合：先清掉自己上一回合的护盾（护盾只维持到自己的下个回合开始）
    n_battle.enemy.clearBlock();
    const MoveInfo move = n_battle.enemy.currentMove(); // 拷贝一份，后面 advanceMove 不影响
    if (move.block > 0) n_battle.enemy.gainBlock(move.block);
    if (move.damage > 0) {
        const int lost = ApplyDamageToPlayer(move.damage);
        AddLog(n_battle.enemy.name() + L"使用「" + move.name + L"」，你失去了 "
            + std::to_wstring(lost) + L" 点生命。");
    } else if (move.block > 0) {
        AddLog(n_battle.enemy.name() + L"使用「" + move.name + L"」护住了自己。");
    }

    if (n_battle.player.isDead()) {
        FinishBattle(-1);
        return;
    }

    n_battle.enemy.advanceMove();
    ++n_battle.turn;

    // 新一回合开始：护盾清空，然后吃圆盾的每回合护盾，再恢复行动力。
    n_battle.player.clearBlock();
    if (g_battleExtra.perTurnBlock > 0) n_battle.player.gainBlock(g_battleExtra.perTurnBlock);
    n_battle.player.refillAP();
    if (g_run.pactDraw) n_battle.player.grantAP(1); // 契约2：每回合额外 1 点行动力

    // 每回合刷新的临时状态
    g_battleExtra.firstSkillUsedThisTurn = false;
    g_battleExtra.ward = 0;  // 月下护符/荆棘甲的首次减伤只保当前一回合
    g_battleExtra.vowUsed = false; // 契约3的每回合首次减伤重新生效

    // 抽新手牌：通常 5 张；契约2“每回合少抽1张”就是 4 张。
    DrawCards(5 - (g_run.pactDraw ? 1 : 0));
}

//【原有·补全】retryBattle：失败页的“从存档重来”= 重新打这一场同样敌人，血量回到进战斗前。
void retryBattle()
{
    if (n_page != PAGE_DEFEAT) return;
    const int enemy = g_battleExtra.enemyIndex;
    const bool boss = g_battleExtra.bossBattle;
    const int startHp = g_battleExtra.battleStartHp > 0 ? g_battleExtra.battleStartHp : g_run.maxHp;
    g_run.hp = std::clamp(startHp, 1, g_run.maxHp);
    StartBattle(enemy, boss);
    notice(L"从存档重来。这一次，换个打法。");
}

//【新增】victoryContinue：P15“继续赶路”。Boss 通关后它变成回主菜单。
void victoryContinue()
{
    if (g_run.finished) { showMenu(); return; }
    if (g_run.levelUpPending) { n_page = PAGE_LEVELUP; return; }
    returnToRoute();
}

//【新增】chooseLevelReward：P12 三选一。
void chooseLevelReward(int index)
{
    if (!g_run.levelUpPending) return;
    switch (index) {
    case 0: // 强健体魄
        g_run.maxHp += 5;
        g_run.hp = std::min(g_run.maxHp, g_run.hp + 5);
        notice(L"强健体魄：生命上限 +5，回复 5 点生命。");
        break;
    case 1: { // 随机卡牌
        const int id = RandomRewardCard();
        g_run.deck.push_back(id);
        notice(std::wstring(L"随机卡牌：获得「") + n_cards[id].name + L"」。");
        break;
    }
    case 2: // 行动力 / 装备槽：这里实现为永久 +1 每回合行动力
        ++g_run.battleMaxAp;
        notice(L"成长：每回合行动力 +1。");
        break;
    default:
        return; // 无效下标不消耗这次升级
    }
    g_run.levelUpPending = false;
    returnToRoute();
}

// ============================================================================
// 十一、事件页交互（全部【新增】）—— 每个函数只做规则，返回值表示成功与否
// ============================================================================

//【新增】buyShopItem：P4 杂货铺四件商品。
bool buyShopItem(int index)
{
    if (n_page != PAGE_SHOP || index < 0 || index >= SHOP_ITEM_COUNT) return false;
    if (g_run.shopSold[index]) { notice(L"这件商品今晚已经卖掉了。"); return false; }
    static const int prices[SHOP_ITEM_COUNT] = { 30, 45, 38, 40 };
    if (g_run.gold < prices[index]) { notice(L"金币不够，再攒一攒吧。"); return false; }

    switch (index) {
    case 0: // 疗伤药水
        if (g_run.pactVow) { notice(L"魔盒契约封住了药水，无法使用治疗药水。"); return false; }
        if (g_run.hp >= g_run.maxHp) { notice(L"生命已满，不需要疗伤药水。"); return false; }
        g_run.gold -= prices[index];
        g_run.hp = std::min(g_run.maxHp, g_run.hp + 8);
        notice(L"喝了疗伤药水，回复 8 点生命。");
        break;
    case 1: // 裂石斩
        g_run.gold -= prices[index];
        g_run.deck.push_back(7);
        notice(L"把「裂石斩」加入了牌组。");
        break;
    case 2: // 旧铜护符
        g_run.gold -= prices[index];
        g_run.relicCopper = true;
        notice(L"获得旧铜护符：每场战斗首次受到的伤害 -2。");
        break;
    case 3: { // 忘忧剪：永久移除一张挥剑
        auto it = std::find(g_run.deck.begin(), g_run.deck.end(), 0);
        if (it == g_run.deck.end()) { notice(L"牌组里已经没有挥剑可剪了。"); return false; }
        g_run.gold -= prices[index];
        g_run.deck.erase(it);
        notice(L"忘忧剪：永久移除了 1 张「挥剑」。");
        break;
    }
    }
    g_run.shopSold[index] = true;
    SaveGame(); // 交易已生效，保留进度（继续游戏会回到 P2）
    return true;
}

//【新增】takeBlessing：P5 三选一。中卡古树的呼吸为推荐，但结果完全由玩家选。
bool takeBlessing(int index)
{
    if (n_page != PAGE_BLESSING) return false;
    if (GetBlessingCount() >= MAX_BLESSINGS) { notice(L"祝福栏已经满了。"); return false; }
    if (index < 0 || index > 2) return false;

    switch (index) {
    case 0:
        if (g_run.blessingFirefly) { notice(L"已经拥有「萤火引路」。"); return false; }
        g_run.blessingFirefly = true;
        notice(L"获得祝福：萤火引路（每场第一张攻击牌 +3）。");
        break;
    case 1:
        if (g_run.blessingTree) { notice(L"已经拥有「古树的呼吸」。"); return false; }
        g_run.blessingTree = true;
        g_run.maxHp += 8;
        g_run.hp = std::min(g_run.maxHp, g_run.hp + 8);
        notice(L"获得祝福：古树的呼吸（最大生命 +8，回复 8 点生命）。");
        break;
    case 2:
        if (g_run.blessingMoon) { notice(L"已经拥有「月光的庇佑」。"); return false; }
        g_run.blessingMoon = true;
        notice(L"获得祝福：月光的庇佑（每回合第一张技能牌 -1 行动力）。");
        break;
    }
    returnToRoute();
    return true;
}

//【新增】openChest：P6 打开宝箱，随机拿 1 张牌直接加入牌组。
bool openChest()
{
    if (n_page != PAGE_CHEST) return false;
    const int id = RandomRewardCard();
    g_run.deck.push_back(id);
    notice(std::wstring(L"打开宝箱：获得「") + n_cards[id].name + L"」，已加入牌组。");
    returnToRoute();
    return true;
}

//【新增】useHealPool：P13 回满生命，回血池会用掉（本局只能用一次）。
bool useHealPool()
{
    if (n_page != PAGE_HEALPOOL || g_run.usedHealPool) return false;
    g_run.usedHealPool = true;
    g_run.hp = g_run.maxHp;
    notice(L"泡进回血池，生命回满了。");
    returnToRoute();
    return true;
}

//【新增】useBandage：P14 每次回复 10 点生命、消耗 1 次使用次数；可留到本事件里继续用。
bool useBandage()
{
    if (n_page != PAGE_BANDAGE) return false;
    if (g_run.bandageUses <= 0) { notice(L"绷带已经用完了。"); return false; }
    if (g_run.hp >= g_run.maxHp) { notice(L"生命已满，不需要使用绷带。"); return false; }
    const int before = g_run.hp;
    g_run.hp = std::min(g_run.maxHp, g_run.hp + 10);
    --g_run.bandageUses;
    notice(L"使用绷带：回复 " + std::to_wstring(g_run.hp - before) + L" 点生命，还剩 "
        + std::to_wstring(g_run.bandageUses) + L" 次。");
    SaveGame();
    return true;
}

//【新增】signPandora：P17 每条契约同时给一个限制和一个祝福，每条都只能选一条。
bool signPandora(int index)
{
    if (n_page != PAGE_PANDORA || g_run.pandoraUsed) return false;
    if (index < 0 || index > 2) return false;
    switch (index) {
    case 0: // 最大生命 -5，换第一张攻击牌 +2
        g_run.maxHp = std::max(1, g_run.maxHp - 5);
        g_run.hp = std::min(g_run.hp, g_run.maxHp);
        g_run.pactBlood = true;
        notice(L"签下契约：最大生命 -5，每场第一张攻击牌伤害 +2。");
        break;
    case 1: // 每回合少抽 1 张，换每回合额外 1 行动力
        g_run.pactDraw = true;
        notice(L"签下契约：每回合少抽 1 张牌，额外获得 1 点行动力。");
        break;
    case 2: // 不能喝治疗药水，换每回合首次受伤 -2
        g_run.pactVow = true;
        notice(L"签下契约：不能使用治疗药水，每回合首次受伤 -2。");
        break;
    }
    g_run.pandoraUsed = true;
    returnToRoute();
    return true;
}

//【新增】buyWitchUpgrade：P7 女巫的四项基础属性升级，每项只能买一次。
bool buyWitchUpgrade(int index)
{
    if (n_page != PAGE_WITCH || index < 0 || index >= WITCH_UPGRADE_COUNT) return false;
    if (g_run.witchSold[index]) { notice(L"女巫说这一项今晚只卖一次。"); return false; }
    static const int prices[WITCH_UPGRADE_COUNT] = { 30, 45, 35, 55 };
    if (g_run.gold < prices[index]) { notice(L"金币不够，女巫不肯降价。"); return false; }
    g_run.gold -= prices[index];
    switch (index) {
    case 0:
        g_run.maxHp += 5;
        g_run.hp = std::min(g_run.maxHp, g_run.hp + 5);
        notice(L"女巫的药剂：生命上限 +5，并回复 5 点生命。");
        break;
    case 1:
        ++g_run.battleMaxAp;
        notice(L"女巫的祝福：每回合战斗行动力 +1。");
        break;
    case 2:
        g_run.startBlock += 2;
        notice(L"女巫的护符：每场战斗开局额外获得 2 点护盾。");
        break;
    case 3:
        ++g_run.openingDrawBonus;
        notice(L"女巫的牌：每场战斗首回合多抽 1 张牌。");
        break;
    }
    g_run.witchSold[index] = true;
    SaveGame();
    return true;
}

//【新增】upgradeAtSmith：P18 铁匠铺，三种卡牌各可打磨一次。
bool upgradeAtSmith(int index)
{
    if (n_page != PAGE_SMITH || index < 0 || index >= SMITH_OPTION_COUNT) return false;
    static const int cardIds[SMITH_OPTION_COUNT] = { 0, 1, 4 };
    static const int prices[SMITH_OPTION_COUNT] = { 30, 35, 40 };
    const int id = cardIds[index];
    if (g_run.smithSold[index] || g_run.cardLevels[id] >= 1) { notice(L"这张牌已经打磨过了。"); return false; }
    if (g_run.gold < prices[index]) { notice(L"金币不够，铁匠不肯开锤。"); return false; }
    g_run.gold -= prices[index];
    g_run.cardLevels[id] = 1;
    g_run.smithSold[index] = true;
    notice(std::wstring(L"铁匠铺：") + n_cards[id].name + L" 升级了，效果永久生效。");
    SaveGame();
    return true;
}
