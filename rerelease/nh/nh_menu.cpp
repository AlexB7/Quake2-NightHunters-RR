//============================================================================
// nh_menu.cpp
//
// Night Hunters menu, built on the rerelease's CTF menu system.
//
// Originally coded by DingBat
// Copyright (c), 1999 The BatCave. All Rights Reserved.
//============================================================================

#include "../g_local.h"

static void ShowNHInfoMenu(edict_t *ent, pmenuhnd_t *p);
static void ShowNHHelpMenu(edict_t *ent, pmenuhnd_t *p);
static void ShowNHHelpMenu2(edict_t *ent, pmenuhnd_t *p);
static void ShowNHHelpMenu3(edict_t *ent, pmenuhnd_t *p);
static void ShowNHHelpMenu4(edict_t *ent, pmenuhnd_t *p);
static void ShowNHHelpMenu5(edict_t *ent, pmenuhnd_t *p);
static void ShowNHMOTD(edict_t *ent, pmenuhnd_t *p);
static void ShowNHModelsMenu(edict_t *ent, pmenuhnd_t *p);
static void ShowNHCreditsMenu(edict_t *ent, pmenuhnd_t *p);
static void ShowNHCreditsMenu2(edict_t *ent, pmenuhnd_t *p);
static void ReturnToNHMainMenu(edict_t *ent, pmenuhnd_t *p);
static void ObserveGame(edict_t *ent, pmenuhnd_t *p);
static void SetupBindings(edict_t *ent, pmenuhnd_t *p);

constexpr int L = PMENU_ALIGN_LEFT;
constexpr int C = PMENU_ALIGN_CENTER;

static const pmenu_t NHMenu[] = {
	{ "* Night Hunters 1.51", C, nullptr },
	{ "", C, nullptr },
	{ "Server Info", L, ShowNHInfoMenu },
	{ "Help/Bindings", L, ShowNHHelpMenu },
	{ "MOTD", L, ShowNHMOTD },
	{ "Models used", L, ShowNHModelsMenu },
	{ "Credits", L, ShowNHCreditsMenu },
	{ "Spectator/chase mode", L, ObserveGame },
	{ "", C, nullptr },
	{ "*Press your flashlight key", C, nullptr },
	{ "*to Enter game", C, nullptr },
	{ "", C, nullptr },
	{ "*Type SETUP at console to", C, nullptr },
	{ "*set default bindings", C, nullptr },
	{ "", C, nullptr },
	{ "[ and ] to scroll up/down", C, nullptr },
	{ "ENTER key to select option", C, nullptr },
	{ "TAB key twice displays menu", C, nullptr },
	{ "ESC closes menu", C, nullptr },
};

static const pmenu_t NHHelpMenu[] = {
	{ "*Help Menu - Page 1 of 5", C, nullptr },
	{ "", C, nullptr },
	{ "As Marine", C, nullptr },
	{ "", C, nullptr },
	{ "you hunt", C, nullptr },
	{ "", C, nullptr },
	{ "the Mutant-Marine,", C, nullptr },
	{ "", C, nullptr },
	{ "code named: Predator,", C, nullptr },
	{ "", C, nullptr },
	{ "to become the Predator", C, nullptr },
	{ "", C, nullptr },
	{ "", C, nullptr },
	{ "", C, nullptr },
	{ "", C, nullptr },
	{ "", C, nullptr },
	{ "Next", C, ShowNHHelpMenu2 },
	{ "", C, nullptr },
};

static const pmenu_t NHHelpMenu2[] = {
	{ "*Help Menu - Page 2 of 5", C, nullptr },
	{ "", C, nullptr },
	{ "If you are a Marine,", C, nullptr },
	{ "", C, nullptr },
	{ "do NOT kill", C, nullptr },
	{ "", C, nullptr },
	{ "or shoot", C, nullptr },
	{ "", C, nullptr },
	{ "other -Marines- !!!", C, nullptr },
	{ "", C, nullptr },
	{ "See the Models Used menu", C, nullptr },
	{ "for models used in game!", C, nullptr },
	{ "", C, nullptr },
	{ "", C, nullptr },
	{ "", C, nullptr },
	{ "", C, nullptr },
	{ "Next", C, ShowNHHelpMenu3 },
	{ "", C, nullptr },
};

