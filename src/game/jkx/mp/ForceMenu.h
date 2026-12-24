#pragma once

#include "ForceLoadout.h"

namespace jkx {
// A local edit never changes the active life. The server validates the
// resulting forcepowers request again when the next character spawns.
struct forceMenu_t {
	enum row_t {
		Rank = forceLoadout_t::Count,
		Jedi,
		Side,
		Preset,
		Commit,
		Cancel,
		Rows
	};

	forceLoadout_t powers;
	forceLoadout_t custom;
	int			   preset	   = 0;
	int			   presetCount = 0;
	int			   rank		   = 7;
	int			   maxRank	   = 7;
	int			   selected	   = forceLoadout_t::Levitation;
	int			   disabled	   = 0;
	int			   teamForce   = 0;
	bool		   teams	   = false;
	bool		   academy	   = false;
	bool		   freeSaber   = false;
	bool		   pointer	   = false;
	int			   mouseX	   = 320;
	int			   mouseY	   = 240;

	bool touched	= false;
	bool chooseJedi = false;
	bool jedi		= true;

	constexpr bool AllocationDisabled( ) const {
		// Outcast hides all allocation for any disable mask. Academy keeps
		// the remaining powers available until every power is disabled.
		const int all = ( 1 << forceLoadout_t::Count ) - 1;
		return academy ? ( disabled & all ) == all : disabled != 0;
	}

	constexpr void SetJedi( bool enable ) {
		using fp = forceLoadout_t;
		jedi	 = enable;
		preset	 = 0;
		if ( !jedi ) {
			for ( int &level : powers.level ) {
				level = 0;
			}
		} else {
			if ( !powers.level[ fp::Levitation ] ) {
				powers.level[ fp::Levitation ] = 1;
			}
			if ( !powers.level[ fp::SaberOffense ] ) {
				powers.level[ fp::SaberOffense ] = 1;
			}
		}
	}

	constexpr void InitRole( bool enabled, bool special ) {
		using fp   = forceLoadout_t;
		chooseJedi = academy && JediMercEnabledJK3MP( enabled, special, freeSaber, disabled );
		if ( !chooseJedi ) {
			return;
		}
		// UpdateForceUsed ignores BOTH first-level skills when opening
		// the menu. WP_HasForcePowers ignores only the free jump.
		for ( int i = 0; i < fp::Count; ++i ) {
			if ( powers.level[ i ] > ( i == fp::Levitation || i == fp::SaberOffense ? 1 : 0 ) ) {
				SetJedi( true );
				return;
			}
		}
		SetJedi( false );
		selected = Jedi;
	}

	constexpr bool CanChangeSide( ) const {
		return !teamForce;
	}

	static constexpr int TeamSide( bool aligned, int team ) {
		// ui_myteam stores Raven's red/blue/spectator codes, not Q4 teams.
		return !aligned ? 0 : team == 1 ? 2 : team == 2 ? 1 : 0;
	}

	constexpr int NextPreset( int direction ) const {
		return ( preset + ( direction < 0 ? presetCount : 1 ) ) % ( presetCount + 1 );
	}

	constexpr void SelectPreset( int index, const char *request ) {
		touched = touched || index || preset;
		if ( !index ) {
			if ( preset ) {
				powers = custom;
			}
		} else {
			// Only leaving Custom captures the draft. Browsing a second file
			// must not discard the player's original allocation.
			if ( !preset ) {
				custom = powers;
			}
			powers = LegalizedForcePowers( request, rank, freeSaber, teamForce, teams, disabled, academy );
		}
		preset = index;
	}

	// Both ingame_playerforce menus hide the team rows in non-team matches.
	// An unrelated server restriction disables a visible row instead.
	constexpr bool VisiblePower( int power ) const {
		return teams || ( power != forceLoadout_t::TeamHeal && power != forceLoadout_t::TeamForce );
	}

	constexpr bool Fixed( int power ) const {
		using fp = forceLoadout_t;
		if ( !academy && disabled && ( power == fp::Levitation || power >= fp::SaberOffense ) ) {
			return true;
		}
		return ( disabled & ( 1 << power ) ) || !VisiblePower( power );
	}

	constexpr int Remaining( ) const {
		int budget = forceMasteryPoints[ rank ];
		for ( int power = 0; power < forceLoadout_t::Count; ++power ) {
			// Server-forced ranks are granted after the cost pass.
			if ( Fixed( power ) ) {
				continue;
			}
			for ( int i = powers.level[ power ]; i > FreeForceLevel( power, freeSaber ); --i ) {
				budget -= forcePowerCost[ power ][ i ];
			}
		}
		return budget;
	}

	constexpr bool CanAdjust( int power, int delta ) const {
		using fp = forceLoadout_t;
		if ( !jedi || AllocationDisabled( ) || power < 0 || power >= fp::Count || Fixed( power ) ||
			 ( forcePowerSide[ power ] && forcePowerSide[ power ] != powers.side ) ) {
			return false;
		}
		if ( ( power == fp::SaberDefense || power == fp::SaberThrow ) && !powers.level[ fp::SaberOffense ] ) {
			return false;
		}
		const int level = powers.level[ power ];
		if ( delta < 0 ) {
			return level > FreeForceLevel( power, freeSaber );
		}
		return delta > 0 && level < 3 && forcePowerCost[ power ][ level + 1 ] <= Remaining( );
	}

