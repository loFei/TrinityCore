/*
* This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
*
* This program is free software; you can redistribute it and/or modify it
* under the terms of the GNU General Public License as published by the
* Free Software Foundation; either version 2 of the License, or (at your
* option) any later version.
*
* This program is distributed in the hope that it will be useful, but WITHOUT
* ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
* FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
* more details.
*
* You should have received a copy of the GNU General Public License along
* with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#include "ScriptMgr.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSplineInit.h"
#include "Player.h"
#include "QuestDef.h"
#include "Random.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellInfo.h"
#include "TemporarySummon.h"
#include "Vehicle.h"

namespace Gilneas::Battle
{
enum BattleForGilneasCity
{
    QUEST_BATTLE_FOR_GILNEAS       = 24904,
    QUEST_HUNT_FOR_SYLVANAS        = 24902,
    QUEST_THEY_HAVE_ALLIES         = 24681,
    QUEST_ENDGAME                  = 26706,

    NPC_KRENNAN_BATTLE             = 38553,
    NPC_LORNA_QUESTGIVER           = 37783,
    NPC_PRINCE_LIAM_BATTLE         = 38218,
    NPC_GILNEAN_MILITIA            = 38221,
    NPC_FORSAKEN_INFANTRY          = 38192,
    NPC_FORSAKEN_CROSSBOWMAN       = 38210,
    NPC_DARK_RANGER_ELITE          = 38464,
    NPC_WORGEN_WARRIOR_BATTLE      = 38348,
    NPC_VILE_ABOMINATION           = 38420,
    NPC_LORNA_BATTLE               = 38426,
    NPC_EMBERSTONE_CANNON          = 38424,
    NPC_FREED_VILLAGER             = 38425,
    NPC_GOREROT                    = 38331,
    NPC_DARIUS_BATTLE              = 38415,
    NPC_GENN_BATTLE                = 38470,
    NPC_SYLVANAS_BATTLE            = 38469,
    NPC_LIAM_DYING                 = 38474,
    NPC_BANSHEE_BATTLE             = 38473,
    NPC_GILNEAN_MASTIFF            = 38468,
    NPC_BATTLE_CITY_CREDIT         = 38854,
    NPC_DAMAGED_CATAPULT           = 38377,
    NPC_LORNA_INN                  = 38611,

    NPC_TOBIAS_HUNT                = 38507,
    NPC_SYLVANAS_HUNT              = 38530,
    NPC_WARHOWL_HUNT               = 38533,
    NPC_CRENSHAW_HUNT              = 38537,
    NPC_FORSAKEN_GENERAL_HUNT      = 38617,
    NPC_CAPTURED_BAT               = 38615,
    NPC_FORSAKEN_CATAPULT_24920    = 38287,
    NPC_FORSAKEN_INVADER_24920     = 38363,
    NPC_FORSAKEN_PLAGUESMITH_24920 = 38364,
    NPC_GRAVEYARD_RAT              = 37889,
    NPC_UNDERGROUND_SPIDER         = 37891,
    NPC_PUTRESCENT_MAGGOT          = 37892,
    NPC_GLAIVE_THROWER_LAUNCHER    = 38150,
    NPC_GLAIVE_THROWER_VEHICLE     = 37927,
    NPC_ENDGAME_HIPPOGRYPH_CLICK   = 43747,
    NPC_ENDGAME_HIPPOGRYPH_FLIGHT  = 43751,
    NPC_ENDGAME_CREDIT             = 43729,

    SPELL_IRON_BOMB                = 72246,
    SPELL_BAT_FLY_BACK             = 72849,
    SPELL_SWING_TORCH              = 70631,

    SPELL_MILITIA_SHOOT            = 6660,
    SPELL_GENN_VS_SYLVANAS         = 72107,
    SPELL_BANSHEE_QUEENS_WAIL      = 72113,
    SPELL_CATAPULT_FIRE            = 72051,
    SPELL_CATAPULT_IMPACT          = 72050,
    SPELL_PHASE_BATTLE             = 69485,

    SOUND_CROWD_ROAR               = 22584,
    NPC_TEXT_KRENNAN_BATTLE        = 900001,

    ACTION_START_BATTLE            = 1,
    ACTION_JOIN_FOLLOW             = 1,
    ACTION_JOIN_ENGAGE             = 2,
    ACTION_JOIN_FIRING_LINE        = 3,
    ACTION_RESET                  = 4,
    ACTION_LORNA_UP                = 1,
    ACTION_LORNA_DOWN              = 2,
    ACTION_LORNA_FREEZE            = 3,
    ACTION_ACTIVATE_BANSHEE        = 1,
    ACTION_ACTIVATE_FINALE         = 1
};

bool s_BattleRunning = false;
ObjectGuid s_TobiasGuid;

static constexpr float BATTLE_MARCH[][3] =
{
    { -1436.00f, 1363.50f, 35.70f },
    { -1443.70f, 1401.10f, 35.70f },
    { -1514.20f, 1419.00f, 35.40f },
    { -1551.20f, 1413.50f, 35.70f },
    { -1553.30f, 1377.80f, 35.70f },
    { -1559.50f, 1335.50f, 35.60f },
    { -1560.50f, 1325.00f, 35.60f },
    { -1596.10f, 1314.50f, 22.80f },
};

static constexpr float WEST_SPINE[][3] =
{
    { -1802.62f, 1411.98f, 19.94f },
    { -1804.16f, 1423.31f, 19.77f },
    { -1806.62f, 1446.45f, 19.09f },
    { -1807.79f, 1470.31f, 19.34f },
    { -1807.33f, 1497.12f, 19.77f },
    { -1800.12f, 1539.74f, 21.77f },
    { -1795.73f, 1569.68f, 20.57f },
    { -1780.15f, 1606.23f, 20.59f },
    { -1772.31f, 1616.20f, 20.59f },
};

static Position const BAT_FLIGHT_PATH[] =
{
    { -1340.0f, 1660.0f, 55.0f },
    { -1280.0f, 1720.0f, 60.0f },
    { -1200.0f, 1740.0f, 60.0f },
    { -1120.0f, 1730.0f, 60.0f },
    { -1040.0f, 1740.0f, 62.0f },
    { -960.0f, 1710.0f, 65.0f },
    { -900.0f, 1660.0f, 68.0f },
    { -860.0f, 1600.0f, 55.0f },
    { -840.0f, 1540.0f, 48.0f },
    { -900.0f, 1500.0f, 52.0f },
    { -980.0f, 1470.0f, 55.0f },
    { -1060.0f, 1450.0f, 55.0f },
    { -1140.0f, 1470.0f, 52.0f },
    { -1220.0f, 1490.0f, 48.0f },
    { -1290.0f, 1540.0f, 40.0f },
    { -1300.0f, 1620.0f, 48.0f },
    { -1240.0f, 1680.0f, 55.0f },
    { -1160.0f, 1660.0f, 58.0f },
    { -1080.0f, 1660.0f, 58.0f },
    { -1000.0f, 1620.0f, 58.0f },
    { -1000.0f, 1560.0f, 55.0f },
    { -1100.0f, 1580.0f, 55.0f },
    { -1200.0f, 1600.0f, 52.0f },
};

struct CannonLeg
{
    float X, Y, Z;
};

static const CannonLeg LORNA_UP[] =
{
    { -1560.12f, 1283.28f, 20.28f },
    { -1575.44f, 1279.97f, 31.47f },
    { -1598.46f, 1289.56f, 36.04f },
};

static const CannonLeg LORNA_DOWN[] =
{
    { -1570.65f, 1316.27f, 35.63f },
    { -1589.55f, 1317.09f, 27.11f },
    { -1622.32f, 1309.68f, 20.06f },
};

static const CannonLeg CANNON_ROUTE_A[] =
{
    { -1553.00f, 1284.50f, 14.00f },
    { -1564.90f, 1280.00f, 24.20f },
    { -1585.40f, 1279.90f, 35.88f },
    { -1592.90f, 1287.30f, 36.00f },
    { -1582.80f, 1299.00f, 35.99f },
    { -1567.30f, 1310.30f, 35.94f },
    { -1571.10f, 1312.60f, 35.63f },
    { -1589.90f, 1314.60f, 26.72f },
    { -1615.24f, 1309.86f, 19.09f },
};

static const CannonLeg CANNON_ROUTE_B[] =
{
    { -1551.50f, 1281.50f, 13.00f },
    { -1563.50f, 1278.60f, 23.50f },
    { -1578.50f, 1275.60f, 33.90f },
    { -1584.50f, 1275.90f, 35.88f },
    { -1590.50f, 1291.50f, 36.00f },
    { -1578.60f, 1298.80f, 35.96f },
    { -1570.30f, 1312.00f, 35.63f },
    { -1574.30f, 1314.78f, 35.63f },
};

static const CannonLeg CANNON_ROUTE_C[] =
{
    { -1552.50f, 1287.50f, 13.50f },
    { -1564.80f, 1284.90f, 23.30f },
    { -1586.20f, 1280.60f, 35.88f },
    { -1590.60f, 1288.30f, 35.99f },
    { -1569.40f, 1301.80f, 35.93f },
    { -1575.13f, 1317.56f, 35.67f },
};

static const CannonLeg* const CANNON_ROUTES[3] = { CANNON_ROUTE_A, CANNON_ROUTE_B, CANNON_ROUTE_C };
static const uint8 CANNON_ROUTE_LEN[3] = { 9, 8, 6 };
static const float CANNON_ROUTE_FACING[3] = { 3.10f, 2.97f, 3.19f };

bool IsBattleFoe(uint32 entry)
{
    return entry == NPC_FORSAKEN_INFANTRY || entry == NPC_FORSAKEN_CROSSBOWMAN || entry == NPC_VILE_ABOMINATION;
}

Creature* FindBattleLiam(Creature* from, Player* player)
{
    if (Map* map = from->GetMap())
    {
        for (auto const& pair : map->GetCreatureBySpawnIdStore())
        {
            Creature* creature = pair.second;
            if (creature && creature->GetEntry() == NPC_PRINCE_LIAM_BATTLE &&
                creature->IsAlive() && from->GetDistance(creature) < 300.0f)
                return creature;
        }
    }

    if (player)
        return GetClosestCreatureWithEntry(player, NPC_PRINCE_LIAM_BATTLE, 300.0f);

    return nullptr;
}

Creature* FindNearestFoe(Creature* seeker, float range)
{
    Creature* best = nullptr;
    float bestDist = 0.0f;

    uint32 const entries[] = { NPC_FORSAKEN_INFANTRY, NPC_FORSAKEN_CROSSBOWMAN, NPC_VILE_ABOMINATION };
    for (uint32 entry : entries)
    {
        if (Creature* foe = GetClosestCreatureWithEntry(seeker, entry, range))
        {
            float dist = seeker->GetDistance(foe);
            if (!best || dist < bestDist)
            {
                best = foe;
                bestDist = dist;
            }
        }
    }

    return best;
}

void DropCombat(Creature* creature)
{
    if (!creature)
        return;

    creature->CombatStop(true);
    creature->GetThreatManager().ClearAllThreat();
    creature->SetLootRecipient(nullptr);
}

void ResetToSpawn(Creature* creature, bool clearCombat = true)
{
    if (!creature || !creature->IsAlive())
        return;

    if (CreatureData const* data = creature->GetCreatureData())
    {
        creature->SetHomePosition(data->spawnPoint);
        if (creature->IsInWorld())
            creature->NearTeleportTo(data->spawnPoint);
    }

    if (clearCombat)
        DropCombat(creature);

    creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED | UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC | UNIT_FLAG_PACIFIED);
    creature->GetMotionMaster()->Clear(false);
    creature->GetMotionMaster()->MoveIdle();
    creature->SetStandState(UNIT_STAND_STATE_STAND);
}

void ReviveOrReset(Creature* creature)
{
    if (!creature)
        return;

    if (!creature->IsAlive())
    {
        creature->SetRespawnDelay(15);
        creature->Respawn(true);
        return;
    }

    ResetToSpawn(creature);
    creature->SetHealth(creature->GetMaxHealth());
}

void MovePathSpline(Creature* creature, CannonLeg const* path, uint8 count, uint32 pointId, float velocity = 0.0f)
{
    if (!creature)
        return;

    Movement::MoveSplineInit init(creature);
    Movement::PointsArray points;
    points.reserve(count);
    for (uint8 i = 0; i < count; ++i)
        points.push_back(G3D::Vector3(path[i].X, path[i].Y, path[i].Z));

    init.MovebyPath(points);
    init.SetWalk(false);
    if (velocity > 0.0f)
        init.SetVelocity(velocity);
    creature->GetMotionMaster()->LaunchMoveSpline(std::move(init), pointId, MOTION_SLOT_ACTIVE, POINT_MOTION_TYPE);
}

void MoveCannonPath(Creature* cannon, uint8 route)
{
    if (!cannon)
        return;

    Movement::MoveSplineInit init(cannon);
    Movement::PointsArray points;
    for (uint8 i = 0; i < CANNON_ROUTE_LEN[route]; ++i)
        points.push_back(G3D::Vector3(CANNON_ROUTES[route][i].X, CANNON_ROUTES[route][i].Y, CANNON_ROUTES[route][i].Z));

    init.MovebyPath(points);
    init.SetWalk(false);
    init.SetVelocity(7.0f);
    init.SetFacing(CANNON_ROUTE_FACING[route]);
    cannon->GetMotionMaster()->LaunchMoveSpline(std::move(init), 200 + route, MOTION_SLOT_ACTIVE, POINT_MOTION_TYPE);
}

struct npc_lorna_questgiver : public ScriptedAI
{
    npc_lorna_questgiver(Creature* creature) : ScriptedAI(creature) { }

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() != QUEST_BATTLE_FOR_GILNEAS)
            return;

        if (!player->HasAura(SPELL_PHASE_BATTLE))
            player->CastSpell(player, SPELL_PHASE_BATTLE, true);

        if (Creature* krennan = GetClosestCreatureWithEntry(me, NPC_KRENNAN_BATTLE, 60.0f))
            krennan->AI()->Talk(0, player);
    }
};

struct npc_krennan_battle : public ScriptedAI
{
    npc_krennan_battle(Creature* creature) : ScriptedAI(creature) { }

    bool GossipHello(Player* player) override
    {
        ClearGossipMenuFor(player);

        if (player->GetQuestStatus(QUEST_BATTLE_FOR_GILNEAS) != QUEST_STATUS_INCOMPLETE)
            return false;

        if (!player->HasAura(SPELL_PHASE_BATTLE))
            player->CastSpell(player, SPELL_PHASE_BATTLE, true);

        Creature* liam = FindBattleLiam(me, player);
        if (!s_BattleRunning && liam && liam->AI())
        {
            liam->AI()->DoAction(ACTION_START_BATTLE);
            SendGossipMenuFor(player, NPC_TEXT_KRENNAN_BATTLE, me);
            return true;
        }

        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "加入战斗！",
            GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        SendGossipMenuFor(player, NPC_TEXT_KRENNAN_BATTLE, me);
        return true;
    }

    bool GossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        uint32 action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);
        if (action != GOSSIP_ACTION_INFO_DEF + 1)
            return false;

        CloseGossipMenuFor(player);

        if (!player->HasAura(SPELL_PHASE_BATTLE))
            player->CastSpell(player, SPELL_PHASE_BATTLE, true);

        Creature* liam = FindBattleLiam(me, player);
        if (!liam)
            return true;

        if (s_BattleRunning)
            player->TeleportTo(liam->GetMapId(), liam->GetPositionX(), liam->GetPositionY(), liam->GetPositionZ(), liam->GetOrientation());
        else if (liam->AI())
            liam->AI()->DoAction(ACTION_START_BATTLE);

        return true;
    }
};

struct npc_gilneas_vermin : public ScriptedAI
{
    npc_gilneas_vermin(Creature* creature) : ScriptedAI(creature) { }

    uint32 _fleeTimer = 0;

    void Reset() override
    {
        _fleeTimer = 0;
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void SpellHit(WorldObject* caster, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_SWING_TORCH)
            return;

        Unit* source = caster->ToUnit();
        if (!source)
            return;

        DropCombat(me);
        me->SetReactState(REACT_PASSIVE);
        me->GetMotionMaster()->Clear(false);
        me->GetMotionMaster()->MoveFleeing(source, 4000);
        _fleeTimer = 4000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_fleeTimer)
        {
            if (_fleeTimer > diff)
            {
                _fleeTimer -= diff;
                return;
            }

            _fleeTimer = 0;
            me->SetReactState(REACT_AGGRESSIVE);
        }

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }
};

struct npc_vesprystus : public ScriptedAI
{
    npc_vesprystus(Creature* creature) : ScriptedAI(creature) { }

    bool GossipHello(Player* player) override
    {
        if (!player)
            return false;

        QuestStatus status = player->GetQuestStatus(26385);
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
            return false;

        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "请安排飞往罗兰之塔（洛达内尔）的航班。",
            GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        SendGossipMenuFor(player, player->GetGossipTextId(me), me->GetGUID());
        return true;
    }

    bool GossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        uint32 action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);
        if (action != GOSSIP_ACTION_INFO_DEF + 1)
            return false;

        CloseGossipMenuFor(player);
        if (player->IsAlive() && !player->IsInCombat() && !player->GetVehicle())
            player->TeleportTo(1, 7448.5f, -329.5f, 8.1f, 3.6f);

        return true;
    }
};

struct npc_admiral_nightwind : public ScriptedAI
{
    npc_admiral_nightwind(Creature* creature) : ScriptedAI(creature) { }

    bool GossipHello(Player* player) override
    {
        if (!player || !player->GetQuestRewardStatus(14434) || !player->GetQuestRewardStatus(26706))
            return false;

        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "我准备好启航前往鲁瑟兰村了。",
            GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        SendGossipMenuFor(player, player->GetGossipTextId(me), me->GetGUID());
        return true;
    }

    bool GossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        uint32 action = player->PlayerTalkClass->GetGossipOptionAction(gossipListId);
        if (action != GOSSIP_ACTION_INFO_DEF + 1)
            return false;

        CloseGossipMenuFor(player);
        if (player->GetQuestRewardStatus(14434) && player->GetQuestRewardStatus(26706) &&
            player->IsAlive() && !player->IsInCombat() && !player->GetVehicle())
            player->TeleportTo(1, 8343.86f, 1165.28f, 4.40044f, 4.83413f);

        return true;
    }
};

struct npc_gilneas_glaive_launcher : public ScriptedAI
{
    npc_gilneas_glaive_launcher(Creature* creature) : ScriptedAI(creature) { }

    bool GossipHello(Player* player) override
    {
        CloseGossipMenuFor(player);
        if (!player || !player->IsAlive() || player->GetVehicle() ||
            player->GetQuestStatus(QUEST_THEY_HAVE_ALLIES) != QUEST_STATUS_INCOMPLETE)
            return true;

        if (TempSummon* vehicle = player->SummonCreature(NPC_GLAIVE_THROWER_VEHICLE,
            me->GetNearPosition(3.0f, me->GetOrientation()), TEMPSUMMON_MANUAL_DESPAWN))
            player->EnterVehicle(vehicle);

        return true;
    }
};

struct npc_gilneas_glaive_vehicle : public ScriptedAI
{
    npc_gilneas_glaive_vehicle(Creature* creature) : ScriptedAI(creature) { }

    uint32 _emptyTimer = 0;

    void Reset() override
    {
        _emptyTimer = 0;
        me->SetReactState(REACT_PASSIVE);
    }

    void OnCharmed(bool) override { }

    void PassengerBoarded(Unit* /*who*/, int8 /*seatId*/, bool apply) override
    {
        if (apply)
            _emptyTimer = 0;
        else
            me->DespawnOrUnsummon(1000);
    }

    void UpdateAI(uint32 diff) override
    {
        Vehicle* kit = me->GetVehicleKit();
        if (kit && kit->GetPassenger(0))
        {
            _emptyTimer = 0;
            return;
        }

        _emptyTimer += diff;
        if (_emptyTimer >= 5000)
            me->DespawnOrUnsummon();
    }
};

