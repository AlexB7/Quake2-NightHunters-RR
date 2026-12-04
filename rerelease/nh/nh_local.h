//===========================================================================
// nh_local.h
//
// Night Hunters for the Quake II Rerelease.
//
// Night Hunters 1.51 (c) 1999 The BatCave. Ported from the original
// 3.20-based source to the 2023 Quake II Rerelease game DLL.
//
// This header is included at the end of g_local.h, so every game
// source file can see the Night Hunters declarations.
//===========================================================================
#pragma once

#include <cstdio>
#include <string>

constexpr const char *NHVER = "1.51";
constexpr const char *NH_GAMEDIR = "nhunters"; // folder holding motd.txt / info.txt

//---------------------------------------------------------------------------
// Default cvar values
//---------------------------------------------------------------------------

// g_cvars.h
#define MAXRATE_DEFAULT					"0"
#define MAX_MARINE_KILL_DEFAULT			"5"
#define PENALTY_DEFAULT					"0"
#define MAX_TIME_DEFAULT				"300"
#define MIN_SCORE_DEFAULT				"-10"
#define MAPLIST_SMALL_MAX_DEFAULT		"4"
#define MAPLIST_MEDIUM_MAX_DEFAULT		"8"

// g_flare.h
#define MAX_FLARES_DEFAULT				"5"
#define FLARE_BRIGHT_DEFAULT			"10"
#define FLARE_DIM_DEFAULT				"5"
#define FLARE_DIE_DEFAULT				"5"
#define FLARE_HEALTH_DEFAULT			"0"
#define FLARE_DAMAGE_DEFAULT			"0"
#define FLARE_RADIUS_DEFAULT			"0"

// g_cmd_teleport.h
#define MAX_SHOTS_DEFAULT				"1"
#define TELEPORT_HEALTH_DEFAULT			"0"
#define PANIC_TIME_DEFAULT				"15"

// g_IRgoggles.h
#define IR_MARINE_FOV_DEFAULT			"75"
#define IR_EFFECT_TIME_DEFAULT			"30"

// p_nhscoreboard.h
#define USE_NH_SCOREBOARD_DEFAULT		"1"

// g_cmd_overload.h
#define ALLOW_PRED_OVERLOAD_DEFAULT		"1"
#define PRED_OVERLOAD_COST_DEFAULT		"2"

// g_safety.h
#define MARINE_SAFETY_TIME_DEFAULT		"10"
#define PREDATOR_SAFETY_TIME_DEFAULT	"2"
#define ENABLE_PREDATOR_SAFETY_DEFAULT	"1"
#define ENABLE_MARINE_SAFETY_DEFAULT	"1"

// q_model.h
#define DEFAULT_PREDATOR_MODEL			"nhpred"
#define DEFAULT_PREDATOR_SKIN			"nhpred"
#define DEFAULT_MARINE_MODEL			"male"
#define DEFAULT_MARINE_SKIN				"nightops"

// p_motd.h
#define MOTD_TIME_DEFAULT				"15"

// p_predator.h
#define PREDATOR_MAX_ROCKETS_DEFAULT	"50"
#define PREDATOR_MAX_SLUGS_DEFAULT		"20"
#define PREDATOR_START_ROCKETS_DEFAULT	"10"
#define PREDATOR_START_SLUGS_DEFAULT	"5"
#define PREDATOR_START_HEALTH_DEFAULT	"200"

// g_lightning.h
#define LIGHT_SHOW_INTERVAL_DEFAULT		"60"

//---------------------------------------------------------------------------
// Cvars (nh_cvars.cpp)
//---------------------------------------------------------------------------
extern cvar_t *sv_maplist;
extern cvar_t *sv_maplist2;
extern cvar_t *sv_maplist3;
extern cvar_t *sv_maplist_small_max;
extern cvar_t *sv_maplist_medium_max;

extern cvar_t *maxrate;
extern cvar_t *maxmarinekill;
extern cvar_t *penalty_threshold;
extern cvar_t *maxtime;
extern cvar_t *minscore;

