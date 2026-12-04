//===========================================================================
// nh_cvars.cpp
//
// Night Hunters server variables.
// Ported from g_cvars.c, g_flare.c, g_cmd_teleport.c, g_IRgoggles.c,
// g_safety.c, q_model.c, p_motd.c, p_predator.c and g_lightning.c.
//
// Copyright (c), 1999 The BatCave. All Rights Reserved.
//===========================================================================

#include "../g_local.h"

cvar_t *sv_maplist;
cvar_t *sv_maplist2;
cvar_t *sv_maplist3;
cvar_t *sv_maplist_small_max;
cvar_t *sv_maplist_medium_max;

cvar_t *maxrate;
cvar_t *maxmarinekill;
cvar_t *penalty_threshold;
cvar_t *maxtime;
cvar_t *minscore;

cvar_t *max_flares;
cvar_t *flare_bright_time;
cvar_t *flare_dim_time;
cvar_t *flare_die_time;
cvar_t *flare_health;
cvar_t *flare_damage;
cvar_t *flare_damage_radius;

cvar_t *max_teleport_shots;
cvar_t *teleport_health;
cvar_t *teleport_panic_time;

cvar_t *IR_marine_fov;
cvar_t *IR_effect_time;

cvar_t *use_NH_scoreboard;
cvar_t *init_marine_weapon;

cvar_t *enable_predator_overload;
cvar_t *predator_overload_cost;

cvar_t *marine_safety_time;
cvar_t *predator_safety_time;
cvar_t *enable_marine_safety;
cvar_t *enable_predator_safety;

cvar_t *predator_model;
cvar_t *predator_skin;
cvar_t *marine_allow_custom;
cvar_t *marine_model;
cvar_t *marine_skin;

cvar_t *motd_time;

cvar_t *predator_max_rockets;
cvar_t *predator_max_slugs;
cvar_t *predator_start_rockets;
cvar_t *predator_start_slugs;
cvar_t *predator_start_health;

cvar_t *enable_light_show;
cvar_t *light_show_interval;

// The original mod checked cvar->modified and reset out-of-range
// values to their default. The rerelease uses modified_count, so
// these simply validate on every read; it is cheap.
static int NH_RangedCvar(cvar_t *cv, float low, float high, const char *def)
{
	if (cv->value < low || cv->value > high)
	{
		gi.cvar_set(cv->name, def);
		return atoi(def);
	}

	return (int) cv->value;
}

static const char *NH_StringCvar(cvar_t *cv, const char *def)
{
	if (!cv->string || !*cv->string)
	{
		gi.cvar_set(cv->name, def);
		return def;
	}

	return cv->string;
}

// maxrate must be between 2000 and 65535 (0 = off)
int getMaxRate()
{
	if (maxrate->value == 0)
		return 0;
	return NH_RangedCvar(maxrate, 2000, 65535, MAXRATE_DEFAULT);
}

// maxmarinekill must be between 0 and 20
int getMaxMarineKill() { return NH_RangedCvar(maxmarinekill, 0, 20, MAX_MARINE_KILL_DEFAULT); }

// penalty_threshold must be below maxmarinekill
int getPenalty()
{
	if (penalty_threshold->value < 0 || penalty_threshold->value >= getMaxMarineKill())
	{
		gi.cvar_set("penalty_threshold", PENALTY_DEFAULT);
		return atoi(PENALTY_DEFAULT);
	}

	return penalty_threshold->integer;
}

// maxtime must be between 0 and 1200 seconds
int getMaxTime() { return NH_RangedCvar(maxtime, 0, 1220, MAX_TIME_DEFAULT); }
// minscore must be between -10 and 0
int getMinScore() { return NH_RangedCvar(minscore, -10, 0, MIN_SCORE_DEFAULT); }
int getMaplistSmallMax() { return NH_RangedCvar(sv_maplist_small_max, 0, 999, MAPLIST_SMALL_MAX_DEFAULT); }
int getMaplistMediumMax() { return NH_RangedCvar(sv_maplist_medium_max, 0, 999, MAPLIST_MEDIUM_MAX_DEFAULT); }

int getMaxFlares() { return NH_RangedCvar(max_flares, 0, 100, MAX_FLARES_DEFAULT); }
int getFlareBrightTime() { return NH_RangedCvar(flare_bright_time, 0, 60, FLARE_BRIGHT_DEFAULT); }
int getFlareDimTime() { return NH_RangedCvar(flare_dim_time, 0, 60, FLARE_DIM_DEFAULT); }
int getFlareDieTime() { return NH_RangedCvar(flare_die_time, 0, 60, FLARE_DIE_DEFAULT); }
int getFlareHealth() { return NH_RangedCvar(flare_health, 0, 200, FLARE_HEALTH_DEFAULT); }
int getFlareDamage() { return NH_RangedCvar(flare_damage, 0, 200, FLARE_DAMAGE_DEFAULT); }
int getFlareDamageRadius() { return NH_RangedCvar(flare_damage_radius, 0, 200, FLARE_RADIUS_DEFAULT); }

