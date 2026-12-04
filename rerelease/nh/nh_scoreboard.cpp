//============================================================================
// nh_scoreboard.cpp
//
// Night Hunters scoreboard.
//
// Originally coded by DingBat
// Copyright (c), 1999 The BatCave. All Rights Reserved.
//============================================================================

#include "../g_local.h"

constexpr size_t SCOREBOARDSIZE = 1024;

static int findChasePlayerNumber(edict_t *target, const int *sorted, int max)
{
	for (int i = 0; i < max; i++)
		if (g_edicts + 1 + sorted[i] == target)
			return i + 1;

	return -1;
}

// Called from DeathmatchScoreboardMessage when use_NH_scoreboard is set.
void NHScoreboardMessage(edict_t *ent, edict_t *killer)
{
	int sorted[MAX_CLIENTS];
	int sortedscores[MAX_CLIENTS];
	int total = 0;

	// sort the clients by score
	for (uint32_t i = 0; i < game.maxclients; i++)
	{
		edict_t *cl_ent = g_edicts + 1 + i;
		if (!cl_ent->inuse || !game.clients[i].pers.connected)
			continue;

		int score = game.clients[i].resp.score;
		int j, k;

		for (j = 0; j < total; j++)
			if (score > sortedscores[j])
				break;

		for (k = total; k > j; k--)
		{
			sorted[k] = sorted[k - 1];
			sortedscores[k] = sortedscores[k - 1];
		}

		sorted[j] = i;
		sortedscores[j] = score;
		total++;
	}

	// add the clients in sorted order
	if (total > 12)
		total = 12;

	std::string string;

	// header
	string += G_Fmt("xv 32 yv 16 string2 \"{:<2.2} {:<15.15}  {:<5.5}  {:<4.4} {:<4.4}  {}\" ",
		"#", "Player", "Score", "Ping", "Time", "Status").data();

	for (int i = 0; i < total; i++)
	{
		gclient_t *cl = &game.clients[sorted[i]];
		edict_t *cl_ent = g_edicts + 1 + sorted[i];

		int y = 32 + (8 * i);

		// Determine player status.
		std::string status;

		if (cl_ent->isCheating)
			status = "Cheating";
		else if (cl_ent->isPredator)
			status = "Predator";
		else if (cl_ent->isObserving)
		{
			if (cl->chase_target && cl->chase_target->inuse)
			{
				int chased = findChasePlayerNumber(cl->chase_target, sorted, total);

				if (chased == -1)
					status = "Chasing...";
				else
					status = G_Fmt("Chasing #{}", chased).data();
			}
			else
				status = "Observing";
		}
		else if (getPenalty() > 0 && cl_ent->killedMarines >= getPenalty())
			status = "(P)Marine";
		else
			status = "Marine";

		// Highlight everyone except myself.
		std::string entry = G_Fmt("xv 32 yv {} {} \"{:2} {:<15.15}  {:4} {:5} {:4}   {}\" ",
			y,
			(cl_ent == ent) ? "string" : "string2",
			i + 1,
			NH_PlayerName(cl_ent).c_str(),
			cl->resp.score,
			cl->ping,
			(int) (level.time - cl->resp.entertime).minutes(),
			status.c_str()).data();

		if (string.size() + entry.size() > SCOREBOARDSIZE)
			break;

		string += entry;
	}

	gi.WriteByte(svc_layout);
	gi.WriteString(string.c_str());
}
