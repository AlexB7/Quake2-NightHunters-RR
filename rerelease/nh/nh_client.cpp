//===========================================================================
// nh_client.cpp
//
// Night Hunters client hooks. Everything Night Hunters changed in
// p_client.c, p_view.c and p_hud.c lives here; the base game files
// call into these functions at the matching spots (look for [NH]).
//
// Also contains safety mode (g_safety.c), MOTD (p_motd.c) and the
// model/skin handling (q_model.c).
//
// Original authors: majoon, DingBat (Bruce Rennie), BatMax (Alex Burger)
// Copyright (c), 1999 The BatCave. All Rights Reserved.
//===========================================================================

#include "../g_local.h"
#include "../m_player.h"

/*
======================================================================

PLAYER STATE

======================================================================
*/

void NH_ResetPlayerState(edict_t *ent)
{
	ClearFlashlight(ent);

	ent->isPredator = false;
	ent->SuicidePredator = false;
	ent->inWaiting = false;
	ent->isFirstConnect = false;
	ent->isObserving = false;
	ent->isChasing = false;
	ent->safety = false;
	ent->isCheating = false;
	ent->spectator_quick_switch = false;
	ent->killedMarines = 0;
	ent->lastMarineKill = 0_ms;
	ent->motd_delay = 0_ms;
	ent->ShowMOTD = 0_ms;
	ent->safety_end = 0_ms;
}

// NH players always start in spectator mode.
void NH_PreConnect(edict_t *ent)
{
	NH_ResetPlayerState(ent);

	ent->isObserving = true;
	ent->client->pers.spectator = true;
	ent->client->resp.spectator = false;
	ent->isFirstConnect = true;
}

void NH_PostConnect(edict_t *ent)
{
	ent->SuicidePredator = false;
	ent->isCheating = false;

	// Skin setup.
	checkMarineSkin(ent, ent->client->pers.userinfo);

	// Clear the flashlight
	ClearFlashlight(ent);

	// Bots can't press the flashlight key, so put them straight in.
	if (ent->svflags & SVF_BOT)
	{
		ent->isFirstConnect = false;
		Start_Play_f(ent);
	}
}

void NH_ClientConnected(edict_t *ent)
{
	char ip[MAX_INFO_VALUE] = { 0 };
	gi.Info_ValueForKey(ent->client->pers.userinfo, "ip", ip, sizeof(ip));

	char name[MAX_INFO_VALUE] = { 0 };
	gi.Info_ValueForKey(ent->client->pers.userinfo, "name", name, sizeof(name));

	gi.LocBroadcast_Print(PRINT_HIGH, "{} connected\n", name);
	gi.Com_PrintFmt("{} connected from IP address: {}\n", name, ip);
}

// Clear flashlight and free predator status
void NH_ClientDisconnect(edict_t *ent)
{
	ClearFlashlight(ent);
	ent->s.sound = 0;

	// lookForPredator will pick a new predator shortly
	NH_ResetPlayerState(ent);
}

/*
======================================================================

PERSISTANT DATA

======================================================================
*/

// If we're the predator, then we start out with the rocket launcher
// and railgun. Returns true if the predator inventory was set up.
bool NH_InitClientPersistant(edict_t *ent, gclient_t *client)
{
	if (!deathmatch->integer || !ent->isPredator)
		return false;

	initPredator(ent);

	client->pers.connected = true;
	client->pers.spawned = true;
	return true;
}

