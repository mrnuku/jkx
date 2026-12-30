// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Menu preference only. Gameplay derives its own title and mode at map entry.
struct home_t {
	int	 title;
	bool multiplayer;
};

struct homeAvailability_t {
	bool jk2sp;
	bool jk2mp;
	bool jk3sp;
	bool jk3mp;

	bool Supports( home_t choice ) const {
		if ( choice.title == 2 ) {
			return choice.multiplayer ? jk2mp : jk2sp;
		}
		return choice.title == 3 && ( choice.multiplayer ? jk3mp : jk3sp );
	}

	home_t ForMode( home_t last, bool multiplayer ) const {
		last.multiplayer = multiplayer;
		if ( Supports( last ) ) {
			return last;
		}
		for ( int title : { 2, 3 } ) {
			if ( Supports( { title, multiplayer } ) ) {
				return { title, multiplayer };
			}
		}
		return { 0, false };
	}

	home_t Resolve( home_t last ) const {
		if ( Supports( last ) ) {
			return last;
		}
		return ForMode( { 0, false }, !jk2sp && !jk3sp );
	}
};

inline const char *HomeName( home_t choice ) {
	if ( choice.title == 2 ) {
		return choice.multiplayer ? "jk2mp" : "jk2sp";
	}
	return choice.title == 3 ? ( choice.multiplayer ? "jk3mp" : "jk3sp" ) : "";
}

inline home_t ParseHome( const char *text ) {
	const home_t choices[] = { { 2, false }, { 3, false }, { 2, true }, { 3, true } };
	for ( home_t choice : choices ) {
		if ( !idStr::Icmp( HomeName( choice ), text ) ) {
			return choice;
		}
	}
	return { 0, false };
}

void CaptureGraphicsOverrides( );
homeAvailability_t InstalledHomes( );
home_t PreferredHome( );
void RememberHome( home_t choice );
} // namespace jkx
