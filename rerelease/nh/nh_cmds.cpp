//===========================================================================
// nh_cmds.cpp
//
// Night Hunters client commands.
// Ported from g_cmds.c, g_cmd_observe.c, g_cmd_overload.c,
// g_cmd_scopetoggle.c, g_cmd_setup.c, g_cmd_spotrep.c,
// g_cmd_teleport.c and g_ctf.c.
//
// Original authors: majoon, DingBat, BatMax
// Copyright (c), 1999 The BatCave. All Rights Reserved.
//===========================================================================

#include "../g_local.h"
#include "../m_player.h"

bool SelectSpawnPoint(edict_t *ent, vec3_t &origin, vec3_t &angles, bool force_spawn, bool &landmark);

/*
======================================================================

OBSERVER MODE

Originally coded by DingBat.

======================================================================
*/

// Apply penalties to players entering observer mode.
void applyObservePenalties(edict_t *ent)
{
	if (!deathmatch->integer)
		return;

	if (ent->isPredator)
	{
		if ((ent->client->resp.score - 1) >= getMinScore())
			ent->client->resp.score--;

		// Pick a new predator
		quitPredator(ent);
	}
	else
	{
		// If a marine has full health, or is dead, they can go to
		// spectator mode for free.
		if (ent->health != 100 && !ent->deadflag)
		{
			if ((ent->client->resp.score - 1) >= getMinScore())
				ent->client->resp.score--;
		}
	}
}

// The original stuffed "spectator 1" to the client. The rerelease
// switches directly; ClientBeginServerFrame does the respawn.
static void Start_Observe_f(edict_t *ent)
{
	if (ent->client->pers.spectator)
		return;

	applyObservePenalties(ent);
	ent->client->pers.spectator = true;
	ent->spectator_quick_switch = true;
}

void Cmd_Observe_f(edict_t *ent)
{
	Start_Observe_f(ent);
}

void Start_Play_f(edict_t *ent)
{
	// Model check
	checkMarineSkin(ent, ent->client->pers.userinfo);

	ent->client->pers.spectator = false;
	ent->spectator_quick_switch = true;
	ent->ShowMOTD = 0_ms;
}

/*
======================================================================

PREDATOR ROCKET OVERLOAD

======================================================================
*/

void Cmd_Overload_f(edict_t *ent)
{
	// Can't do it unless you're the predator, or if dead or inWaiting.
	if (!ent->isPredator || ent->deadflag || ent->inWaiting)
		return;

	// Can't do it if overloads are disabled.
	if (!enable_predator_overload->integer)
		return;

	// Toggle the overload flag.
	ent->client->weapon_overload = !ent->client->weapon_overload;

	if (ent->client->weapon_overload)
		gi.sound(ent, CHAN_AUTO, gi.soundindex("world/fusein.wav"), 1, ATTN_STATIC, 0);
	else
		gi.sound(ent, CHAN_AUTO, gi.soundindex("world/fuseout.wav"), 1, ATTN_STATIC, 0);
}

void ClearOverload(edict_t *ent)
{
	ent->client->ps.stats[STAT_NH_OVERLOAD] = 0;
	ent->client->weapon_overload = false;
}

/*
======================================================================

PREDATOR GUN SCOPE

Originally coded by majoon.

======================================================================
*/

void Cmd_ScopeToggle_f(edict_t *ent)
{
	if (!ent->isPredator)
	{
		gi.LocClient_Print(ent, PRINT_HIGH, "Space marines cannot use the gun scope.\n");
		return;
	}

	float &fov = ent->client->ps.fov;

	if (fov == 90)
	{
		gi.LocClient_Print(ent, PRINT_HIGH, "2x Zoom\n");
		fov = 60;
	}
	else if (fov == 60)
	{
		gi.LocClient_Print(ent, PRINT_HIGH, "4x Zoom\n");
		fov = 40;
	}
	else if (fov == 40)
	{
		gi.LocClient_Print(ent, PRINT_HIGH, "8x Zoom\n");
		fov = 20;
	}
	else
	{
		gi.LocClient_Print(ent, PRINT_HIGH, "1x Zoom\n");
		fov = 90;
	}
}

