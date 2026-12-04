//===========================================================================
// nh_main.cpp
//
// Night Hunters level/game level hooks: precaching, item setup,
// light styles, the per-frame predator check and the player-count
// based map lists.
//
// Ported from g_nh.c, q_devels.c, g_main.c, g_spawn.c and p_hud.c.
//
// Copyright (c), 1999 The BatCave. All Rights Reserved.
//===========================================================================

#include "../g_local.h"

edict_t *CreateTargetChangeLevel(const char *map);

// toggles between the two intermission beat sounds
bool nh_last_beat;

// General random function: returns an integer in [low, high].
int nhrand(int low, int high)
{
	if (high <= low)
		return low;

	return irandom(low, high + 1);
}

// Send a command string to a client.
// e.g. stuffcmd(player, "bind g flashlight\n");
void stuffcmd(edict_t *e, const char *s)
{
	gi.WriteByte(svc_stufftext);
	gi.WriteString(s);
	gi.unicast(e, true);
}

/*
=================
NH_Precache

Called from SP_worldspawn.
=================
*/
void NH_Precache()
{
	gi.soundindex("players/guncock.wav");
	gi.soundindex("misc/predscore.wav");
	gi.soundindex("misc/beat1.wav");
	gi.soundindex("misc/beat2.wav");
	gi.soundindex("misc/newpred.wav");
	gi.soundindex("misc/tele1.wav");
	gi.soundindex("world/bigpump.wav");
	gi.soundindex("world/spark1.wav");
	gi.soundindex("world/spark3.wav");
	gi.soundindex("world/l_hum1.wav");
	gi.soundindex("world/fusein.wav");
	gi.soundindex("world/fuseout.wav");
	gi.soundindex("items/damage2.wav");

	gi.soundindex("predator/boom.wav");
	gi.soundindex("predator/growl_100.wav");
	gi.soundindex("predator/growl_75.wav");
	gi.soundindex("predator/growl_50.wav");
	gi.soundindex("predator/growl_25.wav");
	gi.soundindex("predator/growl2.wav");
	gi.soundindex("predator/growl1.wav");
	gi.soundindex("predator/shortboom.wav");
	gi.soundindex("predator/rg_hum.wav");

	for (int i = 1; i <= 5; i++)
		gi.soundindex(G_Fmt("world/battle{}.wav", i).data());

	gi.imageindex("nhflash");
	gi.imageindex("h_pred");
	gi.imageindex("h_marine");
	gi.imageindex("nhir");
	gi.imageindex("h_over");
	gi.imageindex("h_flare");
	gi.modelindex("models/items/nhir/tris.md2");
	gi.modelindex("models/weapons/v_nhflare/tris.md2");
	gi.modelindex("models/objects/grenade2/tris.md2");
	gi.modelindex("sprites/s_bubble.sp2");

	PrecacheItem(GetItemByIndex(IT_AMMO_FLARES));
}

/*
=================
NH_InitItems

Quad damage and invulnerability become IR goggles.
Called from InitGame, after InitItems.
=================
*/
void NH_InitItems()
{
	for (item_id_t id : { IT_ITEM_QUAD, IT_ITEM_INVULNERABILITY })
	{
		gitem_t *it = GetItemByIndex(id);

		it->use = Use_IRgoggles;
		it->world_model = "models/items/nhir/tris.md2";
		it->icon = "nhir";
		it->use_name = "IR goggles";
		it->pickup_name = "IR goggles";
		it->pickup_name_definite = "IR goggles";
		it->precaches = "items/damage2.wav";
	}
}

/*
=================
NH_InitLightStyles

Night Hunters replaces the standard light settings with the
LOWEST setting (a). Called from SP_worldspawn after the
standard styles are set.
=================
*/
void NH_InitLightStyles()
{
	// 0 normal through 11 slow pulse: total darkness
	for (int i = 0; i <= 11; i++)
		gi.configstring(CS_LIGHTS + i, "a");

	// 63 testing
	gi.configstring(CS_LIGHTS + 63, "z");
}