static Position const ENDGAME_HIPPOGRYPH_PATH[] =
{
    { -1306.00f, 2133.04f,  13.08f },
    { -1234.43f, 2227.21f,  46.47f },
    { -1153.69f, 2390.74f,  79.51f },
    { -1192.23f, 2675.32f, 121.65f },
    { -1371.00f, 3040.16f, 165.30f },
    { -1465.44f, 3254.44f, 190.39f },
};

struct npc_gilneas_hippogryph_endgame : public ScriptedAI
{
    npc_gilneas_hippogryph_endgame(Creature* creature) : ScriptedAI(creature) { }

    bool GossipHello(Player* player) override
    {
        CloseGossipMenuFor(player);
        if (!player || !player->IsAlive() || player->GetVehicle() ||
            player->GetQuestStatus(QUEST_ENDGAME) != QUEST_STATUS_INCOMPLETE)
            return true;

        if (TempSummon* flight = player->SummonCreature(NPC_ENDGAME_HIPPOGRYPH_FLIGHT,
            me->GetNearPosition(1.0f, me->GetOrientation()), TEMPSUMMON_MANUAL_DESPAWN))
            player->EnterVehicle(flight);

        return true;
    }
};

// ponytail: simplified Endgame flight credits after 10s instead of the full map 749
// gunship deck scene; upgrade by scripting the existing gunship map if needed.
struct npc_gilneas_hippogryph_flight : public ScriptedAI
{
    npc_gilneas_hippogryph_flight(Creature* creature) : ScriptedAI(creature) { }