// Marine starting inventory: flares plus the init_marine_weapon.
void NH_InitMarinePersistant(edict_t *ent, gclient_t *client)
{
	if (!deathmatch->integer)
		return;

	gitem_t *flares = GetItemByIndex(IT_AMMO_FLARES);

	// Regardless of marine starting weapon we need to set the
	// number of flares for the marine.
	client->pers.max_ammo[AMMO_FLARES] = max_flares->integer;
	client->pers.inventory[IT_AMMO_FLARES] = getMaxFlares();

	gitem_t *initWeapon = flares;

	if (Q_strcasecmp(init_marine_weapon->string, "flares") != 0)
	{
		// Otherwise, determine default weapon and select that.
		gitem_t *wanted = FindItem(init_marine_weapon->string);

		if (wanted && (wanted->flags & IF_WEAPON))
		{
			initWeapon = wanted;

			// Need to add some ammo.
			if (wanted->ammo && wanted->ammo != wanted->id)
			{
				gitem_t *ammo = GetItemByIndex(wanted->ammo);
				client->pers.inventory[ammo->id] = ammo->quantity;
			}

			// Add weapon to inventory.
			client->pers.inventory[wanted->id] = max(1, client->pers.inventory[wanted->id]);
		}
	}

	// Still want the Blaster in inventory though.
	client->pers.inventory[IT_WEAPON_BLASTER] = 1;

	client->pers.weapon = initWeapon;
	client->pers.lastweapon = initWeapon;
	client->pers.selected_item = initWeapon->id;
	client->newweapon = nullptr;
}

/*
======================================================================

OBITUARIES AND SCORING

======================================================================
*/

// The original (3.20) English obituary fragments, with the
// Night Hunters predator variations.
static void NH_ObituaryText(edict_t *self, edict_t *attacker, const mod_t &mod, const char *&message, const char *&message2)
{
	bool pred = attacker->isPredator && !attacker->inWaiting;
	bool overload = pred && attacker->client && attacker->client->weapon_overload;

	message = "was killed by";
	message2 = "";

	switch (mod.id)
	{
	case MOD_BLASTER:
		message = "was blasted by";
		break;
	case MOD_SHOTGUN:
		message = "was gunned down by";
		break;
	case MOD_SSHOTGUN:
		message = "was blown away by";
		message2 = "'s super shotgun";
		break;
	case MOD_MACHINEGUN:
		message = "was machinegunned by";
		break;
	case MOD_CHAINGUN:
		message = "was cut in half by";
		message2 = "'s chaingun";
		break;
	case MOD_GRENADE:
		message = "was popped by";
		message2 = "'s grenade";
		break;
	case MOD_G_SPLASH:
		message = "was shredded by";
		message2 = "'s shrapnel";
		break;
	case MOD_ROCKET:
		if (overload)
		{
			message = "was creamed by";
			message2 = "'s overloaded impulse cannon";
		}
		else if (pred)
		{
			message = "burst over";
			message2 = "'s impulse cannon";
		}
		else
		{
			message = "ate";
			message2 = "'s rocket";
		}
		break;
	case MOD_R_SPLASH:
		if (overload)
		{
			message = "was obliterated by";
			message2 = "'s overloaded impulse cannon";
		}
		else if (pred)
		{
			message = "was smeared by";
			message2 = "'s impulse cannon";
		}
		else
		{
			message = "almost dodged";
			message2 = "'s rocket";
		}
		break;
	case MOD_HYPERBLASTER:
		message = "was melted by";
		message2 = "'s hyperblaster";
		break;
	case MOD_RAILGUN:
		message = pred ? "was sniped by" : "was railed by";
		break;
	case MOD_BFG_LASER:
		message = "saw the pretty lights from";
		message2 = "'s BFG";
		break;
	case MOD_BFG_BLAST:
		message = "was disintegrated by";
		message2 = "'s BFG blast";
		break;
	case MOD_BFG_EFFECT:
		message = "couldn't hide from";
		message2 = "'s BFG";
		break;
	case MOD_HANDGRENADE:
		message = "caught";
		message2 = "'s handgrenade";
		break;
	case MOD_HG_SPLASH:
		message = "didn't see";
		message2 = "'s handgrenade";
		break;
	case MOD_HELD_GRENADE:
		message = "feels";
		message2 = "'s pain";
		break;
	case MOD_TELEFRAG:
	case MOD_TELEFRAG_SPAWN:
		message = "tried to invade";
		message2 = "'s personal space";
		break;
	case MOD_FLARE:
		message = "gets all flared up over";
		message2 = "'s night light";
		break;
	default:
		break;
	}
}