static const pmenu_t NHHelpMenu3[] = {
	{ "*Help Menu - Page 3 of 5", C, nullptr },
	{ "", C, nullptr },
	{ "Default bindings:", C, nullptr },
	{ "", C, nullptr },
	{ "*g flashlight", L, nullptr },
	{ "*m menu", L, nullptr },
	{ "", C, nullptr },
	{ "*v gunscope (pred)", L, nullptr },
	{ "*o overload (pred)", L, nullptr },
	{ "*e anchor   (pred teleport)", L, nullptr },
	{ "*r recall   (pred teleport)", L, nullptr },
	{ "", C, nullptr },
	{ "*f flare    (marine)", L, nullptr },
	{ "*q report   (marine)", L, nullptr },
	{ "", C, nullptr },
	{ "", C, nullptr },
	{ "Next", C, ShowNHHelpMenu4 },
	{ "", C, nullptr },
};

static const pmenu_t NHHelpMenu4[] = {
	{ "*Help Menu - Page 4 of 5", C, nullptr },
	{ "", C, nullptr },
	{ "For EXAMPLE:", C, nullptr },
	{ "To bind your keys, open", L, nullptr },
	{ "the Quake2 console by", L, nullptr },
	{ "hitting the ~ <tilde> key", L, nullptr },
	{ "(it's under the ESCape", L, nullptr },
	{ "key) and type:", L, nullptr },
	{ "", C, nullptr },
	{ "bind kp_minus overload", L, nullptr },
	{ "bind kp_ins flashlight", L, nullptr },
	{ "bind alt flare", L, nullptr },
	{ "bind home gunscope", L, nullptr },
	{ "bind q report", L, nullptr },
	{ "", C, nullptr },
	{ "", C, nullptr },
	{ "Next", C, ShowNHHelpMenu5 },
	{ "", C, nullptr },
};

static const pmenu_t NHHelpMenu5[] = {
	{ "*Help Menu - Page 5 of 5", C, nullptr },
	{ "", C, nullptr },
	{ "Type SETUP at the Quake2", C, nullptr },
	{ "console for the default", C, nullptr },
	{ "bindings shown on page 3", C, nullptr },
	{ "*OR", C, nullptr },
	{ "choose SET BINDINGS", C, nullptr },
	{ "below", C, nullptr },
	{ "*OR", C, nullptr },
	{ "bind them yourself by hand", C, nullptr },
	{ "", C, nullptr },
	{ "*To join the game", C, nullptr },
	{ "*press your FLASHLIGHT key!!!", C, nullptr },
	{ "", C, nullptr },
	{ "", C, nullptr },
	{ "Back to Main Menu", C, ReturnToNHMainMenu },
	{ "", C, nullptr },
	{ "SET BINDINGS", C, SetupBindings },
};

static const pmenu_t NHCreditsMenu[] = {
	{ "*Credits", C, nullptr },
	{ "", C, nullptr },
	{ "Programmer:", C, nullptr },
	{ "*Bruce Rennie", C, nullptr },
	{ "*dingbat@fragit.net", C, nullptr },
	{ "", C, nullptr },
	{ "Programmer:", C, nullptr },
	{ "*Alex Burger", C, nullptr },
	{ "*batmax@fragit.net", C, nullptr },
	{ "", C, nullptr },
	{ "Instigator:", C, nullptr },
	{ "*Dug Rodger", C, nullptr },
	{ "*batcat@fragit.net", C, nullptr },
	{ "", C, nullptr },
	{ "Original mod by", C, nullptr },
	{ "*Majoon", C, nullptr },
	{ "", C, nullptr },
	{ "More Credits", C, ShowNHCreditsMenu2 },
};

static const pmenu_t NHCreditsMenu2[] = {
	{ "*Credits", C, nullptr },
	{ "", C, nullptr },
	{ "Predator Model by:", C, nullptr },
	{ "*Conan David Hunter", C, nullptr },
	{ "*conan@aw.sgi.com", C, nullptr },
	{ "", C, nullptr },
	{ "NH IR Model by:", C, nullptr },
	{ "*Joseph Cooke (Maru-Ki)", C, nullptr },
	{ "*jdcooke@ionsys.com", C, nullptr },
	{ "", C, nullptr },
	{ "NH Demo by:", C, nullptr },
	{ "*Kyle Heitman (^^o^^ FaTaL)", C, nullptr },
	{ "*soulwound@hotmail.com", C, nullptr },
	{ "", C, nullptr },
	{ "www.fragit.net", C, nullptr },
	{ "/nighthunters", C, nullptr },
	{ "", C, nullptr },
	{ "Back", C, ReturnToNHMainMenu },
};

template<size_t N>
static void NH_OpenMenu(edict_t *ent, const pmenu_t (&menu)[N])
{
	PMenu_Close(ent);
	PMenu_Open(ent, menu, -1, N, nullptr, nullptr);
}