    uint32 _startTimer = 0;
    uint32 _flightTimer = 0;
    bool _flying = false;
    bool _done = false;

    void Reset() override
    {
        _startTimer = 0;
        _flightTimer = 0;
        _flying = false;
        _done = false;
        me->SetReactState(REACT_PASSIVE);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
    }

    void AttackStart(Unit*) override { }
    void EnterEvadeMode(EvadeReason) override { }
    void OnCharmed(bool) override { }

    void PassengerBoarded(Unit* who, int8 /*seatId*/, bool apply) override
    {
        if (!who || who->GetTypeId() != TYPEID_PLAYER)
            return;

        Player* player = who->ToPlayer();
        if (!apply)
        {
            if (!_done)
            {
                _done = true;
                player->TeleportTo(654, -1299.3f, 2129.4f, 5.6f, 5.6f);
                me->DespawnOrUnsummon(1000);
            }
            return;
        }

        if (player->GetQuestStatus(QUEST_ENDGAME) != QUEST_STATUS_INCOMPLETE)
        {
            _done = true;
            if (Vehicle* kit = me->GetVehicleKit())
                kit->RemoveAllPassengers();
            me->DespawnOrUnsummon();
            return;
        }

        player->SetClientControl(me, false);
        me->SetCanFly(true);
        me->SetDisableGravity(true);
        me->SetSpeed(MOVE_FLIGHT, 3.0f);
        me->SetSpeed(MOVE_RUN, 3.0f);
        _startTimer = 1500;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_done)
            return;

        if (_startTimer)
        {
            if (_startTimer > diff)
            {
                _startTimer -= diff;
                return;
            }

            _startTimer = 0;
            _flying = true;
            _flightTimer = 10000;
            me->GetMotionMaster()->Clear(false);
            me->GetMotionMaster()->MoveCyclicPath(ENDGAME_HIPPOGRYPH_PATH,
                sizeof(ENDGAME_HIPPOGRYPH_PATH) / sizeof(Position), false, true, 24.0f);
            return;
        }

        if (_flying)
        {
            if (_flightTimer > diff)
            {
                _flightTimer -= diff;
                return;
            }

            Finish();
        }
    }

    void Finish()
    {
        if (_done)
            return;

        _done = true;
        Player* rider = nullptr;
        if (Vehicle* kit = me->GetVehicleKit())
        {
            if (Unit* passenger = kit->GetPassenger(0))
                rider = passenger->ToPlayer();
            kit->RemoveAllPassengers();
        }

        if (rider)
        {
            rider->SetClientControl(rider, true);
            if (rider->GetQuestStatus(QUEST_ENDGAME) == QUEST_STATUS_INCOMPLETE)
                rider->KilledMonsterCredit(NPC_ENDGAME_CREDIT);
            rider->TeleportTo(654, -1299.3f, 2129.4f, 5.6f, 5.6f);
        }

        me->DespawnOrUnsummon(1000);
    }
};

struct npc_gilnean_militia : public ScriptedAI
{
    npc_gilnean_militia(Creature* creature) : ScriptedAI(creature) { }

    uint8 _mode = 0;
    bool _firingLine = false;
    uint32 _sweepTimer = 1500;
    uint32 _shootTimer = 1500;

    void Reset() override
    {
        _mode = 0;
        _firingLine = false;
        _sweepTimer = 1500;
        _shootTimer = 1500;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_JOIN_FOLLOW:
                _mode = 1;
                _firingLine = false;
                if (!me->GetVictim())
                    FollowLiam();
                break;
            case ACTION_JOIN_ENGAGE:
                _mode = 2;
                _firingLine = false;
                _sweepTimer = urand(0, 2500);
                break;
            case ACTION_JOIN_FIRING_LINE:
                _mode = 0;
                _firingLine = true;
                _shootTimer = urand(400, 2000);
                DropCombat(me);
                me->GetMotionMaster()->Clear(false);
                me->GetMotionMaster()->MoveIdle();
                break;
            case ACTION_RESET:
                _mode = 0;
                _firingLine = false;
                _sweepTimer = 1500;
                _shootTimer = 1500;
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED);
                DropCombat(me);
                me->GetMotionMaster()->Clear(false);
                me->GetMotionMaster()->MoveIdle();
                break;
            default:
                break;
        }
    }

    void FollowLiam()
    {
        if (Creature* liam = GetClosestCreatureWithEntry(me, NPC_PRINCE_LIAM_BATTLE, 250.0f))
        {
            uint32 seat = me->GetGUID().GetCounter();
            me->SetWalk(false);
            me->GetMotionMaster()->MoveFollow(liam, 3.5f + (seat % 7) * 0.9f, M_PI + ((int32(seat % 11) - 5) * 0.18f));
        }
    }

    void StartFight(Creature* foe)
    {
        if (me->Attack(foe, true))
        {
            me->GetThreatManager().AddThreat(foe, 100.0f);
            foe->GetThreatManager().AddThreat(me, 500.0f);
            _sweepTimer = urand(2500, 5000);
        }
    }

    void KilledUnit(Unit* /*victim*/) override
    {
        me->GetMotionMaster()->MoveIdle();
        _sweepTimer = urand(1500, 4500);
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED))
            return;

        if (_firingLine)
        {
            if (_shootTimer > diff)
            {
                _shootTimer -= diff;
                return;
            }

            _shootTimer = urand(3000, 5500);
            Creature* target = GetClosestCreatureWithEntry(me, NPC_BANSHEE_BATTLE, 60.0f);
            if (!target || !target->IsAlive())
                target = GetClosestCreatureWithEntry(me, NPC_SYLVANAS_BATTLE, 80.0f);

            if (target && target->IsAlive() && !me->IsNonMeleeSpellCast(false))
            {
                me->SetFacingToObject(target);
                me->CastSpell(target, SPELL_MILITIA_SHOOT, false);
            }
            return;
        }

        if (!_mode)
            return;

        if (!me->GetVictim())
        {
            if (_sweepTimer > diff)
            {
                _sweepTimer -= diff;
                return;
            }

            _sweepTimer = urand(2500, 5000);
            if (Creature* foe = FindNearestFoe(me, 30.0f))
            {
                StartFight(foe);
                return;
            }

            Creature* liam = GetClosestCreatureWithEntry(me, NPC_PRINCE_LIAM_BATTLE, 250.0f);
            if (liam && !me->IsWithinDistInMap(liam, 28.0f) &&
                me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                FollowLiam();
            return;
        }

        Unit* victim = me->GetVictim();
        if (_shootTimer <= diff)
        {
            if (me->IsStopped() && !me->IsWithinDistInMap(victim, 8.0f) &&
                me->IsWithinDistInMap(victim, 30.0f) && !me->IsNonMeleeSpellCast(false))
            {
                me->CastSpell(victim, SPELL_MILITIA_SHOOT, false);
                _shootTimer = urand(3000, 5200);
            }
            else
                _shootTimer = 1200;
        }
        else
            _shootTimer -= diff;

        DoMeleeAttackIfReady();
    }
};