// Suicides and deaths by the world. The point of this mod is to kill
// the pred, NOT worry about whether they killed themselves or not...
// but predators would kill themselves so they could stay predator,
// so now we punish them for that.
// Returns true if handled (the message has already been printed).
bool NH_ObituaryGeneric(edict_t *self)
{
	if (!deathmatch->integer)
		return false;

	if (self->isPredator)
		self->client->resp.score -= 2;

	self->enemy = nullptr;
	self->SuicidePredator = true;
	return true;
}

// A player killed another player. If one marine kills another, he
// loses a frag; if the predator kills a marine, he gets 1 frag. If a
// marine kills the predator, he gets 3 frags and gets to be the
// predator.
bool NH_ObituaryKill(edict_t *self, edict_t *attacker, const mod_t &mod)
{
	if (!deathmatch->integer)
		return false;

	const char *message, *message2;
	NH_ObituaryText(self, attacker, mod, message, message2);

	if (attacker->isPredator && !attacker->inWaiting)
	{
		gi.LocBroadcast_Print(PRINT_MEDIUM, "{} {} the predator{} ({}).\n",
			self->client->pers.netname, message, message2, attacker->client->pers.netname);

		gi.sound(attacker, CHAN_AUTO, gi.soundindex("misc/predscore.wav"), 1, ATTN_NONE, 0);
		self->s.sound = 0;
		attacker->client->resp.score++;
	}
	else if (!attacker->isPredator && !self->isPredator)
	{
		gi.LocBroadcast_Print(PRINT_MEDIUM, "{} killed fellow marine, {}.\n",
			attacker->client->pers.netname, self->client->pers.netname);

		self->s.sound = 0;
		attacker->killedMarines++;
		attacker->lastMarineKill = level.time;

		if (getPenalty() && attacker->killedMarines == getPenalty())
		{
			gi.LocCenter_Print(attacker, "You just received a PENALTY for that!!!\nNow everyone can see you!\n");
		}
		else
		{
			gi.LocCenter_Print(attacker, "Do NOT kill other marines!!!\nRead the console by pressing the ~\n(tilde) key!\n");
			gi.LocClient_Print(attacker, PRINT_HIGH, "\nYou're NOT supposed to kill other marines!!!\nKill the predator to become the predator!\nIf you don't get it, read the About page on\nhttps://www.fragit.net/nighthunters/\n\n");
		}

		if (attacker->killedMarines >= getMaxMarineKill())
		{
			gi.LocBroadcast_Print(PRINT_MEDIUM, "{} killed too many fellow marines. Goodbye {}!\n",
				attacker->client->pers.netname, attacker->client->pers.netname);
			stuffcmd(attacker, "disconnect\n");

			attacker->s.sound = 0;
			attacker->isPredator = false;
			return true;
		}

		attacker->client->resp.score--;
	}
	else
	{
		gi.LocBroadcast_Print(PRINT_MEDIUM, "The predator ({}) {} {}{}.\n",
			self->client->pers.netname, message, attacker->client->pers.netname, message2);
		gi.LocBroadcast_Print(PRINT_MEDIUM, "{} is now the predator!\n", attacker->client->pers.netname);
		gi.LocCenter_Print(attacker, "You will become the new predator!\n");

		// Reward the killer with 3 frags
		attacker->client->resp.score += 3;

		// Remove one frag from the predator... as to discourage
		// people from PREFERING to be a marine, since kills
		// are worth more as a marine...
		self->client->resp.score--;
	}

	return true;
}

/*
======================================================================

PLAYER DEATH

======================================================================
*/

// If waiting to be pred, doesn't matter that player just melted in the lava..
bool NH_PlayerDieStart(edict_t *self)
{
	return self->inWaiting;
}