extern cvar_t *max_flares;
extern cvar_t *flare_bright_time;
extern cvar_t *flare_dim_time;
extern cvar_t *flare_die_time;
extern cvar_t *flare_health;
extern cvar_t *flare_damage;
extern cvar_t *flare_damage_radius;

extern cvar_t *max_teleport_shots;
extern cvar_t *teleport_health;
extern cvar_t *teleport_panic_time;

extern cvar_t *IR_marine_fov;
extern cvar_t *IR_effect_time;

extern cvar_t *use_NH_scoreboard;
extern cvar_t *init_marine_weapon;

extern cvar_t *enable_predator_overload;
extern cvar_t *predator_overload_cost;

extern cvar_t *marine_safety_time;
extern cvar_t *predator_safety_time;
extern cvar_t *enable_marine_safety;
extern cvar_t *enable_predator_safety;

extern cvar_t *predator_model;
extern cvar_t *predator_skin;
extern cvar_t *marine_allow_custom;
extern cvar_t *marine_model;
extern cvar_t *marine_skin;

extern cvar_t *motd_time;

extern cvar_t *predator_max_rockets;
extern cvar_t *predator_max_slugs;
extern cvar_t *predator_start_rockets;
extern cvar_t *predator_start_slugs;
extern cvar_t *predator_start_health;

extern cvar_t *enable_light_show;
extern cvar_t *light_show_interval;

void NH_InitCvars();

// Validated cvar getters (the original validate*/get* pairs)
int getMaxRate();
int getMaxMarineKill();
int getPenalty();
int getMaxTime();
int getMinScore();
int getMaplistSmallMax();
int getMaplistMediumMax();
int getMaxFlares();
int getFlareBrightTime();
int getFlareDimTime();
int getFlareDieTime();
int getFlareHealth();
int getFlareDamage();
int getFlareDamageRadius();
int getMaxTeleportShots();
int getTeleportHealth();
int getPanicTime();
int getIRMarineFOV();
int getIREffectTime();
int getPredatorOverloadCost();
int getMarineSafetyTime();
int getPredatorSafetyTime();
int getMotdTime();
int getLightShowInterval();
const char *getPredatorModel();
const char *getPredatorSkin();
const char *getMarineModel();
const char *getMarineSkin();

//---------------------------------------------------------------------------
// General helpers (nh_main.cpp)
//---------------------------------------------------------------------------
int  nhrand(int low, int high);
void stuffcmd(edict_t *e, const char *s);
void NH_Precache();
void NH_InitItems();
void NH_InitLightStyles();
void NH_RunFrame();
bool NH_EndDMLevel();
void NH_SetBeginIntermission();
void NH_MoveClientToIntermission(edict_t *ent);
extern bool nh_last_beat;

//---------------------------------------------------------------------------
// Client hooks (nh_client.cpp)
//---------------------------------------------------------------------------
void NH_ResetPlayerState(edict_t *ent);
void NH_PreConnect(edict_t *ent);
void NH_PostConnect(edict_t *ent);
void NH_ClientConnected(edict_t *ent);
void NH_ClientDisconnect(edict_t *ent);
bool NH_InitClientPersistant(edict_t *ent, gclient_t *client);
void NH_InitMarinePersistant(edict_t *ent, gclient_t *client);
bool NH_ObituaryGeneric(edict_t *self);
bool NH_ObituaryKill(edict_t *self, edict_t *attacker, const mod_t &mod);
bool NH_PlayerDieStart(edict_t *self);
void NH_PlayerDieDrops(edict_t *self);
bool NH_PlayerDieShowScores(edict_t *attacker);
bool NH_PlayerDieSounds(edict_t *self, edict_t *attacker, bool gibbed);
void NH_PlayerDieEnd(edict_t *self);
bool NH_SpectatorRespawnCheck(edict_t *ent);
void NH_SpectatorRespawnDone(edict_t *ent);
void NH_ClientThinkMove(edict_t *ent, usercmd_t *ucmd);
void NH_ClientThinkVelocity(edict_t *ent);
bool NH_ClientThinkAttack(edict_t *ent);
void NH_ClientThinkEnd(edict_t *ent);
bool NH_BeginServerFrameSpectator(edict_t *ent);
bool NH_BeginServerFrameDead(edict_t *ent);
void NH_BeginServerFrameEnd(edict_t *ent);
void NH_ClientEndServerFrame(edict_t *ent);
void NH_UserinfoFov(edict_t *ent);
void NH_SetStats(edict_t *ent);
void NH_SetSpectatorStats(edict_t *ent);
void NH_SetClientEffects(edict_t *ent);
bool NH_FallingSounds(edict_t *ent, float delta, int &damage);
const char *NH_PainSound(edict_t *ent, int l);