// Show the NH menu.
void ShowNHMenu(edict_t *ent)
{
	// is menu opened already? If so, close
	if (ent->client->menu)
	{
		PMenu_Close(ent);
		return;
	}

	// close inventory before opening menu
	ent->client->showinventory = false;

	NH_OpenMenu(ent, NHMenu);
}

static void SetEntry(pmenu_t &e, const char *text, int align, SelectFunc_t func = nullptr)
{
	Q_strlcpy(e.text, text, sizeof(e.text));
	e.align = align;
	e.SelectFunc = func;
	e.text_arg1[0] = '\0';
}

static void ShowNHInfoMenu(edict_t *ent, pmenuhnd_t *p)
{
	pmenu_t menu[22] {};
	int i = 0;

	if (FILE *info_file = NH_OpenModFile("info.txt"))
	{
		char line[128];

		// the first line of info.txt is a ruler, and is skipped
		if (fgets(line, sizeof(line), info_file))
		{
			while (i < 20 && fgets(line, sizeof(line), info_file))
			{
				line[strcspn(line, "\r\n")] = '\0';

				// quotes would break the layout
				for (char *c = line; *c; c++)
					if (*c == '"')
						*c = '\'';

				SetEntry(menu[i++], line, C);
			}
		}

		fclose(info_file);
	}
	else
		i = 1;

	SetEntry(menu[i++], "Back", C, ReturnToNHMainMenu);

	PMenu_Close(ent);
	PMenu_Open(ent, menu, -1, i, nullptr, nullptr);
}

static void ShowNHHelpMenu(edict_t *ent, pmenuhnd_t *p) { NH_OpenMenu(ent, NHHelpMenu); }
static void ShowNHHelpMenu2(edict_t *ent, pmenuhnd_t *p) { NH_OpenMenu(ent, NHHelpMenu2); }
static void ShowNHHelpMenu3(edict_t *ent, pmenuhnd_t *p) { NH_OpenMenu(ent, NHHelpMenu3); }
static void ShowNHHelpMenu4(edict_t *ent, pmenuhnd_t *p) { NH_OpenMenu(ent, NHHelpMenu4); }
static void ShowNHHelpMenu5(edict_t *ent, pmenuhnd_t *p) { NH_OpenMenu(ent, NHHelpMenu5); }
static void ShowNHCreditsMenu(edict_t *ent, pmenuhnd_t *p) { NH_OpenMenu(ent, NHCreditsMenu); }
static void ShowNHCreditsMenu2(edict_t *ent, pmenuhnd_t *p) { NH_OpenMenu(ent, NHCreditsMenu2); }
static void ReturnToNHMainMenu(edict_t *ent, pmenuhnd_t *p) { NH_OpenMenu(ent, NHMenu); }

static void ShowNHMOTD(edict_t *ent, pmenuhnd_t *p)
{
	PMenu_Close(ent);
	ShowMOTD(ent);
}

static void ShowNHModelsMenu(edict_t *ent, pmenuhnd_t *p)
{
	pmenu_t menu[16] {};
	int i = 0;

	SetEntry(menu[i++], "*Models used", C);
	SetEntry(menu[i++], "", C);
	SetEntry(menu[i++], "Predator model is:", C);
	SetEntry(menu[i++], "", C);
	SetEntry(menu[i++], getPredatorModel(), C);
	SetEntry(menu[i++], "", C);

	if (!marine_allow_custom->integer)
	{
		SetEntry(menu[i++], "Marine model is:", C);
		SetEntry(menu[i++], "", C);
		SetEntry(menu[i++], getMarineModel(), C);
	}
	else
	{
		SetEntry(menu[i++], "Marines can choose any", C);
		SetEntry(menu[i++], "model except for", C);
		SetEntry(menu[i++], getPredatorModel(), C);
	}

	SetEntry(menu[i++], "", C);
	SetEntry(menu[i++], "Back", C, ReturnToNHMainMenu);

	PMenu_Close(ent);
	PMenu_Open(ent, menu, -1, i, nullptr, nullptr);
}

static void ObserveGame(edict_t *ent, pmenuhnd_t *p)
{
	PMenu_Close(ent);
	ClearFlashlight(ent);
	clearSafetyMode(ent);

	Cmd_Observe_f(ent);
}

static void SetupBindings(edict_t *ent, pmenuhnd_t *p)
{
	Cmd_Setup_f(ent);
}

// Enter the game; only if currently observing or in chasecam.
void EnterGame(edict_t *ent)
{
	if (ent->isObserving)
	{
		// Get rid of the menu.
		PMenu_Close(ent);
		Start_Play_f(ent);
	}
}
