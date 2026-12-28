// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Academy PM_ForceUsingSaberAnim checks the actual torso clip, including
// acrobatics with no active saber move. Its list is intentionally asymmetric.
inline bool ForceUsingSaberAnimJK3( const char *clip ) {
	static const char *const poses[] = { "BOTH_JUMPFLIPSLASHDOWN1",
										 "BOTH_JUMPFLIPSTABDOWN",
										 "BOTH_FORCELEAP2_T__B_",
										 "BOTH_JUMPATTACK6",
										 "BOTH_JUMPATTACK7",
										 "BOTH_FORCELONGLEAP_START",
										 "BOTH_FORCELONGLEAP_ATTACK",
										 "BOTH_FORCEWALLRUNFLIP_START",
										 "BOTH_FORCEWALLRUNFLIP_END",
										 "BOTH_FORCEWALLRUNFLIP_ALT",
										 "BOTH_FORCEWALLREBOUND_FORWARD",
										 "BOTH_FORCEWALLREBOUND_LEFT",
										 "BOTH_FORCEWALLREBOUND_BACK",
										 "BOTH_FORCEWALLREBOUND_RIGHT",
										 "BOTH_FLIP_ATTACK7",
										 "BOTH_FLIP_HOLD7",
										 "BOTH_FLIP_LAND",
										 "BOTH_PULL_IMPALE_STAB",
										 "BOTH_PULL_IMPALE_SWING",
										 "BOTH_A6_SABERPROTECT",
										 "BOTH_A7_SOULCAL",
										 "BOTH_A1_SPECIAL",
										 "BOTH_A2_SPECIAL",
										 "BOTH_A3_SPECIAL",
										 "BOTH_ARIAL_LEFT",
										 "BOTH_ARIAL_RIGHT",
										 "BOTH_CARTWHEEL_LEFT",
										 "BOTH_CARTWHEEL_RIGHT",
										 "BOTH_FLIP_LEFT",
										 "BOTH_FLIP_BACK1",
										 "BOTH_FLIP_BACK2",
										 "BOTH_FLIP_BACK3",
										 "BOTH_ALORA_FLIP_B",
										 "BOTH_BUTTERFLY_LEFT",
										 "BOTH_BUTTERFLY_RIGHT",
										 "BOTH_BUTTERFLY_FL1",
										 "BOTH_BUTTERFLY_FR1",
										 "BOTH_WALL_RUN_RIGHT",
										 "BOTH_WALL_RUN_RIGHT_FLIP",
										 "BOTH_WALL_RUN_RIGHT_STOP",
										 "BOTH_WALL_RUN_LEFT",
										 "BOTH_WALL_RUN_LEFT_FLIP",
										 "BOTH_WALL_RUN_LEFT_STOP",
										 "BOTH_WALL_FLIP_RIGHT",
										 "BOTH_WALL_FLIP_LEFT",
										 "BOTH_FORCEJUMP1",
										 "BOTH_FORCEINAIR1",
										 "BOTH_FORCELAND1",
										 "BOTH_FORCEJUMPBACK1",
										 "BOTH_FORCEINAIRBACK1",
										 "BOTH_FORCELANDBACK1",
										 "BOTH_FORCEJUMPLEFT1",
										 "BOTH_FORCEINAIRLEFT1",
										 "BOTH_FORCELANDLEFT1",
										 "BOTH_FORCEJUMPRIGHT1",
										 "BOTH_FORCEINAIRRIGHT1",
										 "BOTH_FORCELANDRIGHT1",
										 "BOTH_FLIP_F",
										 "BOTH_FLIP_B",
										 "BOTH_FLIP_L",
										 "BOTH_FLIP_R",
										 "BOTH_ALORA_FLIP_1",
										 "BOTH_ALORA_FLIP_2",
										 "BOTH_ALORA_FLIP_3",
										 "BOTH_DODGE_FL",
										 "BOTH_DODGE_FR",
										 "BOTH_DODGE_BL",
										 "BOTH_DODGE_BR",
										 "BOTH_DODGE_L",
										 "BOTH_DODGE_R",
										 "BOTH_DODGE_HOLD_FL",
										 "BOTH_DODGE_HOLD_FR",
										 "BOTH_DODGE_HOLD_BL",
										 "BOTH_DODGE_HOLD_BR",
										 "BOTH_DODGE_HOLD_L",
										 "BOTH_DODGE_HOLD_R",
										 "BOTH_FORCE_GETUP_F1",
										 "BOTH_FORCE_GETUP_F2",
										 "BOTH_FORCE_GETUP_B1",
										 "BOTH_FORCE_GETUP_B2",
										 "BOTH_FORCE_GETUP_B3",
										 "BOTH_FORCE_GETUP_B4",
										 "BOTH_FORCE_GETUP_B5",
										 "BOTH_FORCE_GETUP_B6",
										 "BOTH_GETUP_BROLL_B",
										 "BOTH_GETUP_BROLL_F",
										 "BOTH_GETUP_BROLL_L",
										 "BOTH_GETUP_BROLL_R",
										 "BOTH_GETUP_FROLL_B",
										 "BOTH_GETUP_FROLL_F",
										 "BOTH_GETUP_FROLL_L",
										 "BOTH_GETUP_FROLL_R",
										 "BOTH_WALL_FLIP_BACK1",
										 "BOTH_WALL_FLIP_BACK2",
										 "BOTH_SPIN1",
										 "BOTH_FJSS_TR_BL",
										 "BOTH_FJSS_TL_BR",
										 "BOTH_DEFLECTSLASH__R__L_FIN",
										 "BOTH_ARIAL_F1" };
	for ( const char *pose : poses ) {
		if ( !idStr::Icmp( pose, clip ) ) {
			return true;
		}
	}
	return false;
}

