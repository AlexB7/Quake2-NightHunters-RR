//===========================================================================
// nh_predator.cpp
//
// Predator functions.
//
// Original author: DingBat
// Copyright (c), 1999 The BatCave. All Rights Reserved.
//===========================================================================

#include "../g_local.h"
#include "../m_player.h"

static int countPlayers(edict_t *exclude)
{
	int count = 0;

	for (uint32_t i = 1; i <= game.maxclients; i++)
	{
		edict_t *tmp = &g_edicts[i];

		if (tmp->inuse && tmp->client && !tmp->isObserving && tmp != exclude)
			count++;
	}

	return count;
}

static edict_t *getPlayer(int num, edict_t *exclude)
{
	int found = 0;

	for (uint32_t i = 1; i <= game.maxclients; i++)
	{
		edict_t *tmp = &g_edicts[i];

		if (tmp->inuse && tmp->client && !tmp->isObserving && tmp != exclude)
		{
			found++;

			if (found == num)
				return tmp;
		}
	}

	return nullptr;
}

void quitPredator(edict_t *ent)
{
	if (!ent->isPredator)
		return;

	ent->isPredator = false;
	ent->inWaiting = false;
	randomPredator(ent);
}

void randomPredator(edict_t *exclude)
{
	int count = countPlayers(exclude);

	// No error if count = 0. Just continue.
	if (count == 0)
		return;

	edict_t *player = getPlayer(nhrand(1, count), exclude);

	if (player)
		switchPredator(player);
}

/*
===================
lookForPredator

Looks to see if there is a predator, every few seconds.
===================
*/
void lookForPredator(edict_t *exclude)
{
	for (uint32_t i = 1; i <= game.maxclients; i++)
	{
		edict_t *tmp = &g_edicts[i];

		if (tmp->inuse && tmp->client && !tmp->isObserving && tmp->isPredator)
			return;
	}

	randomPredator(nullptr);
}

void initPredator(edict_t *ent)
{
	gclient_t *client = ent->client;

	client->pers.max_ammo[AMMO_ROCKETS] = predator_max_rockets->integer;
	client->pers.max_ammo[AMMO_SLUGS] = predator_max_slugs->integer;

	client->pers.inventory[IT_AMMO_ROCKETS] = predator_start_rockets->integer;
	client->pers.inventory[IT_AMMO_SLUGS] = predator_start_slugs->integer;

	// Predator starts with rail gun and rocket launcher
	client->pers.inventory[IT_WEAPON_RAILGUN] = 1;
	client->pers.inventory[IT_WEAPON_RLAUNCHER] = 1;

	client->pers.selected_item = IT_WEAPON_RLAUNCHER;
	client->pers.weapon = GetItemByIndex(IT_WEAPON_RLAUNCHER);
	client->pers.lastweapon = client->pers.weapon;

	// Note! Order is important here.
	client->pers.max_health = predator_start_health->integer;
	client->pers.health = predator_start_health->integer;
	ent->health = predator_start_health->integer;

	// Suicide penalty: half health
	if (ent->SuicidePredator)
	{
		client->pers.health = client->pers.health / 2;
		ent->health = client->pers.health;
	}

	client->pers.connected = true;

	// Pred teleport.
	client->pers.teleport_shots = getMaxTeleportShots();
	client->teleport_stored = false;

	// Suicide flag.
	ent->SuicidePredator = false;
}