// Drop IR goggles and shut off flashlight
void NH_PlayerDieDrops(edict_t *self)
{
	if (!deathmatch->integer)
		return;

	if (getIREffectTime())
		deadDropIRgoggles(self);

	ClearFlashlight(self);
	ClearOverload(self);
}

// Show the scoreboard on death, but not when the kill ended the
// match (the intermission shows it), to avoid scoreboard overflows.
bool NH_PlayerDieShowScores(edict_t *attacker)
{
	if (!attacker || !attacker->client)
		return false;

	return !fraglimit->integer || attacker->client->resp.score < fraglimit->integer;
}

// Predator death growl and hand-over of the predator role.
// Returns true if the predator sound replaced the normal one.
bool NH_PlayerDieSounds(edict_t *self, edict_t *attacker, bool gibbed)
{
	if (!deathmatch->integer || !self->isPredator || (attacker && attacker->inWaiting))
		return false;

	gi.sound(self, CHAN_VOICE, gi.soundindex(G_Fmt("predator/growl{}.wav", irandom(1, 3)).data()), 1, ATTN_NORM, 0);

	if (!self->SuicidePredator)
	{
		self->isPredator = false;

		// New predator switch. If the killer isn't a player,
		// lookForPredator picks a random one shortly.
		if (attacker && attacker->client && attacker != self)
		{
			// If attacker is dead, put them into the server first.
			if (gibbed && attacker->deadflag)
				PutClientInServer(attacker);

			switchPredator(attacker);
		}
	}

	return true;
}

void NH_PlayerDieEnd(edict_t *self)
{
	if (!deathmatch->integer)
		return;

	if (self->client->resp.score < getMinScore())
	{
		gi.LocBroadcast_Print(PRINT_MEDIUM, "{}'s score is below {}. Goodbye {}!\n",
			self->client->pers.netname, getMinScore(), self->client->pers.netname);
		stuffcmd(self, "disconnect\n");
	}
}

/*
======================================================================

SPECTATOR (OBSERVER) MODE

======================================================================
*/

// Make sure user isn't inWaiting when trying to switch to spectator
// mode. Returns false to cancel the switch.
bool NH_SpectatorRespawnCheck(edict_t *ent)
{
	if (ent->client->pers.spectator && ent->inWaiting)
	{
		ent->client->pers.spectator = false;
		ent->isObserving = false;
		return false;
	}

	ent->isObserving = false;
	return true;
}

void NH_SpectatorRespawnDone(edict_t *ent)
{
	if (ent->client->pers.spectator)
	{
		gi.LocBroadcast_Print(PRINT_HIGH, "{} has moved to the sidelines\n", ent->client->pers.netname);
		ent->isObserving = true;

		// Apply any spectator penalties
		applyObservePenalties(ent);

		if (ent->isFirstConnect)
		{
			// Display MOTD
			ShowMOTD(ent);
			ent->isFirstConnect = false;
		}
	}
	else
	{
		gi.LocBroadcast_Print(PRINT_HIGH, "{} joined the hunt\n", ent->client->pers.netname);
		ent->isObserving = false;
		ent->isFirstConnect = false;
		ent->ShowMOTD = 0_ms;
	}

	ClearFlashlight(ent);
}

/*
======================================================================

CLIENT THINK

======================================================================
*/

// Predator "switch" freeze period. Called before pmove.
void NH_ClientThinkMove(edict_t *ent, usercmd_t *ucmd)
{
	if (!ent->isPredator || !ent->inWaiting)
		return;

	ent->velocity = {};

	// Very important. Turn off prediction when "freezing" someone.
	ent->client->ps.pmove.pm_flags |= PMF_NO_POSITIONAL_PREDICTION;

	// Clear client commands.
	ucmd->forwardmove = 0;
	ucmd->sidemove = 0;
	ucmd->buttons &= ~(BUTTON_JUMP | BUTTON_CROUCH);
}