// Both sides of a super break prohibit activation even when the ordinary
// locked-animation timer has expired.
inline bool ForceSuperBreakJK3( const char *clip ) {
	if ( idStr::Icmpn( clip, "BOTH_LK_", 8 ) ) {
		return false;
	}
	static const char *const poses[] = {
		"BOTH_LK_S_DL_S_SB_1_L",  "BOTH_LK_S_DL_T_SB_1_L",	"BOTH_LK_S_ST_S_SB_1_L",  "BOTH_LK_S_ST_T_SB_1_L",
		"BOTH_LK_S_S_S_SB_1_L",	  "BOTH_LK_S_S_T_SB_1_L",	"BOTH_LK_DL_DL_S_SB_1_L", "BOTH_LK_DL_DL_T_SB_1_L",
		"BOTH_LK_DL_ST_S_SB_1_L", "BOTH_LK_DL_ST_T_SB_1_L", "BOTH_LK_DL_S_S_SB_1_L",  "BOTH_LK_DL_S_T_SB_1_L",
		"BOTH_LK_ST_DL_S_SB_1_L", "BOTH_LK_ST_DL_T_SB_1_L", "BOTH_LK_ST_ST_S_SB_1_L", "BOTH_LK_ST_ST_T_SB_1_L",
		"BOTH_LK_ST_S_S_SB_1_L",  "BOTH_LK_ST_S_T_SB_1_L",	"BOTH_LK_S_DL_S_SB_1_W",  "BOTH_LK_S_DL_T_SB_1_W",
		"BOTH_LK_S_ST_S_SB_1_W",  "BOTH_LK_S_ST_T_SB_1_W",	"BOTH_LK_S_S_S_SB_1_W",	  "BOTH_LK_S_S_T_SB_1_W",
		"BOTH_LK_DL_DL_S_SB_1_W", "BOTH_LK_DL_DL_T_SB_1_W", "BOTH_LK_DL_ST_S_SB_1_W", "BOTH_LK_DL_ST_T_SB_1_W",
		"BOTH_LK_DL_S_S_SB_1_W",  "BOTH_LK_DL_S_T_SB_1_W",	"BOTH_LK_ST_DL_S_SB_1_W", "BOTH_LK_ST_DL_T_SB_1_W",
		"BOTH_LK_ST_ST_S_SB_1_W", "BOTH_LK_ST_ST_T_SB_1_W", "BOTH_LK_ST_S_S_SB_1_W",  "BOTH_LK_ST_S_T_SB_1_W" };
	for ( const char *pose : poses ) {
		if ( !idStr::Icmp( pose, clip ) ) {
			return true;
		}
	}
	return false;
}

} // namespace jkx
