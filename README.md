# Night Hunters for the Quake II Rerelease

Night Hunters 1.51, ported from the original Quake II 3.20 game source to the
2023 Quake II Rerelease game DLL.

```
 Credits:
	Main team
		Programming/System/Servers BatMax
		Programmer DingBat
		Instigator/graphics/people/dox BatCat
	Original
		Majoon
	Additional
		Predator Model, Conan David Hunter
		Demo(s), FaTaL
		IR Model, Maru-Ki
```

https://www.fragit.net/nighthunters/main.html

## Layout

`rerelease/` is the rerelease game source
([id-Software/quake2-rerelease-dll](https://github.com/id-Software/quake2-rerelease-dll),
`rerelease/`, Update 1, game API 2023) with Night Hunters added:

* `rerelease/nh/` holds the Night Hunters code. Each file says which original file it
  came from:

  | File | Original |
  |------|----------|
  | `nh_local.h` | declarations, cvar defaults (all the old `*.h` files) |
  | `nh_cvars.cpp` | server variables (`g_cvars.c` and the validate/get functions) |
  | `nh_client.cpp` | `p_client.c`/`p_view.c`/`p_hud.c` changes, scoring, `g_safety.c`, `p_motd.c`, `q_model.c`, `g_nh.c` |
  | `nh_predator.cpp` | `p_predator.c`, predator countdown |
  | `nh_flashlight.cpp` | `flashlight.c` |
  | `nh_flare.cpp` | `g_flare.c`, `Weapon_Flare` |
  | `nh_irgoggles.cpp` | `g_IRgoggles.c` |
  | `nh_cmds.cpp` | `g_cmd_*.c`, the say/location code from `g_ctf.c`, the NH commands from `g_cmds.c` |
  | `nh_lightning.cpp` | `g_lightning.c` |
  | `nh_menu.cpp` | `p_nhmenu.c` (uses the rerelease's CTF menu code instead of `p_menu.c`) |
  | `nh_scoreboard.cpp` | `p_nhscoreboard.c` |
  | `nh_main.cpp` | `g_main.c`/`g_spawn.c` changes, map lists, precache, light styles |

* The base game files call into `nh/` at the matching spots. Search for `[NH]`
  to find every change. The base-game edits are in `g_local.h`, `bg_local.h`,
  `g_main.cpp`, `g_spawn.cpp`, `g_items.cpp`, `g_cmds.cpp`, `g_weapon.cpp`,
  `p_client.cpp`, `p_view.cpp`, `p_hud.cpp` and `p_weapon.cpp`.
* `rerelease/packaging/nhunters/` holds the files a server/player needs: the original
  `pak0.pak` (models, sounds, pics), `motd.txt`, `info.txt`, `autoexec.cfg`
  and an `nhserver.cfg` updated for the rerelease.

## Building

### Windows (Visual Studio 2019/2022)

The Quake II Rerelease is a Windows program and loads `game_x64.dll`.

1. Install the dependencies with vcpkg:
   `vcpkg install jsoncpp:x64-windows fmt:x64-windows`
2. Open `rerelease\game.sln` and build the `Release|x64` configuration.

The `nh\` files are already in `game.vcxproj`.

### Linux (GCC)

```
apt install g++ make libfmt-dev libjsoncpp-dev
cd rerelease
make            # build/release/game_x64.so
make BUILD=debug
```

The stock rerelease source did not build with GCC. These small,
compiler-neutral fixes were made: `std::isnan`/`std::isinf` instead of
`isnan`/`isinf`, `#undef CHAR_WIDTH` in `cg_screen.cpp` (it clashes with
glibc), and a GCC export macro in `game.h`.

## Installing

1. Create a `nhunters` folder next to `baseq2` in your Quake II Rerelease
   install, or in your user folder
   (`%USERPROFILE%\Saved Games\Nightdive Studios\Quake II\nhunters`).
2. Copy `game_x64.dll` and everything in `rerelease/packaging/nhunters/` into it.
3. Start the game with `+set game nhunters +set deathmatch 1 +exec nhserver.cfg`
   (add `+set dedicated 1` for a dedicated server).

`motd.txt` and `info.txt` are read from the mod folder (`<game>/motd.txt`).

## Commands

| Command | |
|---|---|
| `flashlight` | flashlight on/off. While observing, joins the game |
| `flare` | select flares (marines) |
| `report` | "predator seen from <location>" to everyone (marines) |
| `gunscope` | 2x/4x/8x zoom (predator) |
| `overload` | double-shot impulse cannon (predator) |
| `anchor` / `recall` | teleport anchor / teleport, or panic teleport just after becoming predator |
| `menu` | Night Hunters menu |
| `observe` | go to spectator/chase mode |
| `motd` | show/hide the message of the day |
| `setup` | bind the default keys |
| `infoman` | info computer |

All the original server variables are supported; see
`rerelease/packaging/nhunters/nhserver.cfg`.

## Differences from the original

Gameplay is meant to match 1.51. These things changed because the rerelease
works differently, or because the original had a bug:

* **Observing.** The original stuffed `spectator 1`/`spectator 0` to clients.
  The rerelease's split-screen userinfo makes that unreliable, so the server
  switches players itself. In deathmatch the client's own `spectator` cvar is
  ignored; use the menu, the `observe` command and the flashlight key.
  There is no spectator limit, since everyone starts as an observer.
* **HUD stats** were 18-25, which the rerelease now uses for CTF. They are
  `STAT_NH_*` after `STAT_ACTIVE_WEAPON` in `bg_local.h`.
* **Timing.** The rerelease runs at 40 Hz and uses millisecond timers. All NH
  timers were converted. The IR goggles' sparks are still sent 10 times a
  second. Flares still burn in 1-second steps, as in the original (100 s
  bright, 50 s dim, 50 s fading with the default cvars).
* **Player names.** The rerelease stores an encoded name token in
  `pers.netname`. The NH scoreboard and skins use the real name from userinfo.
  Obituaries use the token, which the client turns back into the name.
* **Removed:** the `gl_dynamic`/`sw_drawflat` anti-cheat stuffing, because
  those renderer cvars don't exist in the rerelease. The `isCheating` flag
  remains but is never set, as in 1.51. Also dropped, since 1.51 never called
  it: `KickRadiusDamage`, `CTFChaseCam`, `Cmd_Credits_f`/`Cmd_Gotomap_f`,
  `onPlayerConnect` and the unused `q_devels.c` helpers.
* **Bug fixes:**
  * The scoreboard showed every marine as "(P)Marine" when
    `penalty_threshold` was 0.
  * The scores popup on death was disabled whenever `fraglimit` was above 1,
    because of a `!score >= fraglimit` typo. It now shows unless that kill
    ends the match.
  * Observing twice in a row no longer costs points twice.
  * The flashlight can no longer free the wrong entity.
* **Bots** (a rerelease feature) join the hunt right away instead of waiting
  in observer mode.
* `maxspectators` defaults to 64 and `init_marine_weapon` must name a weapon
  (e.g. `Shotgun`), otherwise flares are used.

## Testing status

The module builds with GCC 13. A headless test harness (stub engine, not in
this repo) ran these scenarios:

* connecting
* MOTD, then menu
* joining with the flashlight key
* predator selection and the 5-second countdown
* predator loadout and skin
* predator item restrictions
* gun scope
* overload double rocket
* flares
* flashlight
* anchor/recall
* all three kill/scoring cases
* marine-kills-predator hand-over
* predator suicide penalty
* observing as predator
* lightning
* predator disconnect
* IR goggles
* the player-count map list
* a map change

**Tested in the real game:**

* The Visual Studio build is successful
* Multiplayer game can be launched and others can join
* Game appears to be working as expected although the flashlight could use some improvements.

**Not yet tested in the real game.** Things to check first:

* The Visual Studio build: the code has only been compiled with GCC.
* `svc_stufftext`. `setup` binds keys, too many team kills or a low score
  kicks with `disconnect`, and `maxrate` sets `rate`. The rerelease may
  restrict stufftext.
* Lighting. Light style 0 is set to `a` (pitch black) and lightning flashes
  it, as before. The remaster's lightmaps, dynamic lights and the remastered
  maps' extra lights may look different.
* The 1999 assets in `pak0.pak` (nhpred model, `v_nhflare`, `nhir`, HUD pics,
  sounds) in the remaster renderer, and the box-drawing characters in
  `motd.txt`.
* HUD positions. The rerelease's status bar layout differs, so the NH icons
  were placed to fit around it.