struct npc_soultethered_banshee : public ScriptedAI
{
    npc_soultethered_banshee(Creature* creature) : ScriptedAI(creature) { }

    bool _active = false;

    void Reset() override
    {
        _active = false;
        me->SetVisible(false);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetReactState(REACT_PASSIVE);
        DropCombat(me);
        me->GetMotionMaster()->Clear(false);
        me->GetMotionMaster()->MoveIdle();
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_RESET)
        {
            Reset();
            return;
        }

        if (action != ACTION_ACTIVATE_BANSHEE)
            return;

        _active = true;
        me->SetVisible(true);
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!_active)
            return;

        if (!UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }
};

struct npc_lorna_battle : public ScriptedAI
{
    npc_lorna_battle(Creature* creature) : ScriptedAI(creature) { }

    enum Phase
    {
        PHASE_CAMP = 0,
        PHASE_UP = 1,
        PHASE_AT_GUNS = 2,
        PHASE_DOWN = 3,
        PHASE_BATTLE = 4
    };

    uint8 _phase = PHASE_CAMP;
    uint32 _sweepTimer = 1500;
    uint32 _shootTimer = 1500;

    void Reset() override
    {
        _phase = PHASE_CAMP;
        _sweepTimer = 1500;
        _shootTimer = 1500;
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_LORNA_UP:
                if (_phase == PHASE_CAMP)
                {
                    _phase = PHASE_UP;
                    MovePathSpline(me, LORNA_UP, 3, 21, 7.0f);
                }
                break;
            case ACTION_LORNA_DOWN:
                if (_phase == PHASE_AT_GUNS)
                {
                    _phase = PHASE_DOWN;
                    MovePathSpline(me, LORNA_DOWN, 3, 22, 7.0f);
                }
                break;
            case ACTION_LORNA_FREEZE:
                DropCombat(me);
                me->GetMotionMaster()->Clear(false);
                me->GetMotionMaster()->MoveIdle();
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED);
                break;
            case ACTION_RESET:
                _phase = PHASE_CAMP;
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED);
                DropCombat(me);
                me->GetMotionMaster()->Clear(false);
                me->GetMotionMaster()->MoveIdle();
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        if (id == 21 && _phase == PHASE_UP)
        {
            _phase = PHASE_AT_GUNS;
            me->SetFacingTo(0.95f);
            Talk(0);
        }
        else if (id == 22 && _phase == PHASE_DOWN)
            _phase = PHASE_BATTLE;
    }

    void StartFight(Creature* foe)
    {
        if (me->Attack(foe, true))
        {
            me->GetThreatManager().AddThreat(foe, 100.0f);
            foe->GetThreatManager().AddThreat(me, 500.0f);
            _sweepTimer = urand(2500, 5000);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED))
            return;

        if (_phase != PHASE_BATTLE)
            return;

        if (!me->GetVictim())
        {
            if (_sweepTimer > diff)
            {
                _sweepTimer -= diff;
                return;
            }

            _sweepTimer = urand(2000, 4500);
            if (Creature* foe = FindNearestFoe(me, 30.0f))
            {
                StartFight(foe);
                return;
            }

            if (Creature* liam = GetClosestCreatureWithEntry(me, NPC_PRINCE_LIAM_BATTLE, 250.0f))
                if (!me->IsWithinDistInMap(liam, 25.0f) &&
                    me->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
                {
                    me->SetWalk(false);
                    me->GetMotionMaster()->MoveFollow(liam, 5.0f, M_PI + 0.5f);
                }
            return;
        }

        Unit* victim = me->GetVictim();
        if (_shootTimer <= diff)
        {
            if (me->IsStopped() && !me->IsWithinDistInMap(victim, 8.0f) &&
                me->IsWithinDistInMap(victim, 30.0f) && !me->IsNonMeleeSpellCast(false))
            {
                me->CastSpell(victim, SPELL_MILITIA_SHOOT, false);
                _shootTimer = urand(3000, 5200);
            }
            else
                _shootTimer = 1200;
        }
        else
            _shootTimer -= diff;

        DoMeleeAttackIfReady();
    }
};

struct npc_sylvanas_battle : public ScriptedAI
{
    npc_sylvanas_battle(Creature* creature) : ScriptedAI(creature) { }

    uint8 _step = 0;
    uint32 _timer = 0;

    void Reset() override
    {
        _step = 0;
        _timer = 0;
        me->SetVisible(false);
        me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
        me->SetReactState(REACT_PASSIVE);
        DropCombat(me);
        me->GetMotionMaster()->Clear(false);
        me->GetMotionMaster()->MoveIdle();
        me->SetStandState(UNIT_STAND_STATE_STAND);
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_RESET)
        {
            Reset();
            return;
        }

        if (action == ACTION_ACTIVATE_FINALE && !_step)
        {
            me->SetVisible(true);
            _step = 1;
            _timer = 300;
        }
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        DropCombat(me);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage) override
    {
        uint32 floor = me->GetMaxHealth() / 4;
        if (me->GetHealth() <= floor)
            damage = 0;
        else if (me->GetHealth() - damage <= floor)
        {
            damage = me->GetHealth() - floor;
            if (_step == 3 && _timer > 1200)
                _timer = 1200;
        }
    }

    Creature* GetGenn()
    {
        return GetClosestCreatureWithEntry(me, NPC_GENN_BATTLE, 150.0f);
    }

    void FreezeWitnesses(uint32 entry)
    {
        std::list<Creature*> list;
        GetCreatureListWithEntryInGrid(list, me, entry, 250.0f);
        for (Creature* creature : list)
        {
            if (!creature->IsAlive())
                continue;

            DropCombat(creature);
            creature->GetMotionMaster()->Clear(false);
            creature->GetMotionMaster()->MoveIdle();
            creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_timer)
            return;

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 0;

        switch (_step)
        {
            case 1:
                if (Creature* genn = GetGenn())
                {
                    genn->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                    genn->SetReactState(REACT_AGGRESSIVE);
                    genn->SetWalk(false);
                    genn->GetMotionMaster()->MoveJump(Position(-1678.89f, 1614.87f, 20.61f), 24.0f, 8.0f);
                    genn->CastSpell(me, SPELL_GENN_VS_SYLVANAS, true);
                }
                _timer = 1500;
                break;
            case 2:
                me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                me->SetReactState(REACT_AGGRESSIVE);
                if (Creature* genn = GetGenn())
                {
                    me->Attack(genn, true);
                    me->GetThreatManager().AddThreat(genn, 5000.0f);
                    genn->GetThreatManager().AddThreat(me, 5000.0f);
                    genn->Attack(me, true);
                    genn->AI()->AttackStart(me);
                }

                {
                    std::list<Creature*> banshees;
                    GetCreatureListWithEntryInGrid(banshees, me, NPC_BANSHEE_BATTLE, 80.0f);
                    for (Creature* banshee : banshees)
                        if (banshee->AI())
                            banshee->AI()->DoAction(ACTION_ACTIVATE_BANSHEE);
                }

                _timer = 31000;
                break;
            case 3:
                Talk(0);
                me->CastSpell(me, SPELL_BANSHEE_QUEENS_WAIL, true);
                DropCombat(me);
                me->GetMotionMaster()->Clear(false);
                me->GetMotionMaster()->MoveIdle();

                if (Creature* genn = GetGenn())
                {
                    DropCombat(genn);
                    genn->GetMotionMaster()->MoveJump(Position(-1680.42f, 1620.50f, 20.61f), 18.0f, 6.0f);
                }

                {
                    std::list<Creature*> banshees;
                    GetCreatureListWithEntryInGrid(banshees, me, NPC_BANSHEE_BATTLE, 100.0f);
                    for (Creature* banshee : banshees)
                    {
                        banshee->DespawnOrUnsummon(0, Seconds(15));
                    }
                }

                FreezeWitnesses(NPC_LORNA_BATTLE);
                FreezeWitnesses(NPC_DARIUS_BATTLE);
                FreezeWitnesses(NPC_GILNEAN_MILITIA);
                _timer = 2400;
                break;
            case 4:
                Talk(1);
                me->SetFacingTo(4.94f);
                _timer = 3700;
                break;
            case 5:
                me->SummonCreature(NPC_LIAM_DYING, Position(-1660.79f, 1620.83f, 20.53f, 2.95f), TEMPSUMMON_TIMED_DESPAWN, 900000);
                _timer = 5300;
                break;
            case 6:
            {
                if (Creature* genn = GetGenn())
                    genn->AI()->Talk(2);

                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                me->SetReactState(REACT_PASSIVE);
                me->SetWalk(false);

                Movement::MoveSplineInit init(me);
                Movement::PointsArray flight;
                flight.push_back(G3D::Vector3(-1658.06f, 1620.19f, 20.53f));
                flight.push_back(G3D::Vector3(-1636.61f, 1620.66f, 20.53f));
                flight.push_back(G3D::Vector3(-1631.25f, 1644.79f, 20.55f));
                init.MovebyPath(flight);
                init.SetWalk(false);
                me->GetMotionMaster()->LaunchMoveSpline(std::move(init), 100, MOTION_SLOT_ACTIVE, POINT_MOTION_TYPE);
                _step = 7;
                _timer = 6000;
                return;
            }
            case 7:
                me->SetVisible(false);
                me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                me->SetReactState(REACT_PASSIVE);
                me->GetMotionMaster()->Clear(false);
                me->GetMotionMaster()->MoveIdle();
                me->SetStandState(UNIT_STAND_STATE_STAND);
                _step = 0;
                return;
            default:
                break;
        }

        ++_step;
    }
};