/*
======================================================================

PLAYER CONTROL SETUP

======================================================================
*/

static const char *nh_bindings[][2] = {
	{ "g", "flashlight" },
	{ "m", "menu" },
	{ "v", "gunscope" },
	{ "o", "overload" },
	{ "e", "anchor" },
	{ "r", "recall" },
	{ "f", "flare" },
	{ "q", "report" },
	{ "[", "invprev" },
	{ "]", "invnext" },
	{ "enter", "invuse" },
	{ "tab", "inven" }
};

void Cmd_Setup_f(edict_t *ent)
{
	std::string cmds;

	for (auto &b : nh_bindings)
		cmds += G_Fmt("bind {} {}\n", b[0], b[1]).data();

	stuffcmd(ent, cmds.c_str());

	gi.LocClient_Print(ent, PRINT_HIGH, "\nCreating default bindings for game:\n\n");

	for (size_t i = 0; i < q_countof(nh_bindings); i++)
	{
		if (i == 8)
			gi.LocClient_Print(ent, PRINT_HIGH, "\nCreating default bindings for menu:\n\n");

		gi.LocClient_Print(ent, PRINT_HIGH, "bind {} {}\n", nh_bindings[i][0], nh_bindings[i][1]);
	}

	gi.LocClient_Print(ent, PRINT_HIGH, "\nPress your FLASHLIGHT key to join the game!!!\n\n");
}

/*
======================================================================

PREDATOR TELEPORTER

Originally coded by DingBat.

======================================================================
*/

// Store teleport location
void Cmd_Store_Teleport_f(edict_t *ent)
{
	if (!ent->isPredator)
	{
		gi.LocClient_Print(ent, PRINT_HIGH, "Only predators can teleport\n");
		return;
	}

	// Teleport enabled?
	if (getMaxTeleportShots() <= 0)
	{
		gi.LocClient_Print(ent, PRINT_HIGH, "Teleporter not enabled\n");
		return;
	}

	// If out of shots, say so.
	if (ent->client->pers.teleport_shots <= 0)
	{
		gi.LocCenter_Print(ent, "No more teleport shots left\n");
		return;
	}

	// Copy current position to teleport storage variables.
	ent->client->teleport_origin = ent->s.origin;
	ent->client->teleport_angles = ent->s.angles;

	// Beam me up, Scotty!
	ent->client->teleport_stored = true;

	gi.LocCenter_Print(ent, "Teleport location stored!\nBeam me up, Scotty!\n");
}

// Actually perform teleport.
void Cmd_Load_Teleport_f(edict_t *ent)
{
	// Can't teleport if you just got dead.
	if (ent->deadflag)
		return;

	if (!ent->isPredator)
	{
		gi.LocClient_Print(ent, PRINT_HIGH, "Only predators can teleport\n");
		return;
	}

	// Teleport enabled?
	if (getMaxTeleportShots() <= 0)
	{
		gi.LocClient_Print(ent, PRINT_HIGH, "Teleporter not enabled\n");
		return;
	}

	if (ent->client->pers.teleport_shots <= 0)
	{
		gi.LocCenter_Print(ent, "No more teleport shots left\n");
		return;
	}

	// Point frames
	ent->client->anim_priority = ANIM_WAVE;
	ent->s.frame = FRAME_point01 - 1;
	ent->client->anim_end = FRAME_point12;
	ent->client->anim_time = 0_ms;

	// Panic mode.
	if (!ent->client->teleport_stored)
	{
		if (ent->client->teleport_panic_end < level.time)
		{
			gi.LocCenter_Print(ent, "Panic mode disabled. Run!\n");
			return;
		}

		// Pred is hitting teleport without anchor point.
		// That will usually mean they have just respawned in
		// the middle of a bunch of marines.
		// Allow them to respawn elsewhere without penalty.
		randomTeleport(ent);
		return;
	}

	// Can't teleport if health is below a certain level.
	if (ent->health < getTeleportHealth())
	{
		gi.LocCenter_Print(ent, "You don't have enough health to teleport\n");
		return;
	}

	// Ok to teleport.
	gi.WriteByte(svc_temp_entity);
	gi.WriteByte(TE_BOSSTPORT);
	gi.WritePosition(ent->s.origin);
	gi.multicast(ent->s.origin, MULTICAST_PVS, false);

	gi.unlinkentity(ent);

	// Copy stored coordinates.
	ent->s.origin = ent->client->teleport_origin;
	ent->s.old_origin = ent->client->teleport_origin;

	// Hold the player in place briefly.
	ent->velocity = {};
	ent->client->ps.pmove.pm_time = 160;
	ent->client->ps.pmove.pm_flags |= PMF_TIME_TELEPORT;

	// Teleport splash.
	ent->s.event = EV_PLAYER_TELEPORT;

	// Set new angles
	ent->client->ps.pmove.delta_angles = ent->client->teleport_angles - ent->client->resp.cmd_angles;

	ent->s.angles = {};
	ent->client->ps.viewangles = {};
	ent->client->v_angle = {};
	AngleVectors(ent->client->v_angle, ent->client->v_forward, nullptr, nullptr);

	// Telefrag!
	KillBox(ent, false);

	gi.linkentity(ent);

	// Decrement teleport shots.
	ent->client->pers.teleport_shots--;
}