	constexpr bool Focusable( int row ) const {
		// Rank belongs to the server. Disabled, hidden and opposing-alignment
		// rows cannot receive focus. An unaffordable rank can still be inspected.
		if ( row == Jedi ) {
			return chooseJedi;
		}
		if ( !jedi || AllocationDisabled( ) ) {
			return row == Commit || row == Cancel;
		}
		if ( row == Preset ) {
			return presetCount > 0;
		}
		if ( row == Commit || row == Cancel || row == Side ) {
			return row != Side || CanChangeSide( );
		}
		return row >= 0 && row < Rank && !Fixed( row ) &&
			   ( !forcePowerSide[ row ] || forcePowerSide[ row ] == powers.side ) &&
			   ( row < forceLoadout_t::SaberDefense || powers.level[ forceLoadout_t::SaberOffense ] );
	}

	constexpr void Move( int direction ) {
		if ( !direction ) {
			return;
		}
		do {
			selected = ( selected + Rows + ( direction < 0 ? -1 : 1 ) ) % Rows;
		} while ( !Focusable( selected ) );
	}

	// ingame_playerforce.menu runs setForce "none" from onClose.
	// Use the bounds of the rendered panel, including the widescreen scale.
	constexpr bool Outside( float unit ) const {
		return mouseX <= 320 - 276 * unit || mouseX >= 320 + 276 * unit || mouseY <= 24 || mouseY >= 456;
	}

	constexpr int Hit( float unit ) const {
		const float x = ( mouseX - 320 ) / unit;
		if ( mouseY >= 409 && mouseY < 439 ) {
			return x >= -213 && x < -9 ? Commit : x >= 9 && x < 213 ? Cancel : -1;
		}
		if ( chooseJedi && mouseY >= 35 && mouseY < 63 && x >= 4 && x < 266 ) {
			return Jedi;
		}
		if ( !jedi || AllocationDisabled( ) ) {
			return -1;
		}
		if ( mouseY >= 375 && mouseY < 403 && presetCount ) {
			if ( x >= 4 && x < 266 ) {
				return Preset;
			}
			return x >= -266 && x < -4 && CanChangeSide( ) ? Side : -1;
		}
		if ( !presetCount && mouseY >= 370 && mouseY < 398 && x >= -140 && x < 140 ) {
			return CanChangeSide( ) ? Side : -1;
		}
		const int	column = x >= 4 ? 1 : 0;
		const float offset = x + 266 - 270 * column;
		const int	y	   = mouseY - 96;
		if ( offset < 0 || offset >= 262 || y < 0 || y >= 279 || y % 31 >= 28 ) {
			return -1;
		}
		const int row = column * 9 + y / 31;
		return Focusable( row ) ? row : -1;
	}

	// Hover is separate from keyboard focus. Leaving a control restores
	// its colors even when no other item can take focus.
	constexpr int Highlight( float unit ) const {
		return pointer ? Hit( unit ) : selected;
	}

	constexpr bool ActionSound( ) const {
		// Rank controls consume even an unaffordable attempt. Outcast's
		// side and template controls have no action script.
		return Focusable( selected ) &&
			   ( selected < Rank || ( academy && ( selected == Side || selected == Preset ) ) );
	}

	constexpr bool NotifyOnApply( bool spectator ) const {
		return touched && !spectator && !AllocationDisabled( );
	}

	constexpr void Adjust( int delta ) {
		using fp = forceLoadout_t;
		if ( selected == Jedi && chooseJedi ) {
			touched = true;
			SetJedi( !jedi );
		} else if ( selected == Side && jedi && CanChangeSide( ) ) {
			// UI_ForceSide_HandleKey selects feeder row zero before
			// changing sides. Carry the custom neutral powers across.
			const int side = 3 - powers.side;
			SelectPreset( 0, nullptr );
			touched		= true;
			powers.side = side;
			for ( int i = 0; i < fp::Count; ++i ) {
				if ( forcePowerSide[ i ] && forcePowerSide[ i ] != powers.side ) {
					powers.level[ i ] = 0;
				}
			}
		} else if ( CanAdjust( selected, delta ) ) {
			touched = true;
			preset = 0;
			powers.level[ selected ] += delta < 0 ? -1 : 1;
			if ( selected == fp::SaberOffense ) {
				if ( !powers.level[ fp::SaberOffense ] ) {
					powers.level[ fp::SaberDefense ] = 0;
					powers.level[ fp::SaberThrow ]	 = 0;
				} else if ( disabled & ( 1 << fp::SaberDefense ) ) {
					powers.level[ fp::SaberDefense ] = 3;
				}
			}
		}
	}

	constexpr void Request( char ( &out )[ 23 ] ) const {
		out[ 0 ] = char( '0' + rank );
		out[ 1 ] = '-';
		out[ 2 ] = char( '0' + powers.side );
		out[ 3 ] = '-';
		for ( int i = 0; i < forceLoadout_t::Count; ++i ) {
			out[ 4 + i ] = Fixed( i ) ? '0' : char( '0' + powers.level[ i ] );
		}
		out[ 22 ] = 0;
	}
};

const forceMenu_t *CurrentForceMenuMP( );
void ApplyForceRankMP( bool prompt );
const char *ForcePresetNameMP( );
void CloseForceMenuMP( );
} // namespace jkx
