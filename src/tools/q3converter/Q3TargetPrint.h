#pragma once

namespace q3converter {
// The three retail Siege maps share references, including the two team
// announcements. Keep slots independent of archive, map and spawn order.
inline constexpr int		 academyTargetBase	 = 91150000;
inline constexpr const char *academyTargetKeys[] = {
	"DESE_PRINT_1",	 "DESE_PRINT_2",  "DESE_PRINT_3",  "DESE_PRINT_4",	"DESE_PRINT_5",	 "DESE_PRINT_6",
	"DESE_PRINT_7",	 "DESE_PRINT_8",  "DESE_PRINT_9",  "DESE_PRINT_10", "DESE_PRINT_11", "HOTH_PRINT_1",
	"HOTH_PRINT_2",	 "HOTH_PRINT_3",  "HOTH_PRINT_4",  "HOTH_PRINT_5",	"HOTH_PRINT_6",	 "HOTH_PRINT_7",
	"HOTH_PRINT_8",	 "KORR_ADVANCE",  "KORR_PUSHBACK", "KORR_PRINT_1",	"KORR_PRINT_2",	 "KORR_PRINT_3",
	"KORR_PRINT_4",	 "KORR_PRINT_5",  "KORR_PRINT_6",  "KORR_PRINT_7",	"KORR_PRINT_8",	 "KORR_PRINT_9",
	"KORR_PRINT_10", "KORR_PRINT_11", "KORR_PRINT_12", "KORR_PRINT_13", "KORR_PRINT_14", "KORR_PRINT_15",
	"KORR_PRINT_16", "KORR_PRINT_17", "KORR_PRINT_18", "KORR_PRINT_19", "KORR_PRINT_20", "KORR_PRINT_21",
	"KORR_PRINT_22", "KORR_PRINT_23", "KORR_PRINT_24", "KORR_PRINT_25" };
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
