#pragma once

namespace jkx {

constexpr float CarriedFlagPitchMP( float pitch ) {
	return -pitch * 0.5f - 30.0f;
}

// EVENT_EQUIPMENT writes a short. The legacy fields use bits 0 through 10.
constexpr int invulnerableGearMP = 1 << 11;

enum arenaShell_t {
	shellLizard,
	shellBoon,
	shellLight,
	shellDark,
	shellProtection
};

constexpr int ArenaShellsMP( bool lizard, bool boon, bool light, bool dark, bool protection ) {
	return ( lizard ? 1 << shellLizard : 0 ) | ( boon ? 1 << shellBoon : 0 ) |
		   ( dark	 ? 1 << shellDark
			 : light ? 1 << shellLight
					 : 0 ) |
		   ( protection ? 1 << shellProtection : 0 );
}

constexpr float ArenaShellScaleMP( int shell, bool academy ) {
	return shell == shellProtection ? ( academy ? 1.0f : 1.4f ) : shell == shellLizard ? 1.4f : 2.0f;
}

}