// Teleport entity to a random spawn point.
void randomTeleport(edict_t *ent)
{
	vec3_t spawn_origin, spawn_angles;
	bool landmark = false;

	ent->svflags &= ~SVF_NOCLIENT;

	// Find a spawn point.
	SelectSpawnPoint(ent, spawn_origin, spawn_angles, true, landmark);

	gi.unlinkentity(ent);

	ent->s.origin = spawn_origin;
	ent->s.origin[2] += 1;
	ent->s.old_origin = ent->s.origin;
	ent->client->ps.pmove.origin = ent->s.origin;
	ent->velocity = {};

	// Set delta angle
	ent->client->ps.pmove.delta_angles = spawn_angles - ent->client->resp.cmd_angles;

	ent->s.angles = { 0, spawn_angles[YAW], 0 };
	ent->client->ps.viewangles = ent->s.angles;
	ent->client->v_angle = ent->s.angles;
	AngleVectors(ent->client->v_angle, ent->client->v_forward, nullptr, nullptr);

	gi.linkentity(ent);

	// Reset ent's respawn time.
	ent->client->respawn_time = level.time;

	// add a teleportation effect
	ent->s.event = EV_PLAYER_TELEPORT;

	// Play teleport sound.
	gi.sound(ent, CHAN_VOICE, gi.soundindex("misc/tele1.wav"), 1, ATTN_NORM, 0);
}

/*
======================================================================

SPOT REPORT (say with location)

Ripped from the CTF source, with changes.

======================================================================
*/

static bool loc_CanSee(edict_t *targ, edict_t *inflictor)
{
	// bmodels need special checking because their origin is 0,0,0
	if (targ->movetype == MOVETYPE_PUSH)
		return false; // bmodels not supported

	vec3_t targpoints[8];
	vec3_t org = targ->s.origin, mins = targ->mins, maxs = targ->maxs;

	targpoints[0] = org + mins;
	targpoints[1] = targpoints[0];
	targpoints[1][0] -= mins[0];
	targpoints[2] = targpoints[0];
	targpoints[2][1] -= mins[1];
	targpoints[3] = targpoints[0];
	targpoints[3][0] -= mins[0];
	targpoints[3][1] -= mins[1];
	targpoints[4] = org + maxs;
	targpoints[5] = targpoints[4];
	targpoints[5][0] -= maxs[0];
	targpoints[6] = targpoints[0];
	targpoints[6][1] -= maxs[1];
	targpoints[7] = targpoints[0];
	targpoints[7][0] -= maxs[0];
	targpoints[7][1] -= maxs[1];

	vec3_t viewpoint = inflictor->s.origin;
	viewpoint[2] += inflictor->viewheight;

	for (auto &p : targpoints)
	{
		trace_t trace = gi.traceline(viewpoint, p, inflictor, MASK_SOLID);
		if (trace.fraction == 1.0f)
			return true;
	}

	return false;
}

