#pragma once

namespace jkx {
constexpr float PlumHeightMP( float z, float previous ) {
	return z >= previous - 20 && z <= previous + 20 ? z - 20 : z;
}

constexpr int PlumColorMP( int score ) {
	return score < 0	 ? 0xff1111
		   : score >= 50 ? 0xff00ff
		   : score >= 20 ? 0x0000ff
		   : score >= 10 ? 0xffff00
		   : score >= 2	 ? 0x00ff00
						 : 0xffffff;
}

constexpr int PlaceSuffixMP( int rank ) {
	return rank >= 11 && rank <= 13 ? 0 : rank % 10 <= 3 ? rank % 10 : 0;
}

// Q4 death notices identify weapon slots. The retail alt-fire, homing
// and Force causes cannot be reconstructed from a weapon slot.
constexpr const char *KillKeyMP( bool academy, int slot ) {
	switch ( slot ) {
		case 0:
			return "KILLED_BRYAR";
		case 1:
			return "KILLED_BLASTER";
		case 2:
			return "KILLED_SABER";
		case 3:
			return "KILLED_DISRUPTOR";
		case 4:
			return "KILLED_BOWCASTER";
		case 5:
			return "KILLED_REPEATER";
		case 6:
			return "KILLED_DEMP2";
		case 7:
			return "KILLED_FLECHETTE";
		case 8:
			return "KILLED_ROCKET";
		case 9:
			return "KILLED_THERMAL";
		case 10:
			return "KILLED_TRIPMINE";
		case 11:
			return "KILLED_DETPACK";
		case 12:
			return academy ? "KILLED_MELEE" : "KILLED_STUN";
		case 13:
			return academy ? "KILLED_BRYAR" : "KILLED_GENERIC";
		case 15:
			return academy ? "KILLED_STUN" : "KILLED_GENERIC";
		default:
			return "KILLED_GENERIC";
	}
}

constexpr const char *SuicideKeyMP( bool academy, int slot ) {
	if ( slot == 0 || slot == 1 || ( slot >= 3 && slot <= 5 ) || slot == 7 || ( academy && slot == 13 ) ) {
		return "SUICIDE_SHOT";
	}
	if ( ( slot >= 8 && slot <= 11 ) || ( academy && slot == 14 ) ) {
		return "SUICIDE_EXPLOSIVES";
	}
	return slot == 6 ? "SUICIDE_ELECTROCUTED" : "SUICIDE_GENERICDEATH";
}
}