// Of course, the predator isn't human, so he has more
// running/jumping strength. Called after pmove.
void NH_ClientThinkVelocity(edict_t *ent)
{
	if (!ent->isPredator)
		return;

	if (ent->inWaiting)
		ent->velocity = {};
	else
		ent->velocity *= (0.1275f / 0.125f);
}

// "Attacking" while spectating with the MOTD up closes the MOTD
// (which brings up the menu). Returns true if handled.
bool NH_ClientThinkAttack(edict_t *ent)
{
	if (ent->ShowMOTD > level.time)
	{
		ClearMOTD(ent);
		return true;
	}

	return false;
}

void NH_ClientThinkEnd(edict_t *ent)
{
	if (!deathmatch->integer)
		return;

	gclient_t *client = ent->client;

	// This gives the predator 1 rocket/slug and 10 health every 10 seconds
	if (level.nh_last_boost <= level.time && ent->isPredator && !ent->inWaiting && !ent->deadflag)
	{
		ent->health = min(ent->health + 10, 200);

		if (client->pers.inventory[IT_AMMO_ROCKETS] < client->pers.max_ammo[AMMO_ROCKETS])
			client->pers.inventory[IT_AMMO_ROCKETS]++;

		if (client->pers.inventory[IT_AMMO_SLUGS] < client->pers.max_ammo[AMMO_SLUGS])
			client->pers.inventory[IT_AMMO_SLUGS]++;

		level.nh_last_boost = level.time + 10_sec;
	}

	// If the last time the player killed another marine was more than
	// maxtime seconds ago, reset the marine kill count.
	if (ent->killedMarines && (level.time - ent->lastMarineKill) > gtime_t::from_sec(getMaxTime()))
		ent->killedMarines = 0;

	NH_PredatorCountdown(ent);

	if (ent->motd_delay && level.time >= ent->motd_delay)
	{
		ent->motd_delay = 0_ms;
		if (ent->isObserving)
			ShowMOTD(ent);
	}
}

/*
======================================================================

SERVER FRAME

======================================================================
*/

// Switch between playing and observing. Returns true if the
// switch should happen now.
bool NH_BeginServerFrameSpectator(edict_t *ent)
{
	gclient_t *client = ent->client;

	if (!(ent->spectator_quick_switch || (level.time - client->respawn_time) >= 5_sec))
		return false;

	ent->spectator_quick_switch = false;
	return true;
}

// Dead player: also, if you are the predator, respawn automatically.
// Returns true if the player may respawn now (ignoring buttons).
bool NH_BeginServerFrameDead(edict_t *ent)
{
	return ent->isPredator && !ent->inWaiting;
}

// Server enforced max rate.
void NH_BeginServerFrameEnd(edict_t *ent)
{
	if (!deathmatch->integer || getMaxRate() <= 0)
		return;

	char rate[MAX_INFO_VALUE] = { 0 };
	gi.Info_ValueForKey(ent->client->pers.userinfo, "rate", rate, sizeof(rate));

	if (atoi(rate) > maxrate->value)
	{
		gi.LocClient_Print(ent, PRINT_HIGH, "\nServer enforcing max rate of {}\n", maxrate->string);
		stuffcmd(ent, G_Fmt("rate {}\n", maxrate->string).data());
	}
}

void NH_ClientEndServerFrame(edict_t *ent)
{
	if (!deathmatch->integer)
		return;

	// Menu will be displayed after MOTD expires.
	// Don't do it if the menu is already up.
	if (ent->isObserving && !ent->client->menu && ent->ShowMOTD && level.time >= ent->ShowMOTD)
	{
		ent->ShowMOTD = 0_ms;
		ShowNHMenu(ent);
	}

	// Client IR goggle effects.
	G_SetIREffects(ent);

	if (ent->client->chase_target)
	{
		float fov = ent->client->chase_target->client->ps.fov;

		if (fov < 1 || fov > 160)
			ent->client->ps.fov = 90;
		else
			ent->client->ps.fov = fov;
	}
}

