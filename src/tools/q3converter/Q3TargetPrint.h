// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {
// The three retail Siege maps share references, including the two team
// announcements. Keep slots independent of archive, map and spawn order.
inline constexpr int		 academyTargetBase	 = 91150000;
inline constexpr const char *academyTargetKeys[] = {
	"DESE_PRINT_1", "DESE_PRINT_2", "DESE_PRINT_3", "DESE_PRINT_4", "DESE_PRINT_5", "DESE_PRINT_6", "DESE_PRINT_7",
	"DESE_PRINT_8", "DESE_PRINT_9", "DESE_PRINT_10", "DESE_PRINT_11", "HOTH_PRINT_1", "HOTH_PRINT_2", "HOTH_PRINT_3",
	"HOTH_PRINT_4", "HOTH_PRINT_5", "HOTH_PRINT_6", "HOTH_PRINT_7", "HOTH_PRINT_8", "KORR_ADVANCE", "KORR_PUSHBACK",
	"KORR_PRINT_1", "KORR_PRINT_2", "KORR_PRINT_3", "KORR_PRINT_4", "KORR_PRINT_5", "KORR_PRINT_6", "KORR_PRINT_7",
	"KORR_PRINT_8", "KORR_PRINT_9", "KORR_PRINT_10", "KORR_PRINT_11", "KORR_PRINT_12", "KORR_PRINT_13", "KORR_PRINT_14",
	"KORR_PRINT_15", "KORR_PRINT_16", "KORR_PRINT_17", "KORR_PRINT_18", "KORR_PRINT_19", "KORR_PRINT_20",
	"KORR_PRINT_21", "KORR_PRINT_22", "KORR_PRINT_23", "KORR_PRINT_24", "KORR_PRINT_25",
	// Keep the original notice slots stable when adding team locations.
	"DESE_LOC_1", "DESE_LOC_2", "DESE_LOC_3", "DESE_LOC_4", "DESE_LOC_5", "DESE_LOC_6", "DESE_LOC_7", "DESE_LOC_8",
	"DESE_LOC_9", "DESE_LOC_10", "DESE_LOC_11", "DESE_LOC_12", "DESE_LOC_13", "HOTH_LOC_1", "HOTH_LOC_2", "HOTH_LOC_3",
	"HOTH_LOC_4", "HOTH_LOC_5", "HOTH_LOC_6", "HOTH_LOC_7", "HOTH_LOC_8", "HOTH_LOC_9", "HOTH_LOC_10", "HOTH_LOC_11",
	"HOTH_LOC_12", "KORR_LOC_1", "KORR_LOC_2", "KORR_LOC_3", "KORR_LOC_4", "KORR_LOC_5", "KORR_LOC_6", "KORR_LOC_7",
	"KORR_LOC_8", "KORR_LOC_9", "KORR_LOC_10",
	// Team-specific objective and round messages from the Siege profiles.
	"3_KOR_DS_LOST", "3_KOR_DS_WON", "3_KOR_LS_LOST", "3_KOR_LS_OBJ1_COMP_TEAM1", "3_KOR_LS_OBJ1_COMP_TEAM2",
	"3_KOR_LS_OBJ2_COMP_TEAM1", "3_KOR_LS_OBJ2_COMP_TEAM2", "3_KOR_LS_OBJ3_COMP_TEAM1", "3_KOR_LS_OBJ3_COMP_TEAM2",
	"3_KOR_LS_OBJ4_COMP_TEAM1", "3_KOR_LS_OBJ4_COMP_TEAM2", "3_KOR_LS_OBJ5_COMP_TEAM1", "3_KOR_LS_OBJ6_COMP_TEAM1",
	"3_KOR_LS_OBJ6_COMP_TEAM2", "3_KOR_LS_WON", "DESE_FINAL_REB_LOSE", "DESE_MERCWIN_REBLOSE", "DESE_MERC_WINROUND",
	"DESE_OBJ_1_FINAL", "DESE_OBJ_2_FINAL", "DESE_OBJ_3_FINAL_MERC", "DESE_OBJ_3_FINAL_REB", "DESE_OBJ_4_FINAL",
	"DESE_OBJ_5_FINAL", "DESE_OBJ_REB_WIN", "HOTH_IMP_LOSE_FINAL", "HOTH_IMP_WIN_FINAL", "HOTH_OBJ_1_FINAL",
	"HOTH_OBJ_2_IMP_FINAL", "HOTH_OBJ_2_REB_FINAL", "HOTH_OBJ_3_IMP_FINAL", "HOTH_OBJ_3_REB_FINAL",
	"HOTH_OBJ_4_IMP_FINAL", "HOTH_OBJ_4_REB_FINAL", "HOTH_OBJ_5_FINAL", "HOTH_REBELS_FAILED_MISSION",
	"HOTH_REBELS_WIN_MISSION", "HOTH_REBEL_OBJ_1_WIN" };
inline constexpr int academyTargetCount = sizeof( academyTargetKeys ) / sizeof( academyTargetKeys[ 0 ] );

inline int AcademyTargetString( const char *message ) {
	// Use_Target_Print issues cps for a single leading @. The doubled
	// prefix follows the ordinary cp path and must remain literal here.
	if ( idStr::Icmpn( message, "@SIEGE_", 7 ) ) {
		return 0;
	}
	for ( int i = 0; i < academyTargetCount; ++i ) {
		if ( !idStr::Icmp( message + 7, academyTargetKeys[ i ] ) ) {
			return academyTargetBase + i;
		}
	}
	return 0;
}
} // namespace q3converter
