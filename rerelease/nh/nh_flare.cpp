//===========================================================================
// nh_flare.cpp
//
// Marine flares.
// Originally coded by DingBat.
//
// Copyright (c), 1999 The BatCave. All Rights Reserved.
//===========================================================================

#include "../g_local.h"

// same values as the hand grenade spawnflags in g_weapon.cpp
constexpr spawnflags_t SPAWNFLAG_GRENADE_HAND = 1_spawnflag;
constexpr spawnflags_t SPAWNFLAG_GRENADE_HELD = 2_spawnflag;

void G_RemoveAmmo(edict_t *ent, int32_t quantity);
void P_ProjectSource(edict_t *ent, const vec3_t &angles, vec3_t distance, vec3_t &result_start, vec3_t &result_dir);
void Throw_Generic(edict_t *ent, int FRAME_FIRE_LAST, int FRAME_IDLE_LAST, int FRAME_PRIME_SOUND,
					const char *prime_sound,
					int FRAME_THROW_HOLD, int FRAME_THROW_FIRE, const int *pause_frames, int EXPLODE,
					const char *primed_sound,
					void (*fire)(edict_t *ent, bool held), bool extra_idle_frame);

static void Flare_Sparks(edict_t *ent, int count)
{
	gi.WriteByte(svc_temp_entity);
	gi.WriteByte(TE_WELDING_SPARKS);
	gi.WriteByte(count);
	gi.WritePosition(ent->s.origin);
	gi.WriteDir(vec3_t { 0, -1, 0 });
	gi.WriteByte(1);
	gi.multicast(ent->s.origin, MULTICAST_PVS, false);
}

THINK(Flare_End) (edict_t *ent) -> void
{
	Flare_Sparks(ent, 100);

	// Simple cleanup. Flare disappears.
	G_FreeEdict(ent);
}

// Lower the intensity of the flare as it burns out.
THINK(Flare_Burnout) (edict_t *ent) -> void
{
	ent->count--;

	if (ent->count <= 0)
	{
		if (ent->s.effects & EF_BFG)
		{
			ent->s.renderfx = RF_SHELL_RED;
			ent->s.effects &= ~EF_BFG;
			ent->s.effects |= EF_BLASTER;

			ent->count = getFlareDimTime() * 10;
		}
		else if (ent->s.effects & EF_BLASTER)
		{
			ent->s.effects &= ~EF_BLASTER;

			ent->count = getFlareDieTime() * 10;
		}
		else
		{
			ent->think = Flare_End;
		}
	}

	ent->nextthink = level.time + 1_sec;

	Flare_Sparks(ent, 10);

	gi.linkentity(ent);
}

DIE(Flare_Die) (edict_t *self, edict_t *inflictor, edict_t *attacker, int damage, const vec3_t &point, const mod_t &mod) -> void
{
	Flare_Sparks(self, 100);

	// Simple cleanup. Flare disappears.
	G_FreeEdict(self);
}

// If you hit an enemy with the flare, it does damage.
// Enemy must be player or a monster. Otherwise, nothing happens.
static void Flare_Explode(edict_t *ent)
{
	if (ent->owner && ent->owner->client)
		PlayerNoise(ent->owner, ent->s.origin, PNOISE_IMPACT);

	if (ent->enemy->client || (ent->enemy->svflags & SVF_MONSTER))
	{
		vec3_t v = ent->enemy->s.origin + ((ent->enemy->mins + ent->enemy->maxs) * 0.5f);
		v = ent->s.origin - v;
		float points = ent->dmg - 0.5f * v.length();
		vec3_t dir = ent->enemy->s.origin - ent->s.origin;

		T_Damage(ent->enemy, ent, ent->owner, dir, ent->s.origin, vec3_origin, (int) points, (int) points, DAMAGE_RADIUS, MOD_FLARE);

		G_FreeEdict(ent);
	}
}

TOUCH(Flare_Touch) (edict_t *ent, edict_t *other, const trace_t &tr, bool other_touching_self) -> void
{
	// Guess you can't hit yourself in the face with a flare.
	if (other == ent->owner)
		return;

	// If you toss it off the world, it's gone.
	if (tr.surface && (tr.surface->flags & SURF_SKY))
	{
		G_FreeEdict(ent);
		return;
	}

	// Only do this if flares are intended to do damage.
	if (getFlareDamage() <= 0)
		return;

	// If the other entity doesn't take damage, why bother?
	if (!other->takedamage)
	{
		if (ent->spawnflags.has(SPAWNFLAG_GRENADE_HAND))
			gi.sound(ent, CHAN_VOICE, gi.soundindex(brandom() ? "weapons/hgrenb1a.wav" : "weapons/hgrenb2a.wav"), 1, ATTN_NORM, 0);
		else
			gi.sound(ent, CHAN_VOICE, gi.soundindex("weapons/grenlb1b.wav"), 1, ATTN_NORM, 0);
		return;
	}

	// Otherwise, BOOM!
	ent->enemy = other;
	Flare_Explode(ent);
}

