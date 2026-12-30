// Copyright (C) 2026 JKX
static bool JKXMenuActive( ) {
	return cvarSystem && !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" );
}

// Retained JKX documents use session operations, never arbitrary command text.
bool JKXSessionMenuCommand( const std::string &command ) {
	static const std::set<std::string> commands = { "jediHome",
													"campaignMenu",
													"multiplayerPanel",
													"createSoloExit",
													"joinExit",
													"createArenaButton",
													"createQuickEscape",
													"createDraft",
													"joinInfo",
													"joinInfoDone",
													"joinNewFavorite",
													"joinSaveFavorite",
													"joinCancelFavorite",
													"joinDataRate",
													"joinLookupOpen",
													"joinLookupSearch",
													"joinLookupPick",
													"joinLookupJoin",
													"joinLookupDone",
													"joinLookupEscape",
													"joinPasswordOpen",
													"joinPasswordDone",
													"joinPasswordCancel",
													"joinInfoEscape",
													"connectAbort",
													"jkControlItem",
													"jkPlayer",
													"jkMixer",
													"jkMods",
													"jkModPick",
													"jkModLoad",
													"jkDefaultsPage",
													"jkDefaultsNo",
													"jkOptions",
													"jkVideo",
													"jkApply",
													"jkApplyYes",
													"jkApplyNo",
													"jkKeep",
													"jkDiscard",
													"jkDriver",
													"jkDriverDone",
													"jkDriverEscape",
													"jkEax" };
	return JKXMenuActive( ) && commands.contains( command );
}

bool JKXSessionMenuValueCommand( const std::string &command ) {
	static const std::set<std::string> commands = {
		"jkSensitivity", "jkDeadZone", "jkGamma",	  "jkFilter",	  "jkHostMode", "jkJoinMode",
		"jkBot",		 "jkTeamSkin", "jkMoveStyle", "jkBladeColor", "jkQuality",	"jkShadow",
		"jkSun",		 "jkAA",	   "jkChoice46",  "jkLanguage",	  "jkVoice",	"jkFootsteps" };
	return JKXMenuActive( ) && commands.contains( command );
}