//---------------------------------------------------------------------------
// Safety mode (nh_client.cpp)
//---------------------------------------------------------------------------
void setSafetyMode(edict_t *ent);
void clearSafetyMode(edict_t *ent);

//---------------------------------------------------------------------------
// MOTD (nh_client.cpp)
//---------------------------------------------------------------------------
void ShowMOTD(edict_t *ent);
FILE *NH_OpenModFile(const char *name);
void ClearMOTD(edict_t *ent);

//---------------------------------------------------------------------------
// Models / skins (nh_client.cpp)
//---------------------------------------------------------------------------
void initSkins();
const char *getLivePredatorSkin();
void checkMarineSkin(edict_t *ent, const char *userinfo);
void setPlayerSkin(edict_t *ent, const char *skin);
std::string NH_PlayerName(edict_t *ent);

//---------------------------------------------------------------------------
// Predator (nh_predator.cpp)
//---------------------------------------------------------------------------
void initPredator(edict_t *ent);
void lookForPredator(edict_t *exclude);
void switchPredator(edict_t *ent);
void startPredator(edict_t *ent);
void randomPredator(edict_t *exclude);
void quitPredator(edict_t *ent);
void NH_PredatorCountdown(edict_t *ent);

//---------------------------------------------------------------------------
// Flashlight (nh_flashlight.cpp)
//---------------------------------------------------------------------------
void SP_Flashlight(edict_t *self);
void ClearFlashlight(edict_t *self);
void playerEffects(edict_t *player);
void Cmd_ShowInfo_f(edict_t *ent);

//---------------------------------------------------------------------------
// Flares (nh_flare.cpp)
//---------------------------------------------------------------------------
void fire_flare(edict_t *self, const vec3_t &start, const vec3_t &aimdir, int damage, int speed, gtime_t timer, float damage_radius, bool held);
void Cmd_Flare_f(edict_t *ent);
void Weapon_Flare(edict_t *ent);

//---------------------------------------------------------------------------
// IR goggles (nh_irgoggles.cpp)
//---------------------------------------------------------------------------
void Use_IRgoggles(edict_t *ent, gitem_t *item);
void G_SetIREffects(edict_t *ent);
void deadDropIRgoggles(edict_t *self);

//---------------------------------------------------------------------------
// Commands (nh_cmds.cpp)
//---------------------------------------------------------------------------
bool NH_ClientCommand(edict_t *ent, const char *cmd);
void applyObservePenalties(edict_t *ent);
void Cmd_Observe_f(edict_t *ent);
void Start_Play_f(edict_t *ent);
void Cmd_Overload_f(edict_t *ent);
void ClearOverload(edict_t *ent);
void Cmd_ScopeToggle_f(edict_t *ent);
void Cmd_Setup_f(edict_t *ent);
void Cmd_SpotRep_f(edict_t *ent);
void Cmd_Store_Teleport_f(edict_t *ent);
void Cmd_Load_Teleport_f(edict_t *ent);
void randomTeleport(edict_t *ent);
void NH_SayTeam(edict_t *who, const char *msg);

//---------------------------------------------------------------------------
// Lightning (nh_lightning.cpp)
//---------------------------------------------------------------------------
void Lightning_On();
void Lightning_Off();

//---------------------------------------------------------------------------
// Menu and scoreboard (nh_menu.cpp, nh_scoreboard.cpp)
//---------------------------------------------------------------------------
void ShowNHMenu(edict_t *ent);
void EnterGame(edict_t *ent);
void NHScoreboardMessage(edict_t *ent, edict_t *killer);
