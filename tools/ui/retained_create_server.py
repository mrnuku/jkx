"""The retained Create Server sub-page (docs/dev/ui-visual-design.md sections 8
and 9, "Menu levels"; FLOW-050).

Built by tools/ui/build_retained_screens.py, which writes and checks it with
the other retained screens. CREATE SERVER on the Multiplayer page goes one
level deeper to guis/menu/createserver.rui as Single Player's CAMPAIGN goes to
Campaign: the page sweeps away, MULTIPLAYER becomes the crumb, the top band
steps one notch and the CREATE SERVER label carries to the step's foot, where
the sub-page presents at 350 ms (idSessionLocal::BeginRetainedSubpage). Back
climbs out again onto CREATE SERVER.

The content is the stock p_mp_create's, over the stock page backing: MAP
SELECTION over the chosen map's levelshot (183x137 u at 45,75 u in the 1 u
#414624 border) and the maps the chosen game type plays (42,219 u, 20 u rows,
a page of MAP_ROWS at a time); beside them, from 228,51 u, the settings under
the multiplayer card's tab strip, MATCH, RULES, MODIFIERS and SERVER, as
section 7 setting rows on the stock 24 u pitch, the value column 180 u in;
the enlarged CREATE SERVER plate at 244,397 u; the prompt bar in the bottom
band, its BACK where the stock BACK plate stood at 532,441 u.

The stock page showed eleven settings and hid the rest in ADVANCED OPTIONS, a
popup that grew four tabs of its own. The multiplayer menu tree audit (20
November 2026) put them all on the page under its tabs, the game type first,
the bots beside the player counts, and added the host settings later rounds
had left to the console (the map rotation and map requests, item timers,
team timeouts, the spectator lock and idle players).

The session owns every setting: it publishes create.* and each control asks
for a change through its own verb (RETAINED_CREATE_SETTINGS), which the
session checks against the CVar's range before it writes it. The game type
picks the limit row (Frag Limit, Capture Limit or Control Time) and whether
Tourney's round limit shows; the team rows lock outside team modes, as the
stock rows dimmed. The passwords are masked text fields, and VIEW LOCAL
SERVER BAN LIST opens PLAYER BAN LIST over the page. With nothing of the
stock page missing (RETAINED_CREATE_SERVER_MISSING is empty) the page is the
default.
"""
from __future__ import annotations

from build_retained_screens import (ACCEL, BOTTOM_TO_PAGE, CANVAS_W, CRUMB_SCALE, CRUMB_SLOT, CRUMB_SPAN, FULL, MARKER, OLIVE, ORANGE,
                                    PAGE_TITLE_H, PAGE_TITLE_W, SUBPAGE_SLOT, TITLE_SLOT, TOP_TO_PAGE, TOP_TO_SUBPAGE, U, VALUE,
                                    Document, absolute, action_plate, by_language, colour, confirmation, crumb_fits,
                                    crumb_transform, framing_bands, group, keyword, label, length, linear, lit_field, number,
                                    objectives_scrollbar, page_prompts, page_title, path, pop, rgb, solid, stroke, text_width, track,
                                    transform, typeface, vector)
from retained_difficulty import check_fits, primary_plate
from retained_page_motion import PAGE_ENTER_EASE
from retained_mp_menus import ERROR, match_number_row, row_face, row_states as setting_states, stack_row, value_row, wrapped_width
from retained_saves import PLACEHOLDER, backing, bind_selected, grow_rows, pager_row, picture_frame, row_plates, row_states, table_text
from retained_subpage import subpage_document

# mp_create_val4's values in order, labelled by #str_200929's names; the
# session's RETAINED_CREATE_GAMETYPES lists the same.
GAMETYPES = ("DM", "Tourney", "Team DM", "CTF", "Arena CTF", "DeadZone", "Duel", "Clan Arena", "Freeze Tag", "Red Rover",
             "One Flag CTF", "Arena One Flag CTF", "Horde")
GAMETYPE_NAMES = "#str_200929"
MAP_ROWS = 64                             # RETAINED_CREATE_MAP_ROWS in the session
CYCLE_ROWS = 32                           # RETAINED_CREATE_CYCLE_ROWS in the session
CYCLE_PRESETS = 24                        # RETAINED_CREATE_CYCLE_PRESETS in the session
CYCLE_SCORE_VALUES = (-1, 0, 3, 5, 8, 10, 12, 15, 20, 25, 30, 40, 50, 75, 100)
CYCLE_TIME_VALUES = (-1, 0, 5, 10, 15, 20, 30, 45, 60)
CYCLE_MINP_VALUES = (0, 2, 3, 4, 6, 8, 10, 12)
CYCLE_MAXP_VALUES = (0, 2, 4, 6, 8, 10, 12, 16)

# Section 9, measured from the stock p_mp_create (source units).
# mp_create_header stood from 37 u, under the stepped top band and over the
# page's title in its notch; it starts where the settings pages' strip does
# (STRIP_TOP, 46 u) and keeps its foot, the headings centred in what is left.
HEADER = (44.0, 46.0, 180.0, 28.0)
MAPS_HEAD = (58.0, 52.0, 185.0)           # mp_create_mapsel
SHOT = (45.0, 75.0, 183.0, 137.0)         # mp_create_mapshot
MAP_LIST = (42.0, 219.0, 186.0, 210.0)    # mp_create_maplist: 20 u items, the scrollbar in its last 16 u
MAP_ROW_H = 20.0
OPTIONS = (228.0, 73.0, 377.0)            # mp_create_b1-b12: 377 u on a 24 u pitch
ROW_PITCH = 24.0
VALUE_X = 180.0                           # mp_create_val*: 408 u, 180 u into the row
TABS_TOP = 51.0                           # u: the settings' tab strip, its baseline 2 u over the rows
START = (228.0, 397.0, round(322.0 / U, 4), 37.0)       # mp_create_serverbtn, aligned to the settings column
START_LABEL = (25.0, 6.0, round(284.5 / U, 4), 25.0)
START_MARKER = (8.0, 9.5, 15.0)
RESET_GAP = 8.0                                         # dp between CREATE SERVER and RESET TO DEFAULTS
RESET_LEFT = round(U * START[0] + U * START[2] + RESET_GAP, 4)
RESET_W = round(U * (OPTIONS[0] + OPTIONS[2]) - RESET_LEFT, 4)
RESET_H = 45.0                                          # action_plate height (35 dp visible open cut plate)
RESET_TOP = round(U * START[1] + (U * START[3] - RESET_H) / 2, 4)
ENTRY_W = 66.0                                          # dp: paired numeric entry beside limit sliders
ENTRY_GAP = 6.0
ENTRY_RIGHT_CLEAR = 16.0                                # dp: clear of options_scroll hitbox (width - 14)
NAME_BYTES = 25                                         # mp_create_val1: maxchars 25

# The setting rows: (state, verb, label, kind, minimum, maximum, message).
# A choice's entries come from CHOICES; a number or slider_entry row says
# `message` outside its range; a slider runs from its minimum to its maximum
# in whole steps.
# The session's RETAINED_CREATE_SETTINGS holds the same verbs, states and
# ranges. The stock page and its advanced popup held them on two levels; the
# page now holds every one of them under its tabs (CREATE_TABS).
TAB_ENTER_MS = 160   # ms: a new tab's rows fade in (docs/dev/ui/transitions.md)
SETTINGS = (
    ("lan", "createLan", "#str_200947", "choice", 0, 1, None),
    ("dedicated", "createDedicated", "#str_200053", "toggle", 0, 1, None),
    ("gametype", "createGameType", "#str_233800", "choice", 0, len(GAMETYPES) - 1, None),
    ("autobalance", "createAutoBalance", "#str_201008", "toggle", 0, 1, None),
    ("fraglimit", "createFragLimit", "#str_200060", "slider_entry", 0, 999, "#str_231123"),
    ("capturelimit", "createCaptureLimit", "#str_200215", "slider_entry", 1, 999, "#str_231124"),
    ("controltime", "createControlTime", "#str_222013", "slider_entry", 1, 999, "#str_231124"),
    ("timelimit", "createTimeLimit", "#str_200061", "slider_entry", 0, 60, "#str_231125"),
    ("maxplayers", "createMaxPlayers", "#str_200046", "slider", 1, 16, None),
    ("minplayers", "createMinPlayers", "#str_201007", "slider", 1, 16, None),
    ("voting", "createVoting", "#str_233841", "toggle", 0, 1, None),
    ("teamdamage", "createTeamDamage", "#str_200058", "toggle", 0, 1, None),
    ("tourneylimit", "createTourneyLimit", "#str_200214", "number", 1, 999, "#str_231124"),
    ("usepass", "createUsePass", "#str_233849", "toggle", 0, 1, None),
    ("servermods", "createServerMods", "#str_233843", "toggle", 0, 1, None),
    ("weaponstay", "createWeaponStay", "#str_200967", "toggle", 0, 1, None),
    ("pure", "createPure", "#str_200073", "toggle", 0, 1, None),
    ("rate", "createRate", "#str_233844", "choice", 0, 5, None),
    ("ready", "createReady", "#str_233804", "toggle", 0, 1, None),
    ("spectators", "createSpectators", "#str_233846", "toggle", 0, 1, None),
    ("warmup", "createWarmup", "#str_233803", "toggle", 0, 1, None),
    ("voice", "createVoice", "#str_233842", "toggle", 0, 1, None),
    # Off, Quake 4's buy menu or The Awakening's (si_isBuyingEnabled and si_buyingRules).
    ("buying", "createBuying", "#str_231901", "choice", 0, 2, None),
    ("bots", "createBots", "#str_42210", "choice", 0, 16, None),
    ("botskill", "createBotSkill", "#str_42212", "choice", 1, 5, None),
    ("autojoin", "createAutoJoin", "#str_234124", "toggle", 0, 1, None),
    ("ownerautojoin", "createOwnerAutoJoin", "#str_234125", "toggle", 0, 1, None),
    # openQ4's match rules a host sets most (si_shuffle, si_overtime,
    # si_mercyLimit, si_roundLimit), under the Match Control page's labels.
    ("shuffle", "createShuffle", "#str_201044", "toggle", 0, 1, None),
    ("overtime", "createOvertime", "#str_233856", "number", 0, 999, "#str_231123"),   # seconds
    ("mercy", "createMercy", "#str_41638", "number", 0, 999, "#str_231123"),
    ("roundlimit", "createRoundLimit", "#str_41404", "slider", 0, 60, None),
    # openQ4's Classic multiplayer ruleset (si_ruleset) and its grappling hook.
    ("ruleset", "createRuleset", "#str_42220", "choice", 0, 1, None),
    ("grapple", "createGrapple", "#str_42222", "choice", 0, 2, None),
    # Instagib (si_instagib): any game type with an unlimited railgun and one-hit kills.
    ("instagib", "createInstagib", "#str_231960", "toggle", 0, 1, None),
    # The modifier layer and presets (the game's mp/Modifiers.h and mp/Presets.h): the other
    # modifiers, the single-weapon arenas, the scales in percent and a preset that sets them together.
    ("quadhog", "createQuadHog", "#str_231962", "toggle", 0, 1, None),
    ("vampiric", "createVampiric", "#str_231964", "toggle", 0, 1, None),
    ("frenzy", "createFrenzy", "#str_231966", "toggle", 0, 1, None),
    ("weaponarena", "createWeaponArena", "#str_231968", "choice", 0, 10, None),
    ("powerups", "createPowerups", "#str_231971", "toggle", 0, 1, None),
    ("selfdamage", "createSelfDamage", "#str_231972", "number", 0, 999, "#str_231123"),
    ("knockback", "createKnockback", "#str_231973", "number", 0, 999, "#str_231123"),
    ("falldamage", "createFallDamage", "#str_231974", "number", 0, 999, "#str_231123"),
    ("weaponrespawn", "createWeaponRespawn", "#str_231975", "number", 0, 999, "#str_231123"),
    ("preset", "createPreset", "#str_231976", "choice", 0, 13, None),
    # The host settings later rounds added, which only the console set before
    # (the multiplayer menu tree audit, 20 November 2026): what follows a
    # finished match and whether players may queue maps (the map database's
    # g_mapRotation and g_mapQueue), who sees item timers (si_itemTimers),
    # casual team timeouts (si_timeouts), the spectator lock
    # (si_spectatorLock) and moving idle players to spectators (g_inactivity).
    ("maprotation", "createMapRotation", "#str_232600", "choice", 0, 3, None),
    ("mapqueue", "createMapQueue", "#str_232602", "toggle", 0, 1, None),
    ("itemtimers", "createItemTimers", "#str_232603", "choice", 0, 2, None),
    ("timeouts", "createTimeouts", "#str_233852", "slider", 0, 10, None),
    ("spectatorlock", "createSpectatorLock", "#str_232605", "choice", 0, 2, None),
    ("inactivity", "createInactivity", "#str_232607", "choice", 0, 600, None),
    # What players may show each other (MP-15): the strongest brightskin,
    # rimlight and outline they may put on others (si_maxBrightskin, by the
    # appearance rows' levels) and whether they may force others' models
    # (si_forcedModels).
    ("maxbrightskin", "createMaxBrightskin", "#str_232631", "choice", 0, 3, None),
    ("forcedmodels", "createForcedModels", "#str_233851", "toggle", 0, 1, None),
    # The Create Server audit (30 November 2026): what the host could set only
    # at the console. The match type (casual, or the game type's competitive
    # profile, g_matchProfile: Session_RetainedCreateValue), the start (the
    # ready share in percent of si_warmupReadyPercentage, si_countDown), a
    # round's length (si_roundTimeLimit), the final scoreboard's time
    # (g_gameReviewPause), the map vote and the announcements after a match
    # (g_mapPick, g_intermissionAnnounce); timeouts' length, team locks by
    # players, forfeits of empty teams, the disconnect pause and the rejoin
    # window (si_timeoutLength, g_teamLock, si_forfeit, g_pauseOnDisconnect,
    # g_reconnectRestore); spectator chat and the open caster view
    # (g_spectatorChat, g_casterAccess); what players may use (g_hitFeedback,
    # si_aimAssist); the vote rules (g_votePercent, g_voteLimit,
    # si_spectatorVote); the tick rate (si_fps), connections per address
    # (net_serverMaxClientsPerAddress) and the records (g_identity, g_ranking,
    # g_matchLog).
    ("matchtype", "createMatchType", "#str_233801", "choice", 0, 1, None),
    ("readyshare", "createReadyShare", "#str_233805", "number", 0, 100, "#str_233853"),
    ("countdown", "createCountdown", "#str_233806", "slider", 4, 30, None),
    ("roundtime", "createRoundTime", "#str_233807", "choice", 0, 300, None),
    ("reviewtime", "createReviewTime", "#str_233809", "choice", 10, 60, None),
    ("mappick", "createMapPick", "#str_233811", "toggle", 0, 1, None),
    ("announce", "createAnnounce", "#str_233812", "toggle", 0, 1, None),
    ("timeoutlength", "createTimeoutLength", "#str_233813", "choice", 10, 600, None),
    ("teamlock", "createTeamLock", "#str_233815", "toggle", 0, 1, None),
    ("forfeit", "createForfeit", "#str_233816", "toggle", 0, 1, None),
    ("pausedisconnect", "createPauseDisconnect", "#str_233817", "choice", 0, 300, None),
    ("rejoin", "createRejoin", "#str_233819", "choice", 0, 600, None),
    ("spectatorchat", "createSpectatorChat", "#str_233820", "toggle", 0, 1, None),
    ("casteraccess", "createCasterAccess", "#str_233821", "toggle", 0, 1, None),
    ("hitfeedback", "createHitFeedback", "#str_233822", "choice", 0, 2, None),
    ("aimassist", "createAimAssist", "#str_233824", "choice", 0, 3, None),
    ("votepercent", "createVotePercent", "#str_233829", "choice", 1, 100, None),
    ("votelimit", "createVoteLimit", "#str_233831", "choice", 0, 10, None),
    ("spectatorvote", "createSpectatorVote", "#str_233833", "toggle", 0, 1, None),
    ("tickrate", "createTickRate", "#str_233834", "choice", 30, 90, None),
    ("peraddress", "createPerAddress", "#str_233836", "choice", 0, 16, None),
    ("identity", "createIdentity", "#str_233838", "toggle", 0, 1, None),
    ("ranking", "createRanking", "#str_233839", "toggle", 0, 1, None),
    ("matchlog", "createMatchLog", "#str_233840", "toggle", 0, 1, None),
    # Horde (MP-26), shown while it is chosen: the waves in a run (0 runs
    # until everyone falls), each fighter's lives in a wave and whether the
    # run adds The Awakening's Strogg (si_hordeWaves, si_hordeLives,
    # si_hordeAwakening).
    ("hordewaves", "createHordeWaves", "#str_233854", "number", 0, 99, "#str_233857"),
    ("hordestartwave", "createHordeStartWave", "#str_233987", "number", 1, 99, "#str_233988"),
    ("hordedifficulty", "createHordeDifficulty", "#str_233985", "choice", 0, 3, None),
    ("hordelives", "createHordeLives", "#str_233855", "slider", 1, 9, None),
    ("hordeawakening", "createHordeAwakening", "#str_41425", "toggle", 0, 1, None),
)
# The section headings inside the tabs (section 5's upper-case Lowpixel at
# text.heading): each heading's id and its key. A heading takes no focus.
HEADINGS = {
    "head-game": "#str_233860", "head-players": "#str_233861", "head-start": "#str_233862", "head-after": "#str_233863",
    "head-gameplay": "#str_233864", "head-teams": "#str_233865", "head-ending": "#str_233866", "head-pauses": "#str_233867",
    "head-spectators": "#str_233868", "head-options": "#str_233869", "head-preset": "#str_233870",
    "head-modifiers": "#str_233871", "head-tuning": "#str_233872", "head-server": "#str_233873", "head-access": "#str_233874",
    "head-admin": "#str_233875", "head-voting": "#str_233876", "head-network": "#str_233877", "head-records": "#str_233878",
}
HEADING_H = 22.0       # u: a heading's slot, its baseline over a faint olive rule
# The page's tabs over its settings column (the multiplayer menu tree audit,
# 20 November 2026): the stock page showed eleven rows and hid the rest in
# ADVANCED OPTIONS, a dialog of four tabs. Each tab's name and its rows, in
# order. MATCH holds what the match is: the game type first, its limits, who
# plays it and what map comes next; RULES how it is played; MODIFIERS what
# changes it; SERVER who may join and how the server runs. A row a game type
# does not use gives its place; one that cannot act on it dims.
CREATE_TABS = (
    ("match", "#str_231004", ("head-game", "create-gametype", "create-matchtype", "create-fraglimit", "create-capturelimit",
                              "create-controltime", "create-timelimit", "create-tourneylimit", "create-roundlimit",
                              "create-roundtime", "create-hordewaves", "create-hordestartwave", "create-hordedifficulty",
                              "create-hordelives", "create-hordeawakening",
                              "head-players", "create-maxplayers", "create-minplayers", "create-bots",
                              "create-botskill", "create-autojoin", "create-ownerautojoin",
                              "head-start", "create-warmup", "create-ready", "create-readyshare",
                              "create-countdown", "head-after", "create-reviewtime", "create-maprotation", "create-mapcycle",
                              "create-mapqueue", "create-mappick", "create-announce")),
    ("rules", "#str_233847", ("head-gameplay", "create-ruleset", "create-grapple", "create-weaponstay", "create-buying",
                              "create-teamdamage", "head-teams", "create-autobalance", "create-shuffle", "create-teamlock",
                              "head-ending", "create-overtime", "create-mercy", "create-forfeit", "head-pauses",
                              "create-timeouts", "create-timeoutlength", "create-pausedisconnect", "create-rejoin",
                              "head-spectators", "create-spectators", "create-spectatorlock", "create-spectatorchat",
                              "create-casteraccess", "create-itemtimers", "head-options", "create-hitfeedback",
                              "create-aimassist", "create-maxbrightskin", "create-forcedmodels")),
    ("modifiers", "#str_233848", ("head-preset", "create-preset", "head-modifiers", "create-instagib", "create-quadhog",
                                  "create-vampiric", "create-frenzy", "create-weaponarena", "create-powerups", "head-tuning",
                                  "create-weaponrespawn", "create-selfdamage", "create-knockback", "create-falldamage")),
    ("server", "#str_231007", ("head-server", "create-name", "create-motd", "create-lan", "create-dedicated", "head-access",
                               "create-usepass", "create-password", "create-peraddress", "create-inactivity", "head-admin",
                               "create-rconpassword", "create-adminpassword", "create-refpassword", "create-banlist",
                               "head-voting", "create-voting", "create-votepercent", "create-votelimit", "create-spectatorvote",
                               "head-network", "create-tickrate", "create-rate", "create-pure", "create-servermods",
                               "create-voice", "head-records", "create-identity", "create-ranking", "create-matchlog")),
)
TAB_ROWS = 13           # the rows the column shows at once; a longer tab scrolls
# Each choice's stock list and its values.
CHOICES = {
    "lan": ("#str_200056", (0, 1)),
    "gametype": (GAMETYPE_NAMES, tuple(range(len(GAMETYPES)))),
    "rate": ("#str_200179", (0, 1, 2, 3, 4, 5)),
    "bots": ("#str_42211", (0, *range(2, 17))),
    "botskill": ("#str_42213", (1, 2, 3, 4, 5)),
    "buying": (("#str_41200", "#str_41584", "#str_231900"), (0, 1, 2)),
    "ruleset": ("#str_42221", (0, 1)),
    "grapple": ("#str_42223", (0, 1, 2)),
    # Off, then Quake 4's own weapon names in the game's arena order (RETAINED_CREATE_WEAPON_ARENAS).
    "weaponarena": (("#str_41200", "#str_200106", "#str_200105", "#str_200107", "#str_200108", "#str_200109", "#str_200110",
                     "#str_200111", "#str_200112", "#str_200113", "#str_222001"), tuple(range(11))),
    # Custom, then the built-in presets in the game's order (RETAINED_CREATE_PRESETS).
    "preset": (("#str_231977", "#str_231980", "#str_231960", "#str_231962", "#str_231964", "#str_231966", "#str_231981",
                "#str_231982", "#str_231983", "#str_231988", "#str_231984", "#str_231985", "#str_41308", "#str_41467"), tuple(range(14))),
    "maprotation": ("#str_232601", (0, 1, 2, 3)),
    "itemtimers": ("#str_232604", (0, 1, 2)),
    "spectatorlock": ("#str_232606", (0, 1, 2)),
    # g_inactivity in seconds: off, one, two, five or ten minutes.
    "inactivity": ("#str_232608", (0, 60, 120, 300, 600)),
    # Off, Low, Medium or High (no limit), as the appearance rows name them.
    "maxbrightskin": ("#str_41207", (0, 1, 2, 3)),
    # The Create Server audit's lists: the values are the CVar's own (seconds,
    # percent, Hz, players), but the match type's (Session_RetainedCreateValue).
    "matchtype": ("#str_233802", (0, 1)),
    "roundtime": ("#str_233808", (0, 60, 90, 120, 180, 300)),
    "reviewtime": ("#str_233810", (10, 15, 20, 30, 45, 60)),
    "timeoutlength": ("#str_233814", (30, 60, 90, 120, 180, 300)),
    "pausedisconnect": ("#str_233818", (0, 30, 60, 120, 180, 300)),
    "rejoin": ("#str_232608", (0, 60, 120, 300, 600)),
    "hitfeedback": ("#str_233823", (0, 1, 2)),
    "aimassist": ("#str_233825", (0, 1, 2, 3)),
    "votepercent": ("#str_233830", (51, 60, 67, 75, 100)),
    "votelimit": ("#str_233832", (0, 1, 2, 3, 5)),
    "tickrate": ("#str_233835", (30, 40, 60, 90)),
    "peraddress": ("#str_233837", (0, 1, 2, 4)),
    # Horde's monster difficulty: Easy, Normal, Hard, Nightmare (si_hordeDifficulty).
    "hordedifficulty": ("#str_233986", (0, 1, 2, 3)),
}
# The game types each row serves, by index: the limit row's three, Tourney's
# round limit, and the team modes in which Auto Balance and Team Damage apply
# (the stock gametypeChange event).
FRAG_TYPES = (0, 1, 2, 6, 7, 8, 9)
CAPTURE_TYPES = (3, 4, 10, 11)
CONTROL_TYPES = (5,)
WAVE_TYPES = (12,)             # Horde: its run ends on si_hordeWaves, no limit row here (MP-26)
TEAM_TYPES = (2, 3, 4, 5, 7, 8, 9, 10, 11)
TOURNEY_TYPES = (1,)
DUEL_TYPES = (6,)
ROUND_TYPES = (7, 8, 9)       # the round modes, which end on si_roundLimit (GTF_ROUNDLIMIT)

MAPCYCLE_BYTES = 200                       # pop_createAdv_mapcycle_val: maxchars 200
# The password rows after Use password, as the stock popup orders them: the
# game's password (shown only while Use password is on) and the remote console
# password. Each is masked, may be empty and takes 16 bytes (maxchars 16).
PASSWORDS = (
    ("password", "createPassword", "#str_233850", "passwordEntered", 16),
    ("rconpassword", "createRconPassword", "#str_200069", "rconPasswordEntered", 16),
    # The Create Server audit: the admin password (net_serverAdminPassword, at
    # least 8 bytes, which the server reads when a map starts and then forgets)
    # and the referee's (g_refPassword, converted to a verifier at session start).
    ("adminpassword", "createAdminPassword", "#str_233827", "adminPasswordEntered", 64),
    ("refpassword", "createRefPassword", "#str_233828", "refPasswordEntered", 64),
)
MOTD_BYTES = 256                           # si_motd: the loading screen's three lines
# PLAYER BAN LIST (stock pop_p_createAdv_banlist): the game's ban list under
# NAME and GUID, BAN_ROWS rows at most on the stock 20 u pitch, REMOVE BAN and
# CLOSE where YES and NO stand; the MODS dialog's construction, as wide as
# the stock ADVANCED OPTIONS popup (BAN_MIN_WIDTH) or wider where a
# language's REMOVE BAN or CLOSE needs it,
# the list 22 u in from each side and the GUID column at its half, as the
# stock list's tab stops halved it.
BAN_ROWS = 32                              # RETAINED_CREATE_BAN_ROWS in the session
BAN_TOP, BAN_HEIGHT = 83.0, 280.0          # u
BAN_LIST_LEFT, BAN_LIST_TOP, BAN_LIST_H = 22.0, 25.0, 195.0
BAN_ROW_H = 20.0
BAN_MIN_WIDTH = 428.0                      # u: the stock pop_createAdv the list opened over


def setting_action(doc: Document, verb: str, kind: str) -> str:
    """The verb a row's control asks the session with, carrying its value."""
    doc.actions[verb] = {"operation": "session.menuValue", "input": "boolean" if kind == "toggle" else "number",
                         "arguments": {"command": verb, "value": {"input": "value"}}}
    return verb


def among(types: tuple) -> dict:
    """True while the chosen game type is one of `types`."""
    chosen = {"state": "create.gametype"}
    expression = {"op": "==", "args": [chosen, types[0]]}
    for index in types[1:]:
        expression = {"op": "||", "args": [expression, {"op": "==", "args": [chosen, index]}]}
    return expression


def text_row(doc: Document, ident: str, label_key: str, width: float, value_x: float, state: str, event: str, max_bytes: int,
             row_h: float, allow_empty: bool = False, masked: bool = False, caption: bool = True,
             color_escapes: bool = False, feedback=None) -> dict:
    """A text setting (section 7 with the Save page's text field): the label in
    its column and the field in the value column, which Enter commits into the
    page's own `state` and then runs `event`, which asks the session to take it.
    `allow_empty` lets the text be empty; `masked` shows it as one * a character.
    Without `caption` the row shows no label (an entry dialog's lone field,
    which its title names); `label_key` still names it for assistive output."""
    import retained_mp_menus as _mp
    touch = _mp.TOUCH_CHOICE_POPUP
    shape = [(6, 1), ({"fraction": 1}, 1), ({"fraction": 1}, {"fraction": 1, "dp": -1}), (0, {"fraction": 1, "dp": -1}), (0, 7)]
    plate = vector(f"{ident}-plate", FULL, [path("plate", shape, fill=solid(rgb(OLIVE, 0.12)), stroke=stroke(solid(rgb(OLIVE, 0.32)), 1))])
    wash = vector(f"{ident}-wash", {**FULL, "opacity": number(0)}, [
        path("wash", shape, fill=linear((0, 0), ({"fraction": 1}, 0), [(0, rgb(OLIVE, 0.45)), (1, rgb(OLIVE, 0.1))]))])
    rail = vector(f"{ident}-focus", {**absolute(left=0, top=0, width=4, height=row_h), "opacity": number(0)}, [
        path("rail", [(0, 7), (6, 1), (6, row_h - 1), (0, row_h - 1)], fill=solid(rgb(ORANGE)))])
    caption_node = label(f"{ident}-label", label_key, {"position": keyword("relative"), "display": keyword("block"), "flex-shrink": number(1),
                         "min-width": length(0), **row_face(touch, row_h), "overflow": keyword("hidden")})
    head = group(f"{ident}-head", {**absolute(left=21, top=0, width=value_x - 29, height=row_h), "display": keyword("flex"),
                                   "flex-direction": keyword("row"), "align-items": keyword("center")}, [caption_node])
    field_w, field_h = width - value_x - 12, 38.0 if touch else 22.0
    whole = [(0, 0), ({"fraction": 1}, 0), ({"fraction": 1}, {"fraction": 1}), (0, {"fraction": 1})]
    ink = lambda name, tint, w, h: vector(name, {**absolute(left=0, top=0, width=w, height=h), "display": keyword("block"),
                                                 "opacity": number(1), "pointer-events": keyword("none")},
                                          [path("ink", whole, fill=solid(tint))])
    parts = {part: f"{ident}-{part}" for part in ("viewport", "text", "selection", "caret", "composition", "validation")}
    field_plate = vector(f"{ident}-field", {**FULL, "pointer-events": keyword("none")},
                         [path("field", whole, fill=solid([0, 0, 0, 0.6]), stroke=stroke(solid(rgb(OLIVE, 0.45)), 1))])
    text_node = label(parts["text"], PLACEHOLDER, {**absolute(left=6, top=0, width=4096, height=field_h),
                      **typeface("lowpixel", 16 if touch else 15, field_h, rgb(VALUE)), "white-space": keyword("pre"),
                      "text-align": keyword("left")})
    if touch:
        vp_box = absolute(left=max(value_x - 8, 8) if not caption else value_x - 8, top=(row_h - field_h) / 2, right=12, height=field_h)
    elif not caption:
        vp_left = max(value_x, 8)
        vp_box = absolute(left=vp_left, top=(row_h - field_h) / 2, width=width - vp_left - 8, height=field_h)
    else:
        vp_box = absolute(left=value_x - 8, top=(row_h - field_h) / 2, width=field_w, height=field_h)
    viewport = group(parts["viewport"], {**vp_box,
                                         "display": keyword("block"), "overflow": keyword("hidden")},
                     [field_plate, ink(parts["selection"], rgb(ORANGE, 0.4), 0, field_h), text_node,
                      ink(parts["caret"], [1, 1, 1, 1], 1, field_h), ink(parts["composition"], rgb(ORANGE), 0, 1)])
    validation = label(parts["validation"], PLACEHOLDER, {**absolute(left=21, top=row_h + 1, width=width - 33, height=16),
                       **typeface("lowpixel", 13, 16, rgb(OLIVE)), "white-space": keyword("nowrap"), "overflow": keyword("hidden"),
                       "display": keyword("none")})
    action = f"enter.{ident}"
    doc.actions[action] = {"input": "string", "operation": "ui.state.set", "arguments": {"key": state, "value": {"input": "value"},
                                                                                         "event": event}}
    control = {"role": "text", "label": label_key, "action": action, "value": {"state": state}, "maxBytes": max_bytes,
               **({"allowEmpty": True} if allow_empty else {}), **({"masked": True} if masked else {}),
               **({"colorEscapes": True} if color_escapes else {}), "parts": parts,
               "states": feedback or setting_states(doc, ident, caption)}
    return group(ident, {"position": keyword("relative"), "display": keyword("block"), "width": length(width), "height": length(row_h),
                         "opacity": number(1), "flex-shrink": number(0)}, [plate, wash, rail, *([head] if caption else []), viewport, validation],
                 control=control)


