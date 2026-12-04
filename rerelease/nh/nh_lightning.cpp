//============================================================================
// nh_lightning.cpp
//
// Thunder and lightning: flashes light style 0 and plays thunder.
//
// Original code by: DingBat
// Copyright(c) 1999, The BatCave, All Rights Reserved.
//============================================================================

#include "../g_local.h"

static void Set_Lightning_Effect(int effect)
{
	const char *light;

	switch (effect)
	{
	case 2:
		light = "faaaaaaaaaaaaaaaaaaa";
		break;
	case 3:
		light = "daammeeaaaaaaaaaaaaa";
		break;
	case 4:
		light = "daaaeaaaaaaaaaaaaaaa";
		break;
	case 5:
		light = "zzzeeaaaaaaaaazzeeaa";
		break;
	case 1:
	default:
		light = "daaaaaaaaaaaaaaaaaaa";
		break;
	}

	gi.configstring(CS_LIGHTS + 0, light);
	level.nh_lightning_effect = effect;
}

void Lightning_On()
{
	// If light show not enabled, don't bother.
	if (!enable_light_show->integer)
		return;

	// If light show already on, don't bother.
	if (level.nh_lightning_on)
		return;

	Set_Lightning_Effect(nhrand(1, 5));

	level.nh_lightning_on = true;
	level.nh_lightning_timeout = level.time + 1_sec;
}

void Lightning_Off()
{
	// If light show not enabled, don't bother.
	if (!enable_light_show->integer)
		return;

	gi.configstring(CS_LIGHTS + 0, "a");

	// Generate a new time for lightning.
	level.nh_lightning_on = false;
	level.nh_next_lightning = level.time + gtime_t::from_sec(nhrand(1, max(1, getLightShowInterval())));

	int effect = level.nh_lightning_effect;
	if (effect < 1 || effect > 5)
		effect = 1;

	int sound = gi.soundindex(G_Fmt("world/battle{}.wav", effect).data());

	for (auto player : active_players())
		gi.sound(player, CHAN_AUTO, sound, 1, ATTN_STATIC, 0);
}