/*
=================
NH_RunFrame

Called once per server frame, after ClientEndServerFrames.
=================
*/
void NH_RunFrame()
{
	if (!deathmatch->integer)
		return;

	if (level.time >= level.nh_pred_check_restart)
	{
		// New predator switching.
		lookForPredator(nullptr);

		level.nh_pred_check_restart = level.time + 5_sec;
	}

	// Thunder and lightning.
	// I am the great and powerful Oz!
	if (enable_light_show->integer && level.nh_lightning_on && !level.intermissiontime)
	{
		if (level.time > level.nh_lightning_timeout)
			Lightning_Off();
	}
	else if (level.time > level.nh_next_lightning)
	{
		if (enable_light_show->integer)
			Lightning_On();
		else
			level.nh_next_lightning = level.time + 1_sec;
	}
}

/*
=================
NH_EndDMLevel

Player count based map lists. sv_maplist is used for up to
sv_maplist_small_max players, sv_maplist2 up to
sv_maplist_medium_max players and sv_maplist3 above that.

Returns true if it started the intermission.
=================
*/
static std::string maplist_lastmap[3];

static std::vector<std::string> NH_SplitMaplist(const char *str)
{
	std::vector<std::string> out;
	std::string cur;

	for (const char *p = str; ; p++)
	{
		if (!*p || strchr(" ,\n\r", *p))
		{
			if (!cur.empty())
				out.push_back(cur);
			cur.clear();

			if (!*p)
				break;
		}
		else
			cur += *p;
	}

	return out;
}

bool NH_EndDMLevel()
{
	if (!*sv_maplist->string)
		return false;

	int small_max = getMaplistSmallMax();
	int medium_max = getMaplistMediumMax();

	if (!*sv_maplist2->string)
		small_max = 999;
	if (!*sv_maplist3->string)
		medium_max = 999;

	// count players
	int players = 0;
	for (auto player : active_players())
	{
		(void) player;
		players++;
	}

	cvar_t *lists[3] = { sv_maplist, sv_maplist2, sv_maplist3 };

	// initialize the "last map" of each list to the end of the list
	for (int i = 0; i < 3; i++)
	{
		if (maplist_lastmap[i].empty())
		{
			auto maps = NH_SplitMaplist(lists[i]->string);
			if (!maps.empty())
				maplist_lastmap[i] = maps.back();
		}
	}

	int list = 0;

	if (players > small_max && players <= medium_max && *sv_maplist2->string)
		list = 1;
	else if (players > medium_max && *sv_maplist3->string)
		list = 2;

	auto maps = NH_SplitMaplist(lists[list]->string);
	const std::string &lastmap = maplist_lastmap[list];

	for (size_t i = 0; i < maps.size(); i++)
	{
		if ((!lastmap.empty() && Q_strcasecmp(maps[i].c_str(), lastmap.c_str()) == 0) ||
			Q_strcasecmp(maps[i].c_str(), level.mapname) == 0)
		{
			// Found last map in list. Go on to next one,
			// wrapping around to the first.
			std::string next = maps[(i + 1) % maps.size()];

			maplist_lastmap[list] = next;
			BeginIntermission(CreateTargetChangeLevel(next.c_str()));
			return true;
		}
	}

	return false;
}

// so nobody becomes predator while in intermission
void NH_SetBeginIntermission()
{
	level.nh_pred_check_restart = level.time + 999_sec;
}

void NH_MoveClientToIntermission(edict_t *ent)
{
	ent->s.sound = gi.soundindex(nh_last_beat ? "misc/beat2.wav" : "misc/beat1.wav");

	// Added light effects fading in and out
	gi.configstring(CS_LIGHTS + 0, "abcccbaaaaaaabaaaaaaaa");
}