def return_arrow_paths(tint: list) -> list:
    """The crisp 12x12 dp vector return arrow used for Reset to Defaults and
    each row's individual revert-to-default button."""
    return [
        path("head", [(0, 4), (4, 0), (4, 8)], fill=solid(tint)),
        path("tail", [(4, 4), (9, 4), (11, 6), (11, 9), (9, 11), (3, 11)], closed=False, stroke=stroke(solid(tint), 1.5)),
    ]


def slider_entry_row(doc: Document, ident: str, label_key: str, width: float, value_x: float, value: dict, action: str,
                     minimum: int, maximum: int, message: str, row_h: float) -> tuple[dict, dict]:
    """A whole-number slider paired with a typed numeric entry box in one
    full-width row plate: the slider steps smoothly across the range while the
    recessed inset box accepts any exact integer in range, both through `action`
    and both clear of the column's scrollbar."""
    entry_left = width - ENTRY_RIGHT_CLEAR - ENTRY_W
    track_w = entry_left - 18.0 - value_x
    slider = value_row(doc, ident, label_key, "slider", width, value_x, value=value, action=action,
                       slider=(minimum, maximum, 1, 0), row_h=row_h, placement="screen", wrap=True)
    slider["properties"].update(absolute(left=0, top=0))
    for child in slider["children"]:
        if child["id"] == f"{ident}-value":
            child["properties"]["display"] = keyword("none")
        elif child["id"] == f"{ident}-track":
            old = child["properties"].get("width", {}).get("value")
            child["properties"].pop("right", None)
            child["properties"]["width"] = length(track_w)
            child["properties"]["top"] = length((row_h - child["properties"]["height"]["value"]) / 2)
            if old:
                for drawn in next(part for part in child["children"] if part["id"] == f"{ident}-ramp")["paths"]:
                    for command in drawn["commands"]:
                        command["points"] = [[round(x * track_w / old, 3) if isinstance(x, (int, float)) else x, y] for x, y in command["points"]]
    paired = f"{ident}_number"
    field_h = 22.0
    top = (row_h - field_h) / 2
    whole = [(0, 0), ({"fraction": 1}, 0), ({"fraction": 1}, {"fraction": 1}), (0, {"fraction": 1})]
    ink = lambda name, tint, w, h: vector(name, {**absolute(left=0, top=0, width=w, height=h), "display": keyword("block"),
                                                 "opacity": number(1), "pointer-events": keyword("none")},
                                          [path("ink", whole, fill=solid(tint))])
    parts = {part: f"{paired}-{part}" for part in ("viewport", "text", "selection", "caret", "composition", "validation")}
    plate = vector(f"{paired}-field", {**absolute(left=0, top=top, width=ENTRY_W, height=field_h), "pointer-events": keyword("none")},
                   [path("field", whole, fill=solid([0, 0, 0, 0.6]), stroke=stroke(solid(rgb(OLIVE, 0.45)), 1))])
    focus = vector(f"{paired}-focus", {**absolute(left=0, top=top, width=ENTRY_W, height=field_h), "opacity": number(0),
                                       "pointer-events": keyword("none")}, [path("focus", whole, stroke=stroke(solid(rgb(ORANGE)), 1.5))])
    text = label(parts["text"], PLACEHOLDER, {**absolute(left=6, top=0, width=4096, height=field_h),
                 **typeface("lowpixel", 15, field_h, rgb(VALUE)), "white-space": keyword("pre"), "text-align": keyword("left")})
    viewport = group(parts["viewport"], {**absolute(left=0, top=top, width=ENTRY_W, height=field_h), "display": keyword("block"),
                                         "overflow": keyword("hidden")},
                     [ink(parts["selection"], rgb(ORANGE, 0.4), 0, field_h), text, ink(parts["caret"], [1, 1, 1, 1], 1, field_h),
                      ink(parts["composition"], rgb(ORANGE), 0, 1)])
    over = {language: round(wrapped_width(item)) for language, item in table_text(message).items()
            if wrapped_width(item) > value_x - 29}
    if over:
        raise SystemExit(f"{ident}'s range message {message} would not fit its label's two lines: {over}")
    validation = label(parts["validation"], message, {
        **absolute(left=21 - entry_left, top=1, width=value_x - 29, height=row_h - 2),
        "padding-top": length((row_h - 2 - 26) / 2),
        **typeface("lowpixel", 14, 13, rgb(ERROR)), "background-color": colour([0.035, 0.047, 0.031, 1]),
        "white-space": keyword("normal"), "overflow": keyword("hidden"), "display": keyword("none"), "pointer-events": keyword("none")})
    control = {"role": "number", "label": label_key, "action": action, "value": value, "minimum": minimum, "maximum": maximum,
               "integer": True, "exponent": False, "maxBytes": 8, "parts": parts, "navigation": {"left": ident},
               "states": doc.states(paired, {state: [(f"{paired}-focus", "opacity", number(level))] for state, level in (
                   ("default", 0), ("hover", 0.55), ("focus", 1), ("pressed", 1), ("disabled", 0))})}
    entry = group(paired, {**absolute(left=entry_left, top=0, width=ENTRY_W, height=row_h), "opacity": number(1)},
                  [plate, focus, viewport, validation], control=control)
    return slider, entry


def revert_mark(doc: Document, row_parts: list, ident: str, state: str, width: float, row_h: float) -> dict:
    """Wraps a setting row with its individual graphical revert-to-default
    button in the gutter between the focus rail and the label. Shown only while
    create.<state>.modified is true; activating it reverts that single setting
    and returns focus to the row."""
    modified_key = f"create.{state}.modified"
    doc.state[modified_key] = {"type": "boolean", "initial": False}
    modified = {"state": modified_key}
    button = f"{ident}_reset"
    import retained_mp_menus as _mp
    touch = _mp.TOUCH_CHOICE_POPUP
    whole = [(0, 0), ({"fraction": 1}, 0), ({"fraction": 1}, {"fraction": 1}), (0, {"fraction": 1})]
    arrow = vector(f"{button}-arrow", {**absolute(left=6 if touch else 1, top=(row_h - 12) / 2, width=12, height=12), "opacity": number(0.85),
                                       "pointer-events": keyword("none")}, return_arrow_paths(rgb(ORANGE)))
    focus = vector(f"{button}-focus", {**absolute(left=2 if touch else 0, top=(row_h - (20 if touch else 16)) / 2,
                                                  width=20 if touch else 16, height=20 if touch else 16), "opacity": number(0),
                                       "pointer-events": keyword("none")},
                   [path("focus", whole, fill=solid(rgb(ORANGE, 0.18)), stroke=stroke(solid(rgb(ORANGE)), 1))])
    states = doc.states(button, {name: [(f"{button}-arrow", "opacity", number(ink)), (f"{button}-focus", "opacity", number(ring))]
                                 for name, ink, ring in (("default", 0.85, 0), ("hover", 1, 0.55), ("focus", 1, 1), ("pressed", 1, 1),
                                                         ("disabled", 0.4, 0))})
    mark = group(button, {**absolute(left=0 if touch else 4, top=0, width=32 if touch else 16, height=row_h), "display": keyword("none"), "opacity": number(1)},
                 [focus, arrow], control={"role": "button", "label": "#str_233995", "event": f"revert.{ident}", "states": states,
                                          "navigation": {"left": button, "right": ident}})
    doc.events[f"revert.{ident}"] = [{"op": "if", "condition": modified, "then": [
        {"op": "setState", "values": {"create.revert": state}},
        {"op": "action", "action": "createRevert"},
        {"op": "focus", "control": ident},
    ]}]
    doc.bind(f"{button}.display", button, "display", {"op": "select", "args": [modified, "block", "none"]})
    doc.bind(f"{button}.enabled", button, "enabled", modified)
    return group(f"{ident}_marked", {"position": keyword("relative"), "display": keyword("block"), "width": length(width),
                                     "height": length(row_h), "flex-shrink": number(0)}, [*row_parts, mark])


def reset_plate(doc: Document, ident: str, key: str, left: float, top: float, width: float, height: float, event: str) -> dict:
    """The page-level Reset to Defaults action plate beside CREATE SERVER:
    section 6's open 45-degree cut plate with a vector return-arrow glyph and
    Marine 16 dp label, enabled only while at least one setting is modified."""
    band_top, band_bottom, cut = 5.0, 40.0, 20.0
    fill = [(0, rgb(OLIVE, 0.49)), (0.33, rgb(OLIVE, 0.49)), (1, rgb(OLIVE, 0))]
    rail = [(0, rgb(OLIVE)), (0.33, rgb(OLIVE)), (1, rgb(OLIVE, 0))]
    plate = vector(f"{ident}-plate", {**absolute(left=0, top=0, width=width, height=height), "opacity": number(0.48)}, [
        path("fill", [(0, band_top), (width, band_top), (width, band_bottom), (cut, band_bottom), (0, band_bottom - cut)],
             fill=linear((0, 0), (width, 0), fill)),
        path("rail", [(0.75, band_top), (0.75, band_bottom - cut), (cut, band_bottom - 0.75), (width, band_bottom - 0.75)],
             closed=False, stroke=stroke(linear((0, 0), (width, 0), rail), 1.5)),
    ])
    focus = vector(f"{ident}-focus", {**absolute(left=0, top=0, width=width, height=height), "opacity": number(0)}, [
        path("inset", [(3.5, band_top + 3), (3.5, band_bottom - cut + 1.5), (cut + 1.5, band_bottom - 3.5), (width - 20, band_bottom - 3.5)],
             closed=False, stroke=stroke(solid(rgb(ORANGE)), 1.2))])
    marker_rest = vector(f"{ident}-marker", {**absolute(left=12, top=(height - 12) / 2, width=12, height=12), "opacity": number(0.75),
                                             "pointer-events": keyword("none")}, return_arrow_paths(rgb(MARKER)))
    marker_hot = vector(f"{ident}-marker-hot", {**absolute(left=12, top=(height - 12) / 2, width=12, height=12), "opacity": number(0),
                                                "pointer-events": keyword("none")}, return_arrow_paths(rgb(ORANGE)))
    label_w = width - 34
    text_node = label(f"{ident}-label", key, {**absolute(left=29, top=0, width=label_w, height=height),
                      **typeface("marine", 16, height, [1, 1, 1, 0.85]), "white-space": keyword("nowrap"), "transform": transform()})
    ids = doc.states(ident, {
        "default": [(f"{ident}-plate", "opacity", number(0.48)), (f"{ident}-marker", "opacity", number(0.75)),
                    (f"{ident}-marker-hot", "opacity", number(0)), (f"{ident}-focus", "opacity", number(0)),
                    (f"{ident}-label", "color", colour([1, 1, 1, 0.85])), (f"{ident}-label", "transform", transform())],
        "hover": [(f"{ident}-plate", "opacity", number(0.85)), (f"{ident}-marker", "opacity", number(0)),
                  (f"{ident}-marker-hot", "opacity", number(1)), (f"{ident}-focus", "opacity", number(0)),
                  (f"{ident}-label", "color", colour(rgb(ORANGE))), (f"{ident}-label", "transform", pop(label_w))],
        "focus": [(f"{ident}-plate", "opacity", number(0.85)), (f"{ident}-marker", "opacity", number(0)),
                  (f"{ident}-marker-hot", "opacity", number(1)), (f"{ident}-focus", "opacity", number(1)),
                  (f"{ident}-label", "color", colour(rgb(ORANGE))), (f"{ident}-label", "transform", pop(label_w))],
        "pressed": [(f"{ident}-plate", "opacity", number(1)), (f"{ident}-marker", "opacity", number(0)),
                    (f"{ident}-marker-hot", "opacity", number(1)), (f"{ident}-focus", "opacity", number(1)),
                    (f"{ident}-label", "color", colour(rgb(ORANGE))), (f"{ident}-label", "transform", pop(label_w, 1, 1))],
        "disabled": [(f"{ident}-plate", "opacity", number(0.28)), (f"{ident}-marker", "opacity", number(0.3)),
                     (f"{ident}-marker-hot", "opacity", number(0)), (f"{ident}-focus", "opacity", number(0)),
                     (f"{ident}-label", "color", colour([1, 1, 1, 0.35])), (f"{ident}-label", "transform", transform())],
    })
    doc.bind(f"{ident}.enabled", ident, "enabled", {"state": "create.any_modified"})
    return group(ident, absolute(left=left, top=top, width=width, height=height),
                 [plate, focus, marker_rest, marker_hot, text_node],
                 control={"role": "button", "label": key, "event": event, "states": ids})


def setting_rows(doc: Document, settings: tuple, width: float, value_x: float, row_h: float, controls: dict, placement: str) -> list:
    """The rows of `settings` (see SETTINGS), each reading create.<state> and
    asking its verb, a choice's list unfolding within `placement`; each row is
    wrapped with its individual revert-to-default button. Returns (ident, node)
    pairs and fills `controls` with each row's primary control id by state."""
    rows = []
    for state, verb, label_key, kind, minimum, maximum, message in settings:
        key = f"create.{state}"
        doc.state[key] = {"type": "boolean", "initial": False} if kind == "toggle" else {"type": "number", "initial": minimum}
        action = setting_action(doc, verb, "number" if kind in ("slider", "slider_entry") else kind)
        ident = f"create-{state}"
        if kind == "slider_entry":
            parts = list(slider_entry_row(doc, ident, label_key, width, value_x, value={"state": key}, action=action,
                                          minimum=minimum, maximum=maximum, message=message, row_h=row_h))
        elif kind == "number":
            parts = [match_number_row(doc, ident, label_key, width, value_x, value={"state": key}, action=action, maximum=maximum,
                                      message=message, minimum=minimum, row_h=row_h)]
        elif kind == "slider":
            parts = [value_row(doc, ident, label_key, "slider", width, value_x, value={"state": key}, action=action,
                               slider=(minimum, maximum, 1, 0), row_h=row_h, wrap=True)]
        else:
            entries = None
            if kind == "choice":
                names, values = CHOICES[state]
                # A stock list by index, or each option's own key.
                entries = [(names[index] if isinstance(names, tuple) else (names, index), value) for index, value in enumerate(values)]
            parts = [value_row(doc, ident, label_key, kind, width, value_x, value={"state": key}, action=action, entries=entries,
                               row_h=row_h, placement=placement, wrap=True)]
        rows.append((ident, revert_mark(doc, parts, ident, state, width, row_h)))
        controls[state] = ident
    return rows


def show_when(doc: Document, row: dict, expression: dict) -> None:
    """The row takes its slot only while `expression` holds."""
    ident = row["id"]
    row["properties"]["display"] = keyword("none")
    doc.bind(f"{ident}.display", ident, "display", {"op": "select", "args": [expression, "block", "none"]})


def lock_unless(doc: Document, ident: str, expression: dict, *, slider_entry: bool = False) -> None:
    """The row, its paired entry (when any) and its revert button dim and take
    no input unless `expression` holds."""
    doc.bind(f"{ident}.enabled", ident, "enabled", expression)
    doc.bind(f"{ident}.opacity", ident, "opacity", {"op": "select", "args": [expression, 1, 0.38]})
    if slider_entry:
        paired = f"{ident}_number"
        doc.bind(f"{paired}.enabled", paired, "enabled", expression)
        doc.bind(f"{paired}.opacity", paired, "opacity", {"op": "select", "args": [expression, 1, 0.38]})
    button = f"{ident}_reset"
    enabled = next((binding for binding in doc.bindings if binding["node"] == button and binding["property"] == "enabled"), None)
    if enabled is not None:
        both = {"op": "&&", "args": [expression, enabled["value"]]}
        enabled["value"] = both
        doc.bind(f"{button}.opacity", button, "opacity", {"op": "select", "args": [expression, 1, 0.38]})
        event = doc.events.get(f"revert.{ident}")
        if event:
            event[0]["condition"] = both


def stack_marked_row(doc: Document, wrapper: dict, ident: str, width: float, value_x: float, row_h: float) -> None:
    """Reflows a revert-marked setting row above 100 % text: stacks the row
    under its label, grows the wrapper with it, centres the revert arrow on
    the label's line (clear of line 2's value), and for slider_entry rows moves
    the paired numeric box onto line 2 beside the slider track."""
    import build_retained_screens as b
    children = wrapper["children"]
    primary = children[0]
    stack_row(doc, primary, width, value_x, row_h)
    LARGER, TEXT = b.LARGER, b.TEXT
    grown = next(binding["value"]["args"][1] for binding in doc.bindings
                 if binding["node"] == ident and binding["property"] == "height")
    lead = next(binding["value"]["args"][1] for binding in doc.bindings
                if binding["node"] == f"{ident}-head" and binding["property"] == "height")
    half = {"op": "*", "args": [row_h / 2, TEXT]}
    doc.bind(f"text.{wrapper['id']}.height", wrapper["id"], "height", {"op": "select", "args": [LARGER, grown, row_h]})
    button = f"{ident}_reset"
    doc.bind(f"text.{button}.height", button, "height", {"op": "select", "args": [LARGER, lead, row_h]})
    doc.bind(f"text.{button}-arrow.top", f"{button}-arrow", "top",
             {"op": "select", "args": [LARGER, {"op": "/", "args": [{"op": "-", "args": [lead, 12]}, 2]}, (row_h - 12) / 2]})
    doc.bind(f"text.{button}-focus.top", f"{button}-focus", "top",
             {"op": "select", "args": [LARGER, {"op": "/", "args": [{"op": "-", "args": [lead, 16]}, 2]}, (row_h - 16) / 2]})
    if len(children) == 3 and children[1]["id"] == f"{ident}_number":
        paired = f"{ident}_number"
        authored_left = width - ENTRY_RIGHT_CLEAR - ENTRY_W
        field_h = 22.0
        authored_top = (row_h - field_h) / 2
        entry_w = b.text_times(ENTRY_W)
        entry_left = b.text_sum(width - ENTRY_RIGHT_CLEAR, {"op": "*", "args": [-ENTRY_W, TEXT]})
        doc.bind(f"text.{paired}.left", paired, "left", {"op": "select", "args": [LARGER, entry_left, authored_left]})
        doc.bind(f"text.{paired}.top", paired, "top", {"op": "select", "args": [LARGER, lead, 0]})
        doc.bind(f"text.{paired}.width", paired, "width", {"op": "select", "args": [LARGER, entry_w, ENTRY_W]})
        doc.bind(f"text.{paired}.height", paired, "height", {"op": "select", "args": [LARGER, half, row_h]})
        box_h = b.text_sum(-4, half)
        for part in (f"{paired}-field", f"{paired}-focus", f"{paired}-viewport"):
            doc.bind(f"text.{part}.top", part, "top", {"op": "select", "args": [LARGER, 2, authored_top]})
            doc.bind(f"text.{part}.width", part, "width", {"op": "select", "args": [LARGER, entry_w, ENTRY_W]})
            doc.bind(f"text.{part}.height", part, "height", {"op": "select", "args": [LARGER, box_h, field_h]})
        doc.bind(f"text.{paired}-text.height", f"{paired}-text", "height", {"op": "select", "args": [LARGER, box_h, field_h]})
        doc.bind(f"text.{paired}-text.line-height", f"{paired}-text", "line-height",
                 {"op": "select", "args": [LARGER, b.text_sum(row_h / 2, {"op": "/", "args": [-4, TEXT]}), field_h]})
        doc.bind(f"text.{paired}-validation.left", f"{paired}-validation", "left",
                 {"op": "select", "args": [LARGER, b.text_sum(21 - (width - ENTRY_RIGHT_CLEAR), entry_w), 21 - authored_left]})
        doc.bind(f"text.{paired}-validation.top", f"{paired}-validation", "top",
                 {"op": "select", "args": [LARGER, b.text_sum(1, {"op": "*", "args": [-1, lead]}), 1]})
        doc.bind(f"text.{paired}-validation.width", f"{paired}-validation", "width",
                 {"op": "select", "args": [LARGER, width - 33, value_x - 29]})
        doc.bind(f"text.{paired}-validation.height", f"{paired}-validation", "height",
                 {"op": "select", "args": [LARGER, b.text_sum(-2, lead), row_h - 2]})


def header_band(ident: str, left: float, top: float, width: float, height: float) -> dict:
    """The header band (header, Appendix B.1): an upper-leading cut of about
    9 u, top and leading rails, the fill at 0.49 to half the width, half at
    75 % and 10 % at 95 %, olive at 0.60."""
    w, h, cut = U * width, U * height, U * 9
    fill = [(0, rgb(OLIVE, 0.49)), (0.5, rgb(OLIVE, 0.49)), (0.75, rgb(OLIVE, 0.245)), (0.95, rgb(OLIVE, 0.049)), (1, rgb(OLIVE, 0))]
    rail = [(0, rgb(OLIVE)), (0.5, rgb(OLIVE)), (0.75, rgb(OLIVE, 0.5)), (0.95, rgb(OLIVE, 0.1)), (1, rgb(OLIVE, 0))]
    return vector(ident, {**absolute(left=U * left, top=U * top, width=w, height=h), "opacity": number(0.6), "pointer-events": keyword("none")}, [
        path("fill", [(cut, 0), (w, 0), (w, h), (0, h), (0, cut)], fill=linear((0, 0), (w, 0), fill)),
        path("rail", [(0.75, h), (0.75, cut), (cut, 0.75), (w, 0.75)], closed=False, stroke=stroke(linear((0, 0), (w, 0), rail), 1.5)),
    ])


def map_row(doc: Document, index: int, row_w: float) -> dict:
    """One of the map list's rows: the map's name, Lowpixel at the stock list's
    textscale 0.22 (15.8 dp) on its 20 u pitch. Its first Accept chooses the
    map; Accept on the chosen map moves on to CREATE SERVER."""
    ident, key = f"map-{index}", f"create.map{index}"
    doc.state[key] = {"type": "string", "initial": ""}
    width, height = U * row_w, U * MAP_ROW_H
    tint = [1, 1, 1, 0.8]
    name = label(f"{ident}-name", PLACEHOLDER, {**absolute(left=U * 4, top=0, width=width - U * 8, height=height),
                 **typeface("lowpixel", 15.8, height, tint), "white-space": keyword("nowrap"), "overflow": keyword("hidden"),
                 "pointer-events": keyword("none")})
    doc.bind(f"{ident}-name.text", f"{ident}-name", "text", {"state": key})
    chosen = {"op": "+", "args": [{"state": "create.map_first"}, index]}
    doc.bind(f"{ident}.display", ident, "display",
             {"op": "select", "args": [{"op": "<", "args": [chosen, {"state": "create.map_count"}]}, "block", "none"]})
    bind_selected(doc, ident, {"op": "==", "args": [{"state": "create.map_selected"}, chosen]})
    event = f"mapRow{index}"
    doc.events[event] = [{"op": "if", "condition": {"op": "==", "args": [{"state": "create.map_selected"}, chosen]},
                          "then": [{"op": "focus", "control": "create_start"}],
                          "else": [{"op": "setState", "values": {"create.pick": index}}, {"op": "action", "action": "createMap"}]}]
    ids = row_states(doc, ident, (f"{ident}-name",), (tint,))
    return group(ident, {"position": keyword("relative"), "display": keyword("none"), "width": length(width), "height": length(height),
                         "flex-shrink": number(0)}, [*row_plates(ident, width, height, selectable=True), name],
                 control={"role": "button", "label": PLACEHOLDER, "event": event, "states": ids})


def password_row(doc: Document, state: str, verb: str, label_key: str, event: str, limit: int, width: float, value_x: float,
                 row_h: float) -> dict:
    """A password row: a masked text field that may be empty, committing into
    create.<state> and asking `verb`, which the session takes as its CVar."""
    doc.state[f"create.{state}"] = {"type": "string", "initial": ""}
    doc.session(verb, verb)
    doc.events[event] = [{"op": "action", "action": verb}]
    return text_row(doc, f"create-{state}", label_key, width, value_x, f"create.{state}", event, limit,
                    row_h, allow_empty=True, masked=True)


def heading_row(ident: str, key: str, width: float) -> dict:
    """A section heading inside a tab (section 5: upper-case Lowpixel 14/18 at
    text.heading), its baseline over a faint olive rule across the row; it
    takes no focus and no input."""
    height = U * HEADING_H
    text = label(f"{ident}-label", key, {**absolute(left=8, top=height - 22, width=width - 16, height=18),
                 **typeface("lowpixel", 14, 18, [1, 1, 1, 0.4]), "white-space": keyword("nowrap"), "overflow": keyword("hidden"),
                 "pointer-events": keyword("none")})
    rule = vector(f"{ident}-rule", {**absolute(left=6, top=height - 3, width=width - 12, height=1.2), "pointer-events": keyword("none")}, [
        path("rule", [(0, 0.6), ({"fraction": 1}, 0.6)], closed=False, stroke=stroke(solid(rgb(OLIVE, 0.26)), 1.2))])
    return group(ident, {"position": keyword("relative"), "display": keyword("block"), "width": length(width), "height": length(height),
                         "flex-shrink": number(0), "pointer-events": keyword("none")}, [text, rule])


def link_row(doc: Document, ident: str, label_key: str, width: float, row_h: float, event: str) -> dict:
    """A row that opens a dialog (the stock popup's VIEW LOCAL SERVER BAN LIST):
    a setting row's plate, label and feedback with a chevron pointing on in
    the value column's end, the whole row one button running `event`."""
    shape = [(6, 1), ({"fraction": 1}, 1), ({"fraction": 1}, {"fraction": 1, "dp": -1}), (0, {"fraction": 1, "dp": -1}), (0, 7)]
    plate = vector(f"{ident}-plate", FULL, [path("plate", shape, fill=solid(rgb(OLIVE, 0.12)), stroke=stroke(solid(rgb(OLIVE, 0.32)), 1))])
    wash = vector(f"{ident}-wash", {**FULL, "opacity": number(0)}, [
        path("wash", shape, fill=linear((0, 0), ({"fraction": 1}, 0), [(0, rgb(OLIVE, 0.45)), (1, rgb(OLIVE, 0.1))]))])
    rail = vector(f"{ident}-focus", {**absolute(left=0, top=0, width=4, height=row_h), "opacity": number(0)}, [
        path("rail", [(0, 7), (6, 1), (6, row_h - 1), (0, row_h - 1)], fill=solid(rgb(ORANGE)))])
    caption = label(f"{ident}-label", label_key, {**absolute(left=21, top=0, width=width - 60, height=row_h), **row_face(False, row_h),
                    "white-space": keyword("nowrap"), "overflow": keyword("hidden")})
    chevron = vector(f"{ident}-chevron", absolute(left=width - 21, top=(row_h - 12) / 2, width=6, height=12), [
        path("chevron", [(0, 0), (6, 6), (0, 12)], closed=False, stroke=stroke(solid(rgb(VALUE)), 1.5))])
    return group(ident, {"position": keyword("relative"), "display": keyword("block"), "width": length(width), "height": length(row_h),
                         "opacity": number(1), "flex-shrink": number(0)}, [plate, wash, rail, caption, chevron],
                 control={"role": "button", "label": label_key, "event": event, "states": setting_states(doc, ident)})


def ban_dialog_size() -> tuple[float, float]:
    """PLAYER BAN LIST's width and its action plates' (dp): each plate takes
    the longest UNBAN or CLOSE of any language and 50 dp, at least 176 dp,
    and the dialog both plates beside each other with its 30 and 33 dp margins
    and a 12 dp gap, at least the stock popup's width."""
    longest = max(text_width("marine", text, 20) for key in ("#str_234281", "#str_200923") for text in table_text(key).values())
    action_w = round(max(176.0, longest + 50), 1)
    return round(max(U * BAN_MIN_WIDTH, 2 * action_w + 30 + 33 + 12), 1), action_w