// Switch player to predator. The player is frozen while the
// countdown runs; startPredator finishes the job.
void switchPredator(edict_t *ent)
{
	if (!ent || !ent->client)
		return;

	// Switching player to predator.
	ent->isPredator = true;

	// reset countdown temp variables
	level.nh_be_pred_temp1 = false;
	level.nh_be_pred_temp2 = false;
	level.nh_be_pred_temp3 = false;

	ent->client->ps.gunframe = 0;
	ent->client->ps.gunindex = 0;

	// Remove powerups so their effects disappear.
	ent->client->quad_time = 0_ms;
	ent->client->invincible_time = 0_ms;
	ent->client->breather_time = 0_ms;
	ent->client->enviro_time = 0_ms;
	ent->client->nh_ir_time = 0_ms;

	// Reset fov.
	char fov[MAX_INFO_VALUE] = { 0 };
	gi.Info_ValueForKey(ent->client->pers.userinfo, "fov", fov, sizeof(fov));
	ent->client->ps.fov = clamp((float) atoi(fov), 1.f, 160.f);

	// Don't let them take any damage.
	ent->takedamage = false;

	// Start countdown.
	level.nh_be_pred_time = level.time + 5_sec;

	// Predator is now waiting for countdown to finish.
	ent->inWaiting = true;
}

// Initialize predator.
void startPredator(edict_t *ent)
{
	// First, let's clear the inventory
	ent->client->pers.inventory.fill(0);

	// Then set up inventory.
	initPredator(ent);

	ent->client->newweapon = ent->client->pers.weapon;

	// Force weapon up.
	ChangeWeapon(ent);

	// Movement
	ent->client->ps.pmove.pm_type = PM_NORMAL;
	ent->client->ps.pmove.pm_flags &= ~PMF_NO_POSITIONAL_PREDICTION;
	ent->movetype = MOVETYPE_WALK;
	ent->deadflag = false;

	// No longer waiting to be predator.
	ent->inWaiting = false;

	// Set predator skin.
	setPlayerSkin(ent, getLivePredatorSkin());

	// Hud icon.
	ent->client->ps.stats[STAT_NH_PREDATOR] = gi.imageindex("h_pred");

	PutClientInServer(ent); // to prevent bug of dead head on respawn

	// Play teleport sound.
	gi.sound(ent, CHAN_VOICE, gi.soundindex("misc/tele1.wav"), 1, ATTN_NORM, 0);

	// Start them with their flashlight off.
	ClearFlashlight(ent);

	// Set up the teleporter panic mode.
	ent->client->teleport_panic_end = level.time + gtime_t::from_sec(getPanicTime());

	// Start them in safety mode.
	// Set damage to yes, in case safety mode is off
	ent->takedamage = true;
	setSafetyMode(ent);
}

/*
===================
NH_PredatorCountdown

The new predator countdown: change skin, flip off the marines,
announce, then start the predator. Called from ClientThink.
===================
*/
void NH_PredatorCountdown(edict_t *ent)
{
	if (!ent->isPredator || !ent->inWaiting || !level.nh_be_pred_time)
		return;

	gtime_t remaining = level.nh_be_pred_time - level.time;

	if (remaining > 0_ms)
	{
		if (remaining <= 4_sec && !level.nh_be_pred_temp1)
			level.nh_be_pred_temp1 = true;

		// 3 seconds left: switch to pred model, flip off the marines
		if (remaining <= 3_sec && !level.nh_be_pred_temp2)
		{
			setPlayerSkin(ent, getLivePredatorSkin());

			ent->client->anim_priority = ANIM_WAVE;
			ent->s.frame = FRAME_flip01 - 1;
			ent->client->anim_end = FRAME_flip12;
			ent->client->anim_time = 0_ms;

			gi.sound(ent, CHAN_VOICE, gi.soundindex("world/bigpump.wav"), 1, ATTN_NORM, 0);

			level.nh_be_pred_temp2 = true;
		}

		// 2 seconds left: "you are the new predator" voice
		if (remaining <= 2_sec && !level.nh_be_pred_temp3)
		{
			level.nh_be_pred_temp3 = true;
			gi.sound(ent, CHAN_VOICE, gi.soundindex("misc/newpred.wav"), 1, ATTN_STATIC, 0);
		}

		return;
	}

	level.nh_be_pred_time = 0_ms;

	// New predator switch
	startPredator(ent);
}