static edict_t *loc_findradius(edict_t *from, const vec3_t &org, float rad)
{
	if (!from)
		from = g_edicts;
	else
		from++;

	for (; from < &g_edicts[globals.num_edicts]; from++)
	{
		if (!from->inuse)
			continue;

		vec3_t eorg = org - (from->s.origin + (from->mins + from->maxs) * 0.5f);

		if (eorg.length() > rad)
			continue;

		return from;
	}

	return nullptr;
}

// This array is in 'importance order', it indicates what items are
// more important when reporting their names.
static const struct
{
	const char *classname;
	int priority;
} loc_names[] = {
	{ "item_flag_team1", 1 },
	{ "item_flag_team2", 1 },
	{ "item_quad", 2 },
	{ "item_invulnerability", 2 },
	{ "weapon_bfg", 3 },
	{ "weapon_railgun", 4 },
	{ "weapon_rocketlauncher", 4 },
	{ "weapon_hyperblaster", 4 },
	{ "weapon_chaingun", 4 },
	{ "weapon_grenadelauncher", 4 },
	{ "weapon_machinegun", 4 },
	{ "weapon_supershotgun", 4 },
	{ "weapon_shotgun", 4 },
	{ "weapon_boomer", 4 },
	{ "weapon_phalanx", 4 },
	{ "ammo_trap", 4 },
	{ "item_power_screen", 5 },
	{ "item_power_shield", 5 },
	{ "item_armor_body", 6 },
	{ "item_armor_combat", 6 },
	{ "item_armor_jacket", 6 },
	{ "item_silencer", 7 },
	{ "item_breather", 7 },
	{ "item_enviro", 7 },
	{ "item_adrenaline", 7 },
	{ "item_bandolier", 8 },
	{ "item_pack", 8 },
	{ nullptr, 0 }
};

static std::string NH_SayTeam_Location(edict_t *who)
{
	edict_t *what = nullptr;
	edict_t *hot = nullptr;
	float hotdist = 999999, newdist;
	int hotindex = 999;
	int i;
	bool hotsee = false;
	bool cansee;

	while ((what = loc_findradius(what, who->s.origin, 1024)) != nullptr)
	{
		// find what in loc_classnames
		for (i = 0; loc_names[i].classname; i++)
			if (what->classname && strcmp(what->classname, loc_names[i].classname) == 0)
				break;

		if (!loc_names[i].classname)
			continue;

		// something we can see get priority over something we can't
		cansee = loc_CanSee(what, who);
		if (cansee && !hotsee)
		{
			hotsee = true;
			hotindex = loc_names[i].priority;
			hot = what;
			hotdist = (what->s.origin - who->s.origin).length();
			continue;
		}

		// if we can't see this, but we have something we can see, skip it
		if (hotsee && !cansee)
			continue;

		if (hotsee && hotindex < loc_names[i].priority)
			continue;

		newdist = (what->s.origin - who->s.origin).length();
		if (newdist < hotdist || (cansee && loc_names[i].priority < hotindex))
		{
			hot = what;
			hotdist = newdist;
			hotindex = i;
			hotsee = loc_CanSee(hot, who);
		}
	}

	if (!hot)
		return "nowhere";

	gitem_t *item = FindItemByClassname(hot->classname);
	if (!item)
		return "nowhere";

	std::string buf;

	// in water?
	if (who->waterlevel)
		buf = "in the water ";

	// near or above
	vec3_t v = who->s.origin - hot->s.origin;
	if (fabsf(v[2]) > fabsf(v[0]) && fabsf(v[2]) > fabsf(v[1]))
		buf += (v[2] > 0) ? "above " : "below ";
	else
		buf += "near ";

	buf += "the ";

	// If IR disabled and it found the IR goggles, change to Combat Armor
	if ((item->id == IT_ITEM_QUAD || item->id == IT_ITEM_INVULNERABILITY) && !getIREffectTime())
		buf += "Combat Armor";
	else
		buf += item->use_name ? item->use_name : item->classname;

	return buf;
}