def ban_list_modal(doc: Document, prefix: str = "create", pick_key: str | None = None, pick_verb: str = "createBanPick",
                   remove_verb: str = "createBanRemove", details: bool = False) -> dict:
    """PLAYER BAN LIST (section 6): the game's ban list under NAME and GUID
    headings and an olive rule, on 20 u rows with the list's light and a
    scrollbar, or a line saying there is none; concise UNBAN and CLOSE plates
    stand at the foot. Shared by Create Server and Escape -> Admin."""
    pick_key = pick_key or f"{prefix}.ban_pick"
    doc.state.update({f"{prefix}.ban_count": {"type": "number", "initial": 0}, f"{prefix}.ban_selected": {"type": "number", "initial": -1},
                      pick_key: {"type": "number", "initial": -1}})
    doc.session(pick_verb, pick_verb)
    doc.session(remove_verb, remove_verb)
    width_dp, action_w = ban_dialog_size()
    left, head_top, top, list_h = BAN_LIST_LEFT, 18.0, 33.0, 187.0
    list_w = width_dp / U - 2 * left
    guid_x = round(list_w * (0.34 if details else 0.5), 1)
    detail_x = round(list_w * 0.62, 1) if details else list_w
    heading = {**typeface("lowpixel", 13, U * 12, [1, 1, 1, 0.45]), "white-space": keyword("nowrap"), "overflow": keyword("hidden")}
    parts = [
        label("ban-head-name", "#str_200242", {**absolute(left=U * left, top=U * head_top, width=U * (guid_x - 4), height=U * 12), **heading}),
        label("ban-head-guid", "#str_200924", {**absolute(left=U * (left + guid_x), top=U * head_top,
              width=U * (detail_x - guid_x - (4 if details else 0)), height=U * 12), **heading}),
        *([label("ban-head-detail", "#str_232826", {**absolute(left=U * (left + detail_x), top=U * head_top,
                 width=U * (list_w - detail_x), height=U * 12), **heading})] if details else []),
        vector("ban-rule", absolute(left=U * left, top=U * (top - 2) - 0.6, width=U * list_w, height=1.2), [
            path("rule", [(0, 0.6), ({"fraction": 1}, 0.6)], closed=False, stroke=stroke(solid(rgb(OLIVE, 0.3)), 1.2))]),
        label("ban-empty", "#str_231130", {**absolute(left=U * left, top=U * (top + 10), width=U * list_w, height=U * 16),
              **typeface("lowpixel", 15, U * 16, [1, 1, 1, 0.6]), "white-space": keyword("nowrap"), "overflow": keyword("hidden"),
              "display": keyword("block")}),
    ]
    doc.bind("ban-empty.display", "ban-empty", "display",
             {"op": "select", "args": [{"op": "==", "args": [{"state": f"{prefix}.ban_count"}, 0]}, "block", "none"]})
    rows = []
    width, height = U * (list_w - 16), U * BAN_ROW_H
    cell = {"white-space": keyword("nowrap"), "overflow": keyword("hidden"), "pointer-events": keyword("none")}
    tints = ([1, 1, 1, 0.92], [1, 1, 1, 0.65])
    for index in range(BAN_ROWS):
        ident, key = f"ban-row-{index}", f"{prefix}.ban{index}"
        cells = []
        columns = [("name", 4, guid_x - 8, tints[0])]
        if details:
            columns += [("guid", guid_x, detail_x - guid_x - 4, tints[1]), ("detail", detail_x, list_w - 16 - detail_x - 4, tints[1])]
        else:
            columns += [("guid", guid_x, list_w - 16 - guid_x - 4, tints[1])]
        for column, left_u, column_w, tint in columns:
            doc.state[f"{key}.{column}"] = {"type": "string", "initial": ""}
            node = f"{ident}-{column}"
            cells.append(label(node, PLACEHOLDER, {**absolute(left=U * left_u, top=0, width=U * column_w, height=height),
                                                  **typeface("lowpixel", 15.8, height, tint), **cell}))
            doc.bind(f"{node}.text", node, "text", {"state": f"{key}.{column}"})
        doc.bind(f"{ident}.display", ident, "display",
                 {"op": "select", "args": [{"op": "<", "args": [index, {"state": f"{prefix}.ban_count"}]}, "block", "none"]})
        bind_selected(doc, ident, {"op": "==", "args": [{"state": f"{prefix}.ban_selected"}, index]})
        event = f"banRow{index}"
        doc.events[event] = [{"op": "if", "condition": {"op": "==", "args": [{"state": f"{prefix}.ban_selected"}, index]},
                              "then": [{"op": "focus", "control": "banModal_yes"}],
                              "else": [{"op": "setState", "values": {pick_key: index}}, {"op": "action", "action": pick_verb}]}]
        ids = row_states(doc, ident, (f"{ident}-name",), (tints[0],))
        rows.append(group(ident, {"position": keyword("relative"), "display": keyword("none"), "width": length(width), "height": length(height),
                                  "flex-shrink": number(0)}, [*row_plates(ident, width, height, selectable=True), *cells],
                          control={"role": "button", "label": PLACEHOLDER, "event": event, "states": ids}))
    column_node = group("ban-column", {"position": keyword("relative"), "display": keyword("block")}, rows)
    parts.append(group("ban-list", {**absolute(left=U * left, top=U * top, width=width, height=U * list_h), "overflow": keyword("auto")},
                       [column_node]))
    parts.append(objectives_scrollbar(doc, "ban_scroll", "ban-list", OLIVE, ORANGE, U * (left + list_w) - 24, U * top, U * list_h,
                                      line_step=U * BAN_ROW_H, key="#str_200921"))
    modal = confirmation(doc, "banModal", "#str_200921", PLACEHOLDER, None, yes_event="banRemoveConfirmed", wide_title=True,
                         height_u=BAN_HEIGHT, top_u=BAN_TOP, actions_u=BAN_HEIGHT - 40, contents=parts,
                         yes_key="#str_234281", no_key="#str_200923", width_dp=width_dp, action_w=action_w)
    doc.events["banRemoveConfirmed"] = [{"op": "if", "condition": {"op": ">=", "args": [{"state": f"{prefix}.ban_selected"}, 0]},
                                         "then": [{"op": "action", "action": remove_verb}]}]
    doc.bind("banModal_yes.enabled", "banModal_yes", "enabled", {"op": ">=", "args": [{"state": f"{prefix}.ban_selected"}, 0]})
    return modal