// If the client is a marine and is attempting to use FOV lower than
// 90, then set it to 90. Exception is IR goggles.
void NH_UserinfoFov(edict_t *ent)
{
	if (!deathmatch->integer)
		return;

	if (ent->client->ps.fov < 90 && ent->client->nh_ir_time <= level.time && !ent->isPredator)
		ent->client->ps.fov = 90;
}

/*
======================================================================

HUD STATS

======================================================================
*/

void NH_SetStats(edict_t *ent)
{
	if (!deathmatch->integer)
		return;

	gclient_t *client = ent->client;
	auto &stats = client->ps.stats;

	// Overload icon for predator.
	if (ent->isPredator && enable_predator_overload->integer && client->weapon_overload &&
		client->pers.weapon && client->pers.weapon->id == IT_WEAPON_RLAUNCHER)
		stats[STAT_AMMO_ICON] = gi.imageindex("h_over");

	// IR goggles timer.
	if (!stats[STAT_TIMER_ICON] && client->nh_ir_time > level.time)
	{
		stats[STAT_TIMER_ICON] = gi.imageindex("nhir");
		stats[STAT_TIMER] = (int16_t) ceil((client->nh_ir_time - level.time).seconds());
	}

	// MOTD layout.
	if (ent->ShowMOTD > level.time)
		stats[STAT_LAYOUTS] |= LAYOUTS_LAYOUT;

	// Player icon
	stats[STAT_NH_PREDATOR] = gi.imageindex(ent->isPredator ? "h_pred" : "h_marine");

	// Teleport panic timer and teleport shots.
	stats[STAT_NH_TELEPORT] = 0;
	stats[STAT_NH_PANIC] = 0;

	if (ent->isPredator)
	{
		if (client->teleport_panic_end > level.time && !client->teleport_stored)
			stats[STAT_NH_PANIC] = (int16_t) ceil((client->teleport_panic_end - level.time).seconds());

		stats[STAT_NH_TELEPORT] = client->pers.teleport_shots;
	}

	// Flashlight
	stats[STAT_NH_FLASHLIGHT] = ent->flashlight ? gi.imageindex("nhflash") : 0;

	// Overload (the original showed this through the ammo icon)
	stats[STAT_NH_OVERLOAD] = 0;

	// Safety mode.
	if (ent->safety && ent->safety_end < level.time)
		clearSafetyMode(ent);
	stats[STAT_NH_SAFETY] = ent->safety ? 1 : 0;

	// Predator start countdown.
	if (ent->isPredator && ent->inWaiting && level.nh_be_pred_time > level.time)
	{
		stats[STAT_NH_COUNT] = 1;
		stats[STAT_NH_COUNT_TIME] = (int16_t) ceil((level.nh_be_pred_time - level.time).seconds());
	}
	else
		stats[STAT_NH_COUNT] = 0;
}

void NH_SetSpectatorStats(edict_t *ent)
{
	if (!deathmatch->integer)
		return;

	gclient_t *cl = ent->client;

	if (ent->ShowMOTD > level.time)
		cl->ps.stats[STAT_LAYOUTS] |= LAYOUTS_LAYOUT;

	if (!cl->chase_target || !cl->chase_target->inuse)
	{
		cl->ps.stats[STAT_NH_FLASHLIGHT] = 0;
		cl->ps.stats[STAT_NH_OVERLOAD] = 0;
	}
}

/*
======================================================================

EFFECTS AND SOUNDS

======================================================================
*/