struct npc_liam_dying : public ScriptedAI
{
    npc_liam_dying(Creature* creature) : ScriptedAI(creature) { }

    bool _started = false;
    uint8 _step = 0;
    uint32 _timer = 0;

    void Reset() override
    {
        if (!me->ToTempSummon())
        {
            me->DespawnOrUnsummon(0, Seconds(3600));
            return;
        }

        if (_started)
            return;

        _started = true;
        _step = 0;
        _timer = 0;
        me->SetWalk(false);
        Talk(0);

        Movement::MoveSplineInit init(me);
        Movement::PointsArray dash;
        dash.push_back(G3D::Vector3(-1679.42f, 1620.52f, 20.61f));
        dash.push_back(G3D::Vector3(-1678.52f, 1614.78f, 20.61f));
        init.MovebyPath(dash);
        init.SetWalk(false);
        me->GetMotionMaster()->LaunchMoveSpline(std::move(init), 1, MOTION_SLOT_ACTIVE, POINT_MOTION_TYPE);
    }

    void AttackStart(Unit* /*who*/) override { }
    void MoveInLineOfSight(Unit* /*who*/) override { }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == 1)
        {
            me->SetStandState(UNIT_STAND_STATE_DEAD);
            _step = 1;
            _timer = 1700;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_timer)
            return;

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        switch (_step)
        {
            case 1:
                if (Creature* genn = GetClosestCreatureWithEntry(me, NPC_GENN_BATTLE, 60.0f))
                {
                    genn->SetWalk(true);
                    genn->GetMotionMaster()->MovePoint(2, -1678.83f, 1615.73f, 20.61f);
                }
                _timer = 2100;
                break;
            case 2:
                Talk(1);
                _timer = 700;
                break;
            case 3:
                if (Creature* genn = GetClosestCreatureWithEntry(me, NPC_GENN_BATTLE, 60.0f))
                {
                    genn->GetMotionMaster()->Clear(false);
                    genn->GetMotionMaster()->MoveIdle();
                    genn->SetFacingToObject(me);
                    genn->SetStandState(UNIT_STAND_STATE_KNEEL);
                }
                _timer = 2900;
                break;
            case 4:
                Talk(2);
                {
                    Map::PlayerList const& players = me->GetMap()->GetPlayers();
                    for (MapReference const& ref : players)
                    {
                        Player* player = ref.GetSource();
                        if (player && player->IsAlive() && player->IsWithinDistInMap(me, 300.0f) &&
                            player->GetQuestStatus(QUEST_BATTLE_FOR_GILNEAS) == QUEST_STATUS_INCOMPLETE)
                            player->KilledMonsterCredit(NPC_BATTLE_CITY_CREDIT);
                    }
                }
                _timer = 13000;
                break;
            case 5:
                {
                    uint32 const witnesses[] = { NPC_LORNA_BATTLE, NPC_DARIUS_BATTLE };
                    for (uint32 entry : witnesses)
                    {
                        std::list<Creature*> list;
                        GetCreatureListWithEntryInGrid(list, me, entry, 250.0f);
                        for (Creature* creature : list)
                            creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED);
                    }

                    std::list<Creature*> militia;
                    GetCreatureListWithEntryInGrid(militia, me, NPC_GILNEAN_MILITIA, 250.0f);
                    for (Creature* soldier : militia)
                    {
                        soldier->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED);
                        soldier->DespawnOrUnsummon(0, Seconds(15));
                    }
                    _timer = 0;
                    return;
                }
            default:
                break;
        }

        ++_step;
    }
};

struct npc_damaged_catapult : public ScriptedAI
{
    npc_damaged_catapult(Creature* creature) : ScriptedAI(creature) { }

    uint32 _breakTimer = 0;

    void Reset() override
    {
        _breakTimer = 0;
    }

    void SpellHitTarget(WorldObject* /*target*/, SpellInfo const* spell) override
    {
        if ((spell->Id == SPELL_CATAPULT_FIRE || spell->Id == SPELL_CATAPULT_IMPACT) && !_breakTimer)
            _breakTimer = 14000;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_breakTimer)
            return;

        if (_breakTimer > diff)
        {
            _breakTimer -= diff;
            return;
        }

        _breakTimer = 0;
        me->KillSelf();
    }
};

struct npc_prince_liam_battle : public ScriptedAI
{
    npc_prince_liam_battle(Creature* creature) : ScriptedAI(creature) { }

    bool _running = false;
    uint8 _step = 0;
    uint32 _timer = 0;
    uint32 _gorerotWait = 0;
    uint32 _regroupWait = 0;
    uint32 _abandonWait = 0;

    void Reset() override
    {
        _running = false;
        _step = 0;
        _timer = 0;
        _gorerotWait = 0;
        _regroupWait = 0;
        _abandonWait = 0;
        if (s_BattleRunning)
            s_BattleRunning = false;
    }

    void MoveInLineOfSight(Unit* /*who*/) override { }

    void AttackStart(Unit* who) override
    {
        if (who && me->Attack(who, true))
            DoStartNoMovement(who);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        DropCombat(me);
    }

    void DamageTaken(Unit* attacker, uint32& damage) override
    {
        uint32 floor = me->GetMaxHealth() * 15 / 100;
        if (me->GetHealth() <= floor)
            damage = 0;
        else if (me->GetHealth() - damage < floor)
            damage = me->GetHealth() - floor;

        if (!me->GetVictim() && attacker)
            AttackStart(attacker);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_START_BATTLE || _running)
            return;