def quick_bot_button(doc: Document, ident: str, event: str, caption: dict, glow_box: dict,
                     box: dict, available: dict, *, slot: int = 0) -> dict:
    from build_retained_screens import picture

    glow = picture(ident + "-glow", "", {**glow_box, "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
    doc.bind(ident + ".glow", glow["id"], "image", {"op": "select", "args": [
        available, {"op": "select", "args": [{"state": "create.draft.academy"},
            "q4-decl/jk3/controls/menu_buttonback", "q4-decl/jk2/controls/menu_buttonback"]}, ""]})
    states = doc.states(ident, {state: [(glow["id"], "opacity", number(alpha))] for state, alpha in
                                [("default", 0), ("disabled", 0), ("hover", 1), ("focus", 1), ("pressed", 1)]})
    if slot:
        # UI_TeamMember_HandleKey changes the same live cvar as Create Server.
        doc.events["onRightClick::" + ident] = [{"op": "call", "event": f"draft{slot}Prev"}]
        doc.bind(ident + ".enabled", ident, "enabled", {"state": f"create.draft{slot}.enabled"})
    return group(ident, box, [glow, caption], control={"role": "button", "event": event, "states": states,
                                                       "detail": 1 if slot else 2 if event == "quickBotsDone" else 0,
                                                       "label": "#str_42926" if event == "quickBotsDone" else "#str_231231"})


def arena_popup(doc: Document, *, advanced=False, outcast=False) -> dict:
    """Both titles use advancedcreateserver.menu. Academy also has quickbots.menu."""
    from build_retained_screens import ASPECT_STATE, TEXT_STATE, picture

    name = "advanced" if advanced else "quickBots"
    prefix = "advanced" if advanced else "quick"
    panel = "outcast-server" if outcast else "advanced-server" if advanced else "quick-bots"
    flag = name + ".visible"
    doc.state[flag] = {"type": "boolean", "initial": False}
    visible = {"op": "&&", "args": [{"state": flag}, {"state": "create.draft." + prefix}]}
    for action, opened in (("Show", True), ("Hide", False)):
        doc.events[name + action] = [{"op": "setState", "values": {flag: opened}}]
    # The explicit Done button plays button1. Outside dismissal is silent.
    doc.events[name + "Show"].append({"op": "action", "action": "createArenaButton"})
    doc.events[name + "Done"] = [{"op": "action", "action": "createArenaButton"},
                                {"op": "call", "event": name + "Hide"}]
    if advanced:
        title = {"state": "create.draft.academy"}
        visible = {"op": "&&", "args": [visible, {"op": "!", "args": [title]} if outcast else title]}
    if outcast:
        prefix = "outcast"
    # Outcast's smaller frame is 10 virtual pixels above screen center.
    width, height = (340, 300) if outcast else (560, 380) if advanced else (440, 380)
    half = {"op": "*", "args": [{"state": ASPECT_STATE}, 360]}
    scale = {"op": "min", "args": [U, {"op": "/", "args": [half, width/2+5]}]}

    def scaled(n):
        return {"op": "*", "args": [scale, n]}

    def box(x, y, w, h, parent_w=width, parent_h=height):
        return absolute(length(100*x/parent_w, "%"), length(100*y/parent_h, "%"),
                        length(100*w/parent_w, "%"), length(100*h/parent_h, "%"))

    def ink(name, rect, size, tint, key=PLACEHOLDER, state=None):
        label_node = label(name, key, {**rect, **typeface("profont", size*U, (size+2)*U, tint), "white-space": keyword("nowrap"),
                                      "text-align": keyword("center"),
                                      "overflow": keyword("hidden"), "pointer-events": keyword("none")})
        if state:
            doc.bind(name + ".text", name, "text", {"state": state})
        for prop, amount in (("font-size", size), ("line-height", size+2)):
            doc.bind(name + "." + prop, name, prop, {"op": "/", "args": [scaled(amount), {"state": TEXT_STATE}]})
        return label_node

    elements = (advanced_rules(doc, visible, box, ink, outcast) if advanced else quick_bots(doc, visible, box, ink))
    frame = group(panel + "-panel", absolute(0, 0, width*U, height*U), elements)
    edges = []
    for axis, dim, center, span in (("left", "width", half, width/2), ("top", "height", 360, height/2)):
        edge = {"op": "-", "args": [center, scaled(span)]}
        if outcast and axis == "top":
            edge = {"op": "-", "args": [edge, scaled(10)]}
        doc.bind(prefix + "." + axis, frame["id"], axis, edge)
        doc.bind(prefix + "." + dim, frame["id"], dim, scaled(2*span))
        # outOfBoundsClick dismisses only clicks beyond the frame, never
        # unoccupied space inside it. Keep those strips out of keyboard focus.
        for side in (("left", "right") if axis == "left" else ("top", "bottom")):
            ident = prefix + "-outside-" + side
            bounds = absolute(top=0, bottom=0, width=0) if dim == "width" else absolute(left=0, right=0, height=0)
            states = doc.states(ident, {state: [(ident, "opacity", number(1))] for state in
                                        ("default", "disabled", "hover", "focus", "pressed")})
            edges.append(group(ident, {**bounds, side: length(0), "opacity": number(1)}, control={
                "role": "button", "label": "#str_42926", "focusable": False, "event": name + "Hide", "states": states}))
            extent = {"op": "+", "args": [edge, scaled(20)]} if outcast and side == "bottom" else edge
            doc.bind(ident + ".extent", ident, dim, extent)
    modal = group(panel, dict(FULL), [*edges, frame], modal={"initialFocus": prefix + "-done" if advanced else "quick-bot1", "back": name + "Hide"})
    show_when(doc, modal, visible)
    return modal


def quick_bots(doc, visible, box, ink):
    from build_retained_screens import picture

    elements = []
    for ident, shader, bounds in (("quick-frame", "menu_box_ingame", FULL),
                                  ("quick-strip", "menu_blendbox", box(55, 5, 330, 16))):
        elements.append(picture(ident, "", {**bounds, "pointer-events": keyword("none")}, fit="fill"))
        doc.bind(ident + ".art", ident, "image", {"op": "select", "args": [
            visible, "q4-decl/jk3/controls/" + shader, ""]})
    elements.append(group("quick-border", {**FULL, "box-sizing": keyword("border-box"), "border-width": length(3*U),
                                           "border-color": colour([.265, .824, .886, .25]), "pointer-events": keyword("none")}))
    elements.append(ink("quick-title", box(55, 4, 330, 18), 14, [1, 1, 1, 1], state="create.draft.quickTitle"))
    for slot in range(1, 17):
        name = f"quick-bot{slot}"
        key = f"create.draft{slot}"
        tint = [.65, .65, 1, 1] if slot % 2 else [1, .2, .2, 1]
        number_ink = ink(name + "-number", box(0, -4, 20, 20, 196, 20), 14, tint, state=key + ".number")
        bot = ink(name + "-name", box(20, -4, 176, 20, 196, 20), 14, tint, state=key)
        bot["properties"]["text-align"] = keyword("left")
        opened = {"op": ">=", "args": [{"state": "create.maxplayers"}, slot]}
        doc.bind(name + ".color", bot["id"], "color",
                 [{"op": "select", "args": [opened, c, c*.5]} for c in tint[:3]] + [1])
        elements.append(quick_bot_button(doc, name, f"draft{slot}Next", group(name + "-ink", FULL, [number_ink, bot]),
                                         box(-20, -4, 250, 28, 196, 20),
                                         box(20 if slot <= 8 else 220, 55 + (slot-1)%8*20, 196, 20), visible, slot=slot))
    # quickbots.menu positions descriptions in screen coordinates (320,380).
    # The retained detail subject follows the pointer or keyboard focus.
    for index in (1, 2):
        hint = ink(f"quick-hint{index}", box(5, 330, 430, 20), 14, [1, .682, 0, 1],
                   state=f"create.draft.quickHint{index}")
        show_when(doc, hint, {"op": "==", "args": [{"state": "quickBots.detail"}, index]})
        elements.append(hint)
    done = ink("quick-done-label", FULL, 20, [1, .682, 0, 1], key="#str_42926")
    elements.append(quick_bot_button(doc, "quick-done", "quickBotsDone", done, box(-10, -2, 200, 34, 160, 30),
                                     box(140, 352, 160, 30), visible))
    return elements


def advanced_rules(doc, visible, box, ink, outcast):
    """Use the authored frame, split columns and invisible rows for each release."""
    from build_retained_screens import picture

    page = "outcast" if outcast else "advanced"
    material = "q4-decl/jk2/controls/" if outcast else "q4-decl/jk3/controls/"
    sky = [1, 1, 1, 1] if outcast else [.549, .854, 1, 1]
    accent = [.235, .882, .847, 1] if outcast else [1, .682, 0, 1]
    result = []

    def art(suffix, bounds, shader):
        ident = page + "-" + suffix
        result.append(picture(ident, "", {**bounds, "pointer-events": keyword("none")}, fit="fill"))
        doc.bind(ident + ".art", ident, "image", {"op": "select", "args": [visible, material + shader, ""]})

    if outcast:
        art("frame", FULL, "menu_box_ingame")
    else:
        # Academy's filled background extends below the click bounds.
        result.append(group("advanced-fill", {**box(0, 0, 560, 420), "box-sizing": keyword("border-box"),
                      "border-width": length(U), "border-color": colour([0, 0, .6, 1]),
                      "background-color": colour([0, 0, .4, .95]), "pointer-events": keyword("none")}))
        for n, (key, x, y) in enumerate(((5, 5, 35), (6, 5, 205), (4, 285, 35), (7, 285, 205))):
            result.append(ink(f"advanced-heading{n}", box(x, y-2, 280, 20), 16, sky, state=f"create.draft.advanced{key}"))
    title_x = 5 if outcast else 115
    art("strip", box(title_x, 5, 330, 16), "menu_blendbox")
    result.append(ink(page + "-title", box(title_x, 4, 330, 18), 14, sky, state="create.draft.advanced4"))

    def description(ident, detail, state):
        hint = ink(ident + "-hint", box(5, 238, 330, 30) if outcast else box(5, 376, 550, 40),
                   13 if outcast else 14, accent, state=state)
        hint["properties"]["white-space"] = keyword("normal")
        show_when(doc, hint, {"op": "==", "args": [{"state": "quickBots.detail"}, detail]})
        result.append(hint)

    # Keep authored gaps and mutually exclusive rows in their original places.
    positions = (("friendly", 55), ("saberonly", 75), ("challenge", 95), ("mastery", 115), ("disable", 135),
                 ("dualpowers", 135), ("saberlock", 175), ("jointeam", 225), ("alignment", 285))
    server = (("rotation", 55), ("allowvote", 75), ("dedicated", 95), ("password", 115), ("pure", 225),
              ("download", 245), ("minping", 265), ("maxping", 285), ("maxrate", 305), ("reconnect", 325))
    if outcast:
        positions = (("friendlysaber", 40), ("jointeam", 60), ("pure", 80), ("download", 100), ("saberlock", 120),
                     ("minping", 140), ("maxping", 160), ("maxrate", 180))
        server = ()
    extras = ("friendly", "saberonly", "saberlock", "jointeam", "allowvote", "dedicated", "password",
              "pure", "download", "minping", "maxping", "maxrate", "reconnect", "friendlysaber")
    for n, (name, y) in enumerate(positions + server):
        ident, prefix = page + "-" + name, "create.draft." + name
        active = {"state": prefix + "Available"}
        if name in extras and name not in ("friendly", "saberonly", "allowvote"):
            doc.state[prefix + "Available"] = {"type": "boolean", "initial": False}
            for part in ("Label", "Value", "Hint"):
                doc.state[prefix + part] = {"type": "string", "initial": ""}
        unsupported = name == "download"
        tint = [.5, .5, .5, 1] if unsupported else [1, 1, 1, 1]
        span, split, dy = (320, 190, -3) if outcast else (280, 130 if name == "password" else 165, 0)
        x = 10 if outcast else 5 if n < len(positions) else 285
        rect = box(x, y, span, 20)
        prompt = ink(ident + "-prompt", box(0, dy, split, 20, span, 20), 14, tint, state=prefix + "Label")
        prompt["properties"]["text-align"] = keyword("right")
        if unsupported:
            row = group(ident, {**rect, "pointer-events": keyword("none")}, [prompt])
        else:
            glow = picture(ident + "-glow", "", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
            doc.bind(ident + ".art", glow["id"], "image", {"op": "select", "args": [
                visible, material + "menu_blendbox", ""]})
            states = doc.states(ident, {mode: [(glow["id"], "opacity", number(0 if mode in ("default", "disabled") else 1))]
                                        for mode in ("default", "disabled", "hover", "focus", "pressed")})
            detail = 20 + n
            if name in ("password", "maxrate", "minping", "maxping", "reconnect"):
                row = advanced_field(doc, name, ident, states, rect, glow, prompt, span, split, dy, box)
                row["control"]["detail"] = detail
            else:
                value = ink(ident + "-value", box(split+4, dy, span-split-4, 20, span, 20), 14, tint, state=prefix + "Value")
                value["properties"]["text-align"] = keyword("left")
                event = "arena" + name.capitalize()
                if name in extras and name not in ("friendly", "saberonly", "allowvote"):
                    doc.events[event] = [{"op": "setState", "values": {"create.slot": 29 + extras.index(name)}},
                                         {"op": "action", "action": "createDraft"}]
                right = "onRightClick::arena-" + name
                doc.events["onRightClick::" + ident] = [{"op": "call", "event": right if right in doc.events else event}]
                row = group(ident, rect, [glow, prompt, value], control={"role": "button", "states": states,
                            "detail": detail, "event": event, "label": "#str_42501"})
            description(ident, detail, prefix + "Hint")
        show_when(doc, row, active)
        result.append(row)
    done = ink(page + "-done-label", FULL, 20, [.65, .65, 1, 1] if outcast else accent, state="create.draft.advanced2")
    button = quick_bot_button(doc, page + "-done", "advancedDone", done,
                              FULL if outcast else box(-10, -2, 200, 34, 160, 30),
                              box(100, 267, 140, 30) if outcast else box(200, 352, 160, 30), visible)
    button["control"]["detail"] = 40
    result.append(button)
    description(page + "-done", 40, "create.draft.advanced3")
    return result


def advanced_field(doc, name, ident, states, rect, glow, prompt, span, split, dy, box):
    # Reuse native masked edit and numeric entry, including selection and validation.
    if name == "password":
        doc.events["advancedPassword"] = [{"op": "setState", "values": {"create.slot": 35}},
                                          {"op": "action", "action": "createDraft"}]
        row = text_row(doc, ident, "#str_233850", span*U, split*U, "create.password", "advancedPassword", 8,
                       20*U, allow_empty=True, masked=True, caption=False, feedback=states)
    else:
        # Both menus cap challenge ping and reconnect at four digits.
        # Preserve the SDK's minimum reconnect interval.
        field, slot, minimum, maximum = {
            "minping": ("minping", 38, 0, 9999), "maxping": ("maxping", 39, 0, 9999),
            "maxrate": ("rate", 40, 1, 999999), "reconnect": ("reconnect", 41, 2, 9999)
        }[name]
        key, event, action = "create.draft." + field, "advanced" + field.capitalize(), "enter.advanced-" + field
        doc.state[key] = {"type": "number", "initial": minimum}
        doc.events[event] = [{"op": "setState", "values": {"create.slot": slot}},
                             {"op": "action", "action": "createDraft"}]
        doc.actions[action] = {"input": "number", "operation": "ui.state.set",
            "arguments": {"key": key, "value": {"input": "value"}, "event": event}}
        row = match_number_row(doc, ident, "#str_233844", span*U, split*U, value={"state": key},
                               action=action, minimum=minimum, maximum=maximum, message="#str_43104",
                               feedback=states, row_h=20*U)
    viewport, validation = row["children"][-2:]
    viewport["children"].pop(0)
    viewport["properties"] = {**box(split, dy, span - split, 20, span, 20),
                              "overflow": keyword("hidden"), "display": keyword("block")}
    row["children"] = [glow, prompt, viewport, validation]
    row["properties"] = rect
    return row


def arena_draft(doc: Document, width: float) -> dict:
    """Raven createserver.menu uses eight paired blue/red team members."""
    from build_retained_screens import picture

    doc.session("createDraft", "createDraft")
    doc.session("createArenaButton", "createArenaButton")
    doc.state["create.slot"] = {"type": "number", "initial": 0}
    doc.state["create.draft.art"] = {"type": "string", "initial": ""}
    doc.state["create.draft.quick"] = {"type": "boolean", "initial": False}
    doc.state["create.draft.quickTitle"] = {"type": "string", "initial": ""}
    doc.state["create.draft.quickOpen"] = {"type": "string", "initial": ""}
    doc.state["quickBots.detail"] = {"type": "number", "initial": -1}
    doc.detail = {"state": "quickBots.detail", "none": -1}
    for index in range(3):
        doc.state[f"create.draft.quickHint{index}"] = {"type": "string", "initial": ""}
    for key in ("create.draft", "create.draft.academy"):
        doc.state[key] = {"type": "boolean", "initial": False}
    cells = []
    # Outcast puts all sixteen entries down the right. Academy moves the
    # first eight to x=207 and starts again at y=55 for the second column.
    unit = width / 429
    h = 20 * unit
    academy = {"state": "create.draft.academy"}
    # createserver.menu places the paired Academy rows inside a blue 429x192
    # window. Center Outcast's single 200x370 window in the available column.
    jo_left = (width - 200 * unit) / 2
    frame = picture("arena-window-jo", "", {
        **absolute(left=jo_left, top=0, width=200*unit, height=370*unit),
        "pointer-events": keyword("none")}, fit="fill")
    doc.bind("arena-window-jo.image", "arena-window-jo", "image", {"op": "select", "args": [
        {"op": "&&", "args": [{"state": "create.draft"}, {"op": "!", "args": [academy]}]},
        "q4-decl/jk2/controls/menu_box_mp", ""]})
    window = group("arena-window-ja", {
        **absolute(left=0, top=0, width=width, height=192*unit), "pointer-events": keyword("none"),
        "box-sizing": keyword("border-box"), "border-width": length(unit),
        "border-color": colour([0, 0, .6, 1]), "background-color": colour([0, 0, .6, .5])}, [])
    show_when(doc, window, academy)
    show_when(doc, frame, {"op": "!", "args": [academy]})
    cells.extend([frame, window])
    # Reuse the vacant half of the Academy difficulty row for Select Bots.
    quick = {"state": "create.draft.quick"}
    caption = label("quick-select-label", PLACEHOLDER, {**FULL, **typeface("profont", 15*unit, h, [1, .682, 0, 1]),
                    "text-align": keyword("center"), "white-space": keyword("nowrap"), "pointer-events": keyword("none")})
    doc.bind("quick-select.text", caption["id"], "text", {"state": "create.draft.quickOpen"})
    select = quick_bot_button(doc, "quick-select", "quickBotsShow", caption, absolute(-5*unit, -3*unit, 210*unit, 30*unit),
                              absolute(3*unit, 165*unit, 196*unit, h), quick)
    show_when(doc, select, quick)
    cells.append(select)
    hint = label("quick-hint0", PLACEHOLDER, {**absolute(0, 192*unit, width, h),
                 **typeface("profont", 14*unit, h, [1, .682, 0, 1]), "text-align": keyword("center"),
                 "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "pointer-events": keyword("none")})
    # createserver.menu uses the same slot description as the popup.
    select_hot = {"op": "==", "args": [{"state": "quickBots.detail"}, 0]}
    row_hot = {"op": "==", "args": [{"state": "quickBots.detail"}, 3]}
    doc.bind("quick-hint0.text", hint["id"], "text", {"op": "select", "args": [
        select_hot, {"state": "create.draft.quickHint0"}, {"state": "create.draft.quickHint1"}]})
    show_when(doc, hint, {"op": "&&", "args": [quick, {"op": "||", "args": [select_hot, row_hot]}]})
    cells.append(hint)
    doc.state["create.draft.skill"] = {"type": "boolean", "initial": False}
    # UI_SKILL is 24 units tall, immediately under Academy's two columns.
    # Outcast leaves ten units after its sixteenth row.
    doc.bind("arena-draft.height", "arena-draft", "height", {"op": "select", "args": [
        academy, {"op": "select", "args": [quick, 212*unit, 192*unit]}, 370*unit]})
    for slot in range(1, 18):
        skill = slot == 17
        w = unit * (175 if skill else 196)
        height = h * 1.2 if skill else h
        # Both menus give UI_SKILL a 10-unit prefix, half the numbered
        # slot prefix. Keep the extra reverse control within that margin.
        prefix = (10 if skill else 20) * unit
        key = "create.draft.level" if skill else f"create.draft{slot}"
        doc.state[key] = {"type": "string", "initial": ""}
        enabled = "create.draft.skill" if skill else key + ".enabled"
        if not skill:
            doc.state[enabled] = {"type": "boolean", "initial": False}
        tint = [0.65, 0.65, 1, 1] if slot % 2 else [1, 0.2, 0.2, 1]
        buttons = []
        # Split the reverse click into its own focusable target for keyboard and pad.
        for back in (True, False):
            ident = f"arena-{slot}-" + ("prev" if back else "next")
            event = f"draft{slot}" + ("Prev" if back else "Next")
            doc.events[event] = [{"op": "setState", "values": {"create.slot": -slot if back else slot}},
                                 {"op": "action", "action": "createDraft"}]
            # UI_TeamMember_HandleKey and UI_Skill_HandleKey both wrap
            # backwards on mouse two, anywhere in the active item.
            doc.events["onRightClick::" + ident] = [{"op": "call", "event": f"draft{slot}Prev"}]
            wash = ident + "-wash"
            # Both targets light the same full frame. In createserver.menu
            # Academy's difficultyfieldButton starts 25 units before its field.
            x = 0 if back else -prefix
            layer = picture(wash, "_white", {**absolute(left=x, top=0, width=w, height=height),
                                              "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
            art = {"state": "create.draft.art"}
            if skill:
                doc.bind(wash + ".left", wash, "left", {"op": "select", "args": [academy, x - 25*h/20, x]})
                art = {"op": "select", "args": [academy, art, "q4-decl/jk2/controls/menu_blendbox3"]}
            doc.bind(wash + ".image", wash, "image", art)
            states = doc.states(ident, {state: [(wash, "opacity", number(alpha))] for state, alpha in
                                        [("default", 0), ("disabled", 0), ("hover", 1), ("focus", 1), ("pressed", 1)]})
            if back and not skill:
                doc.state[key + ".number"] = {"type": "string", "initial": ""}
                ink = label(ident + "-number", PLACEHOLDER, {
                    **FULL, **typeface("lowpixel", h * .76, h, tint),
                    "white-space": keyword("nowrap"), "pointer-events": keyword("none")})
                doc.bind(ident + ".number", ident + "-number", "text", {"state": key + ".number"})
            elif back:
                ink = vector(ident + "-arrow", FULL, [path("arrow", [(prefix*.75, h*.3), (prefix*.25, h*.5), (prefix*.75, h*.7)], fill=solid(tint))])
            else:
                ink = label(ident + "-name", PLACEHOLDER, {**FULL, **typeface("lowpixel", h * .76, h, tint),
                            "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "pointer-events": keyword("none")})
                doc.bind(ident + ".text", ident + "-name", "text", {"state": key})
                if skill:
                    doc.bind(ident + ".tint", ident + "-name", "color", [
                        {"op": "select", "args": [academy, value, 1]} for value in (.615, .615, .956, 1)])
            doc.bind(ident + ".enabled", ident, "enabled", {"state": enabled})
            if not skill or not back:
                ink["properties"].update(absolute(left=0, top=-4*unit, width=prefix if back else w-prefix, height=h))
                if skill:
                    doc.bind(ident + ".baseline", ink["id"], "top", {"op": "select", "args": [academy, 2*unit, -4*unit]})
            buttons.append(group(ident, absolute(left=0 if back else prefix, top=0, width=prefix if back else w-prefix, height=height),
                                 [layer, ink], control={"role": "button", "label": "#str_42885" if back else "#str_42886",
                                                        "event": event, "states": states}))
            if not skill:
                buttons[-1]["control"]["detail"] = 3
        cell = f"arena-{slot}"
        doc.bind(cell + ".left", cell, "left", {"op": "select", "args": [
            academy, (3 if slot <= 8 else 231)*unit, jo_left + 2*unit]})
        if skill:
            row = group(cell, absolute(left=231*unit, top=165*unit, width=w, height=height), buttons)
            doc.bind(cell + ".top", cell, "top", {"op": "select", "args": [academy, 165*unit, 335*unit]})
            show_when(doc, row, {"state": enabled})
            cells.append(row)
            continue
        # UI_DrawTeamMember darkens only the ink. Fading the entire row
        # makes closed seats translucent over the animated menu artwork.
        opened = {"op": ">=", "args": [{"state": "create.maxplayers"}, slot]}
        ink_color = [{"op": "select", "args": [opened, c, {"op": "select", "args": [
            academy, c * .5, c * .2]}]} for c in tint[:3]] + [1]
        doc.bind(cell + ".ink", cell + "-next-name", "color", ink_color)
        if slot > 8:
            doc.bind(cell + ".top", cell, "top", {"op": "select", "args": [academy, (slot-9)*h + 5*unit, (slot-1)*h + 5*unit]})
        cells.append(group(cell, {**absolute(left=jo_left + 2*unit, top=(slot-1)*h + 5*unit, width=w, height=h),
                                  "opacity": number(1)}, buttons))
    return group("arena-draft", {"position": keyword("relative"), "width": length(width),
                                 "height": length(h*8), "flex-shrink": number(0)}, cells)


def arena_number_fields(doc: Document, width: float, row_h: float, rows: list, by_state: dict, wins: dict) -> None:
    """Keep the original mode gates and the session's validated actions on both layouts."""
    from build_retained_screens import picture

    doc.state["create.draft.numeric"] = {"type": "boolean", "initial": False}
    enabled = {"state": "create.draft.numeric"}
    academy = {"state": "create.draft.academy"}

    def choose(a, b):
        return {"op": "select", "args": [academy, a, b]}

    fields = [entry for entry in SETTINGS if entry[0] in ("maxplayers", "bots", "fraglimit", "capturelimit", "timelimit")]
    fields.append(("wins", "enter.arena-wins", "#str_41404", "number", 0, 100, "#str_233853"))
    for state, action, key, _, minimum, maximum, message in fields:
        original = wins if state == "wins" else by_state[state]
        display = next(b for b in doc.bindings if b["node"] == original["id"] and b["property"] == "display")
        gate = display["value"]
        display["value"] = {"op": "select", "args": [enabled, "none", gate]}
        ident = "jk-limit-" + state
        caption = "create.draft." + ("win" if state == "wins" else state) + "Label"
        if state != "wins":
            doc.state[caption] = {"type": "string", "initial": ""}
        # ITEM_TYPE_NUMERICFIELD uses a right-aligned prompt, with the
        # editable value immediately to its right. Keep the 640-wide ratios.
        split = choose(width * 145 / 180, width * 150 / 221)
        wash = picture(ident + "-glow", "", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
        doc.bind(ident + ".art", wash["id"], "image", {"op": "select", "args": [
            enabled, {"state": "create.draft.art"}, ""]})
        feedback = doc.states(ident, {mode: [(wash["id"], "opacity", number(0 if mode in ("default", "disabled") else 1))]
                                     for mode in ("default", "disabled", "hover", "focus", "pressed")})
        value = {"state": "create.draft.wins" if state == "wins" else "create." + state}
        row = match_number_row(doc, ident, key, width, width * .75, value=value, action=action, feedback=feedback,
                               minimum=minimum, maximum=maximum, message=message or (
                                   "#str_231126" if state == "maxplayers" else "#str_43104"), row_h=row_h)
        viewport, validation = row["children"][-2:]
        viewport["children"].pop(0)  # The original field has no inset plate.
        viewport["properties"].pop("right", None)
        doc.bind(ident + ".left", viewport["id"], "left", {"op": "+", "args": [split, 5]})
        doc.bind(ident + ".width", viewport["id"], "width", {"op": "-", "args": [width - 5, split]})
        prompt = label(ident + "-prompt", key, {**absolute(0, 0, width, row_h),
                       **typeface("profont", 15, row_h, [1, 1, 1, 1]), "text-align": keyword("right"),
                       "overflow": keyword("hidden"), "white-space": keyword("nowrap"), "pointer-events": keyword("none")})
        doc.bind(ident + ".prompt", prompt["id"], "text", {"state": caption})
        doc.bind(ident + ".align", prompt["id"], "width", split)
        text = next(child for child in viewport["children"] if child["id"] == ident + "-text")
        text["properties"].update(typeface("profont", 15, row_h - 4, [1, 1, 1, 1]))
        for node in (prompt, text):
            doc.bind(node["id"] + ".ink", node["id"], "color", [choose(c, 1) for c in (.615, .615, .956)] + [1])
        row["children"] = [wash, prompt, viewport, validation]
        doc.bind(ident + ".show", ident, "display", {"op": "select", "args": [enabled, gate, "none"]})
        rows.insert(rows.index(original) + 1, row)


def arena_limits(doc: Document, width: float, value_x: float, row_h: float, rows: list, by_state: dict, match: dict) -> None:
    """The arena replaces the frag field for Duel, and the bot field for Siege."""
    for key in ("duel", "siege", "switchAvailable"):
        doc.state["create.draft." + key] = {"type": "boolean", "initial": False}
    for key in ("winLabel", "switchLabel", "switchValue", "switchHint"):
        doc.state["create.draft." + key] = {"type": "string", "initial": ""}
    duel = {"state": "create.draft.duel"}
    siege = {"state": "create.draft.siege"}
    for state, hidden in (("fraglimit", {"op": "||", "args": [duel, siege]}), ("capturelimit", siege),
                          ("timelimit", {"op": "||", "args": [siege, {"op": "&&", "args": [
                              duel, {"state": "create.draft.academy"}]}]}), ("bots", siege)):
        binding = next(item for item in doc.bindings if item["node"] == by_state[state]["id"] and item["property"] == "display")
        binding["value"] = {"op": "select", "args": [hidden, "none", binding["value"]]}
    for event, slot in (("arenaWins", 18), ("arenaSwitch", 19), ("arenaDuelMode", 20)):
        doc.events[event] = [{"op": "setState", "values": {"create.slot": slot}}, {"op": "action", "action": "createDraft"}]
    # duel_fraglimit counts wins. The native scoreboard carries at most 100.
    key = "create.draft.wins"
    doc.state[key] = {"type": "number", "initial": 10}
    doc.actions["enter.arena-wins"] = {"input": "number", "operation": "ui.state.set",
                                      "arguments": {"key": key, "value": {"input": "value"}, "event": "arenaWins"}}
    wins = match_number_row(doc, "arena-wins", "#str_41404", width, value_x, value={"state": key},
                            action="enter.arena-wins", minimum=0, maximum=100, message="#str_233853", row_h=row_h)
    doc.bind("arena-wins.caption", "arena-wins-label", "text", {"state": "create.draft.winLabel"})
    stack_row(doc, wins, width, value_x, row_h)
    show_when(doc, wins, {"op": "&&", "args": [match, duel]})
    rows.insert(rows.index(by_state["fraglimit"]) + 1, wins)

    # Academy createserver.menu uses a right aligned prompt and an adjacent
    # Yes/No ownerdraw. Keep its 145:35 split within the host column.
    from build_retained_screens import picture
    doc.state["create.draft.duelChoice"] = {"type": "boolean", "initial": False}
    mode = {"state": "create.draft.duelChoice"}
    # Both Duel entries share Q4's native match type. Expose the actual
    # Academy ownerdraw selection directly above the Duel win limit.
    glow = picture("arena-duel-glow", "", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, fit="fill")
    doc.bind("arena-duel.art", glow["id"], "image", {"op": "select", "args": [mode, {"state": "create.draft.art"}, ""]})
    pieces = [glow]
    for part, left, align in (("Prompt", 0, "right"), ("Mode", width/2 + 3, "left")):
        key = "create.draft.duel" + part
        doc.state[key] = {"type": "string", "initial": ""}
        ident = "arena-duel-" + part.lower()
        pieces.append(label(ident, PLACEHOLDER, {**absolute(left, 0, width/2 - 3, row_h),
                            **typeface("profont", 15, row_h, [.615, .615, .956, 1]), "text-align": keyword(align),
                            "white-space": keyword("nowrap"), "pointer-events": keyword("none"), "overflow": keyword("hidden")}))
        doc.bind(ident + ".text", ident, "text", {"state": key})
    feedback = doc.states("arena-duel", {kind: [(glow["id"], "opacity", number(opacity))] for kind, opacity in
                          (("default", 0), ("disabled", 0), ("hover", 1), ("focus", 1), ("pressed", 1))})
    choice = group("arena-duel", {"position": keyword("relative"), "width": length(width), "height": length(row_h),
                   "flex-shrink": number(0)}, pieces,
                   control={"role": "button", "event": "arenaDuelMode", "label": "#str_233800", "states": feedback})
    doc.events["onRightClick::arena-duel"] = [{"op": "call", "event": "arenaDuelMode"}]
    show_when(doc, choice, {"op": "&&", "args": [match, mode]})
    rows.insert(rows.index(wins), choice)
    # Outcast puts each choice on its General Rules page. Academy moves
    # challenge and team alignment to Advanced, using a wider value field.
    hints = []
    doc.state["create.draft.advanced"] = {"type": "boolean", "initial": False}
    for n in range(8):
        doc.state[f"create.draft.advanced{n}"] = {"type": "string", "initial": ""}
    advanced = {"state": "create.draft.advanced"}
    host_rows = {}
    available = {"state": "create.draft.switchAvailable"}
    for index, name in enumerate(("switch", "challenge", "alignment", "holocrons", "balance",
                                  "rotation", "mastery", "disable", "dualpowers", "friendly", "saberonly", "allowvote",
                                  "dedicated", "dowarmup", "warmuptime", "password")):
        ident = "arena-" + name
        prefix = "create.draft." + name
        event = "arena" + name.capitalize()
        detail = 4 + index
        if index:
            doc.state[prefix + "Available"] = {"type": "boolean", "initial": False}
            for part in ("Label", "Value", "Hint"):
                doc.state[prefix + part] = {"type": "string", "initial": ""}
            slot = {"allowvote": 33, "dedicated": 34, "dowarmup": 43, "warmuptime": 44, "password": 35}.get(name, 20 + index)
            doc.events[event] = [{"op": "setState", "values": {"create.slot": slot}},
                                 {"op": "action", "action": "createDraft"}]
        active = {"state": prefix + "Available"}
        if name not in ("switch", "balance"):
            hidden = {"op": "&&", "args": [advanced, {"state": "create.draft.academy"}]}
            active = {"op": "&&", "args": [active, {"op": "!", "args": [hidden]}]}
        if index:
            available = {"op": "||", "args": [available, active]}
        glow = picture(ident + "-glow", "", {**absolute(0, 0, width, row_h), "opacity": number(0),
                                             "pointer-events": keyword("none")}, fit="fill")
        doc.bind(ident + ".art", glow["id"], "image", {"op": "select", "args": [
            active, {"state": "create.draft.art"}, ""]})
        children = [glow]
        edit = name in ("warmuptime", "password")
        for part, align in (("Label", "right"), ("Value", "left")):
            if edit and part == "Value":
                continue
            key = ident + "-" + part.lower()
            left = part == "Label"
            # Right alignment ends at textalignx in each authored row.
            def geometry(prompt, total):
                return (0, width * prompt / total) if left else (width * (prompt+4) / total, width * (total-prompt-4) / total)
            x, span = geometry(100 if name == "password" else 120 if name == "mastery" else 150, 221) if index else geometry(145, 180)
            children.append(label(key, PLACEHOLDER, {**absolute(x, 0, span, row_h),
                                  **typeface("profont", 15, row_h, [.615, .615, .956, 1]), "text-align": keyword(align),
                                  "white-space": keyword("nowrap"), "pointer-events": keyword("none"), "overflow": keyword("hidden")}))
            if index:
                ax, aw = geometry(145, 180) if name == "balance" else geometry(165, 280)
                for prop, jo, ja in (("left", x, ax), ("width", span, aw)):
                    if jo != ja:
                        doc.bind(key + "." + prop, key, prop, {"op": "select", "args": [
                            {"state": "create.draft.academy"}, ja, jo]})
            doc.bind(key + ".text", key, "text", {"state": prefix + part})
        states = doc.states(ident, {kind: [(glow["id"], "opacity", number(opacity))] for kind, opacity in
                             (("default", 0), ("disabled", 0), ("hover", 1), ("focus", 1), ("pressed", 1))})
        if edit:
            if name == "password":
                button = text_row(doc, ident, "#str_233850", width, width*100/221, "create.password", event,
                                  8, row_h, allow_empty=True, masked=True, caption=False, feedback=states)
            else:
                key = "create.draft.seconds"
                doc.state[key] = {"type": "number", "initial": 10}
                doc.actions["enter.arena-seconds"] = {"input": "number", "operation": "ui.state.set",
                    "arguments": {"key": key, "value": {"input": "value"}, "event": event}}
                button = match_number_row(doc, ident, "#str_233806", width, width*150/221, value={"state": key},
                                          action="enter.arena-seconds", minimum=4, maximum=3600,
                                          message="#str_43104", feedback=states, row_h=row_h)
            viewport, validation = button["children"][-2:]
            viewport["children"].pop(0)
            button["children"] = [*children, viewport, validation]
            button["control"]["detail"] = detail
        else:
            button = group(ident, absolute(0, 0, width, row_h), children,
                           control={"role": "button", "event": event, "detail": detail, "label": "#str_42501", "states": states})
            doc.events["onRightClick::" + ident] = ([
                {"op": "setState", "values": {"create.slot": -(20 + index)}}, {"op": "action", "action": "createDraft"}
            ] if name in ("holocrons", "mastery", "dualpowers") else [{"op": "call", "event": event}])
        hint = label(ident + "-hint", PLACEHOLDER, {**absolute(0, 0, width, row_h*2),
                     **typeface("profont", 14, 16, [1, .682, 0, 1]), "text-align": keyword("center"),
                     "white-space": keyword("normal"), "pointer-events": keyword("none"), "overflow": keyword("hidden")})
        doc.bind(ident + ".description", hint["id"], "text", {"state": prefix + "Hint"})
        show_when(doc, hint, {"op": "&&", "args": [active, {"op": "==", "args": [{"state": "quickBots.detail"}, detail]}]})
        hints.append(hint)
        row = group(ident + "-row", {"position": keyword("relative"), "width": length(width),
                    "height": length(row_h), "flex-shrink": number(0)}, [button])
        show_when(doc, row, {"op": "&&", "args": [match, active]})
        host_rows[name] = row
    # Retail descText uses a single fixed baseline for the entire menu.
    # Keep one shared two-line area so focusing a row never moves the list.
    opener = label("advanced-open-caption", PLACEHOLDER, {**FULL, **typeface("profont", 18, row_h, [1, .682, 0, 1]),
                   "text-align": keyword("center"), "pointer-events": keyword("none")})
    doc.bind("advanced-open.text", opener["id"], "text", {"state": "create.draft.advanced0"})
    launch = quick_bot_button(doc, "advanced-open", "advancedShow", opener, FULL, absolute(0, 0, width, row_h), advanced)
    doc.bind("advanced-open.color", opener["id"], "color", [
        {"op": "select", "args": [{"state": "create.draft.academy"}, a, b]} for a, b in zip((1, .682, 0), (.65, .65, 1))] + [1])
    launch["control"]["detail"] = 41
    launcher = group("advanced-launch", {"position": keyword("relative"), "width": length(width),
                     "height": length(row_h), "flex-shrink": number(0)}, [launch])
    show_when(doc, launcher, {"op": "&&", "args": [match, advanced]})
    hint = label("advanced-open-hint", PLACEHOLDER, {**absolute(0, 0, width, row_h*2),
                 **typeface("profont", 14, 16, [1, .682, 0, 1]), "text-align": keyword("center"),
                 "white-space": keyword("normal"), "pointer-events": keyword("none"), "overflow": keyword("hidden")})
    doc.bind("advanced-open.hint", hint["id"], "text", {"state": "create.draft.advanced1"})
    show_when(doc, hint, {"op": "&&", "args": [advanced, {"op": "==", "args": [{"state": "quickBots.detail"}, 41]}]})
    hints.append(hint)
    available = {"op": "||", "args": [advanced, available]}
    help_row = group("arena-rule-description", {"position": keyword("relative"), "width": length(width),
                     "height": length(row_h*2), "flex-shrink": number(0)}, hints)
    show_when(doc, help_row, {"op": "&&", "args": [match, available]})
    start = rows.index(by_state["bots"]) + 1
    order = ("switch", "friendly", "holocrons", "saberonly", "challenge", "mastery", "disable",
             "dualpowers", "alignment", "balance", "rotation", "dowarmup", "warmuptime", "allowvote",
             "dedicated", "password")
    rows[start:start] = [host_rows[name] for name in order] + [launcher, help_row]
    arena_number_fields(doc, width, row_h, rows, by_state, wins)


def settings_tabs(doc: Document, width: float, value_x: float, row_h: float, modal_open: dict) -> tuple[list, dict, dict]:
    """The settings column under its tab strip: MATCH, RULES, MODIFIERS and
    SERVER. Uses display:block on create-options so rows never flex-shrink
    vertically, and a flex-anchored scrollbar tracking any viewport height."""
    controls = {}
    entries = setting_rows(doc, SETTINGS, width, value_x, row_h, controls, "screen")
    by_state = {state: node for (state, *_), (_ident, node) in zip(SETTINGS, entries)}
    doc.events["nameEntered"] = [{"op": "action", "action": "createName"}]
    entries.append(("create-name", revert_mark(doc, [text_row(doc, "create-name", "#str_200052", width, value_x, "create.name",
                                                              "nameEntered", NAME_BYTES, row_h, color_escapes=True)], "create-name", "name", width, row_h)))
    entries += [(f"create-{password[0]}", revert_mark(doc, [password_row(doc, *password, width, value_x, row_h)],
                                                      f"create-{password[0]}", password[0], width, row_h))
                for password in PASSWORDS]
    doc.state["create.motd"] = {"type": "string", "initial": ""}
    doc.session("createMotd", "createMotd")
    doc.events["motdEntered"] = [{"op": "action", "action": "createMotd"}]
    entries.append(("create-motd", revert_mark(doc, [text_row(doc, "create-motd", "#str_233826", width, value_x, "create.motd",
                                                              "motdEntered", MOTD_BYTES, row_h, allow_empty=True, color_escapes=True)],
                                               "create-motd", "motd", width, row_h)))
    entries += [(ident, heading_row(ident, key, width)) for ident, key in HEADINGS.items()]
    doc.state["create.mapcycle"] = {"type": "string", "initial": ""}
    doc.session("createMapCycle", "createMapCycle")
    doc.events["mapCycleEntered"] = [{"op": "action", "action": "createMapCycle"}]
    mapcycle = revert_mark(doc, [text_row(doc, "create-mapcycle", "#str_200072", width, value_x, "create.mapcycle", "mapCycleEntered",
                                          MAPCYCLE_BYTES, row_h, allow_empty=True)], "create-mapcycle", "mapcycle", width, row_h)
    entries.append(("create-mapcycle", mapcycle))
    doc.session("createBanList", "createBanList")
    doc.events["banListOpen"] = [{"op": "action", "action": "createBanList"}, {"op": "call", "event": "banModalShow"}]
    entries.append(("create-banlist", link_row(doc, "create-banlist", "#str_233845", width, row_h, "banListOpen")))

    # Game-type visibility & dependency rules.
    team, tourney = among(TEAM_TYPES), among(TOURNEY_TYPES)
    for state, types in (("fraglimit", FRAG_TYPES), ("capturelimit", CAPTURE_TYPES), ("controltime", CONTROL_TYPES)):
        show_when(doc, by_state[state], among(types))
    show_when(doc, by_state["tourneylimit"], tourney)
    show_when(doc, by_state["roundlimit"], among(ROUND_TYPES))
    show_when(doc, by_state["roundtime"], among(ROUND_TYPES))
    for state in ("hordewaves", "hordestartwave", "hordedifficulty", "hordelives", "hordeawakening"):
        show_when(doc, by_state[state], among(WAVE_TYPES))
    lock_unless(doc, controls["matchtype"], {"op": "!", "args": [among(WAVE_TYPES)]})
    script = {"op": "==", "args": [{"state": "create.maprotation"}, 3]}
    show_when(doc, mapcycle, script)
    for state in ("autobalance", "shuffle", "teamdamage", "teamlock", "forfeit", "pausedisconnect"):
        lock_unless(doc, controls[state], team)
    sides = among(TEAM_TYPES + DUEL_TYPES)
    lock_unless(doc, controls["timeouts"], sides)
    lock_unless(doc, controls["timeoutlength"], {"op": "&&", "args": [sides, {"op": ">", "args": [{"state": "create.timeouts"}, 0]}]})
    lock_unless(doc, controls["readyshare"], {"op": "&&", "args": [{"state": "create.warmup"}, {"state": "create.ready"}]})
    lock_unless(doc, controls["ownerautojoin"], {"op": "&&", "args": [
        {"op": "!", "args": [{"state": "create.dedicated"}]},
        {"op": "||", "args": [{"state": "create.autojoin"}, {"op": "!", "args": [{"state": "create.spectators"}]}]},
    ]})
    for state in ("spectatorchat", "casteraccess"):
        lock_unless(doc, controls[state], {"state": "create.spectators"})
    for state in ("votepercent", "votelimit", "spectatorvote"):
        lock_unless(doc, controls[state], {"state": "create.voting"})
    using = {"state": "create.usepass"}
    lock_unless(doc, "create-password", using)
    doc.bind("create-password-viewport.display", "create-password-viewport", "display", {"op": "select", "args": [using, "block", "none"]})
    lock_unless(doc, "create-grapple", {"op": "==", "args": [{"state": "create.ruleset"}, 1]})
    lock_unless(doc, "create-spectatorlock", {"state": "create.spectators"})
    not_instagib = {"op": "!", "args": [{"state": "create.instagib"}]}
    free_loadout = {"op": "&&", "args": [not_instagib, {"op": "==", "args": [{"state": "create.weaponarena"}, 0]}]}
    for ident in ("create-weaponstay", "create-buying", "create-frenzy"):
        lock_unless(doc, ident, free_loadout)
    for ident in ("create-vampiric", "create-weaponarena", "create-powerups"):
        lock_unless(doc, ident, not_instagib)
    lock_unless(doc, "create-quadhog", {"op": "&&", "args": [not_instagib, {"op": "==", "args": [{"state": "create.gametype"}, 0]}]})

    by_id = dict(entries)
    assert sorted(by_id) == sorted(ident for _, _, idents in CREATE_TABS for ident in idents), sorted(by_id)
    rows = [by_id[ident] for _, _, idents in CREATE_TABS for ident in idents]
    doc.state["create.tab"] = {"type": "number", "initial": 0}
    for tab, (_name, _key, idents) in enumerate(CREATE_TABS):
        on_tab = {"op": "==", "args": [{"state": "create.tab"}, tab]}
        for ident in idents:
            node = by_id[ident]
            node_id = node["id"]
            own = next((binding for binding in doc.bindings if binding["node"] == node_id and binding["property"] == "display"), None)
            if own is not None:
                own["value"] = {"op": "select", "args": [on_tab, own["value"], "none"]}
                node["properties"]["display"] = keyword("none")
                continue
            shown = node["properties"].get("display", keyword("block"))["value"]
            node["properties"]["display"] = keyword(shown if tab == 0 else "none")
            doc.bind(f"{node_id}.tab", node_id, "display", {"op": "select", "args": [on_tab, shown, "none"]})

    from retained_mp_menus import tab_strip
    shows = lambda tab: {"op": "==", "args": [{"state": "create.tab"}, tab]}  # noqa: E731
    total_tabs = len(CREATE_TABS) + 1
    focus_shown = [
        *[{"op": "if", "condition": shows(tab), "then": [{"op": "focus", "control": f"tab-{name}"}]}
          for tab, (name, _key, _idents) in enumerate(CREATE_TABS)],
        {"op": "if", "condition": shows(len(CREATE_TABS)), "then": [{"op": "focus", "control": "create_cycle_back"}]},
    ]
    doc.timelines.add("create-tab-enter", TAB_ENTER_MS, [
        track("create-options", "opacity", [(0, number(0)), (1, number(0), PAGE_ENTER_EASE), (TAB_ENTER_MS, number(1))])])
    enter = {"op": "playTimeline", "timeline": "create-tab-enter"}
    for tab, (name, _key, _idents) in enumerate(CREATE_TABS):
        doc.events[f"tab_{name}"] = [{"op": "if", "condition": {"op": "!=", "args": [{"state": "create.tab"}, tab]},
                                      "then": [{"op": "setState", "values": {"create.tab": tab}}, enter]}]
    doc.events["tab_cycle"] = [{"op": "setState", "values": {"create.tab": len(CREATE_TABS)}}]
    doc.events["toggle_cycle_tab"] = [
        {"op": "if", "condition": shows(len(CREATE_TABS)),
         "then": [{"op": "setState", "values": {"create.tab": 0}}, enter],
         "else": [{"op": "setState", "values": {"create.tab": len(CREATE_TABS)}}]},
    ]
    for event, step in (("onTabNext", 1), ("onTabPrevious", -1)):
        # Cycle the 4 visible settings tabs (MATCH..SERVER); when on the Map
        # Cycle Builder drawer (tab 4), Q returns to SERVER and E to MATCH.
        n_settings = len(CREATE_TABS)
        target = 0 if step > 0 else n_settings - 1
        for tab in reversed(range(n_settings)):
            target = {"op": "select", "args": [shows(tab), (tab + step) % n_settings, target]}
        doc.events[event] = [{"op": "if", "condition": {"op": "!", "args": [modal_open]},
                              "then": [{"op": "setState", "values": {"create.tab": target}}, enter, *focus_shown]}]
    strip = tab_strip(doc, width, [(name, key, None) for name, key, _idents in CREATE_TABS], top=0, state="create.tab")
    for ident, node in entries:
        if node["id"] == f"{ident}_marked":
            stack_marked_row(doc, node, ident, width, value_x, row_h)
        elif node.get("control") and node["control"]["role"] != "button":
            stack_row(doc, node, width, value_x, row_h)
    draft = arena_draft(doc, width)
    arena_limits(doc, width, value_x, row_h, rows, by_state, shows(0))
    # Keep the native selector for ordinary maps. The arena ownerdraw
    # publishes its own localized names from the chosen game's string table.
    skill_row = by_state["botskill"]["id"]
    binding = next(item for item in doc.bindings if item["node"] == skill_row and item["property"] == "display")
    binding["value"] = {"op": "select", "args": [{"state": "create.draft"}, "none", binding["value"]]}
    show_when(doc, draft, {"op": "&&", "args": [{"state": "create.draft"}, shows(0)]})
    rows.insert(rows.index(by_state["botskill"]) + 1, draft)
    column = group("create-options", {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(width), "height": length(100, "%"), "flex-shrink": number(0),
        "overflow": keyword("auto"), "opacity": number(1),
    }, rows)
    scrollbar = objectives_scrollbar(doc, "options_scroll", "create-options", OLIVE, ORANGE, 0, 0, 100,
                                     line_step=row_h, key="#str_231004")
    scrollbar["properties"] = {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(12), "height": length(100, "%"), "margin-left": length(2), "flex-shrink": number(0),
    }
    return strip, column, scrollbar


def check_create_fits() -> None:
    """Every shipped language's labels fit: headings, concise START and UNBAN
    plates, every setting row's label in two lines, and every choice's names."""
    one_line = [
        ("#str_200050", "lowpixel", 12, 220.0),
        ("#str_234280", "marine", 20, 148.0),
        ("#str_234284", "marine", 14, 120.0),
        ("#str_231127", "marine", 15, 240.0),
        ("#str_231128", "marine", 15, 240.0),
    ]
    ban_w, _ = ban_dialog_size()
    one_line += [
        ("#str_233845", "lowpixel", 15, U * OPTIONS[2] - 60),
        *((key, "lowpixel", 14, U * OPTIONS[2] - 16) for key in HEADINGS.values()),
        ("#str_231130", "lowpixel", 15, ban_w - 2 * U * BAN_LIST_LEFT),
        ("#str_200921", "marine", 20, ban_w * (1 - 7 / 512) - 6 - (ban_w * 14 / 512 + 17)),
    ]
    check_fits(tuple(one_line), ())
    from retained_mp_menus import wrapped_width
    labels = [key for _, _, key, *_ in SETTINGS] + ["#str_200052", "#str_200072", "#str_233826",
                                                    *(key for _, _, key, *_ in PASSWORDS)]
    over = {(key, language): round(wrapped_width(text)) for key in labels for language, text in table_text(key).items()
            if wrapped_width(text) > U * VALUE_X - 29}
    if over:
        raise SystemExit(f"Create Server labels past their two lines: {over}")
    value_w = (U * OPTIONS[2] - U * VALUE_X - 12) - 14
    for state, (names, values) in CHOICES.items():
        if isinstance(names, tuple):
            texts = {}
            for key in names:
                for language, text in table_text(key).items():
                    texts.setdefault(language, []).append(text)
            lists = {language: ";".join(items) for language, items in texts.items()}
        else:
            lists = table_text(names)
        for language, text in lists.items():
            items = text.split(";")
            if len(items) < len(values):
                raise SystemExit(f"{names} in {language} lists {len(items)} of {len(values)} names")
            for item in items[:len(values)]:
                if text_width("lowpixel", item, 14) > value_w:
                    raise SystemExit(f"{names} in {language}: {item!r} needs {text_width('lowpixel', item, 14):.0f} dp of {value_w:.0f}")


def _icon_ban_shield(tint: list) -> list:
    """Crisp 14x14 dp shield-slash icon for Ban List utility button."""
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [
        path("shield", [(f(0.5, 0), f(0.5, -7)), (f(0.5, 6), f(0.5, -4.5)), (f(0.5, 5.5), f(0.5, 1.5)),
                        (f(0.5, 0), f(0.5, 7)), (f(0.5, -5.5), f(0.5, 1.5)), (f(0.5, -6), f(0.5, -4.5))],
             stroke=stroke(solid(tint), 1.4)),
        path("slash", [(f(0.5, -3.5), f(0.5, -3)), (f(0.5, 3.5), f(0.5, 3.5))],
             closed=False, stroke=stroke(solid(tint), 1.5)),
    ]


def _icon_reset_centered(tint: list) -> list:
    """Centered return-arrow icon for the non-wordy Reset Defaults icon button."""
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [
        path("head", [(f(0.5, -6), f(0.5, -2)), (f(0.5, -2), f(0.5, -6)), (f(0.5, -2), f(0.5, 2))], fill=solid(tint)),
        path("tail", [(f(0.5, -2), f(0.5, -2)), (f(0.5, 3.5), f(0.5, -2)), (f(0.5, 5.5), f(0.5, 0)),
                      (f(0.5, 5.5), f(0.5, 3.5)), (f(0.5, 3.5), f(0.5, 5.5)), (f(0.5, -3), f(0.5, 5.5))],
             closed=False, stroke=stroke(solid(tint), 1.6)),
    ]


def _icon_cycle_list(tint: list) -> list:
    """Centered map-cycle playlist icon: three ordered bars with a play triangle."""
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [
        path("b0", [(f(0.5, -6.5), f(0.5, -4.5)), (f(0.5, 6.5), f(0.5, -4.5))], closed=False, stroke=stroke(solid(tint), 1.6)),
        path("b1", [(f(0.5, -6.5), f(0.5, 0.0)), (f(0.5, 1.5), f(0.5, 0.0))], closed=False, stroke=stroke(solid(tint), 1.6)),
        path("b2", [(f(0.5, -6.5), f(0.5, 4.5)), (f(0.5, 1.5), f(0.5, 4.5))], closed=False, stroke=stroke(solid(tint), 1.6)),
        path("tri", [(f(0.5, 3.2), f(0.5, -0.8)), (f(0.5, 7.2), f(0.5, 2.2)), (f(0.5, 3.2), f(0.5, 5.2))], fill=solid(tint)),
    ]


def _icon_plus(tint: list, half: float = 5.0) -> list:
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [
        path("h", [(f(0.5, -half), f(0.5, 0)), (f(0.5, half), f(0.5, 0))], closed=False, stroke=stroke(solid(tint), 1.8)),
        path("v", [(f(0.5, 0), f(0.5, -half)), (f(0.5, 0), f(0.5, half))], closed=False, stroke=stroke(solid(tint), 1.8)),
    ]


def _icon_arrow_up(tint: list) -> list:
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [path("u", [(f(0.5, -4.5), f(0.5, 2.0)), (f(0.5, 0), f(0.5, -2.5)), (f(0.5, 4.5), f(0.5, 2.0))],
                 closed=False, stroke=stroke(solid(tint), 1.7))]


def _icon_arrow_down(tint: list) -> list:
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [path("d", [(f(0.5, -4.5), f(0.5, -2.0)), (f(0.5, 0), f(0.5, 2.5)), (f(0.5, 4.5), f(0.5, -2.0))],
                 closed=False, stroke=stroke(solid(tint), 1.7))]


def _icon_back_chevron(tint: list) -> list:
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [path("b", [(f(0.5, 2.5), f(0.5, -5.0)), (f(0.5, -2.5), f(0.5, 0)), (f(0.5, 2.5), f(0.5, 5.0))],
                 closed=False, stroke=stroke(solid(tint), 1.8))]


def _icon_sliders(tint: list) -> list:
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [
        path("t1", [(f(0.5, -5.5), f(0.5, -2.8)), (f(0.5, 5.5), f(0.5, -2.8))], closed=False, stroke=stroke(solid(tint), 1.4)),
        path("k1", [(f(0.5, -2.5), f(0.5, -5.0)), (f(0.5, 0.5), f(0.5, -5.0)), (f(0.5, 0.5), f(0.5, -0.6)), (f(0.5, -2.5), f(0.5, -0.6))], fill=solid(tint)),
        path("t2", [(f(0.5, -5.5), f(0.5, 2.8)), (f(0.5, 5.5), f(0.5, 2.8))], closed=False, stroke=stroke(solid(tint), 1.4)),
        path("k2", [(f(0.5, 0.5), f(0.5, 0.6)), (f(0.5, 3.5), f(0.5, 0.6)), (f(0.5, 3.5), f(0.5, 5.0)), (f(0.5, 0.5), f(0.5, 5.0))], fill=solid(tint)),
    ]


def _icon_shuffle(tint: list) -> list:
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [
        path("s1", [(f(0.5, -6), f(0.5, -3.5)), (f(0.5, -2), f(0.5, -3.5)), (f(0.5, 2), f(0.5, 3.5)), (f(0.5, 6), f(0.5, 3.5))],
             closed=False, stroke=stroke(solid(tint), 1.5)),
        path("s2", [(f(0.5, -6), f(0.5, 3.5)), (f(0.5, -2), f(0.5, 3.5)), (f(0.5, 2), f(0.5, -3.5)), (f(0.5, 6), f(0.5, -3.5))],
             closed=False, stroke=stroke(solid(tint), 1.5)),
        path("a1", [(f(0.5, 3.5), f(0.5, -5.8)), (f(0.5, 6.2), f(0.5, -3.5)), (f(0.5, 3.5), f(0.5, -1.2))], fill=solid(tint)),
        path("a2", [(f(0.5, 3.5), f(0.5, 1.2)), (f(0.5, 6.2), f(0.5, 3.5)), (f(0.5, 3.5), f(0.5, 5.8))], fill=solid(tint)),
    ]


def _icon_save(tint: list) -> list:
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [
        path("body", [(f(0.5, -5.5), f(0.5, -5.5)), (f(0.5, 3.0), f(0.5, -5.5)), (f(0.5, 5.5), f(0.5, -3.0)),
                      (f(0.5, 5.5), f(0.5, 5.5)), (f(0.5, -5.5), f(0.5, 5.5))], stroke=stroke(solid(tint), 1.4)),
        path("top", [(f(0.5, -2.5), f(0.5, -5.5)), (f(0.5, -2.5), f(0.5, -1.5)), (f(0.5, 2.0), f(0.5, -1.5)), (f(0.5, 2.0), f(0.5, -5.5))],
             closed=False, stroke=stroke(solid(tint), 1.2)),
        path("bot", [(f(0.5, -3.0), f(0.5, 1.5)), (f(0.5, 3.0), f(0.5, 1.5)), (f(0.5, 3.0), f(0.5, 5.5)), (f(0.5, -3.0), f(0.5, 5.5))],
             closed=False, stroke=stroke(solid(tint), 1.2)),
    ]


def _icon_trash(tint: list) -> list:
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [
        path("lid", [(f(0.5, -5.5), f(0.5, -3.5)), (f(0.5, 5.5), f(0.5, -3.5))], closed=False, stroke=stroke(solid(tint), 1.5)),
        path("cap", [(f(0.5, -2.0), f(0.5, -5.5)), (f(0.5, 2.0), f(0.5, -5.5))], closed=False, stroke=stroke(solid(tint), 1.5)),
        path("box", [(f(0.5, -4.2), f(0.5, -3.5)), (f(0.5, -3.5), f(0.5, 5.5)), (f(0.5, 3.5), f(0.5, 5.5)), (f(0.5, 4.2), f(0.5, -3.5))],
             closed=False, stroke=stroke(solid(tint), 1.4)),
    ]


def _icon_duplicate(tint: list) -> list:
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [
        path("back", [(f(0.5, -5.0), f(0.5, 2.5)), (f(0.5, -5.0), f(0.5, -5.0)), (f(0.5, 2.5), f(0.5, -5.0))],
             closed=False, stroke=stroke(solid(tint), 1.4)),
        path("front", [(f(0.5, -2.0), f(0.5, -2.0)), (f(0.5, 5.0), f(0.5, -2.0)), (f(0.5, 5.0), f(0.5, 5.0)), (f(0.5, -2.0), f(0.5, 5.0))],
             stroke=stroke(solid(tint), 1.4)),
    ]


def _icon_all_modes(tint: list) -> list:
    f = lambda frac, dp=0.0: {"fraction": frac, "dp": dp}  # noqa: E731
    return [
        path("outer", [(f(0.5, 0), f(0.5, -6.0)), (f(0.5, 6.0), f(0.5, 0)), (f(0.5, 0), f(0.5, 6.0)), (f(0.5, -6.0), f(0.5, 0))],
             stroke=stroke(solid(tint), 1.4)),
        path("ch", [(f(0.5, -5.5), f(0.5, 0)), (f(0.5, 5.5), f(0.5, 0))], closed=False, stroke=stroke(solid(tint), 1.1)),
        path("cv", [(f(0.5, 0), f(0.5, -5.5)), (f(0.5, 0), f(0.5, 5.5))], closed=False, stroke=stroke(solid(tint), 1.1)),
    ]


def _map_search_bar(doc: Document, vr_cond: dict) -> dict:
    """Recessed inline map search bar + 2-way Compact List / Graphical Map Grid
    view switcher icons (persisted in ui_createMapView)."""
    from retained_join_game import (
        _f, _icon_cross, _icon_search, _icon_view_list, _icon_view_tiles,
        chamfer_outline, icon_button,
    )
    doc.state["create.map_search"] = {"type": "string", "initial": ""}
    doc.session("createMapSearch", "createMapSearch")
    doc.session("createMapSearchClear", "createMapSearchClear")
    doc.events["mapSearchEntered"] = [{"op": "action", "action": "createMapSearch"}]

    shape = chamfer_outline(cut_tl=6.0)
    bg = vector("create-map-search-plate", {**FULL, "opacity": number(0.88), "pointer-events": keyword("none")}, [
        path("bg", shape, fill=solid([0.03, 0.045, 0.03, 0.94])),
        path("rail", chamfer_outline(cut_tl=6.0, inset=0.5), stroke=stroke(solid(rgb(OLIVE, 0.52)), 1.0)),
    ])
    focus_rail = vector("create-map-search-focus", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
        path("rail", chamfer_outline(cut_tl=6.0, inset=0.6), stroke=stroke(solid(rgb(ORANGE)), 1.3)),
    ])
    icon = vector("create-map-search-icon", {
        "position": keyword("relative"), "display": keyword("block"), "width": length(16), "height": length(16),
        "margin-left": length(8), "margin-right": length(4), "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, _icon_search([1, 1, 1, 0.55]))

    parts = {part: f"create-map-search-{part}" for part in ("viewport", "text", "selection", "caret", "composition", "validation")}
    whole = [(0, 0), (_f(1), 0), (_f(1), _f(1)), (0, _f(1))]
    ink = lambda name, tint, w, h: vector(name, {**absolute(left=0, top=0, width=w, height=h), "display": keyword("block"),
                                                 "opacity": number(1), "pointer-events": keyword("none")},
                                          [path("ink", whole, fill=solid(tint))])
    text_node = label(parts["text"], PLACEHOLDER, {
        **absolute(left=2, top=0, width=4096, height=28),
        **typeface("lowpixel", 13.5, 28, rgb(VALUE, 0.95)), "white-space": keyword("pre"), "text-align": keyword("left"),
    })
    hint = label("create-map-search-hint", "#str_234282", {
        **absolute(left=2, top=0, right=2), "bottom": length(0), "display": keyword("block"),
        **typeface("lowpixel", 12.5, 28, [1, 1, 1, 0.36]), "white-space": keyword("nowrap"),
        "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"), "pointer-events": keyword("none"),
        "opacity": number(1),
    })
    has_q = {"op": "!=", "args": [{"state": "create.map_search"}, ""]}
    doc.bind("create-map-search-hint.display", "create-map-search-hint", "display",
             {"op": "select", "args": [has_q, "none", "block"]})
    viewport = group(parts["viewport"], {
        "position": keyword("relative"), "display": keyword("block"), "flex-grow": number(1), "min-width": length(0),
        "height": length(28), "overflow": keyword("hidden"),
    }, [hint, ink(parts["selection"], rgb(ORANGE, 0.4), 0, 28), text_node,
        ink(parts["caret"], [1, 1, 1, 1], 1, 28), ink(parts["composition"], rgb(ORANGE), 0, 1)])
    validation = label(parts["validation"], PLACEHOLDER, {
        **absolute(left=0, top=0, width=0, height=0), "display": keyword("none"),
        **typeface("lowpixel", 11, 14, rgb(ERROR)),
    })
    action = "enter.create-map-search"
    doc.actions[action] = {"input": "string", "operation": "ui.state.set",
                           "arguments": {"key": "create.map_search", "value": {"input": "value"}, "event": "mapSearchEntered"}}
    ids = doc.states("create-map-search", {
        "default": [("create-map-search-plate", "opacity", number(0.88)), ("create-map-search-focus", "opacity", number(0)),
                    ("create-map-search-hint", "opacity", number(1))],
        "hover": [("create-map-search-plate", "opacity", number(1)), ("create-map-search-focus", "opacity", number(0.6)),
                  ("create-map-search-hint", "opacity", number(0.85))],
        "focus": [("create-map-search-plate", "opacity", number(1)), ("create-map-search-focus", "opacity", number(1)),
                  ("create-map-search-hint", "opacity", number(0))],
        "pressed": [("create-map-search-plate", "opacity", number(1)), ("create-map-search-focus", "opacity", number(1)),
                    ("create-map-search-hint", "opacity", number(0))],
        "disabled": [("create-map-search-plate", "opacity", number(0.35)), ("create-map-search-focus", "opacity", number(0)),
                     ("create-map-search-hint", "opacity", number(0.35))],
    })
    field = group("create-map-search", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "flex-grow": number(1), "min-width": length(0), "height": length(30),
    }, [bg, focus_rail, icon, viewport, validation], control={
        "role": "text", "label": "#str_234282", "action": action,
        "value": {"state": "create.map_search"}, "maxBytes": 31, "allowEmpty": True, "parts": parts, "states": ids,
    })
    doc.bind("vr.create-map-search.height", "create-map-search", "height", {"op": "select", "args": [vr_cond, 40.0, 30.0]})

    clear_btn = icon_button(doc, "create_map_search_clear", "#str_234284", tooltip_key="#str_234284",
                            paths_rest=_icon_cross(rgb(VALUE), 4.0), action="createMapSearchClear",
                            width=28.0, height=30.0, vr_cond=vr_cond, cut=0.0)
    clear_btn["properties"]["display"] = keyword("none")
    clear_btn["properties"]["margin-left"] = length(3)
    doc.bind("create_map_search_clear.display", "create_map_search_clear", "display",
             {"op": "select", "args": [has_q, "flex", "none"]})

    # All-Modes filter toggle + 2-Way Map View Switcher (0 = List, 1 = Tiles)
    doc.state["create.map_all_modes"] = {"type": "boolean", "initial": False}
    doc.session("createMapAllModes", "createMapAllModes")
    doc.actions["createMapViewList"] = {"operation": "settings.player.set", "arguments": {"cvar": "ui_createMapView", "value": 0}}
    doc.actions["createMapViewTiles"] = {"operation": "settings.player.set", "arguments": {"cvar": "ui_createMapView", "value": 1}}
    all_modes_btn = icon_button(doc, "create_map_all_modes", "#str_234309", tooltip_key="#str_234341",
                                paths_rest=_icon_all_modes([1, 1, 1, 0.72]), paths_active=_icon_all_modes([1, 1, 1, 1]),
                                action="createMapAllModes", active={"state": "create.map_all_modes"},
                                width=32.0, height=30.0, vr_cond=vr_cond, cut=5.0)
    all_modes_btn["properties"]["margin-left"] = length(6)
    is_list = {"op": "==", "args": [{"state": "create.map_view"}, 0]}
    is_tile = {"op": "!=", "args": [{"state": "create.map_view"}, 0]}
    v_list = icon_button(doc, "create_map_view_list", "#str_234291", tooltip_key="#str_234291",
                         paths_rest=_icon_view_list([1, 1, 1, 0.72]), paths_active=_icon_view_list([1, 1, 1, 1]),
                         action="createMapViewList", active=is_list, width=32.0, height=30.0, vr_cond=vr_cond, cut=5.0)
    v_list["properties"]["margin-left"] = length(4)
    v_tiles = icon_button(doc, "create_map_view_tiles", "#str_234290", tooltip_key="#str_234290",
                          paths_rest=_icon_view_tiles([1, 1, 1, 0.72]), paths_active=_icon_view_tiles([1, 1, 1, 1]),
                          action="createMapViewTiles", active=is_tile, width=32.0, height=30.0, vr_cond=vr_cond, cut=5.0)
    v_tiles["properties"]["margin-left"] = length(3)

    return group("create-map-bar", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "width": length(100, "%"), "margin-bottom": length(8),
        "flex-shrink": number(0),
    }, [field, clear_btn, all_modes_btn, v_list, v_tiles])


def _hero_map_card(doc: Document, portrait: dict, vr_cond: dict) -> dict:
    """Selected-map hero briefing banner over the Map Picker: chamfered
    levelshot, active preset/modifier pill, selected map name + code, and live
    match telemetry pills (Game Type, Players/Bots, Limits)."""
    from build_retained_screens import RAIL_CARD, picture
    from retained_join_game import _f, chamfer_outline

    shot = picture("create-shot", "", {**FULL, "pointer-events": keyword("none")}, fit="cover")
    arena = {"state": "create.draft"}
    academy = {"state": "create.draft.academy"}

    def arena_value(active, other):
        return {"op": "select", "args": [arena, active, other]}

    doc.bind("create-shot.image", "create-shot", "image", arena_value("", {"state": "create.shot"}))

    movie = picture("create-movie", "", {**FULL, "pointer-events": keyword("none")}, fit="fill")
    doc.bind("create-movie.image", "create-movie", "image", arena_value("", {"state": "create.movie"}))

    # createserver.menu draws the map inside two consecutive one-unit
    # cyan frames. Scale the pair together, leaving room for the host's
    # settings beside it. Never crop the levelshot to the Q4 banner.
    scale = {"op": "select", "args": [portrait, .5, {"op": "select", "args": [vr_cond, .75, .625]}]}

    def extent(ja, jo):
        return {"op": "*", "args": [scale, {"op": "select", "args": [academy, ja, jo]}]}

    media = []
    for kind in ("shot", "movie"):
        ident = "arena-preview-" + kind
        media.append(picture(ident, "", {**FULL, "pointer-events": keyword("none")}, fit="fill"))
        doc.bind(ident + ".image", ident, "image", arena_value({"state": "create." + kind}, ""))
    preview = group("arena-preview", {
        **absolute(left=8, top=6, width=120, height=90), "pointer-events": keyword("none"),
        "box-sizing": keyword("content-box"), "border-width": length(2),
        "border-color": colour([.265, .824, .886, .25]),
    }, media)
    show_when(doc, preview, arena)
    doc.bind("arena-preview.width", "arena-preview", "width", extent(210, 190))
    doc.bind("arena-preview.height", "arena-preview", "height", extent(158, 141))
    doc.bind("arena-preview.border", "arena-preview", "border-width", {"op": "*", "args": [2, scale]})
    doc.bind("arena-preview.inset", "create-hero-overlay", "padding-left",
             arena_value({"op": "+", "args": [18, extent(214, 194)]}, 12))

    scrim = vector("create-hero-scrim", {**FULL, "pointer-events": keyword("none")}, [
        path("grad", [(0, 0), (_f(1), 0), (_f(1), _f(1)), (0, _f(1))],
             fill=linear((0, 0), (0, _f(1)), [(0, [0, 0, 0, 0.45]), (0.42, [0, 0, 0, 0.28]),
                                              (0.75, [0, 0, 0, 0.76]), (1, [0, 0, 0, 0.94])])),
    ])
    frame = vector("create-shot-frame", {**FULL, "pointer-events": keyword("none")}, [
        path("rail", chamfer_outline(cut_tl=10.0, cut_br=12.0, inset=0.6),
             stroke=stroke(solid(rgb(RAIL_CARD, 0.85)), 1.2)),
        path("accent", [(0.75, 22.0), (0.75, 10.2), (10.2, 0.75), (60.0, 0.75)],
             closed=False, stroke=stroke(solid(rgb(ORANGE, 0.88)), 1.6)),
    ])

    kicker = label("create-head-maps", "#str_200050", {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("lowpixel", 11.5, 16, rgb(VALUE, 0.85)), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    preset_lbl = label("create-hero-preset-label", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 11.0, 16, [1, 1, 1, 0.96]), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    doc.bind("create-hero-preset-label.text", "create-hero-preset-label", "text", {"state": "create.summary_preset"})
    preset_bg = vector("create-hero-preset-bg", {**FULL, "pointer-events": keyword("none")}, [
        path("p", chamfer_outline(cut_tl=5.0), fill=solid(rgb(ORANGE, 0.88))),
    ])
    preset_pill = group("create-hero-preset", {
        "position": keyword("relative"), "display": keyword("none"), "padding-left": length(8), "padding-right": length(8),
        "padding-top": length(1), "padding-bottom": length(1), "flex-shrink": number(0),
        "pointer-events": keyword("none"),
    }, [preset_bg, preset_lbl])
    doc.bind("create-hero-preset.display", "create-hero-preset", "display",
             {"op": "select", "args": [{"op": "!=", "args": [{"state": "create.summary_preset"}, ""]}, "block", "none"]})

    top_row = group("create-hero-top", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("space-between"),
        "width": length(100, "%"), "pointer-events": keyword("none"),
    }, [kicker, preset_pill])

    map_name = label("create-hero-name", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 18.0, 22, [1, 1, 1, 0.98]), "white-space": keyword("nowrap"),
        "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"), "flex-shrink": number(1), "min-width": length(0),
        "pointer-events": keyword("none"),
    })
    doc.bind("create-hero-name.text", "create-hero-name", "text", {"state": "create.selected_name"})

    map_code = label("create-hero-path", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"), "margin-left": length(8), "flex-shrink": number(0),
        **typeface("lowpixel", 12.0, 22, [0.76, 0.82, 0.62, 0.88]), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    doc.bind("create-hero-path.text", "create-hero-path", "text", {"state": "create.selected_path"})

    title_row = group("create-hero-title-row", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("baseline"), "width": length(100, "%"), "margin-bottom": length(5),
        "pointer-events": keyword("none"),
    }, [map_name, map_code])

    def telemetry_pill(ident: str, state_key: str, accent: bool = False) -> dict:
        bg = vector(f"{ident}-bg", {**FULL, "pointer-events": keyword("none")}, [
            path("p", chamfer_outline(cut_tl=4.0),
                 fill=solid(rgb(OLIVE, 0.36) if accent else [0.04, 0.06, 0.04, 0.84]),
                 stroke=stroke(solid(rgb(ORANGE if accent else OLIVE, 0.65)), 0.9)),
        ])
        txt = label(f"{ident}-text", PLACEHOLDER, {
            "position": keyword("relative"), "display": keyword("block"),
            **typeface("lowpixel", 12.0, 18, rgb(VALUE, 0.96) if accent else [0.92, 0.95, 0.86, 0.92]),
            "white-space": keyword("nowrap"), "pointer-events": keyword("none"),
        })
        content = {"state": state_key}
        if state_key == "create.summary_mode":
            content = {"op": "select", "args": [{"state": "create.draft.duelChoice"},
                       {"state": "create.draft.duelMode"}, content]}
        doc.bind(f"{ident}-text.text", f"{ident}-text", "text", content)
        return group(ident, {
            "position": keyword("relative"), "display": keyword("block"),
            "padding-left": length(8), "padding-right": length(8), "padding-top": length(1), "padding-bottom": length(1),
            "margin-right": length(6), "flex-shrink": number(0), "pointer-events": keyword("none"),
        }, [bg, txt])

    from retained_join_game import _f, chamfer_outline, icon_button

    pills_cycle = telemetry_pill("create-pill-cycle", "create.cycle.summary", accent=True)
    pills_cycle["properties"]["display"] = keyword("none")
    doc.bind("create-pill-cycle.display", "create-pill-cycle", "display",
             {"op": "select", "args": [{"op": ">", "args": [{"state": "create.cycle.count"}, 0]}, "block", "none"]})

    pills = group("create-hero-pills", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "flex-wrap": keyword("nowrap"), "width": length(100, "%"),
        "pointer-events": keyword("none"),
    }, [
        telemetry_pill("create-pill-mode", "create.summary_mode", accent=True),
        telemetry_pill("create-pill-players", "create.summary_players"),
        telemetry_pill("create-pill-limits", "create.summary_limits"),
        pills_cycle,
    ])

    hero_add = icon_button(doc, "create_hero_cycle_add", "#str_234304", tooltip_key="#str_234330",
                           paths_rest=_icon_plus([1, 1, 1, 0.92], 4.5), action="createCycleAddSelected",
                           width=26.0, height=26.0, vr_cond=vr_cond, cut=5.0)
    hero_add["properties"].update({**absolute(top=8, right=10), "pointer-events": keyword("auto")})

    overlay = group("create-hero-overlay", {
        **FULL, "display": keyword("flex"), "flex-direction": keyword("column"),
        "justify-content": keyword("space-between"), "box-sizing": keyword("border-box"),
        "padding-left": length(12), "padding-right": length(12),
        "padding-top": length(8), "padding-bottom": length(8), "pointer-events": keyword("none"),
    }, [top_row, group("create-hero-bottom", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "width": length(100, "%"), "pointer-events": keyword("none"),
    }, [title_row, pills])])

    for layer in (frame, scrim):
        layer["properties"]["display"] = keyword("block")
        doc.bind(layer["id"] + ".visible", layer["id"], "display", arena_value("none", "block"))
    hero = group("create-shot-back", {
        "position": keyword("relative"), "display": keyword("block"), "width": length(100, "%"),
        "height": length(118), "margin-bottom": length(8), "overflow": keyword("hidden"),
        "background-color": colour([0, 0, 0, 0.8]), "flex-shrink": number(0),
    }, [shot, movie, preview, scrim, overlay, frame, hero_add])
    doc.bind("layout.create-shot-back.height", "create-shot-back", "height",
             {"op": "select", "args": [portrait, 96.0, {"op": "select", "args": [vr_cond, 134.0, 118.0]}]})
    return hero


def _adaptive_map_card(doc: Document, index: int, is_tile: dict, tile_3col: dict, portrait: dict,
                       narrow_land: dict, vr_cond: dict) -> dict:
    """One adaptive map entry (`map-<i>`): renders as a rich Graphical Map Tile
    with full-bleed levelshot art in Tile Grid mode, or as a crisp compact media
    row with mini thumbnail and map code in List mode."""
    from build_retained_screens import LARGER, TEXT, picture, text_times
    from retained_join_game import _f, chamfer_outline

    ident = f"map-{index}"
    name_key = f"create.map{index}"
    path_key = f"create.map{index}.path"
    shot_key = f"create.map{index}.shot"
    cycle_key = f"create.map{index}.cycle"
    title_key = f"create.map{index}.title"
    doc.state[title_key] = {"type": "string", "initial": ""}
    doc.state[name_key] = {"type": "string", "initial": ""}
    doc.state[path_key] = {"type": "string", "initial": ""}
    doc.state[shot_key] = {"type": "string", "initial": ""}
    doc.state[cycle_key] = {"type": "string", "initial": ""}

    chosen = {"op": "+", "args": [{"state": "create.map_first"}, index]}
    visible = {"op": "<", "args": [chosen, {"state": "create.map_count"}]}
    selected = {"op": "==", "args": [{"state": "create.map_selected"}, chosen]}

    # Background plate, hover/focus wash, selected highlight
    tile_shape = chamfer_outline(cut_tl=8.0, cut_br=10.0)
    plate = vector(f"{ident}-plate", {**FULL, "pointer-events": keyword("none")}, [
        path("bg", tile_shape, fill=solid([0.04, 0.055, 0.035, 0.88])),
        path("edge", chamfer_outline(cut_tl=8.0, cut_br=10.0, inset=0.6),
             stroke=stroke(solid(rgb(OLIVE, 0.42)), 1.0)),
    ])
    tile_shot = picture(f"{ident}-tile-shot", "", {
        **absolute(left=1, top=1, right=1, bottom=1), "display": keyword("block"), "pointer-events": keyword("none"),
    }, fit="cover")
    doc.bind(f"{ident}-tile-shot.image", f"{ident}-tile-shot", "image", {"state": shot_key})
    doc.bind(f"{ident}-tile-shot.display", f"{ident}-tile-shot", "display", {"op": "select", "args": [is_tile, "block", "none"]})

    tile_scrim = vector(f"{ident}-tile-scrim", {**FULL, "display": keyword("block"), "pointer-events": keyword("none")}, [
        path("grad", [(0, 0), (_f(1), 0), (_f(1), _f(1)), (0, _f(1))],
             fill=linear((0, 0), (0, _f(1)), [(0, [0, 0, 0, 0.14]), (0.45, [0, 0, 0, 0.25]),
                                              (0.76, [0, 0, 0, 0.80]), (1, [0, 0, 0, 0.95])])),
    ])
    doc.bind(f"{ident}-tile-scrim.display", f"{ident}-tile-scrim", "display", {"op": "select", "args": [is_tile, "block", "none"]})

    list_shot = picture(f"{ident}-list-shot", "", {
        **absolute(left=8, top=5, width=48, height=26), "display": keyword("none"), "pointer-events": keyword("none"),
    }, fit="cover")
    doc.bind(f"{ident}-list-shot.image", f"{ident}-list-shot", "image", {"state": shot_key})
    doc.bind(f"{ident}-list-shot.display", f"{ident}-list-shot", "display", {"op": "select", "args": [is_tile, "none", "block"]})

    hover = vector(f"{ident}-hover", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
        path("wash", tile_shape, fill=solid(rgb(ORANGE, 0.16))),
        path("edge", chamfer_outline(cut_tl=8.0, cut_br=10.0, inset=0.6), stroke=stroke(solid(rgb(ORANGE, 0.72)), 1.2)),
    ])
    sel_node = vector(f"{ident}-selected", {**FULL, "display": keyword("none"), "pointer-events": keyword("none")}, [
        path("wash", tile_shape, fill=linear((0, 0), (0, _f(1)), [(0, rgb(ORANGE, 0.16)), (1, rgb(ORANGE, 0.30))])),
        path("edge", chamfer_outline(cut_tl=8.0, cut_br=10.0, inset=0.75), stroke=stroke(solid(rgb(ORANGE)), 1.8)),
        path("pip", [(8, 2), (24, 2), (20, 6), (8, 6)], fill=solid(rgb(ORANGE))),
    ])
    doc.bind(f"{ident}-selected.display", f"{ident}-selected", "display", {"op": "select", "args": [selected, "block", "none"]})

    focus_rail = vector(f"{ident}-focus", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
        path("ring", chamfer_outline(cut_tl=8.0, cut_br=10.0, inset=0.75), stroke=stroke(solid(rgb(ORANGE)), 2.0)),
    ])

    # Cycle step badge (#1, x2) shown whenever this map is in the active map cycle
    cycle_badge_lbl = label(f"{ident}-cycle-text", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 10.5, 14, [0.04, 0.05, 0.03, 1]), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-cycle-text.text", f"{ident}-cycle-text", "text", {"state": cycle_key})
    cycle_badge = group(f"{ident}-cycle-badge", {
        **absolute(top=6, left=6), "display": keyword("none"),
        "padding-left": length(5), "padding-right": length(5),
        "padding-top": length(1), "padding-bottom": length(1),
        "background-color": colour(rgb(ORANGE, 0.94)),
        "pointer-events": keyword("none"),
    }, [cycle_badge_lbl])
    doc.bind(f"{ident}-cycle-badge.display", f"{ident}-cycle-badge", "display",
             {"op": "select", "args": [{"op": "&&", "args": [is_tile, {"op": "!=", "args": [{"state": cycle_key}, ""]}]}, "block", "none"]})

    # Shared title & code overlay (bottom-anchored in tile mode; top-right frosted code badge in tile mode,
    # inline right-aligned code beside mini thumb in compact list mode so tile names get 100% width!)
    code_badge_lbl = label(f"{ident}-badge-code", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("lowpixel", 10.5, 14, [0.88, 0.92, 0.78, 0.94]), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-badge-code.text", f"{ident}-badge-code", "text", {"state": path_key})
    code_badge = group(f"{ident}-code-badge", {
        **absolute(top=6, right=6), "display": keyword("block"),
        "padding-left": length(5), "padding-right": length(5),
        "padding-top": length(2), "padding-bottom": length(2),
        "background-color": colour([0.02, 0.03, 0.02, 0.78]),
        "border-width": length(1), "border-color": colour(rgb(OLIVE, 0.55)),
        "pointer-events": keyword("none"),
    }, [code_badge_lbl])
    doc.bind(f"{ident}-code-badge.display", f"{ident}-code-badge", "display",
             {"op": "select", "args": [is_tile, "block", "none"]})

    name_lbl = label(f"{ident}-name", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"), "flex-grow": number(1), "min-width": length(0),
        **typeface("lowpixel", 13.5, 18, [1, 1, 1, 0.94]), "white-space": keyword("nowrap"),
        "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"), "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-name.text", f"{ident}-name", "text", {"state": name_key})
    list_cycle_lbl = label(f"{ident}-list-cycle", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("none"), "margin-left": length(6),
        "padding-left": length(4), "padding-right": length(4), "flex-shrink": number(0),
        "background-color": colour(rgb(ORANGE, 0.9)),
        **typeface("marine", 10.5, 15, [0.04, 0.05, 0.03, 1]), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-list-cycle.text", f"{ident}-list-cycle", "text", {"state": cycle_key})
    doc.bind(f"{ident}-list-cycle.display", f"{ident}-list-cycle", "display",
             {"op": "select", "args": [{"op": "&&", "args": [{"op": "!", "args": [is_tile]}, {"op": "!=", "args": [{"state": cycle_key}, ""]}]}, "block", "none"]})
    code_lbl = label(f"{ident}-code", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("none"), "margin-left": length(6), "flex-shrink": number(0),
        **typeface("lowpixel", 11.0, 16, [0.76, 0.82, 0.62, 0.84]), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    doc.bind(f"{ident}-code.text", f"{ident}-code", "text", {"state": path_key})
    doc.bind(f"{ident}-code.display", f"{ident}-code", "display", {"op": "select", "args": [is_tile, "none", "block"]})

    # Text placement wrapper
    meta = group(f"{ident}-meta", {
        **absolute(left=8, right=8, bottom=6), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("baseline"), "justify-content": keyword("space-between"),
        "pointer-events": keyword("none"),
    }, [name_lbl, list_cycle_lbl, code_lbl])
    doc.bind(f"{ident}-meta.left", f"{ident}-meta", "left", {"op": "select", "args": [is_tile, 8.0, 64.0]})
    doc.bind(f"{ident}-meta.bottom", f"{ident}-meta", "bottom", {"op": "select", "args": [is_tile, 6.0, 8.0]})

    inner = group(f"{ident}-inner", {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(100, "%"), "height": length(100, "%"), "overflow": keyword("hidden"),
        "pointer-events": keyword("none"),
    }, [plate, tile_shot, tile_scrim, list_shot, hover, sel_node, focus_rail, cycle_badge, code_badge, meta])

    # createserver.menu FEEDER_ALLMAPS. Draw the original text-only row for
    # converted arenas. The tile view and cycle builder retain their badges.
    academy = {"op": "==", "args": [{"state": title_key}, "jk3"]}
    arena = {"op": "||", "args": [academy, {"op": "==", "args": [{"state": title_key}, "jk2"]}]}
    compact = {"op": "&&", "args": [arena, {"op": "&&", "args": [
        {"op": "!", "args": [is_tile]}, {"op": "!=", "args": [{"state": "create.tab"}, len(CREATE_TABS)]}]}]}
    classic = f"{ident}-classic"
    doc.bind(f"{ident}-inner.display", inner["id"], "display", {"op": "select", "args": [compact, "none", "block"]})
    row_title = label(classic + "-name", PLACEHOLDER, {
        **absolute(left=9, right=3, top=0, bottom=0), **typeface("profont", 15.75, 30, [.65, .65, 1, 1]),
        "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
        "pointer-events": keyword("none"),
    })
    doc.bind(classic + ".name", row_title["id"], "text", {"state": name_key})
    doc.bind(classic + ".ink", row_title["id"], "color", [
        {"op": "select", "args": [academy, ja, jo]} for ja, jo in ((.615, .65), (.615, .65), (.956, 1))] + [1])
    highlight = group(classic + "-selected", {
        **FULL, "display": keyword("none"), "background-color": colour([.25, .464, .578, .5]), "pointer-events": keyword("none"),
    }, [])
    doc.bind(classic + ".selected", highlight["id"], "display", {"op": "select", "args": [selected, "block", "none"]})
    outline = group(classic + "-outline", {
        **FULL, "border-width": length(1), "border-color": colour([.79, .64, .22, 1]),
        "opacity": number(0), "pointer-events": keyword("none"),
    }, [])
    classic_row = group(classic, {
        "position": keyword("relative"), "display": keyword("none"), "width": length(100, "%"), "height": length(100, "%"),
        "background-color": colour([0, 0, .5, .25]), "pointer-events": keyword("none"),
    }, [highlight, row_title, outline])
    doc.bind(classic + ".display", classic, "display", {"op": "select", "args": [compact, "block", "none"]})
    doc.bind(classic + ".bg", classic, "background-color", [0, 0, .5, {"op": "select", "args": [academy, .75, .25]}])

    event = f"mapRow{index}"
    pick = [{"op": "setState", "values": {"create.pick": index}}, {"op": "action", "action": "createMap"}]
    doc.events["onRightClick::" + ident] = [{"op": "if", "condition": compact, "then": pick}]
    doc.events[event] = [
        {"op": "if", "condition": {"op": "==", "args": [{"state": "create.tab"}, len(CREATE_TABS)]},
         "then": [{"op": "setState", "values": {"create.pick": index}}, {"op": "action", "action": "createCycleAddRow"}],
         "else": [
             {"op": "if", "condition": {"op": "&&", "args": [selected, {"op": "!", "args": [compact]}]},
              "then": [{"op": "focus", "control": "create_start"}],
              "else": pick}
         ]}
    ]
    ids = doc.states(ident, {
        "default": [(f"{ident}-hover", "opacity", number(0)), (f"{ident}-focus", "opacity", number(0)),
                    (outline["id"], "opacity", number(0)),
                    (f"{ident}-name", "color", colour([1, 1, 1, 0.94]))],
        "hover": [(f"{ident}-hover", "opacity", number(1)), (f"{ident}-focus", "opacity", number(0)),
                  (outline["id"], "opacity", number(.5)),
                  (f"{ident}-name", "color", colour([1, 1, 1, 1]))],
        "focus": [(f"{ident}-hover", "opacity", number(0.5)), (f"{ident}-focus", "opacity", number(1)),
                  (outline["id"], "opacity", number(1)),
                  (f"{ident}-name", "color", colour(rgb(ORANGE)))],
        "pressed": [(f"{ident}-hover", "opacity", number(1)), (f"{ident}-focus", "opacity", number(1)),
                    (outline["id"], "opacity", number(1)),
                    (f"{ident}-name", "color", colour(rgb(ORANGE)))],
        "disabled": [(f"{ident}-hover", "opacity", number(0)), (f"{ident}-focus", "opacity", number(0)),
                     (outline["id"], "opacity", number(0)),
                     (f"{ident}-name", "color", colour([1, 1, 1, 0.35]))],
    })

    # Outer slot uses border-box padding so 50% / 33.333% / 100% wraps with ZERO rounding jitter.
    tile_w = {"op": "select", "args": [tile_3col, 33.333, 50.0]}
    tile_h = {"op": "select", "args": [vr_cond, 128.0, {"op": "select", "args": [
        {"op": "||", "args": [portrait, narrow_land]}, 96.0, 112.0]}]}
    list_h = {"op": "select", "args": [vr_cond, 44.0, {"op": "select", "args": [LARGER, text_times(36.0), 36.0]}]}

    slot = group(ident, {
        "position": keyword("relative"), "display": keyword("none"), "box-sizing": keyword("border-box"),
        "width": length(50, "%"), "height": length(112),
        "padding-right": length(6), "padding-bottom": length(6), "flex-shrink": number(0),
    }, [inner, classic_row], control={"role": "button", "label": PLACEHOLDER, "event": event, "states": ids})
    doc.bind(f"{ident}.display", ident, "display", {"op": "select", "args": [visible, "block", "none"]})
    doc.bind(f"{ident}.width", ident, "width", {"op": "select", "args": [is_tile, tile_w, 100.0]})
    classic_h = {"op": "select", "args": [vr_cond, list_h, text_times(30.0)]}
    doc.bind(f"{ident}.height", ident, "height", {"op": "select", "args": [is_tile, tile_h,
             {"op": "select", "args": [compact, classic_h, list_h]}]})
    doc.bind(f"{ident}.padding-right", ident, "padding-right", {"op": "select", "args": [is_tile, 6.0, 0.0]})
    doc.bind(f"{ident}.padding-bottom", ident, "padding-bottom", {"op": "select", "args": [is_tile, 6.0,
             {"op": "select", "args": [compact, 0.0, 3.0]}]})
    return slot


def _launch_footer(doc: Document, vr_cond: dict) -> dict:
    """Pinned non-wordy Launch Footer: iconic Reset Defaults (with modified
    amber pip), iconic Ban List shortcut, and concise 1-word START button."""
    from retained_join_game import _f, chamfer_outline, icon_button

    # Iconic Reset Defaults button (return arrow + glowing amber pip when modified)
    reset_btn = icon_button(doc, "create_reset", "#str_233993", tooltip_key="#str_233997",
                            paths_rest=_icon_reset_centered([1, 1, 1, 0.85]),
                            event="resetModalShow", width=40.0, height=38.0, vr_cond=vr_cond, cut=6.0)
    doc.bind("create_reset.enabled", "create_reset", "enabled", {"state": "create.any_modified"})
    pip = vector("create_reset-pip", {**absolute(right=5, top=5, width=6, height=6), "display": keyword("none"),
                                      "pointer-events": keyword("none")}, [
        path("dot", [(0, 0), (6, 0), (6, 6), (0, 6)], fill=solid(rgb(ORANGE)))])
    doc.bind("create_reset-pip.display", "create_reset-pip", "display",
             {"op": "select", "args": [{"state": "create.any_modified"}, "block", "none"]})
    reset_btn["children"].append(pip)

    # Iconic Ban List button (instant access from any tab)
    ban_btn = icon_button(doc, "create_banlist_quick", "#str_233845", tooltip_key="#str_233969",
                          paths_rest=_icon_ban_shield([1, 1, 1, 0.82]),
                          event="banListOpen", width=40.0, height=38.0, vr_cond=vr_cond, cut=6.0)
    ban_btn["properties"]["margin-left"] = length(6)

    # Iconic Map Cycle Builder toggle button with glowing step-count badge
    cycle_active = {"op": "==", "args": [{"state": "create.tab"}, len(CREATE_TABS)]}
    cycle_badge_txt = label("create_cycle_quick-count", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 9.5, 13, [0.04, 0.05, 0.03, 1]), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    doc.bind("create_cycle_quick-count.text", "create_cycle_quick-count", "text", {"state": "create.cycle.count_text"})
    cycle_badge = group("create_cycle_quick-badge", {
        **absolute(top=2, right=2), "display": keyword("none"),
        "padding-left": length(3), "padding-right": length(3),
        "background-color": colour(rgb(ORANGE, 0.96)), "pointer-events": keyword("none"),
    }, [cycle_badge_txt])
    doc.bind("create_cycle_quick-badge.display", "create_cycle_quick-badge", "display",
             {"op": "select", "args": [{"op": ">", "args": [{"state": "create.cycle.count"}, 0]}, "block", "none"]})
    cycle_btn = icon_button(doc, "create_cycle_quick", "#str_234300", tooltip_key="#str_234342",
                            paths_rest=_icon_cycle_list([1, 1, 1, 0.85]),
                            paths_active=_icon_cycle_list([1, 1, 1, 1]),
                            event="toggle_cycle_tab", active=cycle_active,
                            width=40.0, height=38.0, vr_cond=vr_cond, cut=6.0,
                            extra_children=[cycle_badge])
    cycle_btn["properties"]["margin-left"] = length(6)

    util_group = group("create-footer-utils", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"),
    }, [reset_btn, ban_btn, cycle_btn])

    # Concise 1-word primary START plate (Quake 4 45-degree open cut primary button)
    start_shape = chamfer_outline(cut_bl=14.0)
    start_plate = vector("create_start-plate", {**FULL, "opacity": number(0.86), "pointer-events": keyword("none")}, [
        path("bg", start_shape, fill=linear((0, 0), (_f(1), 0), [
            (0, rgb(OLIVE, 0.62)), (0.55, rgb(OLIVE, 0.42)), (1, rgb(OLIVE, 0.14))])),
        path("rail", [(0.75, 0), (0.75, _f(1, -14)), (14, _f(1, -0.75)), (_f(1), _f(1, -0.75))],
             closed=False, stroke=stroke(solid(rgb(ORANGE, 0.92)), 1.6)),
    ])
    start_focus = vector("create_start-focus", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
        path("glow", start_shape, fill=linear((0, 0), (_f(1), 0), [(0, rgb(ORANGE, 0.34)), (1, rgb(ORANGE, 0.08))])),
        path("inset", [(3.5, 3), (3.5, _f(1, -13)), (15, _f(1, -3.5)), (_f(1, -12), _f(1, -3.5))],
             closed=False, stroke=stroke(solid(rgb(ORANGE)), 1.4)),
    ])
    marker_rest = vector("create_start-marker", {
        "position": keyword("relative"), "display": keyword("block"), "width": length(11), "height": length(11),
        "margin-right": length(10), "opacity": number(0.95), "flex-shrink": number(0), "pointer-events": keyword("none"),
    }, [path("tri", [(0, 0), (11, 5.5), (0, 11)], fill=solid(rgb(ORANGE)))])
    start_lbl = label("create_start-label", "#str_234280", {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 20.0, 24, [1, 1, 1, 0.96]), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    start_ids = doc.states("create_start", {
        "default": [("create_start-plate", "opacity", number(0.86)), ("create_start-focus", "opacity", number(0)),
                    ("create_start-label", "color", colour([1, 1, 1, 0.96]))],
        "hover": [("create_start-plate", "opacity", number(1)), ("create_start-focus", "opacity", number(0.65)),
                  ("create_start-label", "color", colour(rgb(ORANGE)))],
        "focus": [("create_start-plate", "opacity", number(1)), ("create_start-focus", "opacity", number(1)),
                  ("create_start-label", "color", colour(rgb(ORANGE)))],
        "pressed": [("create_start-plate", "opacity", number(1)), ("create_start-focus", "opacity", number(1)),
                    ("create_start-label", "color", colour([1, 1, 1, 1]))],
        "disabled": [("create_start-plate", "opacity", number(0.32)), ("create_start-focus", "opacity", number(0)),
                     ("create_start-label", "color", colour([1, 1, 1, 0.35]))],
    })
    start_btn = group("create_start", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("center"),
        "width": length(196), "height": length(40), "padding-left": length(18), "padding-right": length(18),
        "box-sizing": keyword("border-box"), "flex-shrink": number(0),
    }, [start_plate, start_focus, marker_rest, start_lbl],
        control={"role": "button", "label": "#str_234280", "action": "createStart", "states": start_ids})
    doc.bind("vr.create_start.height", "create_start", "height", {"op": "select", "args": [vr_cond, 46.0, 40.0]})
    doc.bind("vr.create_start.width", "create_start", "width", {"op": "select", "args": [vr_cond, 218.0, 196.0]})

    footer = group("create-footer", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("space-between"),
        "width": length(100, "%"), "height": length(52), "padding-top": length(8),
        "border-top-width": length(1), "border-top-color": colour(rgb(OLIVE, 0.32)),
        "box-sizing": keyword("border-box"), "flex-shrink": number(0),
    }, [util_group, start_btn])
    doc.bind("vr.create-footer.height", "create-footer", "height", {"op": "select", "args": [vr_cond, 58.0, 52.0]})
    return footer


def _cycle_state_and_actions(doc: Document) -> None:
    """Declares all create.cycle.* state keys and session actions (shared by
    desktop createserver.rui and touch/createserver.rui)."""
    for verb in (
        "createCycleAddSelected", "createCycleAddRow", "createCycleSelect",
        "createCycleMoveUp", "createCycleMoveDown", "createCycleRemove",
        "createCycleDuplicate", "createCycleResetStep", "createCycleShuffle",
        "createCycleClear", "createCycleFillMode", "createCycleSave",
        "createCycleDeleteSaved",
    ):
        doc.session(verb, verb)
    for verb, kind in (
        ("createCycleBounds", "boolean"),
        ("createCyclePreset", "number"),
        ("createCycleStepEnabled", "boolean"),
        ("createCycleStepGameType", "number"),
        ("createCycleStepPreset", "number"),
        ("createCycleStepScoreLimit", "number"),
        ("createCycleStepTimeLimit", "number"),
        ("createCycleStepMinPlayers", "number"),
        ("createCycleStepMaxPlayers", "number"),
    ):
        doc.actions[verb] = {
            "operation": "session.menuValue", "input": kind,
            "arguments": {"command": verb, "value": {"input": "value"}},
        }
    doc.state.update({
        "create.cycle.count": {"type": "number", "initial": 0},
        "create.cycle.enabled_count": {"type": "number", "initial": 0},
        "create.cycle.selected": {"type": "number", "initial": -1},
        "create.cycle.pick": {"type": "number", "initial": -1},
        "create.cycle.title": {"type": "string", "initial": ""},
        "create.cycle.slug": {"type": "string", "initial": ""},
        "create.cycle.can_delete": {"type": "boolean", "initial": False},
        "create.cycle.bounds": {"type": "boolean", "initial": True},
        "create.cycle.summary": {"type": "string", "initial": ""},
        "create.cycle.count_text": {"type": "string", "initial": ""},
        "create.cycle.save_name": {"type": "string", "initial": ""},
        "create.cycle.preset_count": {"type": "number", "initial": 7},
        "create.cycle.preset_index": {"type": "number", "initial": 0},
        **{f"create.cycle.preset{i}": {"type": "string", "initial": ""} for i in range(CYCLE_PRESETS)},
        "create.cycle.edit_title": {"type": "string", "initial": ""},
        "create.cycle.edit_code": {"type": "string", "initial": ""},
        "create.cycle.edit_shot": {"type": "string", "initial": ""},
        "create.cycle.edit_enabled": {"type": "boolean", "initial": True},
        "create.cycle.edit_gametype": {"type": "number", "initial": 0},
        "create.cycle.edit_preset": {"type": "number", "initial": 0},
        "create.cycle.edit_scorelimit": {"type": "number", "initial": -1},
        "create.cycle.edit_timelimit": {"type": "number", "initial": -1},
        "create.cycle.edit_minplayers": {"type": "number", "initial": 0},
        "create.cycle.edit_maxplayers": {"type": "number", "initial": 0},
    })
    for i in range(CYCLE_ROWS):
        doc.state.update({
            f"create.cycle.row{i}.num": {"type": "string", "initial": ""},
            f"create.cycle.row{i}.name": {"type": "string", "initial": ""},
            f"create.cycle.row{i}.meta": {"type": "string", "initial": ""},
            f"create.cycle.row{i}.shot": {"type": "string", "initial": ""},
            f"create.cycle.row{i}.enabled": {"type": "boolean", "initial": True},
            f"create.cycle.row{i}.customized": {"type": "boolean", "initial": False},
        })


def _cycle_step_choice_entries() -> dict:
    """Shared choice entry tables for the per-step rule override editor."""
    gametypes = [("#str_234301", 0)] + [(("#str_200929", i), i + 1) for i in range(len(GAMETYPES))]
    preset_keys = ("#str_231980", "#str_231960", "#str_231962", "#str_231964", "#str_231966",
                   "#str_231981", "#str_231982", "#str_231983", "#str_231988", "#str_231984",
                   "#str_231985", "#str_41308", "#str_41467")
    presets = [("#str_234301", 0)] + [(k, i + 1) for i, k in enumerate(preset_keys)]
    scores = [(("#str_234326", i), v) for i, v in enumerate(CYCLE_SCORE_VALUES)]
    times = [(("#str_234327", i), v) for i, v in enumerate(CYCLE_TIME_VALUES)]
    minps = [(("#str_234328", i), v) for i, v in enumerate(CYCLE_MINP_VALUES)]
    maxps = [(("#str_234329", i), v) for i, v in enumerate(CYCLE_MAXP_VALUES)]
    return {"gametype": gametypes, "preset": presets, "score": scores, "time": times, "minp": minps, "maxp": maxps}


def _cycle_builder_panel(doc: Document, width: float, vr_cond: dict) -> tuple[dict, list]:
    """Full-height Map Cycle Builder panel inside the right pane when create.tab == 4:
    header bar with iconic playlist actions, preset/template & playback controls,
    compact toggle chips (BOUNDS / QUEUE / PICK), and 32 sleek ordered step cards."""
    from build_retained_screens import picture
    from retained_join_game import _f, _icon_cross, chamfer_outline, icon_button

    has_entries = {"op": ">", "args": [{"state": "create.cycle.count"}, 0]}
    can_shuffle = {"op": ">=", "args": [{"state": "create.cycle.count"}, 2]}

    # Header bar: < Back to Settings | MAP CYCLE [count] | + 🔀 💾 🗑 ✕
    back_btn = icon_button(doc, "create_cycle_back", "#str_200150", tooltip_key="#str_231004",
                           paths_rest=_icon_back_chevron([1, 1, 1, 0.85]),
                           event="tab_match", width=30.0, height=30.0, vr_cond=vr_cond, cut=5.0)
    hdr_title = label("create-cycle-title", "#str_234316", {
        "position": keyword("relative"), "display": keyword("block"),
        "margin-left": length(8), "flex-shrink": number(0),
        **typeface("marine", 16.5, 28, [1, 1, 1, 0.96]), "white-space": keyword("nowrap"),
    })
    cnt_txt = label("create-cycle-hdr-count-text", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 11.0, 16, [0.04, 0.05, 0.03, 1]), "white-space": keyword("nowrap"),
    })
    doc.bind("create-cycle-hdr-count-text.text", "create-cycle-hdr-count-text", "text", {"state": "create.cycle.count_text"})
    cnt_pill = group("create-cycle-hdr-count", {
        "position": keyword("relative"), "display": keyword("none"), "margin-left": length(8),
        "padding-left": length(6), "padding-right": length(6),
        "background-color": colour(rgb(ORANGE, 0.92)), "flex-shrink": number(0),
    }, [cnt_txt])
    doc.bind("create-cycle-hdr-count.display", "create-cycle-hdr-count", "display",
             {"op": "select", "args": [has_entries, "block", "none"]})

    spacer = group("create-cycle-hdr-gap", {"position": keyword("relative"), "flex-grow": number(1), "min-width": length(0)})

    add_btn = icon_button(doc, "create_cycle_add", "#str_234304", tooltip_key="#str_234330",
                          paths_rest=_icon_plus([1, 1, 1, 0.9], 4.5), action="createCycleAddSelected",
                          width=30.0, height=30.0, vr_cond=vr_cond, cut=5.0)
    shuf_btn = icon_button(doc, "create_cycle_shuffle", "#str_201044", tooltip_key="#str_234337",
                           paths_rest=_icon_shuffle([1, 1, 1, 0.85]), action="createCycleShuffle",
                           width=30.0, height=30.0, vr_cond=vr_cond, cut=5.0)
    shuf_btn["properties"]["margin-left"] = length(4)
    doc.bind("create_cycle_shuffle.enabled", "create_cycle_shuffle", "enabled", can_shuffle)

    save_btn = icon_button(doc, "create_cycle_save_btn", "#str_234302", tooltip_key="#str_234339",
                           paths_rest=_icon_save([1, 1, 1, 0.85]), event="cycleSaveModalShow",
                           width=30.0, height=30.0, vr_cond=vr_cond, cut=5.0)
    save_btn["properties"]["margin-left"] = length(4)
    doc.bind("create_cycle_save_btn.enabled", "create_cycle_save_btn", "enabled", has_entries)

    del_btn = icon_button(doc, "create_cycle_delete_btn", "#str_234347", tooltip_key="#str_234340",
                          paths_rest=_icon_trash(rgb(ERROR)), event="cycleDeleteModalShow",
                          width=30.0, height=30.0, vr_cond=vr_cond, cut=5.0)
    del_btn["properties"].update({"margin-left": length(4), "display": keyword("none")})
    doc.bind("create_cycle_delete_btn.display", "create_cycle_delete_btn", "display",
             {"op": "select", "args": [{"state": "create.cycle.can_delete"}, "flex", "none"]})

    clr_btn = icon_button(doc, "create_cycle_clear", "#str_234284", tooltip_key="#str_234338",
                          paths_rest=_icon_cross([1, 1, 1, 0.85], 4.5), action="createCycleClear",
                          width=30.0, height=30.0, vr_cond=vr_cond, cut=5.0)
    clr_btn["properties"]["margin-left"] = length(4)
    doc.bind("create_cycle_clear.enabled", "create_cycle_clear", "enabled", has_entries)

    hdr = group("create-cycle-header", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "width": length(100, "%"), "height": length(36),
        "padding-bottom": length(6), "margin-bottom": length(6),
        "border-bottom-width": length(1), "border-bottom-color": colour(rgb(OLIVE, 0.4)),
        "box-sizing": keyword("border-box"), "flex-shrink": number(0),
    }, [back_btn, hdr_title, cnt_pill, spacer, add_btn, shuf_btn, save_btn, del_btn, clr_btn])

    # Preset selector row + Playback mode row (compact, scales cleanly at 150%-200% text scale)
    from build_retained_screens import LARGER, text_times
    preset_entries = [({"state": f"create.cycle.preset{i}"}, i) for i in range(CYCLE_PRESETS)]
    preset_row = value_row(doc, "create-cycle-preset", "#str_231976", "choice", width + 14, 185.0,
                           value={"state": "create.cycle.preset_index"}, action="createCyclePreset",
                           entries=preset_entries, count={"state": "create.cycle.preset_count"},
                           row_h=34.0, placement="screen", wrap=True)
    preset_row["properties"]["width"] = length(100, "%")
    preset_row["properties"]["margin-bottom"] = length(4)

    rot_names, rot_vals = CHOICES["maprotation"]
    rot_entries = [((rot_names, idx), val) for idx, val in enumerate(rot_vals)]
    rot_row = value_row(doc, "create-cycle-rot", "#str_232600", "choice", width + 14, 185.0,
                        value={"state": "create.maprotation"}, action="createMapRotation",
                        entries=rot_entries, row_h=34.0, placement="screen", wrap=True)
    rot_row["properties"]["width"] = length(100, "%")
    rot_row["properties"]["margin-bottom"] = length(6)
    for row_node in (preset_row, rot_row):
        rid_r = row_node["id"]
        doc.bind(f"text.{rid_r}.height", rid_r, "height",
                 {"op": "select", "args": [LARGER, text_times(34.0), 34.0]})
        for ch in row_node.get("children", ()):
            ch_props = ch.get("properties", {})
            if ch.get("type") == "text":
                ch_props["white-space"] = keyword("nowrap")
                ch_props["overflow"] = keyword("hidden")
                ch_props["text-overflow"] = keyword("ellipsis")
            if ch_props.get("height") == length(34.0):
                doc.bind(f"text.{ch['id']}.height", ch["id"], "height",
                         {"op": "select", "args": [LARGER, text_times(34.0), 34.0]})

    # Compact 3-pill rule strip: BOUNDS | QUEUE | PICK
    def micro_toggle_chip(ident: str, label_key: str, state_key: str, verb: str, tooltip_key: str) -> dict:
        is_on = {"state": state_key}
        shape = chamfer_outline(cut_tl=5.0)
        bg = vector(f"{ident}-bg", {**FULL, "opacity": number(0.7), "pointer-events": keyword("none")}, [
            path("f", shape, fill=solid([0.04, 0.055, 0.035, 0.86])),
            path("r", chamfer_outline(cut_tl=5.0, inset=0.5), stroke=stroke(solid(rgb(OLIVE, 0.52)), 1.0)),
        ])
        lit = vector(f"{ident}-lit", {**FULL, "display": keyword("none"), "pointer-events": keyword("none")}, [
            path("f", shape, fill=solid(rgb(OLIVE, 0.42))),
            path("r", chamfer_outline(cut_tl=5.0, inset=0.6), stroke=stroke(solid(rgb(ORANGE, 0.9)), 1.2)),
        ])
        doc.bind(f"{ident}-lit.display", f"{ident}-lit", "display", {"op": "select", "args": [is_on, "block", "none"]})
        dot = vector(f"{ident}-dot", {
            "position": keyword("relative"), "display": keyword("block"), "width": length(6), "height": length(6),
            "margin-right": length(6), "flex-shrink": number(0), "pointer-events": keyword("none"),
        }, [path("d", [(0, 0), (6, 0), (6, 6), (0, 6)], fill=solid(rgb(OLIVE, 0.5)))])
        dot_on = vector(f"{ident}-dot-on", {
            "position": keyword("relative"), "display": keyword("none"), "width": length(6), "height": length(6),
            "margin-right": length(6), "flex-shrink": number(0), "pointer-events": keyword("none"),
        }, [path("d", [(0, 0), (6, 0), (6, 6), (0, 6)], fill=solid(rgb(ORANGE)))])
        doc.bind(f"{ident}-dot.display", f"{ident}-dot", "display", {"op": "select", "args": [is_on, "none", "block"]})
        txt = label(f"{ident}-lbl", label_key, {
            "position": keyword("relative"), "display": keyword("block"),
            **typeface("marine", 12.0, 24, [1, 1, 1, 0.85]), "white-space": keyword("nowrap"),
            "pointer-events": keyword("none"),
        })
        ids = doc.states(ident, {
            "default": [(f"{ident}-bg", "opacity", number(0.7)), (f"{ident}-lbl", "color", colour([1, 1, 1, 0.85]))],
            "hover": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-lbl", "color", colour(rgb(ORANGE)))],
            "focus": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-lbl", "color", colour(rgb(ORANGE)))],
            "pressed": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-lbl", "color", colour([1, 1, 1, 1]))],
            "disabled": [(f"{ident}-bg", "opacity", number(0.3)), (f"{ident}-lbl", "color", colour([1, 1, 1, 0.35]))],
        })
        return group(ident, {
            "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
            "align-items": keyword("center"), "justify-content": keyword("center"),
            "flex-grow": number(1), "height": length(26), "margin-right": length(5),
        }, [bg, lit, dot, dot_on, txt], control={
            "role": "toggle", "label": label_key, "tooltip": tooltip_key, "action": verb,
            "value": is_on, "parts": {"checked": f"{ident}-dot-on"}, "states": ids,
        })

    c_bounds = micro_toggle_chip("cycle_chip_bounds", "#str_234307", "create.cycle.bounds", "createCycleBounds", "#str_234348")
    c_queue = micro_toggle_chip("cycle_chip_queue", "#str_234306", "create.mapqueue", "createMapQueue", "#str_233920")
    c_pick = micro_toggle_chip("cycle_chip_pick", "#str_234308", "create.mappick", "createMapPick", "#str_233921")
    c_pick["properties"]["margin-right"] = length(0)
    chips_row = group("create-cycle-chips", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "width": length(100, "%"), "margin-bottom": length(8),
        "flex-shrink": number(0),
    }, [c_bounds, c_queue, c_pick])

    # 32 ordered playlist step cards
    step_rows = []
    for idx in range(CYCLE_ROWS):
        rk = f"create.cycle.row{idx}"
        rid = f"cycle-row-{idx}"
        shown_row = {"op": "<", "args": [idx, {"state": "create.cycle.count"}]}
        selected_row = {"op": "==", "args": [{"state": "create.cycle.selected"}, idx]}
        enabled_row = {"state": f"{rk}.enabled"}

        row_shape = chamfer_outline(cut_tl=6.0)
        r_bg = vector(f"{rid}-bg", {**FULL, "pointer-events": keyword("none")}, [
            path("f", row_shape, fill=solid([0.04, 0.055, 0.035, 0.86])),
            path("r", chamfer_outline(cut_tl=6.0, inset=0.5), stroke=stroke(solid(rgb(OLIVE, 0.36)), 1.0)),
        ])
        r_sel = vector(f"{rid}-sel", {**FULL, "display": keyword("none"), "pointer-events": keyword("none")}, [
            path("f", row_shape, fill=solid(rgb(ORANGE, 0.16))),
            path("r", chamfer_outline(cut_tl=6.0, inset=0.6), stroke=stroke(solid(rgb(ORANGE, 0.92)), 1.4)),
        ])
        doc.bind(f"{rid}-sel.display", f"{rid}-sel", "display", {"op": "select", "args": [selected_row, "block", "none"]})

        # Main clickable step card area (selects step; double-click opens STEP RULES editor)
        pick_id = f"cycle-pick-{idx}"
        pick_ev = f"cyclePick{idx}"
        doc.events[pick_ev] = [
            {"op": "if", "condition": selected_row,
             "then": [{"op": "call", "event": "cycleStepModalShow"}],
             "else": [{"op": "setState", "values": {"create.cycle.pick": idx}}, {"op": "action", "action": "createCycleSelect"}]}
        ]
        p_hover = vector(f"{pick_id}-hover", {**FULL, "opacity": number(0), "pointer-events": keyword("none")}, [
            path("h", row_shape, fill=solid(rgb(ORANGE, 0.10))),
        ])
        num_lbl = label(f"{rid}-num", PLACEHOLDER, {
            "position": keyword("relative"), "display": keyword("block"), "width": length(26),
            "text-align": keyword("center"), "flex-shrink": number(0), "margin-right": length(6),
            **typeface("marine", 12.5, 32, rgb(ORANGE)), "white-space": keyword("nowrap"), "pointer-events": keyword("none"),
        })
        doc.bind(f"{rid}-num.text", f"{rid}-num", "text", {"state": f"{rk}.num"})
        thumb = picture(f"{rid}-shot", "", {
            "position": keyword("relative"), "display": keyword("block"), "width": length(46), "height": length(30),
            "margin-right": length(8), "flex-shrink": number(0), "pointer-events": keyword("none"),
        }, fit="cover")
        doc.bind(f"{rid}-shot.image", f"{rid}-shot", "image", {"state": f"{rk}.shot"})
        name_lbl = label(f"{rid}-name", PLACEHOLDER, {
            "position": keyword("relative"), "display": keyword("block"), "width": length(100, "%"),
            **typeface("lowpixel", 13.5, 17, [1, 1, 1, 0.94]), "white-space": keyword("nowrap"),
            "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"), "pointer-events": keyword("none"),
        })
        doc.bind(f"{rid}-name.text", f"{rid}-name", "text", {"state": f"{rk}.name"})
        meta_lbl = label(f"{rid}-meta", PLACEHOLDER, {
            "position": keyword("relative"), "display": keyword("block"), "width": length(100, "%"),
            **typeface("lowpixel", 11.0, 15, [0.76, 0.82, 0.62, 0.85]), "white-space": keyword("nowrap"),
            "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"), "pointer-events": keyword("none"),
        })
        doc.bind(f"{rid}-meta.text", f"{rid}-meta", "text", {"state": f"{rk}.meta"})
        doc.bind(f"{rid}-meta.color", f"{rid}-meta", "color", [
            {"op": "select", "args": [{"state": f"{rk}.customized"}, rgb(VALUE, 0.96)[c], [0.72, 0.78, 0.60, 0.78][c]]}
            for c in range(4)
        ])
        txt_col = group(f"{rid}-txt", {
            "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
            "justify-content": keyword("center"), "flex-grow": number(1), "min-width": length(0),
            "pointer-events": keyword("none"),
        }, [name_lbl, meta_lbl])

        p_ids = doc.states(pick_id, {
            "default": [(f"{pick_id}-hover", "opacity", number(0)), (f"{rid}-name", "color", colour([1, 1, 1, 0.94]))],
            "hover": [(f"{pick_id}-hover", "opacity", number(1)), (f"{rid}-name", "color", colour(rgb(ORANGE)))],
            "focus": [(f"{pick_id}-hover", "opacity", number(1)), (f"{rid}-name", "color", colour(rgb(ORANGE)))],
            "pressed": [(f"{pick_id}-hover", "opacity", number(1)), (f"{rid}-name", "color", colour([1, 1, 1, 1]))],
            "disabled": [(f"{pick_id}-hover", "opacity", number(0)), (f"{rid}-name", "color", colour([1, 1, 1, 0.35]))],
        })
        pick_btn = group(pick_id, {
            "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
            "align-items": keyword("center"), "flex-grow": number(1), "min-width": length(0),
            "height": length(100, "%"), "padding-left": length(6), "padding-right": length(6),
            "box-sizing": keyword("border-box"),
        }, [p_hover, num_lbl, thumb, txt_col], control={
            "role": "button", "label": PLACEHOLDER, "event": pick_ev, "states": p_ids,
        })

        # Trailing compact iconic actions: ↑ ↓ ✎ ✕
        up_ev = f"cycleUp{idx}"
        dn_ev = f"cycleDn{idx}"
        ed_ev = f"cycleEd{idx}"
        rm_ev = f"cycleRm{idx}"
        doc.events[up_ev] = [{"op": "setState", "values": {"create.cycle.pick": idx}}, {"op": "action", "action": "createCycleMoveUp"}]
        doc.events[dn_ev] = [{"op": "setState", "values": {"create.cycle.pick": idx}}, {"op": "action", "action": "createCycleMoveDown"}]
        doc.events[ed_ev] = [{"op": "setState", "values": {"create.cycle.pick": idx}}, {"op": "action", "action": "createCycleSelect"},
                             {"op": "call", "event": "cycleStepModalShow"}]
        doc.events[rm_ev] = [{"op": "setState", "values": {"create.cycle.pick": idx}}, {"op": "action", "action": "createCycleRemove"}]

        b_up = icon_button(doc, f"cycle-up-{idx}", "#str_234331", tooltip_key="#str_234331",
                           paths_rest=_icon_arrow_up([1, 1, 1, 0.78]), event=up_ev,
                           width=24.0, height=26.0, vr_cond=vr_cond, cut=3.0)
        b_dn = icon_button(doc, f"cycle-dn-{idx}", "#str_234332", tooltip_key="#str_234332",
                           paths_rest=_icon_arrow_down([1, 1, 1, 0.78]), event=dn_ev,
                           width=24.0, height=26.0, vr_cond=vr_cond, cut=3.0)
        b_ed = icon_button(doc, f"cycle-ed-{idx}", "#str_234333", tooltip_key="#str_234333",
                           paths_rest=_icon_sliders(rgb(VALUE, 0.92)), event=ed_ev,
                           width=24.0, height=26.0, vr_cond=vr_cond, cut=3.0)
        b_rm = icon_button(doc, f"cycle-rm-{idx}", "#str_234334", tooltip_key="#str_234334",
                           paths_rest=_icon_cross(rgb(ERROR), 3.6), event=rm_ev,
                           width=24.0, height=26.0, vr_cond=vr_cond, cut=3.0)
        for btn in (b_up, b_dn, b_ed, b_rm):
            btn["properties"]["margin-left"] = length(3)
        if idx == 0:
            doc.bind(f"cycle-up-{idx}.enabled", f"cycle-up-{idx}", "enabled", False)
        doc.bind(f"cycle-dn-{idx}.enabled", f"cycle-dn-{idx}", "enabled",
                 {"op": "<", "args": [idx + 1, {"state": "create.cycle.count"}]})

        acts = group(f"{rid}-acts", {
            "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
            "align-items": keyword("center"), "padding-right": length(6), "flex-shrink": number(0),
        }, [b_up, b_dn, b_ed, b_rm])

        row = group(rid, {
            "position": keyword("relative"), "display": keyword("none"), "flex-direction": keyword("row"),
            "align-items": keyword("center"), "width": length(100, "%"), "height": length(48),
            "margin-bottom": length(4), "flex-shrink": number(0), "opacity": number(1),
        }, [r_bg, r_sel, pick_btn, acts])
        doc.bind(f"{rid}.display", rid, "display", {"op": "select", "args": [shown_row, "flex", "none"]})
        doc.bind(f"{rid}.opacity", rid, "opacity", {"op": "select", "args": [enabled_row, 1.0, 0.48]})
        doc.bind(f"vr.{rid}.height", rid, "height", {"op": "select", "args": [vr_cond, 54.0, 48.0]})
        step_rows.append(row)

    # Empty state with concise FILL and ADD plates
    def empty_btn(ident: str, key: str, action: str, primary: bool = False) -> dict:
        bg = vector(f"{ident}-bg", {**FULL, "opacity": number(0.84), "pointer-events": keyword("none")}, [
            path("p", chamfer_outline(cut_bl=7.0),
                 fill=solid(rgb(OLIVE, 0.42) if primary else [0.04, 0.06, 0.04, 0.88]),
                 stroke=stroke(solid(rgb(ORANGE if primary else OLIVE, 0.85)), 1.2)),
        ])
        lbl = label(f"{ident}-lbl", key, {
            "position": keyword("relative"), "display": keyword("block"),
            **typeface("marine", 14.0, 26, [1, 1, 1, 0.94]), "white-space": keyword("nowrap"),
            "pointer-events": keyword("none"),
        })
        ids = doc.states(ident, {
            "default": [(f"{ident}-bg", "opacity", number(0.84)), (f"{ident}-lbl", "color", colour([1, 1, 1, 0.94]))],
            "hover": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-lbl", "color", colour(rgb(ORANGE)))],
            "focus": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-lbl", "color", colour(rgb(ORANGE)))],
            "pressed": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-lbl", "color", colour([1, 1, 1, 1]))],
            "disabled": [(f"{ident}-bg", "opacity", number(0.3)), (f"{ident}-lbl", "color", colour([1, 1, 1, 0.35]))],
        })
        return group(ident, {
            "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
            "align-items": keyword("center"), "justify-content": keyword("center"),
            "height": length(34), "padding-left": length(18), "padding-right": length(18), "margin-right": length(8),
        }, [bg, lbl], control={"role": "button", "label": key, "action": action, "states": ids})

    empty_acts = group("cycle-empty-acts", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("center"), "margin-top": length(12),
    }, [empty_btn("cycle_empty_fill", "#str_234303", "createCycleFillMode", primary=True),
        empty_btn("cycle_empty_add", "#str_234304", "createCycleAddSelected", primary=False)])
    empty_acts["children"][1]["properties"]["margin-right"] = length(0)

    cycle_empty = group("cycle-empty", {
        **FULL, "display": keyword("flex"), "flex-direction": keyword("column"),
        "align-items": keyword("center"), "justify-content": keyword("center"),
        "padding-left": length(20), "padding-right": length(20), "box-sizing": keyword("border-box"),
    }, [
        label("cycle-empty-text", "#str_234320", {
            "position": keyword("relative"), "display": keyword("block"),
            **typeface("lowpixel", 14.5, 20, [1, 1, 1, 0.68]), "text-align": keyword("center"),
            "white-space": keyword("normal"),
        }),
        empty_acts,
    ])
    doc.bind("cycle-empty.display", "cycle-empty", "display",
             {"op": "select", "args": [has_entries, "none", "flex"]})

    cycle_col = group("create-cycle-col", {"position": keyword("relative"), "display": keyword("block"), "width": length(100, "%")}, step_rows)
    cycle_vp = group("create-cycle-list", {
        "position": keyword("relative"), "display": keyword("block"),
        "flex-grow": number(1), "min-width": length(0), "height": length(100, "%"), "overflow": keyword("auto"),
    }, [cycle_col])
    cycle_scroll = objectives_scrollbar(doc, "cycle_scroll", "create-cycle-list", OLIVE, ORANGE, 0, 0, 100,
                                        line_step=52.0, key="#str_234316")
    cycle_scroll["properties"] = {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(12), "height": length(100, "%"), "margin-left": length(2), "flex-shrink": number(0),
    }
    list_wrap = group("create-cycle-list-wrap", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "flex-grow": number(1), "min-height": length(0), "width": length(100, "%"),
    }, [cycle_vp, cycle_scroll, cycle_empty])

    panel = group("create-cycle-panel", {
        "position": keyword("relative"), "display": keyword("none"), "flex-direction": keyword("column"),
        "align-items": keyword("stretch"), "width": length(100, "%"),
        "flex-grow": number(1), "min-height": length(0), "overflow": keyword("hidden"),
    }, [hdr, preset_row, rot_row, chips_row, list_wrap])
    on_cycle = {"op": "==", "args": [{"state": "create.tab"}, len(CREATE_TABS)]}
    doc.bind("create-cycle-panel.display", "create-cycle-panel", "display",
             {"op": "select", "args": [on_cycle, "flex", "none"]})
    return panel, [hdr, chips_row, cycle_scroll, cycle_empty]


