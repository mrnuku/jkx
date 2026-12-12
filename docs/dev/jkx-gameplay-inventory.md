# JKX gameplay source inventory

Compare the local Outcast SP reference at 260c59c2 with the current checkout. SDK delta rows include inherited methods in changed files. Inspect the diff against 9453fe45b before attributing a method to JKX.

[Player](jkx-player-source-inventory.md) · [Combat](jkx-combat-source-inventory.md) · [World](jkx-world-source-inventory.md) · [Presentation](jkx-presentation-source-inventory.md) · [Systems](jkx-systems-source-inventory.md) · [Npc](jkx-npc-source-inventory.md) · [Jedi](jkx-jedi-source-inventory.md) · [Saber](jkx-saber-source-inventory.md) · [Weapon](jkx-weapon-source-inventory.md) · [Force](jkx-force-source-inventory.md) · [Mission](jkx-mission-source-inventory.md)

Run `python tools/jkx/gameplay_inventory.py --write` from the repository root. The local JSON records start line, kind, name and end line for definitions, fields, variables, parameters, enums, constants and calls. The C++ syntax parser sees inactive branches and macros. Counts describe source coverage, not verified behavior. The owner is a starting point for mixed files.

| Source | File | Primary review | Functions | Fields |
|---|---|---|---:|---:|
| Outcast | [references/OpenJK/codeJK2/game/ai.h](../../references/OpenJK/codeJK2/game/ai.h) | systems | 4 | 21 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Atst.cpp](../../references/OpenJK/codeJK2/game/AI_Atst.cpp) | npc | 10 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Default.cpp](../../references/OpenJK/codeJK2/game/AI_Default.cpp) | npc | 15 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Droid.cpp](../../references/OpenJK/codeJK2/game/AI_Droid.cpp) | npc | 14 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_GalakMech.cpp](../../references/OpenJK/codeJK2/game/AI_GalakMech.cpp) | npc | 14 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Grenadier.cpp](../../references/OpenJK/codeJK2/game/AI_Grenadier.cpp) | npc | 11 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Howler.cpp](../../references/OpenJK/codeJK2/game/AI_Howler.cpp) | npc | 9 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp) | npc | 12 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Interrogator.cpp](../../references/OpenJK/codeJK2/game/AI_Interrogator.cpp) | npc | 10 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Jedi.cpp](../../references/OpenJK/codeJK2/game/AI_Jedi.cpp) | jedi | 56 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Mark1.cpp](../../references/OpenJK/codeJK2/game/AI_Mark1.cpp) | npc | 16 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Mark2.cpp](../../references/OpenJK/codeJK2/game/AI_Mark2.cpp) | npc | 10 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_MineMonster.cpp](../../references/OpenJK/codeJK2/game/AI_MineMonster.cpp) | npc | 9 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Remote.cpp](../../references/OpenJK/codeJK2/game/AI_Remote.cpp) | npc | 11 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Seeker.cpp](../../references/OpenJK/codeJK2/game/AI_Seeker.cpp) | npc | 11 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Sentry.cpp](../../references/OpenJK/codeJK2/game/AI_Sentry.cpp) | npc | 12 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Sniper.cpp](../../references/OpenJK/codeJK2/game/AI_Sniper.cpp) | npc | 15 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp](../../references/OpenJK/codeJK2/game/AI_Stormtrooper.cpp) | npc | 31 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/AI_Utils.cpp](../../references/OpenJK/codeJK2/game/AI_Utils.cpp) | npc | 23 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/anims.h](../../references/OpenJK/codeJK2/game/anims.h) | player | 2 | 5 |
| Outcast | [references/OpenJK/codeJK2/game/b_local.h](../../references/OpenJK/codeJK2/game/b_local.h) | systems | 5 | 6 |
| Outcast | [references/OpenJK/codeJK2/game/b_public.h](../../references/OpenJK/codeJK2/game/b_public.h) | npc | 4 | 117 |
| Outcast | [references/OpenJK/codeJK2/game/bg_local.h](../../references/OpenJK/codeJK2/game/bg_local.h) | player | 0 | 12 |
| Outcast | [references/OpenJK/codeJK2/game/bg_misc.cpp](../../references/OpenJK/codeJK2/game/bg_misc.cpp) | player | 11 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/bg_pangles.cpp](../../references/OpenJK/codeJK2/game/bg_pangles.cpp) | player | 9 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/bg_panimate.cpp](../../references/OpenJK/codeJK2/game/bg_panimate.cpp) | player | 56 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/bg_pmove.cpp](../../references/OpenJK/codeJK2/game/bg_pmove.cpp) | player | 96 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/bg_public.h](../../references/OpenJK/codeJK2/game/bg_public.h) | player | 4 | 34 |
| Outcast | [references/OpenJK/codeJK2/game/bg_slidemove.cpp](../../references/OpenJK/codeJK2/game/bg_slidemove.cpp) | player | 2 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/boltons.h](../../references/OpenJK/codeJK2/game/boltons.h) | systems | 0 | 6 |
| Outcast | [references/OpenJK/codeJK2/game/bset.h](../../references/OpenJK/codeJK2/game/bset.h) | systems | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/bstate.h](../../references/OpenJK/codeJK2/game/bstate.h) | systems | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/channels.h](../../references/OpenJK/codeJK2/game/channels.h) | systems | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/dmstates.h](../../references/OpenJK/codeJK2/game/dmstates.h) | systems | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/events.h](../../references/OpenJK/codeJK2/game/events.h) | systems | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/fields.h](../../references/OpenJK/codeJK2/game/fields.h) | systems | 0 | 4 |
| Outcast | [references/OpenJK/codeJK2/game/g_active.cpp](../../references/OpenJK/codeJK2/game/g_active.cpp) | player | 36 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_breakable.cpp](../../references/OpenJK/codeJK2/game/g_breakable.cpp) | world | 19 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_camera.cpp](../../references/OpenJK/codeJK2/game/g_camera.cpp) | mission | 5 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_client.cpp](../../references/OpenJK/codeJK2/game/g_client.cpp) | player | 27 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_cmds.cpp](../../references/OpenJK/codeJK2/game/g_cmds.cpp) | systems | 29 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_combat.cpp](../../references/OpenJK/codeJK2/game/g_combat.cpp) | combat | 42 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_functions.cpp](../../references/OpenJK/codeJK2/game/g_functions.cpp) | systems | 8 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_functions.h](../../references/OpenJK/codeJK2/game/g_functions.h) | systems | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_fx.cpp](../../references/OpenJK/codeJK2/game/g_fx.cpp) | world | 18 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_headers.h](../../references/OpenJK/codeJK2/game/g_headers.h) | systems | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_ICARUS.cpp](../../references/OpenJK/codeJK2/game/g_ICARUS.cpp) | mission | 13 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_icarus.h](../../references/OpenJK/codeJK2/game/g_icarus.h) | mission | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_inventory.cpp](../../references/OpenJK/codeJK2/game/g_inventory.cpp) | systems | 6 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_itemLoad.cpp](../../references/OpenJK/codeJK2/game/g_itemLoad.cpp) | world | 14 | 1 |
| Outcast | [references/OpenJK/codeJK2/game/g_items.cpp](../../references/OpenJK/codeJK2/game/g_items.cpp) | world | 28 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_items.h](../../references/OpenJK/codeJK2/game/g_items.h) | world | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_local.h](../../references/OpenJK/codeJK2/game/g_local.h) | systems | 4 | 54 |
| Outcast | [references/OpenJK/codeJK2/game/g_main.cpp](../../references/OpenJK/codeJK2/game/g_main.cpp) | systems | 30 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_mem.cpp](../../references/OpenJK/codeJK2/game/g_mem.cpp) | systems | 3 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_misc.cpp](../../references/OpenJK/codeJK2/game/g_misc.cpp) | world | 78 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_misc_model.cpp](../../references/OpenJK/codeJK2/game/g_misc_model.cpp) | world | 12 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_missile.cpp](../../references/OpenJK/codeJK2/game/g_missile.cpp) | weapon | 14 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_mover.cpp](../../references/OpenJK/codeJK2/game/g_mover.cpp) | world | 51 | 4 |
| Outcast | [references/OpenJK/codeJK2/game/g_nav.cpp](../../references/OpenJK/codeJK2/game/g_nav.cpp) | npc | 41 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_nav.h](../../references/OpenJK/codeJK2/game/g_nav.h) | npc | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_navigator.cpp](../../references/OpenJK/codeJK2/game/g_navigator.cpp) | npc | 97 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_navigator.h](../../references/OpenJK/codeJK2/game/g_navigator.h) | npc | 9 | 96 |
| Outcast | [references/OpenJK/codeJK2/game/g_navnew.cpp](../../references/OpenJK/codeJK2/game/g_navnew.cpp) | npc | 13 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_object.cpp](../../references/OpenJK/codeJK2/game/g_object.cpp) | world | 5 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_objectives.cpp](../../references/OpenJK/codeJK2/game/g_objectives.cpp) | mission | 5 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_public.h](../../references/OpenJK/codeJK2/game/g_public.h) | systems | 0 | 22 |
| Outcast | [references/OpenJK/codeJK2/game/g_ref.cpp](../../references/OpenJK/codeJK2/game/g_ref.cpp) | systems | 14 | 2 |
| Outcast | [references/OpenJK/codeJK2/game/g_roff.cpp](../../references/OpenJK/codeJK2/game/g_roff.cpp) | mission | 7 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_roff.h](../../references/OpenJK/codeJK2/game/g_roff.h) | mission | 0 | 22 |
| Outcast | [references/OpenJK/codeJK2/game/g_savegame.cpp](../../references/OpenJK/codeJK2/game/g_savegame.cpp) | systems | 22 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_session.cpp](../../references/OpenJK/codeJK2/game/g_session.cpp) | systems | 5 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_shared.h](../../references/OpenJK/codeJK2/game/g_shared.h) | systems | 22 | 369 |
| Outcast | [references/OpenJK/codeJK2/game/g_spawn.cpp](../../references/OpenJK/codeJK2/game/g_spawn.cpp) | world | 18 | 5 |
| Outcast | [references/OpenJK/codeJK2/game/g_svcmds.cpp](../../references/OpenJK/codeJK2/game/g_svcmds.cpp) | systems | 18 | 5 |
| Outcast | [references/OpenJK/codeJK2/game/g_target.cpp](../../references/OpenJK/codeJK2/game/g_target.cpp) | world | 48 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/G_Timer.cpp](../../references/OpenJK/codeJK2/game/G_Timer.cpp) | systems | 16 | 3 |
| Outcast | [references/OpenJK/codeJK2/game/g_trigger.cpp](../../references/OpenJK/codeJK2/game/g_trigger.cpp) | world | 35 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_turret.cpp](../../references/OpenJK/codeJK2/game/g_turret.cpp) | npc | 36 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_usable.cpp](../../references/OpenJK/codeJK2/game/g_usable.cpp) | world | 7 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_utils.cpp](../../references/OpenJK/codeJK2/game/g_utils.cpp) | systems | 54 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_weapon.cpp](../../references/OpenJK/codeJK2/game/g_weapon.cpp) | weapon | 17 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/g_weaponLoad.cpp](../../references/OpenJK/codeJK2/game/g_weaponLoad.cpp) | weapon | 46 | 4 |
| Outcast | [references/OpenJK/codeJK2/game/genericparser2.cpp](../../references/OpenJK/codeJK2/game/genericparser2.cpp) | systems | 10 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/genericparser2.h](../../references/OpenJK/codeJK2/game/genericparser2.h) | systems | 9 | 11 |
| Outcast | [references/OpenJK/codeJK2/game/ghoul2_shared.h](../../references/OpenJK/codeJK2/game/ghoul2_shared.h) | systems | 17 | 68 |
| Outcast | [references/OpenJK/codeJK2/game/NPC.cpp](../../references/OpenJK/codeJK2/game/NPC.cpp) | npc | 42 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/NPC_behavior.cpp](../../references/OpenJK/codeJK2/game/NPC_behavior.cpp) | npc | 21 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/NPC_combat.cpp](../../references/OpenJK/codeJK2/game/NPC_combat.cpp) | npc | 43 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/NPC_goal.cpp](../../references/OpenJK/codeJK2/game/NPC_goal.cpp) | npc | 7 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/npc_headers.h](../../references/OpenJK/codeJK2/game/npc_headers.h) | npc | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/NPC_misc.cpp](../../references/OpenJK/codeJK2/game/NPC_misc.cpp) | npc | 2 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/NPC_move.cpp](../../references/OpenJK/codeJK2/game/NPC_move.cpp) | npc | 11 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/NPC_reactions.cpp](../../references/OpenJK/codeJK2/game/NPC_reactions.cpp) | npc | 12 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/NPC_senses.cpp](../../references/OpenJK/codeJK2/game/NPC_senses.cpp) | npc | 28 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/NPC_sounds.cpp](../../references/OpenJK/codeJK2/game/NPC_sounds.cpp) | npc | 2 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/NPC_spawn.cpp](../../references/OpenJK/codeJK2/game/NPC_spawn.cpp) | npc | 68 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/NPC_stats.cpp](../../references/OpenJK/codeJK2/game/NPC_stats.cpp) | npc | 17 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/NPC_utils.cpp](../../references/OpenJK/codeJK2/game/NPC_utils.cpp) | npc | 23 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/objectives.h](../../references/OpenJK/codeJK2/game/objectives.h) | mission | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/Q3_Interface.cpp](../../references/OpenJK/codeJK2/game/Q3_Interface.cpp) | mission | 192 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/Q3_Interface.h](../../references/OpenJK/codeJK2/game/Q3_Interface.h) | mission | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/Q3_Registers.cpp](../../references/OpenJK/codeJK2/game/Q3_Registers.cpp) | mission | 18 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/Q3_Registers.h](../../references/OpenJK/codeJK2/game/Q3_Registers.h) | mission | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/say.h](../../references/OpenJK/codeJK2/game/say.h) | systems | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/statindex.h](../../references/OpenJK/codeJK2/game/statindex.h) | systems | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/surfaceflags.h](../../references/OpenJK/codeJK2/game/surfaceflags.h) | systems | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/teams.h](../../references/OpenJK/codeJK2/game/teams.h) | systems | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/w_local.h](../../references/OpenJK/codeJK2/game/w_local.h) | systems | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/weapons.h](../../references/OpenJK/codeJK2/game/weapons.h) | weapon | 0 | 42 |
| Outcast | [references/OpenJK/codeJK2/game/wp_atst.cpp](../../references/OpenJK/codeJK2/game/wp_atst.cpp) | weapon | 3 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp](../../references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp) | weapon | 2 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_bot_laser.cpp](../../references/OpenJK/codeJK2/game/wp_bot_laser.cpp) | weapon | 1 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_bowcaster.cpp](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp) | weapon | 3 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp](../../references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp) | weapon | 1 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_demp2.cpp](../../references/OpenJK/codeJK2/game/wp_demp2.cpp) | weapon | 5 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_det_pack.cpp](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp) | weapon | 3 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_disruptor.cpp](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp) | weapon | 4 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_emplaced_gun.cpp](../../references/OpenJK/codeJK2/game/wp_emplaced_gun.cpp) | weapon | 1 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_flechette.cpp](../../references/OpenJK/codeJK2/game/wp_flechette.cpp) | weapon | 7 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_melee.cpp](../../references/OpenJK/codeJK2/game/wp_melee.cpp) | weapon | 1 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_repeater.cpp](../../references/OpenJK/codeJK2/game/wp_repeater.cpp) | weapon | 3 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp) | weapon | 2 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_saber.cpp](../../references/OpenJK/codeJK2/game/wp_saber.cpp) | saber | 65 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_saber.h](../../references/OpenJK/codeJK2/game/wp_saber.h) | saber | 0 | 10 |
| Outcast | [references/OpenJK/codeJK2/game/wp_stun_baton.cpp](../../references/OpenJK/codeJK2/game/wp_stun_baton.cpp) | weapon | 1 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_thermal.cpp](../../references/OpenJK/codeJK2/game/wp_thermal.cpp) | weapon | 6 | 0 |
| Outcast | [references/OpenJK/codeJK2/game/wp_trip_mine.cpp](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp) | weapon | 6 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/animtable.h](../../references/OpenJK/codeJK2/cgame/animtable.h) | presentation | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_camera.cpp](../../references/OpenJK/codeJK2/cgame/cg_camera.cpp) | mission | 37 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_camera.h](../../references/OpenJK/codeJK2/cgame/cg_camera.h) | mission | 0 | 53 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp](../../references/OpenJK/codeJK2/cgame/cg_consolecmds.cpp) | presentation | 10 | 1 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_credits.cpp](../../references/OpenJK/codeJK2/cgame/cg_credits.cpp) | presentation | 15 | 12 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_draw.cpp](../../references/OpenJK/codeJK2/cgame/cg_draw.cpp) | presentation | 38 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_drawtools.cpp](../../references/OpenJK/codeJK2/cgame/cg_drawtools.cpp) | presentation | 15 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_effects.cpp](../../references/OpenJK/codeJK2/cgame/cg_effects.cpp) | presentation | 11 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_ents.cpp](../../references/OpenJK/codeJK2/cgame/cg_ents.cpp) | presentation | 32 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_event.cpp](../../references/OpenJK/codeJK2/cgame/cg_event.cpp) | presentation | 8 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_info.cpp](../../references/OpenJK/codeJK2/cgame/cg_info.cpp) | presentation | 4 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_lights.cpp](../../references/OpenJK/codeJK2/cgame/cg_lights.cpp) | presentation | 3 | 3 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_local.h](../../references/OpenJK/codeJK2/cgame/cg_local.h) | presentation | 0 | 219 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_localents.cpp](../../references/OpenJK/codeJK2/cgame/cg_localents.cpp) | presentation | 16 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_main.cpp](../../references/OpenJK/codeJK2/cgame/cg_main.cpp) | presentation | 63 | 8 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_marks.cpp](../../references/OpenJK/codeJK2/cgame/cg_marks.cpp) | presentation | 5 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_media.h](../../references/OpenJK/codeJK2/cgame/cg_media.h) | presentation | 0 | 192 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_players.cpp](../../references/OpenJK/codeJK2/cgame/cg_players.cpp) | presentation | 53 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_playerstate.cpp](../../references/OpenJK/codeJK2/cgame/cg_playerstate.cpp) | presentation | 5 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_predict.cpp](../../references/OpenJK/codeJK2/cgame/cg_predict.cpp) | presentation | 11 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_public.h](../../references/OpenJK/codeJK2/cgame/cg_public.h) | presentation | 0 | 11 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_scoreboard.cpp](../../references/OpenJK/codeJK2/cgame/cg_scoreboard.cpp) | mission | 4 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_servercmds.cpp](../../references/OpenJK/codeJK2/cgame/cg_servercmds.cpp) | presentation | 11 | 1 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_snapshot.cpp](../../references/OpenJK/codeJK2/cgame/cg_snapshot.cpp) | presentation | 9 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_syscalls.cpp](../../references/OpenJK/codeJK2/cgame/cg_syscalls.cpp) | presentation | 111 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_text.cpp](../../references/OpenJK/codeJK2/cgame/cg_text.cpp) | presentation | 9 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_view.cpp](../../references/OpenJK/codeJK2/cgame/cg_view.cpp) | presentation | 32 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/cg_weapons.cpp](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp) | presentation | 28 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FX_ATSTMain.cpp](../../references/OpenJK/codeJK2/cgame/FX_ATSTMain.cpp) | presentation | 5 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FX_Blaster.cpp](../../references/OpenJK/codeJK2/cgame/FX_Blaster.cpp) | presentation | 4 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FX_Bowcaster.cpp](../../references/OpenJK/codeJK2/cgame/FX_Bowcaster.cpp) | presentation | 3 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FX_BryarPistol.cpp](../../references/OpenJK/codeJK2/cgame/FX_BryarPistol.cpp) | presentation | 6 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FX_DEMP2.cpp](../../references/OpenJK/codeJK2/cgame/FX_DEMP2.cpp) | presentation | 5 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FX_Disruptor.cpp](../../references/OpenJK/codeJK2/cgame/FX_Disruptor.cpp) | presentation | 3 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FX_Emplaced.cpp](../../references/OpenJK/codeJK2/cgame/FX_Emplaced.cpp) | presentation | 3 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FX_Flechette.cpp](../../references/OpenJK/codeJK2/cgame/FX_Flechette.cpp) | presentation | 4 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FX_HeavyRepeater.cpp](../../references/OpenJK/codeJK2/cgame/FX_HeavyRepeater.cpp) | presentation | 6 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FX_RocketLauncher.cpp](../../references/OpenJK/codeJK2/cgame/FX_RocketLauncher.cpp) | presentation | 4 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FxPrimitives.cpp](../../references/OpenJK/codeJK2/cgame/FxPrimitives.cpp) | presentation | 48 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FxPrimitives.h](../../references/OpenJK/codeJK2/cgame/FxPrimitives.h) | presentation | 95 | 120 |
| Outcast | [references/OpenJK/codeJK2/cgame/FxScheduler.cpp](../../references/OpenJK/codeJK2/cgame/FxScheduler.cpp) | presentation | 22 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FxScheduler.h](../../references/OpenJK/codeJK2/cgame/FxScheduler.h) | presentation | 30 | 169 |
| Outcast | [references/OpenJK/codeJK2/cgame/FxSystem.cpp](../../references/OpenJK/codeJK2/cgame/FxSystem.cpp) | presentation | 15 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FxSystem.h](../../references/OpenJK/codeJK2/cgame/FxSystem.h) | presentation | 0 | 20 |
| Outcast | [references/OpenJK/codeJK2/cgame/FxTemplate.cpp](../../references/OpenJK/codeJK2/cgame/FxTemplate.cpp) | presentation | 64 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/FxUtil.cpp](../../references/OpenJK/codeJK2/cgame/FxUtil.cpp) | presentation | 27 | 2 |
| Outcast | [references/OpenJK/codeJK2/cgame/FxUtil.h](../../references/OpenJK/codeJK2/cgame/FxUtil.h) | presentation | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/cgame/strip_objectives.h](../../references/OpenJK/codeJK2/cgame/strip_objectives.h) | mission | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/icarus/BlockStream.cpp](../../references/OpenJK/codeJK2/icarus/BlockStream.cpp) | mission | 38 | 0 |
| Outcast | [references/OpenJK/codeJK2/icarus/blockstream.h](../../references/OpenJK/codeJK2/icarus/blockstream.h) | mission | 13 | 43 |
| Outcast | [references/OpenJK/codeJK2/icarus/icarus.h](../../references/OpenJK/codeJK2/icarus/icarus.h) | mission | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/icarus/Instance.cpp](../../references/OpenJK/codeJK2/icarus/Instance.cpp) | mission | 31 | 0 |
| Outcast | [references/OpenJK/codeJK2/icarus/instance.h](../../references/OpenJK/codeJK2/icarus/instance.h) | mission | 1 | 33 |
| Outcast | [references/OpenJK/codeJK2/icarus/Interface.cpp](../../references/OpenJK/codeJK2/icarus/Interface.cpp) | mission | 1 | 0 |
| Outcast | [references/OpenJK/codeJK2/icarus/interface.h](../../references/OpenJK/codeJK2/icarus/interface.h) | mission | 0 | 1 |
| Outcast | [references/OpenJK/codeJK2/icarus/Interpreter.cpp](../../references/OpenJK/codeJK2/icarus/Interpreter.cpp) | mission | 54 | 0 |
| Outcast | [references/OpenJK/codeJK2/icarus/interpreter.h](../../references/OpenJK/codeJK2/icarus/interpreter.h) | mission | 3 | 68 |
| Outcast | [references/OpenJK/codeJK2/icarus/module.h](../../references/OpenJK/codeJK2/icarus/module.h) | mission | 0 | 0 |
| Outcast | [references/OpenJK/codeJK2/icarus/Sequence.cpp](../../references/OpenJK/codeJK2/icarus/Sequence.cpp) | mission | 20 | 0 |
| Outcast | [references/OpenJK/codeJK2/icarus/sequence.h](../../references/OpenJK/codeJK2/icarus/sequence.h) | mission | 11 | 27 |
| Outcast | [references/OpenJK/codeJK2/icarus/Sequencer.cpp](../../references/OpenJK/codeJK2/icarus/Sequencer.cpp) | mission | 44 | 0 |
| Outcast | [references/OpenJK/codeJK2/icarus/sequencer.h](../../references/OpenJK/codeJK2/icarus/sequencer.h) | mission | 6 | 56 |
| Outcast | [references/OpenJK/codeJK2/icarus/TaskManager.cpp](../../references/OpenJK/codeJK2/icarus/TaskManager.cpp) | mission | 56 | 0 |
| Outcast | [references/OpenJK/codeJK2/icarus/taskmanager.h](../../references/OpenJK/codeJK2/icarus/taskmanager.h) | mission | 11 | 63 |
| Outcast | [references/OpenJK/codeJK2/icarus/Tokenizer.cpp](../../references/OpenJK/codeJK2/icarus/Tokenizer.cpp) | mission | 233 | 0 |
| Outcast | [references/OpenJK/codeJK2/icarus/tokenizer.h](../../references/OpenJK/codeJK2/icarus/tokenizer.h) | mission | 1 | 223 |
| JKX | [src/game/jkx/OutcastRandom.h](../../src/game/jkx/OutcastRandom.h) | systems | 2 | 0 |
| JKX | [src/game/jkx/ai/ActorShock.h](../../src/game/jkx/ai/ActorShock.h) | npc | 1 | 0 |
| JKX | [src/game/jkx/ai/AlertEvents.cpp](../../src/game/jkx/ai/AlertEvents.cpp) | npc | 14 | 4 |
| JKX | [src/game/jkx/ai/AlertEvents.h](../../src/game/jkx/ai/AlertEvents.h) | npc | 0 | 9 |
| JKX | [src/game/jkx/ai/AlertSenses.h](../../src/game/jkx/ai/AlertSenses.h) | npc | 1 | 0 |
| JKX | [src/game/jkx/ai/CeilingTurret.cpp](../../src/game/jkx/ai/CeilingTurret.cpp) | npc | 18 | 0 |
| JKX | [src/game/jkx/ai/CeilingTurret.h](../../src/game/jkx/ai/CeilingTurret.h) | npc | 1 | 40 |
| JKX | [src/game/jkx/ai/GalakMech.cpp](../../src/game/jkx/ai/GalakMech.cpp) | npc | 8 | 0 |
| JKX | [src/game/jkx/ai/GalakMech.h](../../src/game/jkx/ai/GalakMech.h) | npc | 0 | 12 |
| JKX | [src/game/jkx/ai/GalakShield.h](../../src/game/jkx/ai/GalakShield.h) | npc | 4 | 5 |
| JKX | [src/game/jkx/ai/Gonk.cpp](../../src/game/jkx/ai/Gonk.cpp) | npc | 4 | 0 |
| JKX | [src/game/jkx/ai/Gonk.h](../../src/game/jkx/ai/Gonk.h) | npc | 0 | 4 |
| JKX | [src/game/jkx/ai/GroundDroid.cpp](../../src/game/jkx/ai/GroundDroid.cpp) | npc | 12 | 0 |
| JKX | [src/game/jkx/ai/GroundDroid.h](../../src/game/jkx/ai/GroundDroid.h) | npc | 0 | 12 |
| JKX | [src/game/jkx/ai/ImperialProbe.cpp](../../src/game/jkx/ai/ImperialProbe.cpp) | npc | 14 | 0 |
| JKX | [src/game/jkx/ai/ImperialProbe.h](../../src/game/jkx/ai/ImperialProbe.h) | npc | 0 | 16 |
| JKX | [src/game/jkx/ai/Interrogator.cpp](../../src/game/jkx/ai/Interrogator.cpp) | npc | 6 | 0 |
| JKX | [src/game/jkx/ai/Interrogator.h](../../src/game/jkx/ai/Interrogator.h) | npc | 0 | 6 |
| JKX | [src/game/jkx/ai/Jedi.cpp](../../src/game/jkx/ai/Jedi.cpp) | jedi | 177 | 0 |
| JKX | [src/game/jkx/ai/Jedi.h](../../src/game/jkx/ai/Jedi.h) | jedi | 0 | 199 |
| JKX | [src/game/jkx/ai/JediTactics.h](../../src/game/jkx/ai/JediTactics.h) | jedi | 72 | 3 |
| JKX | [src/game/jkx/ai/MouseDroid.cpp](../../src/game/jkx/ai/MouseDroid.cpp) | npc | 8 | 0 |
| JKX | [src/game/jkx/ai/MouseDroid.h](../../src/game/jkx/ai/MouseDroid.h) | npc | 0 | 9 |
| JKX | [src/game/jkx/ai/MouseSpawner.cpp](../../src/game/jkx/ai/MouseSpawner.cpp) | npc | 4 | 0 |
| JKX | [src/game/jkx/ai/MouseSpawner.h](../../src/game/jkx/ai/MouseSpawner.h) | npc | 0 | 5 |
| JKX | [src/game/jkx/ai/NPC.cpp](../../src/game/jkx/ai/NPC.cpp) | npc | 127 | 2 |
| JKX | [src/game/jkx/ai/NPC.h](../../src/game/jkx/ai/NPC.h) | npc | 0 | 161 |
| JKX | [src/game/jkx/ai/NPCPain.h](../../src/game/jkx/ai/NPCPain.h) | npc | 1 | 0 |
| JKX | [src/game/jkx/ai/NPC_Weapon.cpp](../../src/game/jkx/ai/NPC_Weapon.cpp) | npc | 33 | 0 |
| JKX | [src/game/jkx/ai/PortableSentry.cpp](../../src/game/jkx/ai/PortableSentry.cpp) | npc | 11 | 0 |
| JKX | [src/game/jkx/ai/PortableSentry.h](../../src/game/jkx/ai/PortableSentry.h) | npc | 2 | 25 |
| JKX | [src/game/jkx/ai/ProbeFlight.h](../../src/game/jkx/ai/ProbeFlight.h) | npc | 9 | 0 |
| JKX | [src/game/jkx/ai/Sentry.cpp](../../src/game/jkx/ai/Sentry.cpp) | npc | 10 | 0 |
| JKX | [src/game/jkx/ai/Sentry.h](../../src/game/jkx/ai/Sentry.h) | npc | 1 | 17 |
| JKX | [src/game/jkx/ai/SightGrid.cpp](../../src/game/jkx/ai/SightGrid.cpp) | npc | 3 | 0 |
| JKX | [src/game/jkx/ai/SightGrid.h](../../src/game/jkx/ai/SightGrid.h) | npc | 0 | 0 |
| JKX | [src/game/jkx/ai/Squad.cpp](../../src/game/jkx/ai/Squad.cpp) | npc | 19 | 0 |
| JKX | [src/game/jkx/ai/Squad.h](../../src/game/jkx/ai/Squad.h) | npc | 0 | 14 |
| JKX | [src/game/jkx/ai/SquadTactics.h](../../src/game/jkx/ai/SquadTactics.h) | npc | 11 | 0 |
| JKX | [src/game/jkx/ai/Stormtrooper.cpp](../../src/game/jkx/ai/Stormtrooper.cpp) | npc | 19 | 0 |
| JKX | [src/game/jkx/ai/Stormtrooper.h](../../src/game/jkx/ai/Stormtrooper.h) | npc | 0 | 18 |
| JKX | [src/game/jkx/ai/StormtrooperTactics.h](../../src/game/jkx/ai/StormtrooperTactics.h) | npc | 4 | 0 |
| JKX | [src/game/jkx/ai/Waypoints.cpp](../../src/game/jkx/ai/Waypoints.cpp) | npc | 9 | 4 |
| JKX | [src/game/jkx/ai/Waypoints.h](../../src/game/jkx/ai/Waypoints.h) | npc | 0 | 0 |
| JKX | [src/game/jkx/camera/MouseCamera.cpp](../../src/game/jkx/camera/MouseCamera.cpp) | mission | 8 | 0 |
| JKX | [src/game/jkx/camera/MouseCamera.h](../../src/game/jkx/camera/MouseCamera.h) | mission | 1 | 12 |
| JKX | [src/game/jkx/camera/PlayerViewControl.inl](../../src/game/jkx/camera/PlayerViewControl.inl) | presentation | 7 | 0 |
| JKX | [src/game/jkx/camera/SecurityViewCamera.cpp](../../src/game/jkx/camera/SecurityViewCamera.cpp) | mission | 11 | 0 |
| JKX | [src/game/jkx/camera/SecurityViewCamera.h](../../src/game/jkx/camera/SecurityViewCamera.h) | mission | 0 | 10 |
| JKX | [src/game/jkx/entity/FixedBeam.cpp](../../src/game/jkx/entity/FixedBeam.cpp) | world | 5 | 0 |
| JKX | [src/game/jkx/entity/FixedBeam.h](../../src/game/jkx/entity/FixedBeam.h) | world | 0 | 9 |
| JKX | [src/game/jkx/entity/FloorStation.cpp](../../src/game/jkx/entity/FloorStation.cpp) | world | 3 | 0 |
| JKX | [src/game/jkx/entity/FloorStation.h](../../src/game/jkx/entity/FloorStation.h) | world | 0 | 3 |
| JKX | [src/game/jkx/entity/HallTrail.cpp](../../src/game/jkx/entity/HallTrail.cpp) | world | 1 | 0 |
| JKX | [src/game/jkx/entity/HallTrail.h](../../src/game/jkx/entity/HallTrail.h) | world | 0 | 1 |
| JKX | [src/game/jkx/entity/HallTrailPulse.cpp](../../src/game/jkx/entity/HallTrailPulse.cpp) | world | 6 | 0 |
| JKX | [src/game/jkx/entity/HallTrailPulse.h](../../src/game/jkx/entity/HallTrailPulse.h) | world | 0 | 12 |
| JKX | [src/game/jkx/entity/Maglock.cpp](../../src/game/jkx/entity/Maglock.cpp) | world | 7 | 0 |
| JKX | [src/game/jkx/entity/Maglock.h](../../src/game/jkx/entity/Maglock.h) | world | 0 | 7 |
| JKX | [src/game/jkx/entity/MovingBeamTarget.cpp](../../src/game/jkx/entity/MovingBeamTarget.cpp) | world | 12 | 0 |
| JKX | [src/game/jkx/entity/MovingBeamTarget.h](../../src/game/jkx/entity/MovingBeamTarget.h) | world | 0 | 18 |
| JKX | [src/game/jkx/entity/SeveredLimb.cpp](../../src/game/jkx/entity/SeveredLimb.cpp) | combat | 13 | 8 |
| JKX | [src/game/jkx/entity/SeveredLimb.h](../../src/game/jkx/entity/SeveredLimb.h) | combat | 0 | 22 |
| JKX | [src/game/jkx/entity/StationPolicy.h](../../src/game/jkx/entity/StationPolicy.h) | world | 3 | 0 |
| JKX | [src/game/jkx/gamesys/ClassicDatapad.inl](../../src/game/jkx/gamesys/ClassicDatapad.inl) | presentation | 4 | 11 |
| JKX | [src/game/jkx/gamesys/ClassicHud.inl](../../src/game/jkx/gamesys/ClassicHud.inl) | presentation | 9 | 7 |
| JKX | [src/game/jkx/gamesys/Crosshair.inl](../../src/game/jkx/gamesys/Crosshair.inl) | systems | 4 | 0 |
| JKX | [src/game/jkx/gamesys/ForceJump.inl](../../src/game/jkx/gamesys/ForceJump.inl) | player | 8 | 0 |
| JKX | [src/game/jkx/gamesys/ForceThrowLoose.inl](../../src/game/jkx/gamesys/ForceThrowLoose.inl) | force | 3 | 0 |
| JKX | [src/game/jkx/gamesys/Jump.h](../../src/game/jkx/gamesys/Jump.h) | player | 1 | 0 |
| JKX | [src/game/jkx/gamesys/LightAmpGoggles.inl](../../src/game/jkx/gamesys/LightAmpGoggles.inl) | presentation | 4 | 0 |
| JKX | [src/game/jkx/gamesys/PlayerAnimation.inl](../../src/game/jkx/gamesys/PlayerAnimation.inl) | player | 7 | 0 |
| JKX | [src/game/jkx/gamesys/PlayerForce.inl](../../src/game/jkx/gamesys/PlayerForce.inl) | force | 16 | 0 |
| JKX | [src/game/jkx/gamesys/Roll.inl](../../src/game/jkx/gamesys/Roll.inl) | systems | 1 | 0 |
| JKX | [src/game/jkx/gamesys/ShieldContact.h](../../src/game/jkx/gamesys/ShieldContact.h) | systems | 1 | 0 |
| JKX | [src/game/jkx/gamesys/ShieldImpact.inl](../../src/game/jkx/gamesys/ShieldImpact.inl) | combat | 3 | 0 |
| JKX | [src/game/jkx/script/AffectEvents.inl](../../src/game/jkx/script/AffectEvents.inl) | mission | 8 | 0 |
| JKX | [src/game/jkx/script/CinematicMusic.cpp](../../src/game/jkx/script/CinematicMusic.cpp) | mission | 1 | 0 |
| JKX | [src/game/jkx/script/CinematicMusic.h](../../src/game/jkx/script/CinematicMusic.h) | mission | 0 | 1 |
| JKX | [src/game/jkx/script/CinematicSpawner.cpp](../../src/game/jkx/script/CinematicSpawner.cpp) | mission | 4 | 0 |
| JKX | [src/game/jkx/script/CinematicSpawner.h](../../src/game/jkx/script/CinematicSpawner.h) | mission | 0 | 5 |
| JKX | [src/game/jkx/script/Objectives.inl](../../src/game/jkx/script/Objectives.inl) | mission | 2 | 0 |
| JKX | [src/game/jkx/script/PlayerEvents.inl](../../src/game/jkx/script/PlayerEvents.inl) | mission | 1 | 0 |
| JKX | [src/game/jkx/script/PropertyEvents.inl](../../src/game/jkx/script/PropertyEvents.inl) | mission | 7 | 0 |
| JKX | [src/game/jkx/script/Relay.cpp](../../src/game/jkx/script/Relay.cpp) | mission | 5 | 0 |
| JKX | [src/game/jkx/script/Relay.h](../../src/game/jkx/script/Relay.h) | mission | 0 | 7 |
| JKX | [src/game/jkx/script/Score.cpp](../../src/game/jkx/script/Score.cpp) | mission | 16 | 0 |
| JKX | [src/game/jkx/script/Score.h](../../src/game/jkx/script/Score.h) | mission | 0 | 27 |
| JKX | [src/game/jkx/script/ScriptRunner.cpp](../../src/game/jkx/script/ScriptRunner.cpp) | mission | 6 | 0 |
| JKX | [src/game/jkx/script/ScriptRunner.h](../../src/game/jkx/script/ScriptRunner.h) | mission | 0 | 10 |
| JKX | [src/game/jkx/script/TargetEvents.inl](../../src/game/jkx/script/TargetEvents.inl) | mission | 3 | 0 |
| JKX | [src/game/jkx/script/VariableEvents.inl](../../src/game/jkx/script/VariableEvents.inl) | mission | 5 | 0 |
| JKX | [src/game/jkx/vehicle/Emplaced.cpp](../../src/game/jkx/vehicle/Emplaced.cpp) | world | 9 | 0 |
| JKX | [src/game/jkx/vehicle/Emplaced.h](../../src/game/jkx/vehicle/Emplaced.h) | world | 0 | 9 |
| JKX | [src/game/jkx/vehicle/WeaponEmplaced.cpp](../../src/game/jkx/vehicle/WeaponEmplaced.cpp) | weapon | 4 | 0 |
| JKX | [src/game/jkx/vehicle/WeaponEmplaced.h](../../src/game/jkx/vehicle/WeaponEmplaced.h) | weapon | 0 | 4 |
| JKX | [src/game/jkx/weapon/ArsenalPickup.cpp](../../src/game/jkx/weapon/ArsenalPickup.cpp) | weapon | 3 | 0 |
| JKX | [src/game/jkx/weapon/ArsenalPickup.h](../../src/game/jkx/weapon/ArsenalPickup.h) | weapon | 0 | 3 |
| JKX | [src/game/jkx/weapon/ArsenalPickupPolicy.h](../../src/game/jkx/weapon/ArsenalPickupPolicy.h) | weapon | 3 | 4 |
| JKX | [src/game/jkx/weapon/Blaster.h](../../src/game/jkx/weapon/Blaster.h) | weapon | 6 | 0 |
| JKX | [src/game/jkx/weapon/BoltProjectile.cpp](../../src/game/jkx/weapon/BoltProjectile.cpp) | weapon | 14 | 0 |
| JKX | [src/game/jkx/weapon/BoltProjectile.h](../../src/game/jkx/weapon/BoltProjectile.h) | weapon | 0 | 22 |
| JKX | [src/game/jkx/weapon/DeployedCharge.cpp](../../src/game/jkx/weapon/DeployedCharge.cpp) | weapon | 15 | 0 |
| JKX | [src/game/jkx/weapon/DeployedCharge.h](../../src/game/jkx/weapon/DeployedCharge.h) | weapon | 0 | 18 |
| JKX | [src/game/jkx/weapon/ForceGrip.h](../../src/game/jkx/weapon/ForceGrip.h) | force | 7 | 0 |
| JKX | [src/game/jkx/weapon/ForceLightning.h](../../src/game/jkx/weapon/ForceLightning.h) | force | 4 | 0 |
| JKX | [src/game/jkx/weapon/ForcePresentation.h](../../src/game/jkx/weapon/ForcePresentation.h) | force | 8 | 0 |
| JKX | [src/game/jkx/weapon/ForceSpeed.h](../../src/game/jkx/weapon/ForceSpeed.h) | force | 3 | 0 |
| JKX | [src/game/jkx/weapon/HitLocation.h](../../src/game/jkx/weapon/HitLocation.h) | systems | 3 | 5 |
| JKX | [src/game/jkx/weapon/JK2CombatPolicy.h](../../src/game/jkx/weapon/JK2CombatPolicy.h) | combat | 14 | 2 |
| JKX | [src/game/jkx/weapon/LooseSaber.cpp](../../src/game/jkx/weapon/LooseSaber.cpp) | saber | 10 | 0 |
| JKX | [src/game/jkx/weapon/LooseSaber.h](../../src/game/jkx/weapon/LooseSaber.h) | saber | 0 | 9 |
| JKX | [src/game/jkx/weapon/PlayerSaber.inl](../../src/game/jkx/weapon/PlayerSaber.inl) | saber | 4 | 0 |
| JKX | [src/game/jkx/weapon/SaberBlade.h](../../src/game/jkx/weapon/SaberBlade.h) | saber | 29 | 0 |
| JKX | [src/game/jkx/weapon/SaberBodyTrace.h](../../src/game/jkx/weapon/SaberBodyTrace.h) | saber | 8 | 17 |
| JKX | [src/game/jkx/weapon/SaberClash.h](../../src/game/jkx/weapon/SaberClash.h) | saber | 0 | 0 |
| JKX | [src/game/jkx/weapon/SaberLock.h](../../src/game/jkx/weapon/SaberLock.h) | saber | 10 | 2 |
| JKX | [src/game/jkx/weapon/SaberModelTrace.h](../../src/game/jkx/weapon/SaberModelTrace.h) | saber | 1 | 0 |
| JKX | [src/game/jkx/weapon/SaberMoveController.cpp](../../src/game/jkx/weapon/SaberMoveController.cpp) | saber | 85 | 69 |
| JKX | [src/game/jkx/weapon/SaberMoveController.h](../../src/game/jkx/weapon/SaberMoveController.h) | saber | 9 | 63 |
| JKX | [src/game/jkx/weapon/SaberMoveData.cpp](../../src/game/jkx/weapon/SaberMoveData.cpp) | saber | 0 | 0 |
| JKX | [src/game/jkx/weapon/SaberMoveData.h](../../src/game/jkx/weapon/SaberMoveData.h) | saber | 21 | 10 |
| JKX | [src/game/jkx/weapon/SaberOffense.h](../../src/game/jkx/weapon/SaberOffense.h) | mission | 20 | 2 |
| JKX | [src/game/jkx/weapon/SaberPresentation.cpp](../../src/game/jkx/weapon/SaberPresentation.cpp) | saber | 14 | 2 |
| JKX | [src/game/jkx/weapon/SaberPresentation.h](../../src/game/jkx/weapon/SaberPresentation.h) | saber | 4 | 28 |
| JKX | [src/game/jkx/weapon/SaberSweep.h](../../src/game/jkx/weapon/SaberSweep.h) | saber | 15 | 0 |
| JKX | [src/game/jkx/weapon/ThermalProjectile.cpp](../../src/game/jkx/weapon/ThermalProjectile.cpp) | weapon | 5 | 0 |
| JKX | [src/game/jkx/weapon/ThermalProjectile.h](../../src/game/jkx/weapon/ThermalProjectile.h) | weapon | 0 | 5 |
| JKX | [src/game/jkx/weapon/TripMine.cpp](../../src/game/jkx/weapon/TripMine.cpp) | weapon | 10 | 0 |
| JKX | [src/game/jkx/weapon/TripMine.h](../../src/game/jkx/weapon/TripMine.h) | weapon | 0 | 14 |
| JKX | [src/game/jkx/weapon/Weapon.cpp](../../src/game/jkx/weapon/Weapon.cpp) | weapon | 9 | 0 |
| JKX | [src/game/jkx/weapon/Weapon.h](../../src/game/jkx/weapon/Weapon.h) | weapon | 1 | 10 |
| JKX | [src/game/jkx/weapon/WeaponBaton.cpp](../../src/game/jkx/weapon/WeaponBaton.cpp) | weapon | 7 | 0 |
| JKX | [src/game/jkx/weapon/WeaponBaton.h](../../src/game/jkx/weapon/WeaponBaton.h) | weapon | 0 | 8 |
| JKX | [src/game/jkx/weapon/WeaponBowcaster.cpp](../../src/game/jkx/weapon/WeaponBowcaster.cpp) | weapon | 6 | 0 |
| JKX | [src/game/jkx/weapon/WeaponBowcaster.h](../../src/game/jkx/weapon/WeaponBowcaster.h) | weapon | 1 | 8 |
| JKX | [src/game/jkx/weapon/WeaponBryar.cpp](../../src/game/jkx/weapon/WeaponBryar.cpp) | weapon | 9 | 0 |
| JKX | [src/game/jkx/weapon/WeaponBryar.h](../../src/game/jkx/weapon/WeaponBryar.h) | weapon | 1 | 13 |
| JKX | [src/game/jkx/weapon/WeaponDEMP2.cpp](../../src/game/jkx/weapon/WeaponDEMP2.cpp) | weapon | 6 | 0 |
| JKX | [src/game/jkx/weapon/WeaponDEMP2.h](../../src/game/jkx/weapon/WeaponDEMP2.h) | weapon | 1 | 8 |
| JKX | [src/game/jkx/weapon/WeaponDetPack.cpp](../../src/game/jkx/weapon/WeaponDetPack.cpp) | weapon | 3 | 0 |
| JKX | [src/game/jkx/weapon/WeaponDetPack.h](../../src/game/jkx/weapon/WeaponDetPack.h) | weapon | 0 | 4 |
| JKX | [src/game/jkx/weapon/WeaponDisruptor.cpp](../../src/game/jkx/weapon/WeaponDisruptor.cpp) | weapon | 6 | 0 |
| JKX | [src/game/jkx/weapon/WeaponDisruptor.h](../../src/game/jkx/weapon/WeaponDisruptor.h) | weapon | 0 | 7 |
| JKX | [src/game/jkx/weapon/WeaponE11.cpp](../../src/game/jkx/weapon/WeaponE11.cpp) | weapon | 3 | 0 |
| JKX | [src/game/jkx/weapon/WeaponE11.h](../../src/game/jkx/weapon/WeaponE11.h) | weapon | 0 | 3 |
| JKX | [src/game/jkx/weapon/WeaponFire.cpp](../../src/game/jkx/weapon/WeaponFire.cpp) | weapon | 24 | 6 |
| JKX | [src/game/jkx/weapon/WeaponFire.h](../../src/game/jkx/weapon/WeaponFire.h) | weapon | 0 | 25 |
| JKX | [src/game/jkx/weapon/WeaponFlechette.cpp](../../src/game/jkx/weapon/WeaponFlechette.cpp) | weapon | 2 | 0 |
| JKX | [src/game/jkx/weapon/WeaponFlechette.h](../../src/game/jkx/weapon/WeaponFlechette.h) | weapon | 0 | 2 |
| JKX | [src/game/jkx/weapon/WeaponPresentation.cpp](../../src/game/jkx/weapon/WeaponPresentation.cpp) | presentation | 10 | 0 |
| JKX | [src/game/jkx/weapon/WeaponPresentation.h](../../src/game/jkx/weapon/WeaponPresentation.h) | presentation | 3 | 16 |
| JKX | [src/game/jkx/weapon/WeaponRepeater.cpp](../../src/game/jkx/weapon/WeaponRepeater.cpp) | weapon | 2 | 0 |
| JKX | [src/game/jkx/weapon/WeaponRepeater.h](../../src/game/jkx/weapon/WeaponRepeater.h) | weapon | 0 | 2 |
| JKX | [src/game/jkx/weapon/WeaponRocket.cpp](../../src/game/jkx/weapon/WeaponRocket.cpp) | weapon | 8 | 0 |
| JKX | [src/game/jkx/weapon/WeaponRocket.h](../../src/game/jkx/weapon/WeaponRocket.h) | weapon | 0 | 13 |
| JKX | [src/game/jkx/weapon/WeaponSaber.cpp](../../src/game/jkx/weapon/WeaponSaber.cpp) | saber | 77 | 2 |
| JKX | [src/game/jkx/weapon/WeaponSaber.h](../../src/game/jkx/weapon/WeaponSaber.h) | saber | 0 | 82 |
| JKX | [src/game/jkx/weapon/WeaponThermal.cpp](../../src/game/jkx/weapon/WeaponThermal.cpp) | weapon | 7 | 0 |
| JKX | [src/game/jkx/weapon/WeaponThermal.h](../../src/game/jkx/weapon/WeaponThermal.h) | weapon | 0 | 10 |
| JKX | [src/game/jkx/weapon/WeaponTripMine.cpp](../../src/game/jkx/weapon/WeaponTripMine.cpp) | weapon | 2 | 0 |
| JKX | [src/game/jkx/weapon/WeaponTripMine.h](../../src/game/jkx/weapon/WeaponTripMine.h) | weapon | 0 | 2 |
| Converter | [src/tools/q3converter/Q3Archive.cpp](../../src/tools/q3converter/Q3Archive.cpp) | systems | 16 | 0 |
| Converter | [src/tools/q3converter/Q3Archive.h](../../src/tools/q3converter/Q3Archive.h) | systems | 2 | 34 |
| Converter | [src/tools/q3converter/Q3ArsenalPickups.h](../../src/tools/q3converter/Q3ArsenalPickups.h) | weapon | 2 | 4 |
| Converter | [src/tools/q3converter/Q3Assets.cpp](../../src/tools/q3converter/Q3Assets.cpp) | systems | 11 | 0 |
| Converter | [src/tools/q3converter/Q3Assets.h](../../src/tools/q3converter/Q3Assets.h) | systems | 2 | 15 |
| Converter | [src/tools/q3converter/Q3BespinGroups.cpp](../../src/tools/q3converter/Q3BespinGroups.cpp) | systems | 10 | 3 |
| Converter | [src/tools/q3converter/Q3BespinGroups.h](../../src/tools/q3converter/Q3BespinGroups.h) | systems | 0 | 0 |
| Converter | [src/tools/q3converter/Q3BespinRanking.cpp](../../src/tools/q3converter/Q3BespinRanking.cpp) | systems | 9 | 7 |
| Converter | [src/tools/q3converter/Q3BespinRanking.h](../../src/tools/q3converter/Q3BespinRanking.h) | systems | 0 | 2 |
| Converter | [src/tools/q3converter/Q3BespinReceivers.cpp](../../src/tools/q3converter/Q3BespinReceivers.cpp) | systems | 6 | 0 |
| Converter | [src/tools/q3converter/Q3BespinReceivers.h](../../src/tools/q3converter/Q3BespinReceivers.h) | systems | 0 | 3 |
| Converter | [src/tools/q3converter/Q3BespinShaping.cpp](../../src/tools/q3converter/Q3BespinShaping.cpp) | systems | 6 | 2 |
| Converter | [src/tools/q3converter/Q3BespinShaping.h](../../src/tools/q3converter/Q3BespinShaping.h) | systems | 0 | 4 |
| Converter | [src/tools/q3converter/Q3Bsp.cpp](../../src/tools/q3converter/Q3Bsp.cpp) | systems | 38 | 2 |
| Converter | [src/tools/q3converter/Q3Bsp.h](../../src/tools/q3converter/Q3Bsp.h) | systems | 0 | 101 |
| Converter | [src/tools/q3converter/Q3Convert.cpp](../../src/tools/q3converter/Q3Convert.cpp) | systems | 319 | 249 |
| Converter | [src/tools/q3converter/Q3Convert.h](../../src/tools/q3converter/Q3Convert.h) | systems | 0 | 0 |
| Converter | [src/tools/q3converter/Q3DoorSoundSets.cpp](../../src/tools/q3converter/Q3DoorSoundSets.cpp) | presentation | 4 | 0 |
| Converter | [src/tools/q3converter/Q3DoorSoundSets.h](../../src/tools/q3converter/Q3DoorSoundSets.h) | presentation | 0 | 8 |
| Converter | [src/tools/q3converter/Q3Entities.cpp](../../src/tools/q3converter/Q3Entities.cpp) | systems | 20 | 3 |
| Converter | [src/tools/q3converter/Q3Entities.h](../../src/tools/q3converter/Q3Entities.h) | systems | 0 | 48 |
| Converter | [src/tools/q3converter/Q3Geometry.cpp](../../src/tools/q3converter/Q3Geometry.cpp) | systems | 16 | 3 |
| Converter | [src/tools/q3converter/Q3Geometry.h](../../src/tools/q3converter/Q3Geometry.h) | systems | 0 | 48 |
| Converter | [src/tools/q3converter/Q3Icarus.cpp](../../src/tools/q3converter/Q3Icarus.cpp) | mission | 94 | 26 |
| Converter | [src/tools/q3converter/Q3Icarus.h](../../src/tools/q3converter/Q3Icarus.h) | mission | 0 | 29 |
| Converter | [src/tools/q3converter/Q3LightLayout.cpp](../../src/tools/q3converter/Q3LightLayout.cpp) | systems | 22 | 22 |
| Converter | [src/tools/q3converter/Q3LightLayout.h](../../src/tools/q3converter/Q3LightLayout.h) | systems | 0 | 17 |
| Converter | [src/tools/q3converter/Q3LightRefresh.cpp](../../src/tools/q3converter/Q3LightRefresh.cpp) | systems | 12 | 3 |
| Converter | [src/tools/q3converter/Q3Lights.cpp](../../src/tools/q3converter/Q3Lights.cpp) | systems | 53 | 9 |
| Converter | [src/tools/q3converter/Q3Lights.h](../../src/tools/q3converter/Q3Lights.h) | systems | 0 | 152 |
| Converter | [src/tools/q3converter/Q3Lwo.cpp](../../src/tools/q3converter/Q3Lwo.cpp) | systems | 24 | 11 |
| Converter | [src/tools/q3converter/Q3Lwo.h](../../src/tools/q3converter/Q3Lwo.h) | systems | 0 | 22 |
| Converter | [src/tools/q3converter/Q3Map.cpp](../../src/tools/q3converter/Q3Map.cpp) | systems | 50 | 5 |
| Converter | [src/tools/q3converter/Q3Map.h](../../src/tools/q3converter/Q3Map.h) | systems | 0 | 316 |
| Converter | [src/tools/q3converter/Q3Material.cpp](../../src/tools/q3converter/Q3Material.cpp) | systems | 31 | 5 |
| Converter | [src/tools/q3converter/Q3Material.h](../../src/tools/q3converter/Q3Material.h) | systems | 0 | 117 |
| Converter | [src/tools/q3converter/Q3Md3.cpp](../../src/tools/q3converter/Q3Md3.cpp) | systems | 11 | 2 |
| Converter | [src/tools/q3converter/Q3Md3.h](../../src/tools/q3converter/Q3Md3.h) | systems | 0 | 2 |
| Converter | [src/tools/q3converter/Q3Proc.cpp](../../src/tools/q3converter/Q3Proc.cpp) | systems | 4 | 0 |
| Converter | [src/tools/q3converter/Q3Proc.h](../../src/tools/q3converter/Q3Proc.h) | systems | 3 | 29 |
| Converter | [src/tools/q3converter/Q3ProcLoad.cpp](../../src/tools/q3converter/Q3ProcLoad.cpp) | systems | 10 | 11 |
| Converter | [src/tools/q3converter/Q3ProcVolume.cpp](../../src/tools/q3converter/Q3ProcVolume.cpp) | systems | 22 | 13 |
| Converter | [src/tools/q3converter/Q3RavenText.cpp](../../src/tools/q3converter/Q3RavenText.cpp) | systems | 9 | 0 |
| Converter | [src/tools/q3converter/Q3Roff.h](../../src/tools/q3converter/Q3Roff.h) | mission | 1 | 11 |
| Converter | [src/tools/q3converter/Q3Shader.cpp](../../src/tools/q3converter/Q3Shader.cpp) | systems | 27 | 0 |
| Converter | [src/tools/q3converter/Q3Shader.h](../../src/tools/q3converter/Q3Shader.h) | systems | 0 | 74 |
| Converter | [src/tools/q3converter/Q3ShaderLibrary.cpp](../../src/tools/q3converter/Q3ShaderLibrary.cpp) | systems | 15 | 0 |
| Converter | [src/tools/q3converter/Q3ShaderLibrary.h](../../src/tools/q3converter/Q3ShaderLibrary.h) | systems | 2 | 34 |
| Converter | [src/tools/q3converter/Q3Skeletal.cpp](../../src/tools/q3converter/Q3Skeletal.cpp) | systems | 60 | 12 |
| Converter | [src/tools/q3converter/Q3Skeletal.h](../../src/tools/q3converter/Q3Skeletal.h) | systems | 0 | 66 |
| Converter | [src/tools/q3converter/Q3SourceGrid.cpp](../../src/tools/q3converter/Q3SourceGrid.cpp) | systems | 4 | 2 |
| Converter | [src/tools/q3converter/Q3SourceGrid.h](../../src/tools/q3converter/Q3SourceGrid.h) | systems | 1 | 22 |
| Converter | [src/tools/q3converter/Q3SourceGridWrite.cpp](../../src/tools/q3converter/Q3SourceGridWrite.cpp) | systems | 6 | 0 |
| Converter | [src/tools/q3converter/Q3SourceGridWrite.h](../../src/tools/q3converter/Q3SourceGridWrite.h) | systems | 0 | 6 |
| Converter | [src/tools/q3converter/Q3Surface.h](../../src/tools/q3converter/Q3Surface.h) | systems | 7 | 2 |
| Converter | [src/tools/q3converter/Q3TriangleTrace.cpp](../../src/tools/q3converter/Q3TriangleTrace.cpp) | systems | 9 | 0 |
| Converter | [src/tools/q3converter/Q3TriangleTrace.h](../../src/tools/q3converter/Q3TriangleTrace.h) | systems | 1 | 22 |
| Converter | [src/tools/q3converter/Q3Waypoints.h](../../src/tools/q3converter/Q3Waypoints.h) | systems | 1 | 0 |
| Converter | [src/tools/q3converter/RavenFlags.h](../../src/tools/q3converter/RavenFlags.h) | systems | 0 | 0 |
| SDK delta | [src/game/AF.cpp](../../src/game/AF.cpp) | systems | 31 | 0 |
| SDK delta | [src/game/AF.h](../../src/game/AF.h) | systems | 7 | 51 |
| SDK delta | [src/game/Actor.cpp](../../src/game/Actor.cpp) | systems | 168 | 3 |
| SDK delta | [src/game/Actor.h](../../src/game/Actor.h) | systems | 13 | 239 |
| SDK delta | [src/game/Camera.cpp](../../src/game/Camera.cpp) | mission | 80 | 0 |
| SDK delta | [src/game/Camera.h](../../src/game/Camera.h) | mission | 11 | 80 |
| SDK delta | [src/game/ClassicLights.cpp](../../src/game/ClassicLights.cpp) | presentation | 21 | 18 |
| SDK delta | [src/game/Effect.cpp](../../src/game/Effect.cpp) | presentation | 25 | 0 |
| SDK delta | [src/game/Effect.h](../../src/game/Effect.h) | presentation | 1 | 33 |
| SDK delta | [src/game/Entity.cpp](../../src/game/Entity.cpp) | world | 325 | 0 |
| SDK delta | [src/game/Entity.h](../../src/game/Entity.h) | world | 29 | 423 |
| SDK delta | [src/game/Game.h](../../src/game/Game.h) | systems | 6 | 281 |
| SDK delta | [src/game/Game_local.cpp](../../src/game/Game_local.cpp) | systems | 321 | 69 |
| SDK delta | [src/game/Game_local.h](../../src/game/Game_local.h) | systems | 88 | 749 |
| SDK delta | [src/game/IK.cpp](../../src/game/IK.cpp) | player | 28 | 0 |
| SDK delta | [src/game/Item.cpp](../../src/game/Item.cpp) | world | 100 | 4 |
| SDK delta | [src/game/Item.h](../../src/game/Item.h) | world | 5 | 128 |
| SDK delta | [src/game/Light.cpp](../../src/game/Light.cpp) | systems | 64 | 0 |
| SDK delta | [src/game/Light.h](../../src/game/Light.h) | systems | 4 | 81 |
| SDK delta | [src/game/LightGridBakeFilter.h](../../src/game/LightGridBakeFilter.h) | systems | 2 | 0 |
| SDK delta | [src/game/Misc.cpp](../../src/game/Misc.cpp) | world | 215 | 0 |
| SDK delta | [src/game/Misc.h](../../src/game/Misc.h) | world | 6 | 285 |
| SDK delta | [src/game/Mover.cpp](../../src/game/Mover.cpp) | world | 261 | 0 |
| SDK delta | [src/game/Mover.h](../../src/game/Mover.h) | world | 11 | 349 |
| SDK delta | [src/game/Player.cpp](../../src/game/Player.cpp) | player | 487 | 23 |
| SDK delta | [src/game/Player.h](../../src/game/Player.h) | player | 60 | 1002 |
| SDK delta | [src/game/PlayerView.cpp](../../src/game/PlayerView.cpp) | presentation | 37 | 0 |
| SDK delta | [src/game/PlayerView.h](../../src/game/PlayerView.h) | presentation | 3 | 122 |
| SDK delta | [src/game/Projectile.cpp](../../src/game/Projectile.cpp) | weapon | 75 | 0 |
| SDK delta | [src/game/Projectile.h](../../src/game/Projectile.h) | weapon | 8 | 154 |
| SDK delta | [src/game/Sound.cpp](../../src/game/Sound.cpp) | presentation | 17 | 0 |
| SDK delta | [src/game/Sound.h](../../src/game/Sound.h) | presentation | 0 | 24 |
| SDK delta | [src/game/Target.cpp](../../src/game/Target.cpp) | world | 74 | 0 |
| SDK delta | [src/game/Target.h](../../src/game/Target.h) | world | 0 | 91 |
| SDK delta | [src/game/Trigger.cpp](../../src/game/Trigger.cpp) | world | 71 | 0 |
| SDK delta | [src/game/Trigger.h](../../src/game/Trigger.h) | world | 0 | 102 |
| SDK delta | [src/game/Weapon.cpp](../../src/game/Weapon.cpp) | weapon | 165 | 0 |
| SDK delta | [src/game/Weapon.h](../../src/game/Weapon.h) | weapon | 21 | 319 |
| SDK delta | [src/game/WorldSpawn.cpp](../../src/game/WorldSpawn.cpp) | world | 6 | 0 |
| SDK delta | [src/game/WorldSpawn.h](../../src/game/WorldSpawn.h) | world | 0 | 5 |
| SDK delta | [src/game/ai/AAS_tactical.cpp](../../src/game/ai/AAS_tactical.cpp) | npc | 59 | 70 |
| SDK delta | [src/game/ai/AI.cpp](../../src/game/ai/AI.cpp) | npc | 143 | 0 |
| SDK delta | [src/game/ai/AI.h](../../src/game/ai/AI.h) | npc | 66 | 759 |
| SDK delta | [src/game/ai/AI_Actions.cpp](../../src/game/ai/AI_Actions.cpp) | npc | 26 | 2 |
| SDK delta | [src/game/ai/AI_Debug.cpp](../../src/game/ai/AI_Debug.cpp) | npc | 3 | 0 |
| SDK delta | [src/game/ai/AI_Manager.cpp](../../src/game/ai/AI_Manager.cpp) | npc | 29 | 0 |
| SDK delta | [src/game/ai/AI_Manager.h](../../src/game/ai/AI_Manager.h) | npc | 5 | 60 |
| SDK delta | [src/game/ai/AI_Move.cpp](../../src/game/ai/AI_Move.cpp) | npc | 117 | 51 |
| SDK delta | [src/game/ai/AI_States.cpp](../../src/game/ai/AI_States.cpp) | npc | 59 | 0 |
| SDK delta | [src/game/ai/AI_events.cpp](../../src/game/ai/AI_events.cpp) | npc | 87 | 0 |
| SDK delta | [src/game/ai/AI_pathing.cpp](../../src/game/ai/AI_pathing.cpp) | npc | 28 | 23 |
| SDK delta | [src/game/anim/Anim.cpp](../../src/game/anim/Anim.cpp) | player | 61 | 24 |
| SDK delta | [src/game/anim/Anim.h](../../src/game/anim/Anim.h) | player | 17 | 320 |
| SDK delta | [src/game/anim/Anim_Blend.cpp](../../src/game/anim/Anim_Blend.cpp) | player | 205 | 9 |
| SDK delta | [src/game/client/ClientEffect.cpp](../../src/game/client/ClientEffect.cpp) | presentation | 25 | 0 |
| SDK delta | [src/game/client/ClientEffect.h](../../src/game/client/ClientEffect.h) | presentation | 9 | 32 |
| SDK delta | [src/game/client/ClientMoveable.h](../../src/game/client/ClientMoveable.h) | systems | 2 | 34 |
| SDK delta | [src/game/gamesys/Event.h](../../src/game/gamesys/Event.h) | systems | 9 | 45 |
| SDK delta | [src/game/gamesys/HudPrimitives.h](../../src/game/gamesys/HudPrimitives.h) | systems | 6 | 1 |
| SDK delta | [src/game/gamesys/SysCmds.cpp](../../src/game/gamesys/SysCmds.cpp) | systems | 184 | 7 |
| SDK delta | [src/game/gamesys/WeaponWheel.inl](../../src/game/gamesys/WeaponWheel.inl) | weapon | 31 | 0 |
| SDK delta | [src/game/physics/Clip.cpp](../../src/game/physics/Clip.cpp) | systems | 80 | 31 |
| SDK delta | [src/game/physics/Physics_AF.h](../../src/game/physics/Physics_AF.h) | systems | 48 | 532 |
| SDK delta | [src/game/physics/Physics_Monster.cpp](../../src/game/physics/Physics_Monster.cpp) | systems | 41 | 0 |
| SDK delta | [src/game/physics/Physics_Player.cpp](../../src/game/physics/Physics_Player.cpp) | player | 79 | 0 |
| SDK delta | [src/game/physics/Physics_Player.h](../../src/game/physics/Physics_Player.h) | player | 8 | 115 |
| SDK delta | [src/game/script/Script_Program.cpp](../../src/game/script/Script_Program.cpp) | mission | 124 | 6 |
| SDK delta | [src/game/script/Script_Thread.cpp](../../src/game/script/Script_Thread.cpp) | mission | 181 | 0 |
| SDK delta | [src/game/script/Script_Thread.h](../../src/game/script/Script_Thread.h) | mission | 16 | 199 |
| SDK delta | [src/game/vehicle/Vehicle.h](../../src/game/vehicle/Vehicle.h) | world | 37 | 204 |
| SDK delta | [src/game/vehicle/VehicleController.cpp](../../src/game/vehicle/VehicleController.cpp) | world | 23 | 0 |
| SDK delta | [src/game/vehicle/VehicleStatic.cpp](../../src/game/vehicle/VehicleStatic.cpp) | world | 10 | 0 |
| SDK delta | [src/game/vehicle/VehicleStatic.h](../../src/game/vehicle/VehicleStatic.h) | world | 0 | 7 |
