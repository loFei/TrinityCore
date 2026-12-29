/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 */

#include "Creature.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"

#include <list>

namespace Darkshore
{
enum DarkshoreQuests
{
    QUEST_LAST_WAVE_OF_SURVIVORS     = 13518,
    QUEST_A_LOVE_ETERNAL             = 13563,
    QUEST_A_LOST_COMPANION           = 13564,
    QUEST_COAXING_THE_SPIRITS        = 13547,
    QUEST_LEAVE_NO_TRACKS            = 13892,
    QUEST_STEPPING_UP_SURVEILLANCE   = 13948,

    NPC_FOREMAN_BALSOTH              = 34406,
    NPC_DOOMSPEAKER_TREVELLION       = 34326,
    NPC_SURVEILLANCE_CREDIT_1        = 34410,
    NPC_SURVEILLANCE_CREDIT_2        = 34411,

    SPELL_ON_THE_PROWL               = 65426,
};

// 13518 - The Last Wave of Survivors: rescue the four survivors on the coast.
struct npc_darkshore_survivor : public ScriptedAI
{
    explicit npc_darkshore_survivor(Creature* creature) : ScriptedAI(creature) { }

    bool GossipHello(Player* player) override
    {
        if (!player || player->GetQuestStatus(QUEST_LAST_WAVE_OF_SURVIVORS) != QUEST_STATUS_INCOMPLETE)
            return false;

        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "救起幸存者。", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        SendGossipMenuFor(player, player->GetGossipTextId(me), me->GetGUID());
        return true;
    }

    bool GossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        if (!player || player->PlayerTalkClass->GetGossipOptionAction(gossipListId) != GOSSIP_ACTION_INFO_DEF + 1)
            return false;

        player->KilledMonsterCredit(me->GetEntry());
        CloseGossipMenuFor(player);
        return true;
    }
};

// 13564 - A Lost Companion: finding Grimclaw completes the search.
struct npc_darkshore_grimclaw : public ScriptedAI
{
    explicit npc_darkshore_grimclaw(Creature* creature) : ScriptedAI(creature) { }

    bool GossipHello(Player* player) override
    {
        if (!player || player->GetQuestStatus(QUEST_A_LOST_COMPANION) != QUEST_STATUS_INCOMPLETE)
            return false;

        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "找到你了，利爪。", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        SendGossipMenuFor(player, player->GetGossipTextId(me), me->GetGUID());
        return true;
    }

    bool GossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        if (!player || player->PlayerTalkClass->GetGossipOptionAction(gossipListId) != GOSSIP_ACTION_INFO_DEF + 1)
            return false;

        CloseGossipMenuFor(player);
        player->CompleteQuest(QUEST_A_LOST_COMPANION);
        return true;
    }
};

// 13547 - Coaxing the Spirits: wake the four spirits resting in Darkshore.
struct npc_darkshore_spirit_corpse : public ScriptedAI
{
    explicit npc_darkshore_spirit_corpse(Creature* creature) : ScriptedAI(creature) { }

    bool GossipHello(Player* player) override
    {
        if (!player || player->GetQuestStatus(QUEST_COAXING_THE_SPIRITS) != QUEST_STATUS_INCOMPLETE)
            return false;

        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "唤醒灵魂。", GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        SendGossipMenuFor(player, player->GetGossipTextId(me), me->GetGUID());
        return true;
    }

    bool GossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
    {
        if (!player || player->PlayerTalkClass->GetGossipOptionAction(gossipListId) != GOSSIP_ACTION_INFO_DEF + 1)
            return false;

        player->KilledMonsterCredit(me->GetEntry());
        CloseGossipMenuFor(player);
        return true;
    }
};

// 13892 / 13948 - spy on the Twilight's Hammer while disguised as a panther.
struct npc_darkshore_surveillance : public ScriptedAI
{
    explicit npc_darkshore_surveillance(Creature* creature) : ScriptedAI(creature), _checkTimer(1000) { }

    void UpdateAI(uint32 diff) override
    {
        if (_checkTimer <= diff)
        {
            _checkTimer = 1000;

            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 15.0f);
            for (Player* player : players)
            {
                if (!player->HasAura(SPELL_ON_THE_PROWL))
                    continue;

                if (me->GetEntry() == NPC_FOREMAN_BALSOTH && player->GetQuestStatus(QUEST_LEAVE_NO_TRACKS) == QUEST_STATUS_INCOMPLETE)
                    player->KilledMonsterCredit(NPC_SURVEILLANCE_CREDIT_1);
                else if (me->GetEntry() == NPC_DOOMSPEAKER_TREVELLION && player->GetQuestStatus(QUEST_STEPPING_UP_SURVEILLANCE) == QUEST_STATUS_INCOMPLETE)
                    player->KilledMonsterCredit(NPC_SURVEILLANCE_CREDIT_2);
            }
        }
        else
            _checkTimer -= diff;

        if (UpdateVictim())
            DoMeleeAttackIfReady();
    }

private:
    uint32 _checkTimer;
};
}

void AddSC_darkshore()
{
    using namespace Darkshore;
    RegisterCreatureAI(npc_darkshore_survivor);
    RegisterCreatureAI(npc_darkshore_grimclaw);
    RegisterCreatureAI(npc_darkshore_spirit_corpse);
    RegisterCreatureAI(npc_darkshore_surveillance);
}