def _cycle_modals(doc: Document, vr_cond: dict) -> tuple[list, list]:
    """The three sleek Map Cycle modals: STEP RULES editor, SAVE MAP CYCLE, and DELETE CYCLE."""
    from build_retained_screens import picture
    from retained_join_game import icon_button

    entries = _cycle_step_choice_entries()
    modal_w = 540.0
    inner_l = 24.0
    inner_w = modal_w - 2 * inner_l
    val_x = 200.0
    row_h = 33.0

    # 1. STEP RULES modal (cycleStepModal)
    step_shot = picture("cycle-step-shot", "", {
        "position": keyword("relative"), "display": keyword("block"), "width": length(64), "height": length(40),
        "margin-right": length(10), "flex-shrink": number(0), "background-color": colour([0, 0, 0, 0.7]),
    }, fit="cover")
    doc.bind("cycle-step-shot.image", "cycle-step-shot", "image", {"state": "create.cycle.edit_shot"})
    step_title = label("cycle-step-title", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"), "width": length(100, "%"),
        **typeface("marine", 16.0, 20, [1, 1, 1, 0.96]), "white-space": keyword("nowrap"),
        "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis"),
    })
    doc.bind("cycle-step-title.text", "cycle-step-title", "text", {"state": "create.cycle.edit_title"})
    step_code = label("cycle-step-code", PLACEHOLDER, {
        "position": keyword("relative"), "display": keyword("block"), "width": length(100, "%"),
        **typeface("lowpixel", 12.0, 16, rgb(VALUE, 0.85)), "white-space": keyword("nowrap"),
    })
    doc.bind("cycle-step-code.text", "cycle-step-code", "text", {"state": "create.cycle.edit_code"})
    step_meta = group("cycle-step-meta", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "justify-content": keyword("center"), "flex-grow": number(1), "min-width": length(0),
    }, [step_title, step_code])
    dup_btn = icon_button(doc, "cycle_step_dup", "#str_234335", tooltip_key="#str_234335",
                          paths_rest=_icon_duplicate([1, 1, 1, 0.88]), action="createCycleDuplicate",
                          width=32.0, height=32.0, vr_cond=vr_cond, cut=5.0)
    rst_btn = icon_button(doc, "cycle_step_reset", "#str_234336", tooltip_key="#str_234336",
                          paths_rest=_icon_reset_centered([1, 1, 1, 0.88]), action="createCycleResetStep",
                          width=32.0, height=32.0, vr_cond=vr_cond, cut=5.0)
    rst_btn["properties"]["margin-left"] = length(6)
    step_hdr = group("cycle-step-hdr", {
        **absolute(left=inner_l, top=26, width=inner_w, height=44),
        "display": keyword("flex"), "flex-direction": keyword("row"), "align-items": keyword("center"),
    }, [step_shot, step_meta, dup_btn, rst_btn])

    step_rows = [
        value_row(doc, "cycle-edit-enabled", "#str_234321", "toggle", inner_w, val_x,
                  value={"state": "create.cycle.edit_enabled"}, action="createCycleStepEnabled",
                  row_h=row_h, placement="screen", wrap=True),
        value_row(doc, "cycle-edit-gametype", "#str_233800", "choice", inner_w, val_x,
                  value={"state": "create.cycle.edit_gametype"}, action="createCycleStepGameType",
                  entries=entries["gametype"], row_h=row_h, placement="screen", wrap=True),
        value_row(doc, "cycle-edit-preset", "#str_231976", "choice", inner_w, val_x,
                  value={"state": "create.cycle.edit_preset"}, action="createCycleStepPreset",
                  entries=entries["preset"], row_h=row_h, placement="screen", wrap=True),
        value_row(doc, "cycle-edit-score", "#str_234322", "choice", inner_w, val_x,
                  value={"state": "create.cycle.edit_scorelimit"}, action="createCycleStepScoreLimit",
                  entries=entries["score"], row_h=row_h, placement="screen", wrap=True),
        value_row(doc, "cycle-edit-time", "#str_234323", "choice", inner_w, val_x,
                  value={"state": "create.cycle.edit_timelimit"}, action="createCycleStepTimeLimit",
                  entries=entries["time"], row_h=row_h, placement="screen", wrap=True),
        value_row(doc, "cycle-edit-minp", "#str_234324", "choice", inner_w, val_x,
                  value={"state": "create.cycle.edit_minplayers"}, action="createCycleStepMinPlayers",
                  entries=entries["minp"], row_h=row_h, placement="screen", wrap=True),
        value_row(doc, "cycle-edit-maxp", "#str_234325", "choice", inner_w, val_x,
                  value={"state": "create.cycle.edit_maxplayers"}, action="createCycleStepMaxPlayers",
                  entries=entries["maxp"], row_h=row_h, placement="screen", wrap=True),
    ]
    for r in step_rows:
        r["properties"]["margin-bottom"] = length(3)
    step_list = group("cycle-step-rows", {
        **absolute(left=inner_l, top=78, width=inner_w, height=264),
        "display": keyword("block"), "overflow": keyword("auto"),
    }, step_rows)
    step_modal = confirmation(doc, "cycleStepModal", "#str_234317", PLACEHOLDER, None,
                              close_key="#str_234147", wide_title=True,
                              height_u=280.0, top_u=82.0, actions_u=238.0,
                              width_dp=modal_w, contents=[step_hdr, step_list])

    # 2. SAVE MAP CYCLE modal (cycleSaveModal)
    doc.events["cycleSaveEntered"] = [{"op": "call", "event": "cycleSaveConfirmed"}]
    save_field = text_row(doc, "cycle-save-name", "#str_234319", 432.0, 24.0, "create.cycle.save_name",
                          "cycleSaveEntered", 40, 38.0, allow_empty=False, caption=False)
    save_field["properties"].update(absolute(left=24, top=54, width=432, height=38))
    save_modal = confirmation(doc, "cycleSaveModal", "#str_234318", PLACEHOLDER, None,
                              yes_event="cycleSaveConfirmed", wide_title=True,
                              height_u=136.0, top_u=155.0, actions_u=96.0,
                              yes_key="#str_234302", no_key="#str_200168",
                              contents=[save_field])
    doc.events["cycleSaveConfirmed"] = [
        {"op": "action", "action": "createCycleSave"},
        {"op": "call", "event": "cycleSaveModalHide"},
    ]

    # 3. DELETE CYCLE confirmation modal (cycleDeleteModal)
    del_modal = confirmation(doc, "cycleDeleteModal", "#str_234347", "#str_234346", None,
                             yes_event="cycleDeleteConfirmed")
    doc.events["cycleDeleteConfirmed"] = [
        {"op": "call", "event": "cycleDeleteModalHide"},
        {"op": "action", "action": "createCycleDeleteSaved"},
    ]

    return [step_modal, save_modal, del_modal], [step_hdr]