void fire_flare(edict_t *self, const vec3_t &start, const vec3_t &aimdir, int damage, int speed, gtime_t timer, float damage_radius, bool held)
{
	// Firing flare ends safety mode.
	clearSafetyMode(self);

	vec3_t dir = vectoangles(aimdir);
	vec3_t forward, right, up;
	AngleVectors(dir, forward, right, up);

	edict_t *flare = G_Spawn();
	flare->s.origin = start;
	flare->velocity = aimdir * speed;
	flare->velocity += up * (200 + crandom() * 10.0f);
	flare->velocity += right * (crandom() * 10.0f);
	flare->avelocity = { 300, 300, 300 };
	flare->movetype = MOVETYPE_BOUNCE;
	flare->clipmask = MASK_PROJECTILE;
	flare->solid = SOLID_BBOX;
	flare->svflags |= SVF_PROJECTILE;

	// This gives it the "glow area".
	flare->s.effects |= EF_BFG | EF_COLOR_SHELL;

	// Should be a white flare.
	flare->s.renderfx |= (RF_SHELL_GREEN | RF_SHELL_RED | RF_SHELL_BLUE);
	flare->s.renderfx &= ~RF_GLOW;

	flare->s.modelindex = gi.modelindex("models/objects/grenade2/tris.md2");
	flare->owner = self;
	flare->touch = Flare_Touch;

	// The flare starts to "burn out" after a second.
	flare->nextthink = level.time + 1_sec;
	flare->think = Flare_Burnout;

	// Number of ticks in this "phase" of flare life.
	flare->count = getFlareBrightTime() * 10;

	// Flares may not do damage.
	flare->dmg = getFlareDamage();
	flare->dmg_radius = (float) getFlareDamageRadius();
	flare->classname = "flare";
	flare->spawnflags = SPAWNFLAG_GRENADE_HAND;
	if (held)
		flare->spawnflags |= SPAWNFLAG_GRENADE_HELD;

	flare->mins = { -3, -3, 0 };
	flare->maxs = { 3, 3, 6 };
	flare->mass = 2;

	flare->die = Flare_Die;

	// Flares may not have health.
	flare->health = getFlareHealth();
	flare->takedamage = true;

	gi.linkentity(flare);
}

// Flare command.
void Cmd_Flare_f(edict_t *ent)
{
	// Pred cannot use flares.
	if (ent->isPredator)
	{
		gi.LocClient_Print(ent, PRINT_HIGH, "Predator cannot use flares\n");
		return;
	}

	gitem_t *it = GetItemByIndex(IT_AMMO_FLARES);

	if (!ent->client->pers.inventory[it->id])
	{
		// Customized out of ammo message.
		if (max_flares->integer <= 0)
			gi.LocClient_Print(ent, PRINT_HIGH, "Flares are not enabled.\n");
		else if (max_flares->integer == 1)
			gi.LocClient_Print(ent, PRINT_HIGH, "Only one flare per respawn.\n");
		else
			gi.LocClient_Print(ent, PRINT_HIGH, "Only {} flares per respawn.\n", max_flares->integer);
		return;
	}

	gi.LocClient_Print(ent, PRINT_HIGH, "Flare selected\n");
	it->use(ent, it);
}

//======================================================================
// New weapon: Flare. Thrown like a hand grenade.
//======================================================================
static void weapon_flare_fire(edict_t *ent, bool held)
{
	int damage = 1;
	float radius = (float) (damage + 40);

	vec3_t start, dir;
	P_ProjectSource(ent, { max(-62.5f, ent->client->v_angle[0]), ent->client->v_angle[1], ent->client->v_angle[2] }, { 8, 8, -8 }, start, dir);

	gtime_t timer = ent->client->grenade_time - level.time;
	int speed = (int) (ent->health <= 0 ? GRENADE_MINSPEED : min(GRENADE_MINSPEED + (GRENADE_TIMER - timer).seconds() * ((GRENADE_MAXSPEED - GRENADE_MINSPEED) / GRENADE_TIMER.seconds()), GRENADE_MAXSPEED));

	ent->client->grenade_time = 0_ms;

	// Only change to this method. Otherwise same as weapon_grenade_fire.
	fire_flare(ent, start, dir, damage, speed, timer, radius, held);

	G_RemoveAmmo(ent, 1);
}

void Weapon_Flare(edict_t *ent)
{
	constexpr int pause_frames[] = { 29, 34, 39, 48, 0 };

	Throw_Generic(ent, 15, 48, 5, "weapons/hgrena1b.wav", 11, 12, pause_frames, true, "weapons/hgrenc1b.wav", weapon_flare_fire, false);
}