void NH_SetClientEffects(edict_t *ent)
{
	if (!deathmatch->integer)
		return;

	// show cheaters!!!
	if (ent->isCheating)
	{
		ent->s.effects |= EF_COLOR_SHELL;
		ent->s.renderfx |= (RF_SHELL_RED | RF_SHELL_GREEN | RF_SHELL_BLUE);
	}

	// Safety mode.
	if (ent->safety)
	{
		ent->s.effects |= EF_COLOR_SHELL;

		if (!ent->isPredator)
			ent->s.renderfx |= RF_SHELL_RED;
	}
	// Bad players handicap
	else if (!ent->isPredator && getPenalty() > 0 && ent->killedMarines >= getPenalty())
	{
		ent->s.effects |= EF_COLOR_SHELL;
		ent->s.renderfx |= RF_FULLBRIGHT;
	}
}

// Let's have the predator have his own falling sounds, and no
// falling damage. Returns true if handled.
bool NH_FallingSounds(edict_t *ent, float delta, int &damage)
{
	if (!deathmatch->integer || !ent->isPredator)
		return false;

	ent->s.event = EV_NONE;
	gi.sound(ent, CHAN_VOICE, gi.soundindex(delta >= 55 ? "predator/growl_25.wav" : "predator/growl_50.wav"), 1, ATTN_NORM, 0);
	damage = 0;
	return true;
}

// Predator pain growls. l is the index into the standard pain
// sound list (0-1 = 25, 2-3 = 50, 4-5 = 75, 6-7 = 100).
const char *NH_PainSound(edict_t *ent, int l)
{
	if (!deathmatch->integer || !ent->isPredator)
		return nullptr;

	static const char *growls[] = {
		"predator/growl_25.wav",
		"predator/growl_50.wav",
		"predator/growl_75.wav",
		"predator/growl_100.wav"
	};

	return growls[(l >> 1) & 3];
}

/*
======================================================================

SAFETY MODE

Original Author: Bruce Rennie (DingBat)

======================================================================
*/

void setSafetyMode(edict_t *ent)
{
	if (!deathmatch->integer)
		return;

	// Predator and marines may have separate safety modes
	if (ent->isPredator)
	{
		if (getPredatorSafetyTime() <= 0 || !enable_predator_safety->integer)
			return;

		ent->safety_end = level.time + gtime_t::from_sec(getPredatorSafetyTime());
	}
	else
	{
		if (getMarineSafetyTime() <= 0 || !enable_marine_safety->integer)
			return;

		ent->safety_end = level.time + gtime_t::from_sec(getMarineSafetyTime());
	}

	// Make player invulnerable
	ent->takedamage = false;

	ent->client->ps.stats[STAT_NH_SAFETY] = 1;
	ent->safety = true;
}

void clearSafetyMode(edict_t *ent)
{
	if (!ent->safety)
		return;

	if (ent->isPredator)
	{
		if (getPredatorSafetyTime() <= 0)
			return;
	}
	else
	{
		if (getMarineSafetyTime() <= 0)
			return;
	}

	ent->takedamage = true;
	ent->safety = false;
	ent->client->ps.stats[STAT_NH_SAFETY] = 0;
}

/*
======================================================================

MESSAGE OF THE DAY

Originally coded by: BatMax and DingBat

======================================================================
*/

// Open a Night Hunters text file (motd.txt / info.txt) from the
// mod folder.
FILE *NH_OpenModFile(const char *name)
{
	cvar_t *game_cvar = gi.cvar("game", "", CVAR_NOFLAGS);
	const char *dirs[] = { game_cvar->string, NH_GAMEDIR };

	for (const char *dir : dirs)
	{
		if (!dir || !*dir)
			continue;

		if (FILE *f = fopen(G_Fmt("{}/{}", dir, name).data(), "r"))
			return f;
	}

	return nullptr;
}

