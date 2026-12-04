//===========================================================================
// nh_flashlight.cpp
//
// Flashlight, player glow/translucency and the info computer.
// Originally coded by majoon.
//
// Copyright (c), 1999 The BatCave. All Rights Reserved.
//===========================================================================

#include "../g_local.h"

/*---------------------------------------------
  FlashlightThink

  Updates the light's position, angle, and shape.
  <self> is the flashlight entity
---------------------------------------------*/
THINK(FlashlightThink) (edict_t *self) -> void
{
	edict_t *owner = self->owner;

	if (!owner || !owner->inuse || !owner->client || owner->flashlight != self)
	{
		if (owner && owner->flashlight == self)
			owner->flashlight = nullptr;
		G_FreeEdict(self);
		return;
	}

	vec3_t forward, right, up;
	AngleVectors(owner->client->v_angle, forward, right, up);

	vec3_t start = G_ProjectSource(owner->s.origin, { 24, 6, (float) owner->viewheight - 7 }, forward, right);
	vec3_t end = start + (forward * 8192);

	trace_t tr = gi.traceline(start, end, owner, CONTENTS_SOLID | CONTENTS_MONSTER | CONTENTS_DEADMONSTER | CONTENTS_PLAYER);

	if (tr.fraction != 1)
		tr.endpos = tr.endpos - (forward * 4);

	if (tr.ent && ((tr.ent->svflags & SVF_MONSTER) || tr.ent->client))
	{
		if (tr.ent->takedamage && tr.ent != owner)
			self->s.skinnum = 1;
	}
	else
		self->s.skinnum = 0;

	self->s.angles = vectoangles(tr.plane.normal);
	self->s.origin = tr.endpos;

	gi.linkentity(self);
	self->nextthink = level.time + 100_ms;
}

// This one clears the flashlight
void ClearFlashlight(edict_t *self)
{
	edict_t *fl = self->flashlight;

	if (!fl)
		return;

	// only free it if it really is our flashlight
	if (fl->inuse && fl->owner == self && fl->classname && !strcmp(fl->classname, "flashlight"))
		G_FreeEdict(fl);

	self->flashlight = nullptr;
}

/*----------------------------------------
  SP_Flashlight

  Create/remove the flashlight entity
-----------------------------------------*/
void SP_Flashlight(edict_t *self)
{
	// Spectators
	if (self->inWaiting || self->isObserving)
		return;

	// Also don't allow this if dead.
	if (self->deadflag)
		return;

	if (self->flashlight)
	{
		ClearFlashlight(self);

		if (!self->isPredator)
			gi.sound(self, CHAN_VOICE, gi.soundindex("world/spark1.wav"), 1, ATTN_NORM, 0);

		return;
	}

	if (!self->isPredator)
		gi.sound(self, CHAN_VOICE, gi.soundindex("world/spark3.wav"), 1, ATTN_NORM, 0);

	vec3_t forward, right;
	AngleVectors(self->client->v_angle, forward, right, nullptr);

	edict_t *fl = G_Spawn();
	fl->owner = self;
	fl->movetype = MOVETYPE_NOCLIP;
	fl->solid = SOLID_NOT;
	fl->classname = "flashlight";
	fl->s.origin = G_ProjectSource(self->s.origin, { 100, 0, 0 }, forward, right);
	fl->s.modelindex = gi.modelindex("sprites/s_bubble.sp2");
	fl->s.skinnum = 0;

	if (self->isPredator)
		fl->s.effects = EF_FLAG2;
	else
		fl->s.effects |= EF_BFG;

	fl->s.renderfx |= RF_TRANSLUCENT | RF_FULLBRIGHT;

	fl->think = FlashlightThink;
	fl->nextthink = level.time + 100_ms;

	self->flashlight = fl;
}

// The player will glow a tad if he's using the flashlight, as to
// not give an unfair advantage! Or, the predator is partially
// transparent and does NOT glow when using the flashlight (or, in
// his case, the light scope).
void playerEffects(edict_t *player)
{
	if (!deathmatch->integer)
		return;

	if (player->flashlight && !player->isPredator)
		player->s.effects = EF_FLAG1;

	if (player->isPredator)
		player->s.renderfx = (player->s.renderfx & RF_STAIR_STEP) | RF_TRANSLUCENT;
}

/*
==================
Cmd_ShowInfo_f

Display the info computer.
==================
*/
void Cmd_ShowInfo_f(edict_t *ent)
{
	ent->client->showinventory = false;
	ent->client->showscores = false;

	gi.WriteByte(svc_layout);
	gi.WriteString("xv 32 yv 8 picn help ");
	gi.unicast(ent, true);
}
