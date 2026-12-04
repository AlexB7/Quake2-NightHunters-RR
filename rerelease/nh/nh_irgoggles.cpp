//===========================================================================
// nh_irgoggles.cpp
//
// IR goggles. Quad damage and invulnerability are replaced by IR
// goggles that zoom the marine's view and flash a spark on every
// player in sight.
//
// Originally coded by DingBat, based on a tutorial developed by Decker.
// Copyright (c), 1999 The BatCave. All Rights Reserved.
//===========================================================================

#include "../g_local.h"

// We need to know whether the player was carrying the quad or the
// invuln for the death drop.
static gitem_t *IR_type_dropped;

void Use_IRgoggles(edict_t *ent, gitem_t *item)
{
	IR_type_dropped = item;
	ent->client->pers.inventory[item->id]--;

	// For marines, set fov to cvar.
	if (!ent->isPredator)
		ent->client->ps.fov = (float) getIRMarineFOV();

	gtime_t duration = gtime_t::from_sec(getIREffectTime());

	if (ent->client->nh_ir_time > level.time)
		ent->client->nh_ir_time += duration;
	else
		ent->client->nh_ir_time = level.time + duration;
}

// Send a tiny flash at every other live player's origin, only to
// the viewer. TE_WELDING_SPARKS is the only temp entity that gives
// a somewhat proper flash of light.
static void IR_FlashPlayers(edict_t *ent, edict_t *skip)
{
	for (uint32_t j = 1; j <= game.maxclients; j++)
	{
		edict_t *ent2 = &g_edicts[j];

		if (!ent2->inuse || ent2 == ent || ent2 == skip)
			continue;
		if (ent2->isObserving || ent2->deadflag)
			continue;

		gi.WriteByte(svc_temp_entity);
		gi.WriteByte(TE_WELDING_SPARKS);
		gi.WriteByte(1);						// number of pixels; we need very very few!
		gi.WritePosition(ent2->s.origin);		// origin of light
		gi.WriteDir(ent2->movedir);				// not relevant
		gi.WriteByte(0);						// color index for pixels

		// Don't make it reliable, it isn't so important
		gi.unicast(ent, false);
	}
}

void G_SetIREffects(edict_t *ent)
{
	// The original ran at 10 frames a second; keep the same rate
	// of sparks at the rerelease's higher tick rate.
	bool flash_frame = (level.time.milliseconds() % 100) < gi.frame_time_ms;

	// Is this player's IR goggles active? Also set for players in
	// observe mode.
	if (ent->client->nh_ir_time > level.time || (ent->isObserving && !ent->client->chase_target))
	{
		if (flash_frame)
			IR_FlashPlayers(ent, nullptr);
	}
	else if (!ent->isPredator)
	{
		// Reset marine fov.
		char fov[MAX_INFO_VALUE] = { 0 };
		gi.Info_ValueForKey(ent->client->pers.userinfo, "fov", fov, sizeof(fov));

		if (atoi(fov) >= 90)
			ent->client->ps.fov = (float) min(atoi(fov), 160);
		else
			ent->client->ps.fov = 90;
	}

	// For setting IR when chasing a person who has IR.
	edict_t *target = ent->client->chase_target;

	if (target && target->client && target->client->nh_ir_time > level.time)
	{
		if (!ent->isPredator && !ent->isObserving)
			ent->client->ps.fov = (float) getIRMarineFOV();

		if (flash_frame)
			IR_FlashPlayers(ent, target);
	}
}

void deadDropIRgoggles(edict_t *self)
{
	// Are we in the middle of using the IR goggles?
	if (self->client->nh_ir_time <= level.time || !IR_type_dropped)
		return;

	edict_t *drop = Drop_Item(self, IR_type_dropped);
	drop->spawnflags |= SPAWNFLAG_ITEM_DROPPED_PLAYER;
	drop->spawnflags &= ~SPAWNFLAG_ITEM_DROPPED;
	drop->svflags &= ~SVF_INSTANCED;

	self->client->nh_ir_time = 0_ms;
}