int getMaxTeleportShots() { return NH_RangedCvar(max_teleport_shots, 0, 20, MAX_SHOTS_DEFAULT); }
int getTeleportHealth() { return NH_RangedCvar(teleport_health, 0, 200, TELEPORT_HEALTH_DEFAULT); }
int getPanicTime() { return NH_RangedCvar(teleport_panic_time, 0, 60, PANIC_TIME_DEFAULT); }

int getIRMarineFOV() { return NH_RangedCvar(IR_marine_fov, 45, 120, IR_MARINE_FOV_DEFAULT); }
int getIREffectTime() { return NH_RangedCvar(IR_effect_time, 0, 120, IR_EFFECT_TIME_DEFAULT); }

int getPredatorOverloadCost() { return NH_RangedCvar(predator_overload_cost, 0, 10, PRED_OVERLOAD_COST_DEFAULT); }

int getMarineSafetyTime() { return NH_RangedCvar(marine_safety_time, 0, 10, MARINE_SAFETY_TIME_DEFAULT); }
int getPredatorSafetyTime() { return NH_RangedCvar(predator_safety_time, 0, 10, PREDATOR_SAFETY_TIME_DEFAULT); }

int getMotdTime() { return NH_RangedCvar(motd_time, 0, 9999, MOTD_TIME_DEFAULT); }
int getLightShowInterval() { return NH_RangedCvar(light_show_interval, 0, 9999, LIGHT_SHOW_INTERVAL_DEFAULT); }

const char *getPredatorModel() { return NH_StringCvar(predator_model, DEFAULT_PREDATOR_MODEL); }
const char *getPredatorSkin() { return NH_StringCvar(predator_skin, DEFAULT_PREDATOR_SKIN); }
const char *getMarineModel() { return NH_StringCvar(marine_model, DEFAULT_MARINE_MODEL); }
const char *getMarineSkin() { return NH_StringCvar(marine_skin, DEFAULT_MARINE_SKIN); }