void ShowMOTD(edict_t *ent)
{
	std::string layout;
	char line[128];
	int y = 16;

	if (FILE *motd_file = NH_OpenModFile("motd.txt"))
	{
		// like the original, the first line of the file is skipped
		if (!fgets(line, sizeof(line), motd_file))
			line[0] = '\0';

		for (int i = 0; i < 20 && fgets(line, sizeof(line), motd_file); i++, y += 8)
		{
			// strip line ends and quotes (they would break the layout)
			std::string text;
			for (const char *c = line; *c; c++)
				if (*c != '\r' && *c != '\n' && *c != '"')
					text += *c;

			layout += G_Fmt("xv 0 yv {} string \"{}\" ", y, text).data();
		}

		fclose(motd_file);
	}
	else
	{
		layout = G_Fmt("xv 0 yv 16 string2 \"Night Hunters {}\" ", NHVER).data();
	}

	gi.WriteByte(svc_layout);
	gi.WriteString(layout.c_str());
	gi.unicast(ent, true);

	ent->ShowMOTD = level.time + gtime_t::from_sec(getMotdTime());
}

// Closing the MOTD early brings up the menu next frame.
void ClearMOTD(edict_t *ent)
{
	ent->ShowMOTD = level.time;
}

/*
======================================================================

MODELS AND SKINS

Original author: DingBat

======================================================================
*/

static std::string predatorModel;
static std::string predatorSkin;
static std::string marineSkin;

constexpr size_t SKINLEN = 64;

static void setLivePredatorSkin(const char *model, const char *skin)
{
	if (!model || !*model || !skin || !*skin || (strlen(model) + strlen(skin)) > SKINLEN)
	{
		// Some weird model or skin values. Use the defaults.
		predatorSkin = G_Fmt("{}/{}", DEFAULT_PREDATOR_MODEL, DEFAULT_PREDATOR_SKIN).data();
		predatorModel = DEFAULT_PREDATOR_MODEL;
	}
	else
	{
		predatorSkin = G_Fmt("{}/{}", model, skin).data();
		predatorModel = model;
	}
}

const char *getLivePredatorSkin()
{
	return predatorSkin.c_str();
}

static void setDefaultMarineSkin()
{
	// Just in case the predator uses the marine model.
	if (predatorModel == getMarineModel())
	{
		if (!strcmp(getMarineModel(), "male"))
			marineSkin = "female/jungle";
		else
			marineSkin = "male/nightops";
	}
	else
		marineSkin = G_Fmt("{}/{}", getMarineModel(), getMarineSkin()).data();
}

void initSkins()
{
	setLivePredatorSkin(getPredatorModel(), getPredatorSkin());
	setDefaultMarineSkin();
}

// The rerelease replaces pers.netname with an encoded "##P<n>" token
// (the client fills in the name), so take the real name from userinfo.
std::string NH_PlayerName(edict_t *ent)
{
	char name[MAX_INFO_VALUE] = { 0 };

	if (!gi.Info_ValueForKey(ent->client->pers.userinfo, "name", name, sizeof(name)))
		return ent->client->pers.netname;

	return name;
}

void setPlayerSkin(edict_t *ent, const char *skin)
{
	int playernum = ent - g_edicts - 1;

	char dogtag[MAX_INFO_VALUE] = { 0 };
	gi.Info_ValueForKey(ent->client->pers.userinfo, "dogtag", dogtag, sizeof(dogtag));

	gi.configstring(CS_PLAYERSKINS + playernum, G_Fmt("{}\\{}\\{}", NH_PlayerName(ent).c_str(), skin, dogtag).data());
}

// Marines may not use the predator model.
void checkMarineSkin(edict_t *ent, const char *userinfo)
{
	char value[MAX_INFO_VALUE] = { 0 };
	gi.Info_ValueForKey(userinfo, "skin", value, sizeof(value));

	const char *slash = strchr(value, '/');

	if (!marine_allow_custom->integer || !slash)
	{
		setPlayerSkin(ent, marineSkin.c_str());
		return;
	}

	std::string model(value, slash - value);

	// Do NOT use predator_model->value. This may not be the
	// current default predator skin. Use predatorModel.
	if (Q_strcasecmp(model.c_str(), predatorModel.c_str()) == 0)
		setPlayerSkin(ent, marineSkin.c_str());
	else
		setPlayerSkin(ent, value); // Skin as specified by user.
}