        StartBattle();
    }

    bool HasQuestPlayerNear(float range) const
    {
        Map::PlayerList const& players = me->GetMap()->GetPlayers();
        for (MapReference const& ref : players)
        {
            Player* player = ref.GetSource();
            if (!player || !player->IsAlive() || !player->IsWithinDistInMap(me, range))
                continue;

            QuestStatus status = player->GetQuestStatus(QUEST_BATTLE_FOR_GILNEAS);
            if (status == QUEST_STATUS_INCOMPLETE ||
                (status == QUEST_STATUS_COMPLETE && !player->GetQuestRewardStatus(QUEST_BATTLE_FOR_GILNEAS)))
                return true;
        }
        return false;
    }

    void PrepareBattlefield()
    {
        static uint32 const resetEntries[] =
        {
            NPC_GILNEAN_MILITIA, NPC_FORSAKEN_INFANTRY, NPC_FORSAKEN_CROSSBOWMAN,
            NPC_VILE_ABOMINATION, NPC_DARK_RANGER_ELITE, NPC_LORNA_BATTLE,
            NPC_EMBERSTONE_CANNON, NPC_DARIUS_BATTLE, NPC_GOREROT,
            NPC_DAMAGED_CATAPULT, NPC_SYLVANAS_BATTLE, NPC_GENN_BATTLE,
            NPC_BANSHEE_BATTLE, NPC_GILNEAN_MASTIFF, NPC_WORGEN_WARRIOR_BATTLE
        };

        for (uint32 entry : resetEntries)
        {
            std::list<Creature*> list;
            GetCreatureListWithEntryInGrid(list, me, entry, 500.0f);
            for (Creature* creature : list)
            {
                if (entry == NPC_GILNEAN_MILITIA && creature->AI())
                    creature->AI()->DoAction(ACTION_RESET);
                else if (entry == NPC_LORNA_BATTLE && creature->AI())
                    creature->AI()->DoAction(ACTION_RESET);

                ReviveOrReset(creature);

                if (entry == NPC_SYLVANAS_BATTLE)
                {
                    if (creature->AI())
                        creature->AI()->DoAction(ACTION_RESET);
                    creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    creature->SetReactState(REACT_PASSIVE);
                }
                else if (entry == NPC_BANSHEE_BATTLE)
                {
                    if (creature->AI())
                        creature->AI()->DoAction(ACTION_RESET);
                    creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    creature->SetReactState(REACT_PASSIVE);
                }
                else if (entry == NPC_EMBERSTONE_CANNON)
                    creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
                else if (entry == NPC_GENN_BATTLE || entry == NPC_DARIUS_BATTLE)
                {
                    creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                    creature->SetReactState(REACT_AGGRESSIVE);
                }
            }
        }

        {
            std::list<Creature*> dyingList;
            GetCreatureListWithEntryInGrid(dyingList, me, NPC_LIAM_DYING, 500.0f);
            for (Creature* dying : dyingList)
                if (dying->ToTempSummon())
                    dying->DespawnOrUnsummon();
        }

        if (CreatureData const* data = me->GetCreatureData())
        {
            me->SetHomePosition(data->spawnPoint);
            me->NearTeleportTo(data->spawnPoint);
        }
        me->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_STUNNED | UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        me->SetHealth(me->GetMaxHealth());
        DropCombat(me);
        me->GetMotionMaster()->Clear(false);
        me->GetMotionMaster()->MoveIdle();
    }

    void StartBattle()
    {
        _running = true;
        s_BattleRunning = true;
        _step = 1;
        _timer = 1000;
        _gorerotWait = 0;
        _regroupWait = 0;
        _abandonWait = 0;

        PrepareBattlefield();
    }

    void MoveLiam(uint32 pointId, float x, float y, float z)
    {
        DropCombat(me);
        me->GetMotionMaster()->Clear(false);
        me->SetWalk(false);
        me->GetMotionMaster()->MovePoint(pointId, x, y, z);
    }

    void OrderMilitia(int32 action)
    {
        std::list<Creature*> militia;
        GetCreatureListWithEntryInGrid(militia, me, NPC_GILNEAN_MILITIA, 120.0f);
        for (Creature* soldier : militia)
            if (soldier->IsAlive() && soldier->AI())
                soldier->AI()->DoAction(action);
    }

    void CheerMilitia()
    {
        std::list<Creature*> militia;
        GetCreatureListWithEntryInGrid(militia, me, NPC_GILNEAN_MILITIA, 90.0f);
        for (Creature* soldier : militia)
            if (soldier->IsAlive())
                soldier->HandleEmoteCommand(EMOTE_ONESHOT_CHEER);
    }

    void BringCannons()
    {
        std::vector<Creature*> cannons;
        std::list<Creature*> list;
        GetCreatureListWithEntryInGrid(list, me, NPC_EMBERSTONE_CANNON, 120.0f);
        for (Creature* cannon : list)
            cannons.push_back(cannon);

        std::sort(cannons.begin(), cannons.end(), [](Creature* a, Creature* b)
        {
            return a->GetPositionY() < b->GetPositionY();
        });

        if (cannons.size() >= 3)
        {
            MoveCannonPath(cannons[0], 1); // north gun
            MoveCannonPath(cannons[1], 0); // lower street gun
            MoveCannonPath(cannons[2], 2); // south gun
        }
        else
            for (Creature* cannon : cannons)
                MoveCannonPath(cannon, 0);

        for (Creature* cannon : cannons)
            cannon->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);

        if (Creature* lorna = GetClosestCreatureWithEntry(me, NPC_LORNA_BATTLE, 120.0f))
            if (lorna->AI())
                lorna->AI()->DoAction(ACTION_LORNA_UP);
    }

    void ResetBattleAborted()
    {
        _running = false;
        s_BattleRunning = false;
        _step = 0;
        _timer = 0;

        PrepareBattlefield();

        // Put the prince back at the bridge after a short respawn.
        me->DespawnOrUnsummon(0, Seconds(15));
    }

    void FinishBattle()
    {
        _running = false;
        s_BattleRunning = false;
        _step = 0;
        _timer = 0;

        // Clear the square's remaining Forsaken for the finale.
        uint32 const fadeEntries[] = { NPC_FORSAKEN_INFANTRY, NPC_FORSAKEN_CROSSBOWMAN, NPC_VILE_ABOMINATION, NPC_DARK_RANGER_ELITE };
        for (uint32 entry : fadeEntries)
        {
            std::list<Creature*> list;
            GetCreatureListWithEntryInGrid(list, me, entry, 300.0f);
            for (Creature* creature : list)
            {
                if (creature->IsAlive())
                    creature->DespawnOrUnsummon(0, Seconds(7200));
            }
        }

        std::list<Creature*> militia;
        GetCreatureListWithEntryInGrid(militia, me, NPC_GILNEAN_MILITIA, 300.0f);
        for (Creature* soldier : militia)
            if (soldier->IsAlive() && soldier->AI())
                soldier->AI()->DoAction(ACTION_JOIN_FIRING_LINE);

        me->DespawnOrUnsummon(0, Seconds(15));
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_running)
            return;

        if (me->GetVictim())
            DoMeleeAttackIfReady();

        if (_step >= 8 && _step <= 27 && _timer)
        {
            if (!HasQuestPlayerNear(150.0f))
            {
                _abandonWait += diff;
                if (_abandonWait >= 120000)
                {
                    ResetBattleAborted();
                    return;
                }
                return;
            }
            _abandonWait = 0;
        }

        if (!_timer)
            return;

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        _timer = 0;

        switch (_step)
        {
            case 1:
                Talk(0);
                _timer = 8400;
                break;
            case 2:
                Talk(1);
                _timer = 10900;
                break;
            case 3:
                Talk(2);
                _timer = 10900;
                break;
            case 4:
                Talk(3);
                _timer = 10800;
                break;
            case 5:
                Talk(4);
                _timer = 10900;
                break;
            case 6:
                Talk(5);
                CheerMilitia();
                _timer = 3600;
                break;
            case 7:
                Talk(6);
                me->PlayDirectSound(SOUND_CROWD_ROAR);
                CheerMilitia();
                OrderMilitia(ACTION_JOIN_FOLLOW);
                MoveLiam(1, BATTLE_MARCH[0][0], BATTLE_MARCH[0][1], BATTLE_MARCH[0][2]);
                _timer = 29000;
                break;
            case 8:
                Talk(7);
                MoveLiam(2, BATTLE_MARCH[1][0], BATTLE_MARCH[1][1], BATTLE_MARCH[1][2]);
                _timer = 20000;
                break;
            case 9:
                MoveLiam(3, BATTLE_MARCH[2][0], BATTLE_MARCH[2][1], BATTLE_MARCH[2][2]);
                _timer = 25000;
                break;
            case 10:
                Talk(8);
                OrderMilitia(ACTION_JOIN_ENGAGE);
                _timer = 20000;
                break;
            case 11:
                OrderMilitia(ACTION_JOIN_FOLLOW);
                MoveLiam(4, BATTLE_MARCH[3][0], BATTLE_MARCH[3][1], BATTLE_MARCH[3][2]);
                _timer = 14000;
                break;
            case 12:
                MoveLiam(5, BATTLE_MARCH[4][0], BATTLE_MARCH[4][1], BATTLE_MARCH[4][2]);
                _timer = 12000;
                break;
            case 13:
                MoveLiam(6, BATTLE_MARCH[5][0], BATTLE_MARCH[5][1], BATTLE_MARCH[5][2]);
                _timer = 12000;
                break;
            case 14:
                MoveLiam(7, BATTLE_MARCH[6][0], BATTLE_MARCH[6][1], BATTLE_MARCH[6][2]);
                _timer = 11000;
                break;
            case 15:
                OrderMilitia(ACTION_JOIN_ENGAGE);
                _timer = 15000;
                break;
            case 16:
                Talk(9);
                OrderMilitia(ACTION_JOIN_FOLLOW);
                MoveLiam(8, BATTLE_MARCH[7][0], BATTLE_MARCH[7][1], BATTLE_MARCH[7][2]);
                _timer = 9000;
                break;
            case 17:
                BringCannons();
                _timer = 18700;
                break;
            case 18:
                Talk(10);
                OrderMilitia(ACTION_JOIN_FOLLOW);
                MoveLiam(9, -1637.70f, 1307.60f, 19.80f);
                _timer = 12000;
                break;
            case 19:
                OrderMilitia(ACTION_JOIN_ENGAGE);
                if (Creature* lorna = GetClosestCreatureWithEntry(me, NPC_LORNA_BATTLE, 150.0f))
                    if (lorna->AI())
                        lorna->AI()->DoAction(ACTION_LORNA_DOWN);
                _timer = 30000;
                break;
            case 20:
                Talk(8);
                OrderMilitia(ACTION_JOIN_FOLLOW);
                MoveLiam(10, -1760.10f, 1341.80f, 20.00f);
                _timer = 14000;
                break;
            case 21:
                OrderMilitia(ACTION_JOIN_ENGAGE);
                if (Creature* gorerot = GetClosestCreatureWithEntry(me, NPC_GOREROT, 150.0f))
                    if (gorerot->AI())
                        gorerot->AI()->Talk(0);
                _timer = 11000;
                break;
            case 22:
                if (Creature* darius = GetClosestCreatureWithEntry(me, NPC_DARIUS_BATTLE, 150.0f))
                    if (darius->AI())
                        darius->AI()->Talk(0);
                _timer = 2000;
                break;
            case 23:
                {
                    Creature* gorerot = GetClosestCreatureWithEntry(me, NPC_GOREROT, 150.0f);
                    if (gorerot && gorerot->IsAlive() && _gorerotWait < 15000)
                    {
                        _gorerotWait += 2000;
                        _timer = 2000;
                        return;
                    }

                    if (_regroupWait < 3000)
                    {
                        _regroupWait += 1000;
                        _timer = 1000;
                        return;
                    }
                    _regroupWait = 0;

                    if (Creature* darius = GetClosestCreatureWithEntry(me, NPC_DARIUS_BATTLE, 150.0f))
                    {
                        if (darius->AI())
                            darius->AI()->Talk(1);
                        darius->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED);
                        darius->SetWalk(false);
                        darius->GetMotionMaster()->MoveFollow(me, 4.5f, M_PI * 0.85f);
                    }

                    OrderMilitia(ACTION_JOIN_FOLLOW);
                    MoveLiam(11, -1777.00f, 1422.00f, 20.30f);
                    _timer = 12000;
                    break;
                }
            case 24:
                {
                    DropCombat(me);
                    me->GetMotionMaster()->Clear(false);
                    Movement::MoveSplineInit init(me);
                    Movement::PointsArray spine;
                    for (uint8 i = 0; i < 9; ++i)
                        spine.push_back(G3D::Vector3(WEST_SPINE[i][0], WEST_SPINE[i][1], WEST_SPINE[i][2]));
                    init.MovebyPath(spine);
                    init.SetWalk(false);
                    me->GetMotionMaster()->LaunchMoveSpline(std::move(init), 24, MOTION_SLOT_ACTIVE, POINT_MOTION_TYPE);
                    _timer = 52000;
                    break;
                }
            case 25:
                _timer = 3000;
                break;
            case 26:
                OrderMilitia(ACTION_JOIN_ENGAGE);
                _timer = 8000;
                break;
            case 27:
                {
                    if (Creature* genn = GetClosestCreatureWithEntry(me, NPC_GENN_BATTLE, 250.0f))
                    {
                        genn->NearTeleportTo(-1739.14f, 1661.59f, 20.59f, 5.62f);
                        genn->SetHomePosition(-1739.14f, 1661.59f, 20.59f, 5.62f);
                        genn->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
                        genn->SetReactState(REACT_AGGRESSIVE);
                        genn->SetWalk(false);
                        genn->GetMotionMaster()->MovePoint(1, -1699.16f, 1630.61f, 20.61f);
                        if (genn->AI())
                            genn->AI()->Talk(0);
                    }

                    DropCombat(me);
                    me->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    MoveLiam(14, -1757.84f, 1676.58f, 22.16f);

                    if (Creature* darius = GetClosestCreatureWithEntry(me, NPC_DARIUS_BATTLE, 150.0f))
                    {
                        DropCombat(darius);
                        darius->GetMotionMaster()->Clear(false);
                        darius->GetMotionMaster()->MoveIdle();
                    }

                    _timer = 6800;
                    break;
                }
            case 28:
                if (Creature* genn = GetClosestCreatureWithEntry(me, NPC_GENN_BATTLE, 250.0f))
                    if (genn->AI())
                        genn->AI()->Talk(1);

                if (Creature* sylvanas = GetClosestCreatureWithEntry(me, NPC_SYLVANAS_BATTLE, 250.0f))
                    if (sylvanas->AI())
                        sylvanas->AI()->DoAction(ACTION_ACTIVATE_FINALE);

                _timer = 3200;
                break;
            case 29:
                FinishBattle();
                return;
            default:
                break;
        }

        ++_step;
    }
};