def _classic_host(doc: Document, visible: dict) -> dict:
    """Retail createserver.menu coordinates in the 640 by 480 menu space."""
    from build_retained_screens import picture
    from retained_join_game import _and, _eq, _not, _or, _s, _sel

    solo = _s("create.solo")
    rules = _s("create.soloRules")
    academy = _or(solo, _s("create.draft.academy"))
    for i in range(8):
        doc.state[f"create.soloLabel{i}"] = {"type": "string", "initial": ""}

    def solo_label(i):
        return _s(f"create.soloLabel{i}")
    for i in range(13):
        doc.state[f"create.host.label{i}"] = {"type": "string", "initial": ""}

    def caption(i):
        return _s(f"create.host.label{i}")

    def rect(x, y, w, h):
        return absolute(left=x*1.5, top=y*1.5, width=w*1.5, height=h*1.5)

    def geometry(ident, outcast, jedi, quick=None):
        for prop, jo, ja, q in zip(("left", "top", "width", "height"), outcast, jedi, quick or jedi):
            if jo != ja or q != ja:
                pos = _sel(academy, ja*1.5, jo*1.5)
                doc.bind(ident + "." + prop, ident, prop, _sel(solo, q*1.5, pos) if q != ja else pos)
        return rect(*outcast)

    def image(ident, jo, ja, props):
        node = picture(ident, "", {**props, "pointer-events": keyword("none")}, fit="fill")
        jo = "q4-decl/jk2/controls/" + jo if jo else ""
        ja = "q4-decl/jk3/controls/" + ja if ja else ""
        doc.bind(ident + ".image", ident, "image", _sel(visible, _sel(academy, ja, jo), ""))
        return node

    def text(ident, value, props, size=17, tint=(1, 1, 1, 1), align="center"):
        node = label(ident, PLACEHOLDER, {**props, **typeface("profont", size, size+5, list(tint)),
                     "display": keyword("block"), "text-align": keyword(align), "pointer-events": keyword("none"),
                     "white-space": keyword("nowrap"), "overflow": keyword("hidden"), "text-overflow": keyword("ellipsis")})
        doc.bind(ident + ".text", ident, "text", value)
        return node

    nodes = [
        image("host-center", "", "main_centerblue", rect(156, 154, 320, 240)),
        image("host-left", "", "menu_side_text", rect(0, 0, 160, 480)),
        image("host-right", "", "menu_side_text_right", rect(480, 0, 160, 480)),
        image("host-frame", "menu1", "main_background", FULL),
    ]
    shared = nodes
    nodes = [
        image("host-band", "menu_blendbox", "menu_blendbox", rect(50, 4, 540, 16)),
        text("host-heading", caption(0), rect(50, 4, 540, 16), 19),
    ]

    def show(ident, condition):
        nodes[-1]["properties"]["display"] = keyword("none")
        doc.bind(ident + ".show", ident, "display", _sel(condition, "block", "none"))

    for i, bounds in enumerate([(2, 50, 200, 370), (204, 50, 227, 370), (433, 50, 200, 370)]):
        nodes.append(image(f"host-box{i}", "menu_box_mp", "", rect(*bounds)))
    for i, bounds in enumerate([(2, 50, 200, 192), (204, 50, 429, 192), (204, 244, 429, 178)]):
        ident = f"host-fill{i}"
        nodes.append(group(ident, {**rect(*bounds), "background-color": colour([0, 0, .35, .9])}, []))
        show(ident, academy)

    def button(ident, event, jo, ja, value, suffix=None, *, enabled=None, tint=None, prev=None):
        art = image(ident + "-art", "menu_blendbox3" if jo[3] < 30 else "menu_buttonback",
                    "menu_buttonback", {**FULL, "opacity": number(0)})
        controls = [art]
        split = 62 if suffix else 100
        props = {**absolute(left=0, top=3, bottom=0), "width": length(split, "%")}
        prompt = text(ident + "-prompt", value, props, 16 if jo[3] < 30 else 19, tint or [.65, .65, 1, 1])
        controls.append(prompt)
        if not tint:
            doc.bind(ident + ".tint", prompt["id"], "color", [_sel(academy, a, b) for a, b in
                     zip((1, .682, 0, 1), (.65, .65, 1, 1))])
        if suffix:
            controls.append(text(ident + "-value", suffix, {**absolute(top=3, right=0, bottom=0),
                                 "width": length(100-split, "%")}, 15))
        states = doc.states(ident, {mode: [(art["id"], "opacity", number(alpha))] for mode, alpha in
                              (("default", 0), ("disabled", 0), ("hover", 1), ("focus", 1), ("pressed", 1))})
        if enabled:
            doc.bind(ident + ".enabled", ident, "enabled", enabled)
            doc.bind(ident + ".opacity", ident, "opacity", _sel(enabled, 1, .42))
        if prev:
            doc.events["onRightClick::" + ident] = [{"op": "call", "event": prev}]
        nodes.append(group(ident, {**geometry(ident, jo, ja), "opacity": number(1)}, controls,
                           control={"role": "button", "label": PLACEHOLDER, "event": event, "states": states}))

    for tag, slot in (("hostNext", 45), ("hostPrev", -45)):
        doc.events[tag] = [{"op": "setState", "values": {"create.slot": slot}}, {"op": "action", "action": "createDraft"}]
    for key in ("filter", "mode"):
        doc.state["create.host."+key] = {"type": "number", "initial": 0}
    doc.state["create.host.outcast"] = {"type": "boolean", "initial": False}
    doc.state["create.host.modeLabel"] = {"type": "string", "initial": ""}
    mode_name = _sel(_not(_eq(_s("create.host.modeLabel"), "")), _s("create.host.modeLabel"), _s("create.summary_mode"))
    has_selection = _and({"op": ">=", "args": [_s("create.map_selected"), 0]},
                    {"op": "<", "args": [_s("create.map_selected"), _s("create.map_count")]})
    button("host-mode", "hostNext", (10, 20, 300, 32), (5, 25, 255, 26), caption(1), mode_name, prev="hostPrev")
    button("host-view", "hostExtended", (574, 23, 60, 24), (574, 23, 60, 24), "#str_234133")

    def field(name, jo, ja, title, action, state, maximum, minimum=None, key="#str_200052", error=None, prefix="host-"):
        ident = prefix + name
        width = 1.5 * min(jo[2], ja[2])
        split = width * (.48 if minimum is None else .75)
        glow = image(ident + "-glow", "menu_blendbox3", "menu_blendbox", {**FULL, "opacity": number(0)})
        states = doc.states(ident, {mode: [(glow["id"], "opacity", number(int(mode in ("focus", "hover", "pressed"))))]
                                     for mode in ("default", "disabled", "hover", "focus", "pressed")})
        if minimum is None:
            secret = state == "create.password"
            row = text_row(doc, ident, key, width, split, state, action, maximum, 30, allow_empty=secret,
                           masked=secret, caption=False, color_escapes=not secret, feedback=states)
        else:
            # Give the transient error line room to extend across the adjacent column.
            row = match_number_row(doc, ident, key, 440, split, value=_s(state), action=action, feedback=states,
                                   minimum=minimum, maximum=maximum, message=error or "#str_43104", row_h=30)
        viewport, validation = row["children"][-2:]
        viewport["children"].pop(0)
        viewport["properties"].update({"width": length(width - split - 5)})
        viewport["properties"].pop("right", None)
        prompt = text(ident+"-caption", title, absolute(0, 3, split-4, 25), 15, (.65, .65, 1, 1), "right")
        row["children"] = [glow, prompt, viewport, validation]
        row["properties"].update(geometry(ident, jo, ja))
        nodes.append(row)

    field("name", (320, 20, 250, 30), (260, 25, 310, 26), caption(2), "nameEntered", "create.name", 32)
    for i, y in ((11, 55), (12, 155)):
        ident = f"host-section{i}"
        nodes.append(text(ident, caption(i), rect(10, y, 180, 20), 17, [1, .682, 0, 1]))
        show(ident, academy)
    positions = dict(maxplayers=(53, 95), timelimit=(73, 175), fraglimit=(93, 195),
                     capturelimit=(93, 195), wins=(93, 215), bots=(253, 75))
    entries = [item for item in SETTINGS if item[0] in positions]
    entries.append(("wins", "enter.arena-wins", "#str_41404", "number", 0, 100, "#str_233853"))
    for name, action, key, _, minimum, maximum, message in entries:
        jo, ja = positions[name]
        title = _s("create.draft." + ("win" if name == "wins" else name) + "Label")
        field(name, (207, jo, 221, 20), (10, ja, 180, 20), title, action,
              "create.draft.wins" if name == "wins" else "create."+name, maximum, minimum, key, message)
        # Reuse the same mode gates as Match without inheriting the extended tab selection.
        def gate(expr):
            if expr == _s("create.tab"):
                return 0
            if isinstance(expr, dict) and "args" in expr:
                return {**expr, "args": [gate(arg) for arg in expr["args"]]}
            return expr
        expr = next(b["value"] for b in doc.bindings if b["node"] == "jk-limit-"+name and b["property"] == "display")
        doc.bind("host-"+name+".show", "host-"+name, "display", gate(expr))
    for name, y in (("friendly", 113), ("holocrons", 113), ("saberonly", 133), ("challenge", 153),
                    ("mastery", 173), ("disable", 193), ("alignment", 213), ("balance", 233),
                    ("rotation", 273), ("dowarmup", 293), ("warmuptime", 313), ("allowvote", 333),
                    ("dedicated", 353), ("password", 393), ("switch", 75)):
        prefix = "create.draft." + name
        ident = "host-" + name
        bounds = (207, y, 221, 20)
        action = "arena" + name.capitalize()
        if name == "password":
            field(name, bounds, bounds, _s(prefix+"Label"), action, "create.password", 8, key="#str_233850")
        elif name == "warmuptime":
            field(name, bounds, bounds, _s(prefix+"Label"), "enter.arena-seconds", "create.draft.seconds", 3600, 4, "#str_233806")
        else:
            button(ident, action, bounds, (10, 115 if name=="balance" else 75, 180, 20),
                   _s(prefix+"Label"), _s(prefix+"Value"))
        show(ident, _and(_s(prefix+"Available"), True if name in ("balance", "switch") else _not(academy)))
    button("host-duel", "arenaDuelMode", (207, 373, 221, 20), (10, 135, 180, 20),
           _s("create.draft.duelPrompt"), _s("create.draft.duelMode"))
    show("host-duel", _and(_s("create.draft.duelChoice"), _eq(_s("create.host.modeLabel"), "")))

    for i in range(16):
        slot = i + 1
        ident = f"host-slot{slot}"
        key = f"create.draft{slot}"
        button(ident, f"draft{slot}Next", (435, 55+i*20, 196, 20), (207+228*(i//8), 55+20*(i%8), 196, 20),
               _s(key), enabled=_s(key+".enabled"), tint=[1,.25,.25,1] if i%2 else [.65,.65,1,1], prev=f"draft{slot}Prev")
        nodes[-1]["children"].append(text(ident+"-number", _s(key+".number"), rect(0, 2, 20, 17), 14))
    button("host-skill", "draft17Next", (435, 385, 196, 20), (435, 215, 175, 24), _s("create.draft.level"),
           enabled=_s("create.draft.skill"), prev="draft17Prev")
    button("host-quick", "quickBotsShow", (207, 215, 196, 24), (207, 215, 196, 24), _s("create.draft.quickOpen"))
    show("host-quick", _and(academy, _s("create.draft.quick")))

    media = []
    for name in ("shot", "movie"):
        ident = "host-"+name
        media.append(picture(ident, "", {**FULL, "pointer-events": keyword("none")}, fit="fill"))
        doc.bind(ident+".image", ident, "image", _sel(visible, _s("create."+name), ""))
    preview = group("host-preview", {**geometry("host-preview", (7, 57, 190, 141), (314, 254, 210, 158),
                     (290, 124, 320, 240)), "border-width": length(2), "border-color": colour([.265, .824, .886, .5])}, media)

    rows = []
    for i in range(-1, MAP_ROWS+1):
        ident = f"host-map{i+1}"
        event = f"hostPick{i+1}"
        chosen = {"op": "+", "args": [_s("create.map_first"), i]}
        selected = _eq(_s("create.map_selected"), chosen)
        available = {"op": "<", "args": [chosen, _s("create.map_count")]}
        title = _s(f"create.map{i}")
        if i < 0 or i == MAP_ROWS:
            action = "mapsNewer" if i < 0 else "mapsOlder"
            title = "#str_231127" if i < 0 else "#str_231128"
            if i < 0:
                available = {"op": ">", "args": [_s("create.map_first"), 0]}
            doc.events[event] = [{"op": "action", "action": action}]
        else:
            doc.events[event] = [{"op": "setState", "values": {"create.pick": i}}, {"op": "action", "action": "createMap"}]
        prompt = text(ident+"-name", title, rect(4, 1, 166, 16), 15, align="left")
        states = doc.states(ident, {mode: [(prompt["id"], "color", colour([1,.682,0,1] if hot else [1,1,1,1]))]
                              for mode, hot in (("default", False), ("hover", True), ("focus", True), ("pressed", True), ("disabled", False))})
        rows.append(group(ident, {"position": keyword("relative"), "height": length(24), "width": length(100, "%"),
                          "display": keyword("block"), "background-color": colour([.3,.3,.85,0])}, [prompt],
                          control={"role":"button", "event":event, "label":PLACEHOLDER, "states":states}))
        doc.bind(ident + ".show", ident, "display", _sel(available, "block", "none"))
        doc.bind(ident + ".pitch", ident, "height", _sel(solo, 30, 24))
        doc.bind(ident+".active", ident, "background-color", [.3,.3,.85,_sel(selected,.55,0)])
    maps = group("host-maps", {**geometry("host-maps", (6,205,192,211), (2,244,200,178), (35,125,194,250)),
                 "overflow": keyword("auto"), "display": keyword("block")}, rows)
    doc.bind("host-maps.show", "host-maps", "display", _sel(_and(solo, rules), "none", "block"))
    doc.events["hostStart"] = [{"op":"action", "action":"createStart"}]
    for i, (name, event) in enumerate((("back","onBack"), ("advanced","advancedShow"), ("begin","hostStart"))):
        x = 10 + i*210
        button("host-"+name, event, (x,430,200,32), (x,444,200,32), caption(i+3),
               enabled=_s("create.draft.advanced") if i == 1 else has_selection if i == 2 else None)
    # createserver.menu displays the focused item's description in the
    # lower margin. Use the same focus channel as the two host popups.
    hints = {"host-"+tag: caption(index) for index, tag in enumerate(
             ("mode", "name", "back", "advanced", "begin"), 6)}
    for node in list(nodes):
        ident = node["id"]
        key = "create.draft." + ident.removeprefix("host-") + "Hint"
        hint = hints.get(ident) or (_s(key) if key in doc.state else None)
        if hint and "control" in node:
            detail = 100 + len(nodes)
            node["control"]["detail"] = detail
            hint_id = ident + "-hint"
            nodes.append(text(hint_id, hint, geometry(hint_id, (10,462,620,18), (10,423,620,20)),
                              15, (.45,.85,1,1)))
            show(hint_id, _eq(_s("quickBots.detail"), detail))
    host = group("host-settings", {**FULL, "display": keyword("block")}, nodes)
    doc.bind("host-settings.show", "host-settings", "display", _sel(solo, "none", "block"))

    # quickgame.menu and quickgame2.menu share the active map, thumbnail
    # and preview lease. Neither page exposes the public server settings.
    heading = [.549, .854, 1, 1]
    nodes = [
        image("solo-band", "", "menu_buttonback", rect(150, 11, 340, 30)),
        text("solo-title", solo_label(0), rect(50, 14, 540, 20), 19, heading),
        group("solo-mat", {**rect(280, 104, 340, 280), "background-color": colour([0, 0, .6, .5]),
                           "border-width": length(1.5), "border-color": colour([0, 0, .6, 1])}, []),
    ]
    button("solo-mode", "hostNext", (170,60,300,32), (170,60,300,32), caption(1), mode_name, prev="hostPrev")
    show("solo-mode", _not(rules))
    nodes.append(text("solo-listing", solo_label(1), rect(30,105,200,24), 17, heading))
    show("solo-listing", _not(rules))
    nodes.append(group("solo-map-fill", {**rect(35,125,194,250), "background-color": colour([0,0,.5,.75]),
                        "border-width": length(1.5), "border-color": colour([.79,.64,.22,.5])}, []))
    show("solo-map-fill", _not(rules))
    for i, y in enumerate((110, 200, 280), 4):
        ident = f"solo-heading{i}"
        nodes.append(text(ident, solo_label(i), rect(5,y,240,20), 17, heading))
        show(ident, rules)
    siege = _s("create.draft.siege")
    duel = _s("create.draft.duel")
    for name, y in (("saberonly", 130), ("disable", 150), ("mastery", 170)):
        key = "create.draft." + name
        bounds = (5, y, 240, 20)
        button("solo-"+name, "arena"+name.capitalize(), bounds, bounds, _s(key+"Label"), _s(key+"Value"),
               enabled=_s(key+"Available"), tint=[.615,.615,.956,1], prev="onRightClick::arena-"+name)
        show("solo-"+name, rules if name == "saberonly" else _and(rules, _not(siege)))
    # Solo keeps the time limit visible in Duel. The three scoring
    # fields share one position, selected by the current game type.
    for name, action, key, _, minimum, maximum, message in entries:
        bounds = (5, {"bots": 300, "maxplayers": 320, "timelimit": 220}.get(name, 240), 240, 20)
        title = _s("create.draft." + ("win" if name == "wins" else name) + "Label")
        field(name, bounds, bounds, title, action, "create.draft.wins" if name == "wins" else "create."+name,
              maximum, minimum, key, message, prefix="solo-")
        gate = {"fraglimit": _and(_not(_or(duel, siege)), among(FRAG_TYPES)),
                "capturelimit": _and(_not(_or(duel, siege)), among(CAPTURE_TYPES)), "wins": duel,
                "bots": _not(siege)}.get(name, True)
        show("solo-"+name, _and(rules, gate))
    button("solo-skill", "draft17Next", (5,340,240,20), (5,340,240,20), solo_label(7), _s("create.draft.level"),
           enabled=_s("create.draft.skill"), prev="draft17Prev", tint=[.615,.615,.956,1])
    show("solo-skill", _and(rules, _not(siege)))
    button("solo-bots-open", "quickBotsShow", (5,360,240,20), (5,360,240,20), _s("create.draft.quickOpen"))
    show("solo-bots-open", _and(rules, _and(_not(siege), _s("create.draft.quick"))))

    doc.session("createSoloExit", "createSoloExit")
    doc.events["soloExit"] = [{"op": "action", "action": "createSoloExit"}]
    doc.events["soloNext"] = [{"op": "if", "condition": _and(solo, has_selection), "then": [
        {"op": "if", "condition": rules, "then": [{"op": "action", "action": "createStart"}],
         "else": [{"op": "setState", "values": {"create.soloRules": True}},
                  {"op": "focus", "control": "solo-timelimit"}]}]}]
    for name, event, x, title in (("back", "onBack", 59, caption(3)), ("exit", "soloExit", 255, solo_label(3)),
                                  ("next", "soloNext", 455, solo_label(2))):
        bounds = (x, 444, 130, 24)
        button("solo-"+name, event, bounds, bounds, title, enabled=has_selection if name == "next" else None)
    quick = group("solo-settings", {**FULL, "display": keyword("none")}, nodes)
    doc.bind("solo-settings.show", "solo-settings", "display", _sel(solo, "block", "none"))
    panel = group("host-panel", {**absolute(top=0, width=960, height=720), "left": length(50, "%"),
                  "margin-left": length(-480), "background-color": colour([0, 0, 0, 1])}, [*shared, host, quick, preview, maps])
    return group("host-screen", {**FULL, "display": keyword("none"), "background-color": colour([0, 0, 0, 1])}, [panel])


def _subpage_frame(doc: Document, stage: dict, back_bar: dict, overlays: list, activate: list) -> dict:
    """Full-bleed widescreen-aware Create Server sub-page frame preserving
    exact Multiplayer -> Create Server -> Multiplayer transition choreography."""
    from retained_join_game import _f
    from retained_saves import BACKING_ALPHA

    panel = group("create-panel", {**absolute(left=0, top=0, right=0, bottom=0), "opacity": number(1)}, [stage, back_bar])
    content = group("content", {**absolute(left=0, top=0, right=0, bottom=0), "transform": transform(), "opacity": number(1)}, [panel])

    canvas_titles = {**absolute(top=0, width=CANVAS_W, height=720), "left": length(50, "%"), "margin-left": length(-CANVAS_W / 2)}
    titles = group("titles", {**canvas_titles, "pointer-events": keyword("none")}, [
        group("crumb-clip", {**absolute(left=U * CRUMB_SLOT[0], top=0, width=U * CRUMB_SPAN, height=U * 40), "overflow": keyword("hidden")}, [
            label("crumb", "#str_200002", {**absolute(left=0, top=U * TITLE_SLOT[1], width=U * PAGE_TITLE_W, height=U * PAGE_TITLE_H),
                                           **typeface("marine", 18, U * PAGE_TITLE_H, [1, 1, 1, 0.4]), "white-space": keyword("nowrap"),
                                           "transform": crumb_transform()})]),
        page_title("title", "#str_200026", *SUBPAGE_SLOT),
    ])
    from build_retained_screens import fixed_text
    fixed_text(doc, titles)

    bands = framing_bands("band")
    page_top, sub_top = transform(*TOP_TO_PAGE), transform(*TOP_TO_SUBPAGE)
    bands[0]["properties"]["transform"] = sub_top
    bands[1]["properties"]["transform"] = transform(*BOTTOM_TO_PAGE)
    for drawn in bands[1].get("paths", []):
        for command in drawn["commands"]:
            for pt in command.get("points", []):
                if isinstance(pt[1], (int, float)):
                    pt[1] = {"fraction": 1, "dp": round(pt[1] - 720, 4)}

    backing_node = backing("create-backing")
    backing_node["properties"] = {**FULL, "opacity": number(1), "pointer-events": keyword("none")}
    backing_node["paths"] = [path("shade", [(0, 0), (_f(1), 0), (_f(1), _f(1)), (0, _f(1))],
                                  fill=solid([0, 0, 0, BACKING_ALPHA]))]

    identity, swept_left = transform(), transform(-640 * U, 0)
    white = lambda alpha: colour([1, 1, 1, alpha])  # noqa: E731
    fits = crumb_fits("#str_200002")
    variants = [("", CRUMB_SCALE)] + [(f"-{language}", fit) for language, fit in fits.items()]
    doc.timelines.add("arrive", 150, [
        track("content", "opacity", [(0, number(1)), (1, number(1)), (150, number(1))]),
        track("content", "transform", [(0, identity), (1, identity), (150, identity)]),
        track("create-panel", "opacity", [(0, number(0)), (1, number(0)), (150, number(1))]),
        track("create-backing", "opacity", [(0, number(0)), (1, number(0)), (150, number(1))]),
        track("title", "color", [(0, white(0.5)), (1, white(0.5)), (150, white(0.5))]),
    ])
    doc.timelines.add("rest", 1, [
        track("band-top", "transform", [(0, sub_top), (1, sub_top)]),
        track("content", "transform", [(0, identity), (1, identity)]),
        track("content", "opacity", [(0, number(1)), (1, number(1))]),
        track("create-panel", "opacity", [(0, number(0)), (1, number(0))]),
        track("create-backing", "opacity", [(0, number(0)), (1, number(0))]),
        track("title", "color", [(0, white(0.5)), (1, white(0.5))]),
        track("crumb", "color", [(0, white(0.4)), (1, white(0.4))]),
        track("crumb-clip", "width", [(0, length(U * CRUMB_SPAN)), (1, length(U * CRUMB_SPAN))]),
    ])
    doc.timelines.add("subpageLeave", 300, [
        track("title", "color", [(0, white(0)), (1, white(0)), (300, white(0))]),
        track("create-panel", "opacity", [(0, number(1)), (250, number(0)), (300, number(0))]),
        track("create-backing", "opacity", [(0, number(1)), (250, number(0)), (300, number(0))]),
        track("content", "transform", [(0, identity), (300, swept_left)]),
        track("band-top", "transform", [(0, sub_top, ACCEL), (300, page_top)]),
        track("crumb", "color", [(0, white(0.4)), (150, white(0.4)), (300, white(0.5))]),
        track("crumb-clip", "width", [(0, length(U * CRUMB_SPAN)), (150, length(U * CRUMB_SPAN)),
                                      (151, length(U * PAGE_TITLE_W)), (300, length(U * PAGE_TITLE_W))]),
    ])
    for suffix, scale in variants:
        doc.timelines.add(f"crumbRest{suffix}", 1, [track("crumb", "transform", [(0, crumb_transform(scale)), (1, crumb_transform(scale))])])
        doc.timelines.add(f"crumbLeave{suffix}", 300, [
            track("crumb", "transform", [(0, crumb_transform(scale)), (150, crumb_transform(scale)), (300, identity)])])
    doc.events["onActivate"] = [{"op": "playTimeline", "timeline": "arrive"}, *by_language(doc, "crumbRest", fits), *activate]
    doc.events["onDeactivate"] = [{"op": "playTimeline", "timeline": "rest"}, *by_language(doc, "crumbRest", fits)]
    doc.events["subpageLeave"] = [{"op": "playTimeline", "timeline": "subpageLeave"}, *by_language(doc, "crumbLeave", fits)]

    from retained_mp_menus import dedupe_symbols
    from retained_join_game import _and, _ne, _not, _or, _s, _sel
    doc.state["create.extended"] = {"type": "boolean", "initial": False}
    doc.state["create.solo"] = {"type": "boolean", "initial": False}
    doc.state["create.soloRules"] = {"type": "boolean", "initial": False}
    solo = _s("create.solo")
    classic = _and(_s("create.draft.numeric"), _ne(_s("create.host.label0"), ""))
    visible = _or(solo, _and(classic, _not(_s("create.extended"))))
    host = _classic_host(doc, visible)
    doc.events["hostExtended"] = [{"op": "setState", "values": {"create.extended": True}},
                                  {"op": "focus", "control": "create_start"}]
    doc.events["onBack"] = [{"op": "if", "condition": _and(classic, _s("create.extended")),
                             "then": [{"op": "setState", "values": {"create.extended": False}},
                                      {"op": "focus", "control": "host-view"}], "else": doc.events["onBack"]}]
    doc.events["onBack"] = [{"op": "if", "condition": solo, "then": [
        {"op": "if", "condition": _s("create.soloRules"), "then": [
            {"op": "setState", "values": {"create.soloRules": False}},
            {"op": "focus", "control": "solo-mode"}], "else": [{"op": "action", "action": "back"}]}],
        "else": doc.events["onBack"]}]
    doc.events["onActivate"].append({"op": "if", "condition": solo, "then": [
        {"op": "setState", "values": {"create.soloRules": False}}, {"op": "focus", "control": "solo-mode"}]})
    doc.events["onDeactivate"].append({"op": "setState", "values": {"create.extended": False, "create.soloRules": False}})
    doc.bind("host-screen.visible", "host-screen", "display", _sel(visible, "block", "none"))
    stock = [*lit_field("field", 0.7), backing_node, *bands, content, titles]
    for node in stock:
        ident = node["id"]
        props = node["properties"]
        props.setdefault("display", keyword("block"))
        doc.bind(ident+".stock", ident, "display", _sel(visible, "none", "block"))
    result = doc.build(group("screen", {**FULL, "background-color": colour([0, 0, 0, 1])}, [
        *stock, host, *overlays,
    ]))
    result["canvas"]["minWidth"] = 960
    return dedupe_symbols(result)


def create_server_document() -> dict:
    """Modernized widescreen-aware Create Server sub-page:
    - Left: Visual Map Picker & Launch Briefing (hero selected-map banner with
      live Game Type / Players / Limits / Preset telemetry pills, inline Map
      Search, Compact List / Graphical Map Tiles switcher, and responsive
      multi-column Graphical Map Tile Grid).
    - Right: Ergonomic tabbed Match Configuration (MATCH / RULES / MODIFIERS /
      SERVER) over a pinned non-wordy Launch Footer (Reset icon, Ban List icon,
      concise 1-word START button).
    - Adapts seamlessly across 4:3, 16:10, 16:9, 21:9, 32:9, portrait (< 1:1),
      VR (view.variant=="vr"), and 150%/200% text scale."""
    from build_retained_screens import ASPECT_STATE, LARGER, RAIL_CARD, fixed_text, text_source, variant_is, walk_nodes
    from retained_join_game import _f, chamfer_outline

    check_create_fits()
    doc = Document("openq4.createserver")
    text_source(doc)
    doc.session("back", "createBack")
    doc.session("createMap", "createMap")
    doc.session("createStart", "createStart")
    doc.session("createName", "createName")
    doc.session("createRevert", "createRevert")
    doc.session("createResetDefaults", "createResetDefaults")
    doc.session("mapsNewer", "createMapsNewer")
    doc.session("mapsOlder", "createMapsOlder")
    _cycle_state_and_actions(doc)
    doc.events["onBack"] = [{"op": "action", "action": "back"}]
    doc.state.update({
        ASPECT_STATE: {"type": "number", "initial": 1.7778, "view": "aspect"},
        "create.map_view": {"type": "number", "initial": 1, "cvar": "ui_createMapView"},
        "create.gametype": {"type": "number", "initial": 0},
        "create.map_count": {"type": "number", "initial": 0},
        "create.map_total": {"type": "number", "initial": 0},
        "create.map_first": {"type": "number", "initial": 0},
        "create.map_selected": {"type": "number", "initial": -1},
        "create.pick": {"type": "number", "initial": -1},
        "create.shot": {"type": "string", "initial": ""},
        "create.movie": {"type": "string", "initial": ""},
        "create.selected_name": {"type": "string", "initial": ""},
        "create.selected_path": {"type": "string", "initial": ""},
        "create.summary_mode": {"type": "string", "initial": ""},
        "create.summary_players": {"type": "string", "initial": ""},
        "create.summary_limits": {"type": "string", "initial": ""},
        "create.summary_preset": {"type": "string", "initial": ""},
        "create.name": {"type": "string", "initial": ""},
        "create.revert": {"type": "string", "initial": ""},
        "create.any_modified": {"type": "boolean", "initial": False},
    })

    aspect = {"state": ASPECT_STATE}
    portrait = {"op": "<", "args": [aspect, 1.0]}
    ultrawide = {"op": ">=", "args": [aspect, 2.0]}
    narrow_land = {"op": "&&", "args": [{"op": ">=", "args": [aspect, 1.0]}, {"op": "<", "args": [aspect, 1.45]}]}
    vr_cond = variant_is(doc, "vr")
    is_tile = {"op": "!=", "args": [{"state": "create.map_view"}, 0]}
    tile_3col = {"op": "&&", "args": [
        {"op": "||", "args": [ultrawide, portrait]},
        {"op": "&&", "args": [{"op": "!", "args": [vr_cond]}, {"op": "!", "args": [LARGER]}]},
    ]}
    modal_open = {"op": "||", "args": [
        {"op": "||", "args": [{"state": "banModal.visible"}, {"state": "resetModal.visible"}]},
        {"op": "||", "args": [{"state": "cycleStepModal.visible"},
                              {"op": "||", "args": [{"state": "cycleSaveModal.visible"}, {"state": "cycleDeleteModal.visible"}]}]},
    ]}
    modal_open = {"op": "||", "args": [modal_open, {"op": "||", "args": [{"state": "quickBots.visible"}, {"state": "advanced.visible"}]}]}

    # --- Left Pane: Hero Map Briefing + Inline Map Search + Graphical Map Gallery ---
    hero = _hero_map_card(doc, portrait, vr_cond)
    map_bar = _map_search_bar(doc, vr_cond)

    def map_pager(ident: str, key: str, action: str, shown: dict) -> dict:
        bg = vector(f"{ident}-bg", {**FULL, "opacity": number(0.7), "pointer-events": keyword("none")}, [
            path("p", chamfer_outline(cut_tl=6.0), fill=solid([0.05, 0.07, 0.05, 0.85]),
                 stroke=stroke(solid(rgb(OLIVE, 0.55)), 1.0)),
        ])
        lbl = label(f"{ident}-label", key, {
            "position": keyword("relative"), "display": keyword("block"),
            **typeface("marine", 14.0, 26, [1, 1, 1, 0.86]), "white-space": keyword("nowrap"),
            "pointer-events": keyword("none"),
        })
        ids = doc.states(ident, {
            "default": [(f"{ident}-bg", "opacity", number(0.7)), (f"{ident}-label", "color", colour([1, 1, 1, 0.86]))],
            "hover": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-label", "color", colour(rgb(ORANGE)))],
            "focus": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-label", "color", colour(rgb(ORANGE)))],
            "pressed": [(f"{ident}-bg", "opacity", number(1)), (f"{ident}-label", "color", colour([1, 1, 1, 1]))],
            "disabled": [(f"{ident}-bg", "opacity", number(0.3)), (f"{ident}-label", "color", colour([1, 1, 1, 0.35]))],
        })
        node = group(ident, {
            "position": keyword("relative"), "display": keyword("none"), "flex-direction": keyword("row"),
            "align-items": keyword("center"), "justify-content": keyword("center"),
            "width": length(100, "%"), "height": length(30), "margin-bottom": length(4), "flex-shrink": number(0),
        }, [bg, lbl], control={"role": "button", "label": key, "action": action, "states": ids})
        doc.bind(f"{ident}.display", ident, "display", {"op": "select", "args": [shown, "flex", "none"]})
        return node

    newer = map_pager("maps-newer", "#str_231127", "mapsNewer", {"op": ">", "args": [{"state": "create.map_first"}, 0]})
    older = map_pager("maps-older", "#str_231128", "mapsOlder",
                      {"op": "<", "args": [{"op": "+", "args": [{"state": "create.map_first"}, MAP_ROWS]}, {"state": "create.map_count"}]})
    map_items = [_adaptive_map_card(doc, index, is_tile, tile_3col, portrait, narrow_land, vr_cond) for index in range(MAP_ROWS)]
    maps_col = group("maps-column", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "flex-wrap": keyword("wrap"),
        "width": length(100, "%"), "box-sizing": keyword("border-box"),
    }, [newer, *map_items, older])
    doc.bind("maps-column.flex-direction", "maps-column", "flex-direction", {"op": "select", "args": [is_tile, "row", "column"]})
    doc.bind("maps-column.flex-wrap", "maps-column", "flex-wrap", {"op": "select", "args": [is_tile, "wrap", "nowrap"]})

    # Empty map search state
    clear_bg = vector("maps_clear_search-bg", {**FULL, "opacity": number(0.8), "pointer-events": keyword("none")}, [
        path("p", chamfer_outline(cut_bl=8.0), fill=solid(rgb(OLIVE, 0.36)), stroke=stroke(solid(rgb(ORANGE, 0.8)), 1.2)),
    ])
    clear_lbl = label("maps_clear_search-label", "#str_234284", {
        "position": keyword("relative"), "display": keyword("block"),
        **typeface("marine", 14.0, 24, [1, 1, 1, 0.92]), "white-space": keyword("nowrap"),
        "pointer-events": keyword("none"),
    })
    clear_ids = doc.states("maps_clear_search", {
        "default": [("maps_clear_search-bg", "opacity", number(0.8)), ("maps_clear_search-label", "color", colour([1, 1, 1, 0.92]))],
        "hover": [("maps_clear_search-bg", "opacity", number(1)), ("maps_clear_search-label", "color", colour(rgb(ORANGE)))],
        "focus": [("maps_clear_search-bg", "opacity", number(1)), ("maps_clear_search-label", "color", colour(rgb(ORANGE)))],
        "pressed": [("maps_clear_search-bg", "opacity", number(1)), ("maps_clear_search-label", "color", colour([1, 1, 1, 1]))],
        "disabled": [("maps_clear_search-bg", "opacity", number(0.3)), ("maps_clear_search-label", "color", colour([1, 1, 1, 0.35]))],
    })
    clear_search_btn = group("maps_clear_search", {
        "position": keyword("relative"), "display": keyword("none"), "flex-direction": keyword("row"),
        "align-items": keyword("center"), "justify-content": keyword("center"),
        "height": length(34), "padding-left": length(18), "padding-right": length(18), "margin-top": length(10),
    }, [clear_bg, clear_lbl], control={"role": "button", "label": "#str_234284", "action": "createMapSearchClear", "states": clear_ids})
    doc.bind("maps_clear_search.display", "maps_clear_search", "display",
             {"op": "select", "args": [{"op": "!=", "args": [{"state": "create.map_search"}, ""]}, "flex", "none"]})
    maps_empty = group("maps-empty", {
        **FULL, "display": keyword("none"), "flex-direction": keyword("column"),
        "align-items": keyword("center"), "justify-content": keyword("center"), "padding-left": length(16), "padding-right": length(16),
    }, [
        label("maps-empty-text", "#str_234283", {
            "position": keyword("relative"), "display": keyword("block"),
            **typeface("lowpixel", 15.0, 20, [1, 1, 1, 0.65]), "text-align": keyword("center"),
        }),
        clear_search_btn,
    ])
    doc.bind("maps-empty.display", "maps-empty", "display",
             {"op": "select", "args": [{"op": "==", "args": [{"state": "create.map_count"}, 0]}, "flex", "none"]})

    maps_viewport = group("maps-list", {
        "position": keyword("relative"), "display": keyword("block"),
        "flex-grow": number(1), "min-width": length(0), "height": length(100, "%"), "overflow": keyword("auto"),
    }, [maps_col])
    maps_scroll = objectives_scrollbar(doc, "maps_scroll", "maps-list", OLIVE, ORANGE, 0, 0, 100,
                                       line_step=44.0, key="#str_200050")
    maps_scroll["properties"] = {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(12), "height": length(100, "%"), "margin-left": length(2), "flex-shrink": number(0),
    }
    maps_list_shell = group("maps-list-shell", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "flex-grow": number(1), "min-height": length(0), "width": length(100, "%"),
    }, [maps_viewport, maps_scroll, maps_empty])

    maps_pane = group("create-maps-pane", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "flex-grow": number(1), "flex-shrink": number(1), "min-width": length(0), "min-height": length(0),
        "width": length(100, "%"), "height": length(100, "%"), "max-height": length(1000),
        "margin-right": length(12), "margin-bottom": length(0), "overflow": keyword("hidden"),
    }, [hero, map_bar, maps_list_shell])
    doc.bind("layout.maps-pane.flex-grow", "create-maps-pane", "flex-grow", {"op": "select", "args": [portrait, 0, 1]})
    doc.bind("layout.maps-pane.flex-shrink", "create-maps-pane", "flex-shrink", {"op": "select", "args": [portrait, 0, 1]})
    doc.bind("layout.maps-pane.max-height", "create-maps-pane", "max-height", {"op": "select", "args": [portrait, 460.0, 1000.0]})
    doc.bind("layout.maps-pane.margin-right", "create-maps-pane", "margin-right", {"op": "select", "args": [portrait, 0.0, 12.0]})
    doc.bind("layout.maps-pane.margin-bottom", "create-maps-pane", "margin-bottom", {"op": "select", "args": [portrait, 12.0, 0.0]})

    # --- Right Pane: Tabbed Match Configuration + Map Cycle Builder + Pinned Launch Footer ---
    options_w = U * OPTIONS[2]
    strip, column, options_scroll = settings_tabs(doc, options_w, U * VALUE_X, U * ROW_PITCH, modal_open)
    on_settings = {"op": "<", "args": [{"state": "create.tab"}, len(CREATE_TABS)]}
    tabs = group("create-tabs", {
        "position": keyword("relative"), "display": keyword("block"),
        "width": length(options_w), "height": length(U * (OPTIONS[1] - TABS_TOP)), "flex-shrink": number(0),
    }, strip)
    doc.bind("create-tabs.display", "create-tabs", "display", {"op": "select", "args": [on_settings, "block", "none"]})
    options_wrap = group("create-options-wrap", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "flex-grow": number(1), "min-height": length(0), "width": length(options_w + 14), "overflow": keyword("hidden"),
    }, [column, options_scroll])
    doc.bind("create-options-wrap.display", "create-options-wrap", "display", {"op": "select", "args": [on_settings, "flex", "none"]})
    cycle_panel, cycle_fixed = _cycle_builder_panel(doc, options_w, vr_cond)
    footer = _launch_footer(doc, vr_cond)

    settings_frame = vector("create-settings-frame", {**FULL, "pointer-events": keyword("none")}, [
        path("bg", chamfer_outline(cut_tr=10.0, cut_bl=12.0), fill=solid([0.03, 0.042, 0.028, 0.82])),
        path("rail", chamfer_outline(cut_tr=10.0, cut_bl=12.0, inset=0.6), stroke=stroke(solid(rgb(RAIL_CARD, 0.52)), 1.0)),
    ])
    settings_inner = group("create-settings-inner", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "align-items": keyword("center"), "width": length(100, "%"), "flex-grow": number(1), "min-height": length(0),
        "padding-left": length(10), "padding-right": length(10), "padding-top": length(8), "padding-bottom": length(4),
        "box-sizing": keyword("border-box"), "overflow": keyword("hidden"),
    }, [tabs, options_wrap, cycle_panel, footer])

    settings_pane = group("create-settings-pane", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "width": length(100, "%"), "max-width": length(options_w + 34),
        "flex-grow": number(0), "flex-shrink": number(0), "min-height": length(0), "overflow": keyword("hidden"),
    }, [settings_frame, settings_inner])
    doc.bind("layout.settings-pane.max-width", "create-settings-pane", "max-width",
             {"op": "select", "args": [portrait, 1000.0, options_w + 34]})
    doc.bind("layout.settings-pane.flex-grow", "create-settings-pane", "flex-grow",
             {"op": "select", "args": [portrait, 1, 0]})
    doc.bind("layout.settings-pane.flex-shrink", "create-settings-pane", "flex-shrink",
             {"op": "select", "args": [portrait, 1, 0]})

    workspace = group("create-workspace", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("row"),
        "align-items": keyword("stretch"),
        "flex-grow": number(1), "min-height": length(0), "width": length(100, "%"), "overflow": keyword("hidden"),
    }, [maps_pane, settings_pane])
    doc.bind("layout.workspace.flex-direction", "create-workspace", "flex-direction",
             {"op": "select", "args": [portrait, "column", "row"]})

    shell = group("create-shell", {
        "position": keyword("relative"), "display": keyword("flex"), "flex-direction": keyword("column"),
        "width": length(100, "%"), "max-width": length(1400), "height": length(100, "%"),
        "margin-left": keyword("auto"), "margin-right": keyword("auto"),
        "padding-left": length(16), "padding-right": length(16), "box-sizing": keyword("border-box"),
        "overflow": keyword("hidden"),
    }, [workspace])
    doc.bind("layout.shell.padding-left", "create-shell", "padding-left",
             {"op": "select", "args": [{"op": "||", "args": [portrait, narrow_land]}, 10.0, 16.0]})
    doc.bind("layout.shell.padding-right", "create-shell", "padding-right",
             {"op": "select", "args": [{"op": "||", "args": [portrait, narrow_land]}, 10.0, 16.0]})

    stage = group("create-stage", {
        **absolute(left=0, top=64, right=0, bottom=56), "display": keyword("flex"), "flex-direction": keyword("column"),
        "overflow": keyword("hidden"),
    }, [shell])

    # Controller View button toggles Map List <-> Graphical Map Grid (guarded against modals)
    doc.events["onViewButton"] = [{"op": "if", "condition": {"op": "!", "args": [modal_open]}, "then": [
        {"op": "if", "condition": is_tile,
         "then": [{"op": "action", "action": "createMapViewList"}],
         "else": [{"op": "action", "action": "createMapViewTiles"}]}]}]

    # Prompt bar anchored flush to the bottom band at all aspect ratios
    back = page_prompts(doc, "create_back", action="back", in_canvas=False)
    back["properties"].pop("top", None)
    back["properties"]["bottom"] = length(13.5)

    # Modals: Reset to Defaults confirmation & Player Ban List
    reset_modal = confirmation(doc, "resetModal", "#str_233993", "#str_233994", None, yes_event="resetDefaultsConfirmed")
    doc.events["resetDefaultsConfirmed"] = [
        {"op": "call", "event": "resetModalHide"},
        {"op": "action", "action": "createResetDefaults"},
    ]
    doc.events["resetModalHidden"].append({
        "op": "if",
        "condition": {"op": "!", "args": [{"state": "create.any_modified"}]},
        "then": [{"op": "focus", "control": "create_start"}],
    })
    bans = ban_list_modal(doc)
    ban_nodes = {node["id"]: node for node in walk_nodes(bans)}
    grow_rows(doc, ban_nodes["ban-column"])
    for ident in ("ban-head-name", "ban-head-guid"):
        fixed_text(doc, ban_nodes[ident])
    cycle_modals, cycle_modal_fixed = _cycle_modals(doc, vr_cond)

    # Furniture keeps its size at 150%/200% text while setting rows & map list rows reflow cleanly.
    for node in (hero, map_bar, maps_scroll, options_scroll, tabs, footer, maps_empty, *cycle_fixed, *cycle_modal_fixed):
        fixed_text(doc, node)

    activate = [{"op": "setState", "values": {"create.tab": 0, "quickBots.visible": False, "advanced.visible": False}},
                {"op": "focus", "control": "create_start"}]
    return _subpage_frame(doc, stage, back, [bans, reset_modal, *cycle_modals, arena_popup(doc), arena_popup(doc, advanced=True),
                                               arena_popup(doc, advanced=True, outcast=True)], activate=activate)