static std::string NH_SayTeam_Sight(edict_t *who)
{
	std::string s, s2;
	int n = 0;

	for (uint32_t i = 1; i <= game.maxclients; i++)
	{
		edict_t *targ = g_edicts + i;

		if (!targ->inuse || targ == who || !loc_CanSee(targ, who))
			continue;

		if (!s2.empty())
		{
			if (n)
				s += ", ";
			s += s2;
			s2.clear();
			n++;
		}

		s2 = targ->client->pers.netname;
	}

	if (s2.empty())
		return "no one";

	if (n)
		s += " and ";
	s += s2;
	return s;
}

void NH_SayTeam(edict_t *who, const char *msg)
{
	std::string outmsg;

	for (const char *p = msg; *p; p++)
	{
		if (*p == '%' && p[1])
		{
			p++;

			switch (*p)
			{
			case 'l':
			case 'L':
				outmsg += NH_SayTeam_Location(who);
				break;
			case 'n':
			case 'N':
				outmsg += NH_SayTeam_Sight(who);
				break;
			default:
				outmsg += *p;
			}
		}
		else
			outmsg += *p;
	}

	// flood protection
	if (CheckFlood(who))
		return;

	for (auto player : active_players())
		gi.LocClient_Print(player, PRINT_CHAT, "({}): {}\n", who->client->pers.netname, outmsg.c_str());
}

// Marine spot report.
void Cmd_SpotRep_f(edict_t *ent)
{
	// Spot report only available to marines.
	if (ent->isPredator || ent->isObserving || ent->deadflag)
		return;

	// Talking takes you out of safety mode.
	clearSafetyMode(ent);

	NH_SayTeam(ent, "** predator seen from %l **");
}

/*
======================================================================

COMMAND DISPATCH

======================================================================
*/

bool NH_ClientCommand(edict_t *ent, const char *cmd)
{
	if (!deathmatch->integer)
		return false;

	if (Q_strcasecmp(cmd, "setup") == 0)
		Cmd_Setup_f(ent);
	// This is the flashlight command, used to turn on and off the
	// flashlight. If observing, the flashlight key enters the game.
	else if (Q_strcasecmp(cmd, "flashlight") == 0)
	{
		if (ent->isObserving)
			EnterGame(ent);
		else
			SP_Flashlight(ent);
	}
	// A gun scope for the predator, BUT... ONLY the predator can use it.
	else if (Q_strcasecmp(cmd, "gunscope") == 0)
		Cmd_ScopeToggle_f(ent);
	else if (Q_strcasecmp(cmd, "infoman") == 0)
		Cmd_ShowInfo_f(ent);
	else if (Q_strcasecmp(cmd, "flare") == 0)
		Cmd_Flare_f(ent);
	else if (Q_strcasecmp(cmd, "anchor") == 0)
		Cmd_Store_Teleport_f(ent);
	else if (Q_strcasecmp(cmd, "recall") == 0)
		Cmd_Load_Teleport_f(ent);
	else if (Q_strcasecmp(cmd, "menu") == 0)
		ShowNHMenu(ent);
	else if (Q_strcasecmp(cmd, "observe") == 0)
		Cmd_Observe_f(ent);
	else if (Q_strcasecmp(cmd, "motd") == 0)
	{
		if (ent->ShowMOTD)
			ent->ShowMOTD = 0_ms;
		else
			ShowMOTD(ent);
	}
	else if (Q_strcasecmp(cmd, "closemenu") == 0)
		PMenu_Close(ent);
	else if (Q_strcasecmp(cmd, "overload") == 0)
		Cmd_Overload_f(ent);
	else if (Q_strcasecmp(cmd, "report") == 0)
		Cmd_SpotRep_f(ent);
	else
		return false;

	return true;
}