struct npc_lorna_hunt : public ScriptedAI
{
    npc_lorna_hunt(Creature* creature) : ScriptedAI(creature) { }

    void StartHunt(Player* player)
    {
        if (s_TobiasGuid)
            if (Creature* old = me->GetMap()->GetCreature(s_TobiasGuid))
                if (old->IsAlive() && old->IsInWorld())
                    return;

        if (Creature* tobias = me->SummonCreature(NPC_TOBIAS_HUNT, Position(-1661.0f, 1588.5f, 22.9f, 3.2f),
                TEMPSUMMON_MANUAL_DESPAWN))
        {
            s_TobiasGuid = tobias->GetGUID();
            tobias->SetWalk(false);
            if (tobias->AI())
                tobias->AI()->DoAction(1);
        }

        if (player && !player->HasAura(69485))
            player->CastSpell(player, 69485, true);
    }

    bool GossipHello(Player* player) override
    {
        if (player && player->GetQuestStatus(QUEST_HUNT_FOR_SYLVANAS) == QUEST_STATUS_INCOMPLETE)
            StartHunt(player);

        return false;
    }

    void QuestAccept(Player* player, Quest const* quest) override
    {
        if (quest->GetQuestId() == QUEST_HUNT_FOR_SYLVANAS)
            StartHunt(player);
    }
};

struct npc_tobias_hunt : public ScriptedAI
{
    npc_tobias_hunt(Creature* creature) : ScriptedAI(creature) { }

    uint8 _step = 0;
    uint32 _timer = 0;

    void Reset() override
    {
        _step = 0;
        _timer = 0;
        me->SetWalk(false);
    }

    void DoAction(int32 action) override
    {
        if (action == 1 && !_step)
        {
            _step = 1;
            _timer = 500;
        }
    }