/*
=================
NH_InitCvars

Called from InitGame.
=================
*/
void NH_InitCvars()
{
	gi.Com_PrintFmt("Night Hunters {}\nhttps://www.fragit.net/nighthunters/\n\n", NHVER);

	gi.cvar("nhversion", NHVER, CVAR_SERVERINFO | CVAR_LATCH);

	// marine kill control
	minscore = gi.cvar("minscore", MIN_SCORE_DEFAULT, CVAR_NOFLAGS);
	maxmarinekill = gi.cvar("maxmarinekill", MAX_MARINE_KILL_DEFAULT, CVAR_NOFLAGS);
	penalty_threshold = gi.cvar("penalty_threshold", PENALTY_DEFAULT, CVAR_NOFLAGS);
	maxtime = gi.cvar("maxtime", MAX_TIME_DEFAULT, CVAR_NOFLAGS);

	// map lists (by number of players)
	sv_maplist = gi.cvar("sv_maplist", "", CVAR_NOFLAGS);
	sv_maplist2 = gi.cvar("sv_maplist2", "", CVAR_NOFLAGS);
	sv_maplist3 = gi.cvar("sv_maplist3", "", CVAR_NOFLAGS);
	sv_maplist_small_max = gi.cvar("sv_maplist_small_max", MAPLIST_SMALL_MAX_DEFAULT, CVAR_NOFLAGS);
	sv_maplist_medium_max = gi.cvar("sv_maplist_medium_max", MAPLIST_MEDIUM_MAX_DEFAULT, CVAR_NOFLAGS);

	// flares
	max_flares = gi.cvar("max_flares", MAX_FLARES_DEFAULT, CVAR_NOFLAGS);
	flare_bright_time = gi.cvar("flare_bright_time", FLARE_BRIGHT_DEFAULT, CVAR_NOFLAGS);
	flare_dim_time = gi.cvar("flare_dim_time", FLARE_DIM_DEFAULT, CVAR_NOFLAGS);
	flare_die_time = gi.cvar("flare_die_time", FLARE_DIE_DEFAULT, CVAR_NOFLAGS);
	flare_health = gi.cvar("flare_health", FLARE_HEALTH_DEFAULT, CVAR_NOFLAGS);
	// Note: If you're going to use one, use both.
	flare_damage = gi.cvar("flare_damage", FLARE_DAMAGE_DEFAULT, CVAR_NOFLAGS);
	flare_damage_radius = gi.cvar("flare_damage_radius", FLARE_RADIUS_DEFAULT, CVAR_NOFLAGS);

	// teleport
	max_teleport_shots = gi.cvar("max_teleport_shots", MAX_SHOTS_DEFAULT, CVAR_NOFLAGS);
	teleport_health = gi.cvar("teleport_health", TELEPORT_HEALTH_DEFAULT, CVAR_NOFLAGS);
	teleport_panic_time = gi.cvar("teleport_panic_time", PANIC_TIME_DEFAULT, CVAR_NOFLAGS);
	getMaxTeleportShots();
	getTeleportHealth();
	getPanicTime();

	// IR goggles
	IR_marine_fov = gi.cvar("IR_marine_fov", IR_MARINE_FOV_DEFAULT, CVAR_NOFLAGS);
	IR_effect_time = gi.cvar("IR_effect_time", IR_EFFECT_TIME_DEFAULT, CVAR_LATCH);

	// NH scoreboard
	use_NH_scoreboard = gi.cvar("use_NH_scoreboard", USE_NH_SCOREBOARD_DEFAULT, CVAR_NOFLAGS);

	// marine initial weapon
	init_marine_weapon = gi.cvar("init_marine_weapon", "flares", CVAR_NOFLAGS);

	// predator overload
	enable_predator_overload = gi.cvar("enable_predator_overload", ALLOW_PRED_OVERLOAD_DEFAULT, CVAR_NOFLAGS);
	predator_overload_cost = gi.cvar("predator_overload_cost", PRED_OVERLOAD_COST_DEFAULT, CVAR_NOFLAGS);

	// max rate
	maxrate = gi.cvar("maxrate", MAXRATE_DEFAULT, CVAR_NOFLAGS);

	// safety mode
	marine_safety_time = gi.cvar("marine_safety_time", MARINE_SAFETY_TIME_DEFAULT, CVAR_NOFLAGS);
	predator_safety_time = gi.cvar("predator_safety_time", PREDATOR_SAFETY_TIME_DEFAULT, CVAR_NOFLAGS);
	enable_predator_safety = gi.cvar("enable_predator_safety", ENABLE_PREDATOR_SAFETY_DEFAULT, CVAR_NOFLAGS);
	enable_marine_safety = gi.cvar("enable_marine_safety", ENABLE_MARINE_SAFETY_DEFAULT, CVAR_NOFLAGS);

	// predator and marine models; cannot be changed at the console
	predator_model = gi.cvar("predator_model", DEFAULT_PREDATOR_MODEL, CVAR_LATCH);
	predator_skin = gi.cvar("predator_skin", DEFAULT_PREDATOR_SKIN, CVAR_LATCH);
	marine_allow_custom = gi.cvar("marine_allow_custom", "1", CVAR_SERVERINFO | CVAR_LATCH);
	marine_model = gi.cvar("marine_model", DEFAULT_MARINE_MODEL, CVAR_SERVERINFO | CVAR_LATCH);
	marine_skin = gi.cvar("marine_skin", DEFAULT_MARINE_SKIN, CVAR_SERVERINFO | CVAR_LATCH);
	initSkins();

	// message of the day hang time
	motd_time = gi.cvar("motd_time", MOTD_TIME_DEFAULT, CVAR_NOFLAGS);

	// predator starting inventory
	predator_max_rockets = gi.cvar("predator_max_rockets", PREDATOR_MAX_ROCKETS_DEFAULT, CVAR_NOFLAGS);
	predator_max_slugs = gi.cvar("predator_max_slugs", PREDATOR_MAX_SLUGS_DEFAULT, CVAR_NOFLAGS);
	predator_start_rockets = gi.cvar("predator_start_rockets", PREDATOR_START_ROCKETS_DEFAULT, CVAR_NOFLAGS);
	predator_start_slugs = gi.cvar("predator_start_slugs", PREDATOR_START_SLUGS_DEFAULT, CVAR_NOFLAGS);
	predator_start_health = gi.cvar("predator_start_health", PREDATOR_START_HEALTH_DEFAULT, CVAR_NOFLAGS);

	// sound and light show
	enable_light_show = gi.cvar("enable_light_show", "1", CVAR_NOFLAGS);
	light_show_interval = gi.cvar("light_show_interval", LIGHT_SHOW_INTERVAL_DEFAULT, CVAR_NOFLAGS);
	getLightShowInterval();
}