    void PrepareActor(Creature* actor)
    {
        if (!actor)
            return;

        actor->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_IMMUNE_TO_NPC);
        actor->SetReactState(REACT_PASSIVE);
        actor->SetWalk(true);
        actor->GetMotionMaster()->Clear(false);
        actor->GetMotionMaster()->MoveIdle();
    }

    Creature* SummonActor(uint32 entry, float x, float y, float z, float o)
    {
        Creature* actor = me->SummonCreature(entry, Position(x, y, z, o), TEMPSUMMON_MANUAL_DESPAWN);
        PrepareActor(actor);
        return actor;
    }

    void FinishHunt()
    {
        Map::PlayerList const& players = me->GetMap()->GetPlayers();
        for (MapReference const& ref : players)
        {
            Player* player = ref.GetSource();
            if (player && player->IsAlive() &&
                player->GetQuestStatus(QUEST_HUNT_FOR_SYLVANAS) == QUEST_STATUS_INCOMPLETE &&
                me->IsWithinDistInMap(player, 300.0f))
                player->AreaExploredOrEventHappens(QUEST_HUNT_FOR_SYLVANAS);
        }

        uint32 const actors[] = { NPC_FORSAKEN_GENERAL_HUNT, NPC_SYLVANAS_HUNT, NPC_WARHOWL_HUNT, NPC_CRENSHAW_HUNT };
        for (uint32 entry : actors)
            if (Creature* actor = GetClosestCreatureWithEntry(me, entry, 100.0f))
                actor->DespawnOrUnsummon(Seconds(1));

        if (s_TobiasGuid == me->GetGUID())
            s_TobiasGuid = ObjectGuid::Empty;
        me->DespawnOrUnsummon(Seconds(2));
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_timer)
            return;

        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }

        switch (_step)
        {
            case 1:
                Talk(0);
                me->GetMotionMaster()->MovePoint(10, -1653.0f, 1600.0f, 21.0f);
                _timer = 4000;
                break;
            case 2:
                Talk(2);
                me->GetMotionMaster()->MovePoint(20, -1627.0f, 1609.0f, 20.5f);
                _timer = 4000;
                break;
            case 3:
                me->GetMotionMaster()->MovePoint(30, -1490.0f, 1578.0f, 20.6f);
                _timer = 9000;
                break;
            case 4:
                if (Creature* general = SummonActor(NPC_FORSAKEN_GENERAL_HUNT, -1478.0f, 1575.0f, 20.6f, 5.3f))
                    if (general->AI())
                        general->AI()->Talk(0);
                _timer = 4000;
                break;
            case 5:
                Talk(3);
                _timer = 3000;
                break;
            case 6:
                me->GetMotionMaster()->MovePoint(40, -1613.0f, 1537.0f, 20.6f);
                _timer = 8000;
                break;
            case 7:
                Talk(4);
                SummonActor(NPC_SYLVANAS_HUNT, -1600.0f, 1600.0f, 20.6f, 3.1f);
                if (Creature* warhowl = SummonActor(NPC_WARHOWL_HUNT, -1593.0f, 1602.0f, 20.6f, 3.1f))
                    warhowl->GetMotionMaster()->MovePoint(1, -1593.0f, 1576.0f, 20.6f);
                if (Creature* crenshaw = SummonActor(NPC_CRENSHAW_HUNT, -1607.0f, 1602.0f, 20.6f, 3.1f))
                    crenshaw->GetMotionMaster()->MovePoint(1, -1607.0f, 1576.0f, 20.6f);
                if (Creature* sylvanas = GetClosestCreatureWithEntry(me, NPC_SYLVANAS_HUNT, 60.0f))
                    sylvanas->GetMotionMaster()->MovePoint(1, -1600.0f, 1574.0f, 20.6f);
                _timer = 6000;
                break;
            case 8:
                if (Creature* warhowl = GetClosestCreatureWithEntry(me, NPC_WARHOWL_HUNT, 60.0f))
                    warhowl->AI()->Talk(0);
                _timer = 5000;
                break;
            case 9:
                if (Creature* sylvanas = GetClosestCreatureWithEntry(me, NPC_SYLVANAS_HUNT, 60.0f))
                    sylvanas->AI()->Talk(0);
                _timer = 5000;
                break;
            case 10:
                if (Creature* warhowl = GetClosestCreatureWithEntry(me, NPC_WARHOWL_HUNT, 60.0f))
                    warhowl->AI()->Talk(1);
                _timer = 6000;
                break;
            case 11:
                if (Creature* sylvanas = GetClosestCreatureWithEntry(me, NPC_SYLVANAS_HUNT, 60.0f))
                    sylvanas->AI()->Talk(1);
                _timer = 8000;
                break;
            case 12:
                if (Creature* warhowl = GetClosestCreatureWithEntry(me, NPC_WARHOWL_HUNT, 60.0f))
                    warhowl->AI()->Talk(2);
                _timer = 4000;
                break;
            case 13:
                if (Creature* sylvanas = GetClosestCreatureWithEntry(me, NPC_SYLVANAS_HUNT, 60.0f))
                    sylvanas->AI()->Talk(2);
                _timer = 4000;
                break;
            case 14:
                if (Creature* warhowl = GetClosestCreatureWithEntry(me, NPC_WARHOWL_HUNT, 60.0f))
                {
                    warhowl->GetMotionMaster()->MovePoint(2, -1593.0f, 1610.0f, 20.6f);
                    warhowl->DespawnOrUnsummon(Seconds(3));
                }
                if (Creature* crenshaw = GetClosestCreatureWithEntry(me, NPC_CRENSHAW_HUNT, 60.0f))
                    crenshaw->AI()->Talk(0);
                _timer = 6000;
                break;
            case 15:
                if (Creature* sylvanas = GetClosestCreatureWithEntry(me, NPC_SYLVANAS_HUNT, 60.0f))
                    sylvanas->AI()->Talk(3);
                _timer = 7000;
                break;
            case 16:
                if (Creature* crenshaw = GetClosestCreatureWithEntry(me, NPC_CRENSHAW_HUNT, 60.0f))
                    crenshaw->AI()->Talk(1);
                _timer = 3000;
                break;
            case 17:
                if (Creature* sylvanas = GetClosestCreatureWithEntry(me, NPC_SYLVANAS_HUNT, 60.0f))
                {
                    sylvanas->GetMotionMaster()->MovePoint(2, -1600.0f, 1620.0f, 20.6f);
                    sylvanas->DespawnOrUnsummon(Seconds(3));
                }
                if (Creature* crenshaw = GetClosestCreatureWithEntry(me, NPC_CRENSHAW_HUNT, 60.0f))
                {
                    crenshaw->GetMotionMaster()->MovePoint(2, -1607.0f, 1610.0f, 20.6f);
                    crenshaw->DespawnOrUnsummon(Seconds(3));
                }
                FinishHunt();
                _step = 0;
                _timer = 0;
                return;
            default:
                break;
        }

        ++_step;
    }
};


struct npc_captured_bat : public ScriptedAI
{
    npc_captured_bat(Creature* creature) : ScriptedAI(creature) { }

    bool _flying = false;

    void Reset() override
    {
        _flying = false;
        me->SetWalk(false);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!passenger || passenger->GetTypeId() != TYPEID_PLAYER)
            return;

        if (apply)
        {
            _flying = true;
            me->GetMotionMaster()->Clear(false);
            me->GetMotionMaster()->MoveCyclicPath(BAT_FLIGHT_PATH, sizeof(BAT_FLIGHT_PATH) / sizeof(Position), false, true, 16.0f);
        }
        else if (_flying)
        {
            _flying = false;
            me->GetMotionMaster()->Clear(false);
            me->GetMotionMaster()->MoveIdle();
            Position home = me->GetHomePosition();
            me->NearTeleportTo(home);
        }
    }
};

class spell_gilneas_iron_bomb : public SpellScript
{
    void HandleCast()
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Player* rider = caster->ToPlayer();
        Creature* bat = caster->ToCreature();
        if (bat && bat->GetVehicleKit())
            if (Unit* passenger = bat->GetVehicleKit()->GetPassenger(0))
                rider = passenger->ToPlayer();
        else if (rider && rider->GetVehicleBase())
            bat = rider->GetVehicleBase()->ToCreature();

        if (!rider)
        {
            Map::PlayerList const& players = caster->GetMap()->GetPlayers();
            for (MapReference const& ref : players)
            {
                Player* player = ref.GetSource();
                if (!player || !player->IsAlive() ||
                    player->GetQuestStatus(24920) != QUEST_STATUS_INCOMPLETE)
                    continue;

                if (player->GetVehicleBase() == caster || caster->IsWithinDistInMap(player, 80.0f))
                {
                    rider = player;
                    break;
                }
            }
        }

        if (!rider)
            return;

        static uint32 const foeEntries[] = { NPC_FORSAKEN_CATAPULT_24920, NPC_FORSAKEN_INVADER_24920, NPC_FORSAKEN_PLAGUESMITH_24920 };
        for (uint32 entry : foeEntries)
        {
            std::list<Creature*> foes;
            caster->GetCreatureListWithEntryInGrid(foes, entry, 90.0f);
            for (Creature* foe : foes)
            {
                if (!foe->IsAlive())
                    continue;

                Map::PlayerList const& players = caster->GetMap()->GetPlayers();
                for (MapReference const& ref : players)
                {
                    Player* player = ref.GetSource();
                    if (player && player->IsAlive() &&
                        player->GetQuestStatus(24920) == QUEST_STATUS_INCOMPLETE &&
                        player->IsWithinDistInMap(foe, 120.0f))
                        player->KilledMonsterCredit(entry);
                }

                foe->KillSelf();
            }
        }
    }

    void Register() override
    {
        OnCast.Register(&spell_gilneas_iron_bomb::HandleCast);
    }
};

class spell_gilneas_bat_fly_back : public SpellScript
{
    void HandleCast()
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        Player* player = caster->ToPlayer();
        Creature* bat = caster->ToCreature();
        if (bat && bat->GetVehicleKit())
            if (Unit* passenger = bat->GetVehicleKit()->GetPassenger(0))
                player = passenger->ToPlayer();
        else if (player && player->GetVehicleBase())
            bat = player->GetVehicleBase()->ToCreature();

        if (!player)
            return;

        if (bat)
        {
            player->ExitVehicle();
            bat->GetMotionMaster()->Clear(false);
            bat->GetMotionMaster()->MoveIdle();
            Position home = bat->GetHomePosition();
            bat->NearTeleportTo(home);
        }

        player->TeleportTo(player->GetMapId(), -1652.0f, 1654.0f, 21.5f, 5.6f);
    }

    void Register() override
    {
        OnCast.Register(&spell_gilneas_bat_fly_back::HandleCast);
    }
};

}

void AddSC_gilneas_battle()
{
    using namespace Gilneas::Battle;
    RegisterCreatureAI(npc_lorna_questgiver);
    RegisterCreatureAI(npc_krennan_battle);
    RegisterCreatureAI(npc_admiral_nightwind);
    RegisterCreatureAI(npc_vesprystus);
    RegisterCreatureAI(npc_gilneas_vermin);
    RegisterCreatureAI(npc_gilneas_glaive_launcher);
    RegisterCreatureAI(npc_gilneas_glaive_vehicle);
    RegisterCreatureAI(npc_gilneas_hippogryph_endgame);
    RegisterCreatureAI(npc_gilneas_hippogryph_flight);
    RegisterCreatureAI(npc_gilnean_militia);
    RegisterCreatureAI(npc_soultethered_banshee);
    RegisterCreatureAI(npc_lorna_battle);
    RegisterCreatureAI(npc_sylvanas_battle);
    RegisterCreatureAI(npc_liam_dying);
    RegisterCreatureAI(npc_damaged_catapult);
    RegisterCreatureAI(npc_prince_liam_battle);
    RegisterCreatureAI(npc_lorna_hunt);
    RegisterCreatureAI(npc_tobias_hunt);
    RegisterCreatureAI(npc_captured_bat);
    RegisterSpellScript(spell_gilneas_iron_bomb);
    RegisterSpellScript(spell_gilneas_bat_fly_back);
}
