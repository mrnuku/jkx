// Copyright (C) 2026 JKX
#pragma once

#include "../hud/MenuRect.h"
#include "ForceLoadout.h"
#include "NameField.h"

class idUserInterface;

namespace jkx {
idUserInterface *ForceAllocationDocumentMP( );
// A local edit never changes the active life. The server validates the
// resulting forcepowers request again when the next character spawns.
struct forceMenu_t {
	enum row_t {
		Rank = forceLoadout_t::Count,
		Jedi,
		Side,
		Preset,
		Filename,
		SaveTemplate,
		Commit,
		Cancel,
		Rows
	};

	nameFieldMP_t  filename;
	bool		   draggingPreset = false;
	bool		   saveFailed	  = false;
	forceLoadout_t powers;
	forceLoadout_t custom;
	int			   presetOffset = -1;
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
		presetOffset = -1;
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
		if ( row == Filename || row == SaveTemplate ) {
			return true;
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
		// Menu_SetNextCursorItem follows itemDef order, not the network
		// forcepowers indices. The two alignment groups occupy the same rows.
		using fp			  = forceLoadout_t;
		constexpr int items[] = {
			Jedi,		 Side,			Preset,			  Filename,			SaveTemplate,	fp::Levitation,
			fp::Push,	 fp::Pull,		fp::Speed,		  fp::See,			fp::Absorb,		fp::Heal,
			fp::Protect, fp::Telepathy, fp::TeamHeal,	  fp::Grip,			fp::Drain,		fp::Lightning,
			fp::Rage,	 fp::TeamForce, fp::SaberOffense, fp::SaberDefense, fp::SaberThrow, Commit,
			Cancel };
		constexpr int count = Rows - 1; // Rank is a read-only owner draw.
		static_assert( sizeof( items ) / sizeof( items[ 0 ] ) == count );
		int index = 0;
		while ( index < count && items[ index ] != selected ) {
			++index;
		}
		if ( index == count && direction > 0 ) {
			index = -1;
		}
		do {
			index	 = ( index + count + ( direction < 0 ? -1 : 1 ) ) % count;
			selected = items[ index ];
		} while ( !Focusable( selected ) );
	}

	// ingame_playerforce.menu overlays the light and dark rows. Keep
	// the authored gaps between neutral, alignment and saber powers.
	constexpr int PowerRow( int power ) const {
		constexpr int rows[] = { 6, 0, 3, 1, 2, 8, 5, 7, 8, 7, 5, 9, 9, 6, 4, 10, 11, 12 };
		return rows[ power ];
	}

	constexpr int PowerTop( int power ) const {
		constexpr int top[] = { 170, 187, 204, 221, 238, 263, 280, 297, 314, 331, 356, 373, 390 };
		return top[ PowerRow( power ) ];
	}

	constexpr bool NeedsSaberAttack( ) const {
		return !freeSaber && !powers.level[ forceLoadout_t::SaberOffense ];
	}

	constexpr bool ShowPower( int power ) const {
		return ( power < forceLoadout_t::SaberDefense || !NeedsSaberAttack( ) ) && VisiblePower( power ) &&
			   ( !forcePowerSide[ power ] || forcePowerSide[ power ] == powers.side );
	}

	constexpr int PresetStart( ) const {
		const int first = presetOffset >= 0 ? presetOffset : preset > 5 ? preset - 5 : 0;
		const int last	= presetCount > 5 ? presetCount - 5 : 0;
		return first < last ? first : last;
	}

	// Item_ListBox_HandleKey pages by the six complete 17-unit cells.
	constexpr int PagePreset( int direction ) const {
		const int row = preset + direction * 6;
		return row < 0 ? 0 : row > presetCount ? presetCount : row;
	}

	constexpr void RevealPreset( int first ) {
		presetOffset = preset < first ? preset : preset >= first + 6 ? preset - 5 : first;
		presetOffset = PresetStart( );
	}

	constexpr void ScrollPresets( int direction ) {
		const int first = PresetStart( ) + direction;
		presetOffset	= first < 0 ? 0 : first;
		presetOffset	= PresetStart( );
	}

	constexpr int PresetAtPointer( ) const {
		// Six complete 17-unit cells inside the 110-unit list border.
		if ( mouseY < 171 || mouseY >= 273 ) {
			return -1;
		}
		const int row = PresetStart( ) + ( mouseY - 171 ) / 17;
		return row <= presetCount ? row : -1;
	}

	constexpr int PresetLeft( ) const {
		return academy ? 121 : 125;
	}

	constexpr int FilenameTop( ) const {
		return academy ? 290 : 310;
	}

	constexpr bool OverPresetList( float unit ) const {
		return MenuRect( 320 + ( mouseX - 320 ) / unit, mouseY, PresetLeft( ), 170, 185, 110 );
	}

	constexpr bool PresetBar( float unit ) const {
		const float x = 320 + ( mouseX - 320 ) / unit;
		return jedi && !AllocationDisabled( ) && presetCount &&
			   MenuRect( x, mouseY, PresetLeft( ) + 168, 170, 17, 110 );
	}

	constexpr bool Outside( float unit ) const {
		return !MenuRect( mouseX, mouseY, 320 - 215 * unit, 40, 430 * unit, 425 );
	}

	constexpr int Hit( float unit ) const {
		const float x = 320 + ( mouseX - 320 ) / unit;
		if ( MenuRect( x, mouseY, 245, 410, 150, 32 ) ) {
			return Commit;
		}
		if ( MenuRect( x, mouseY, 121, 410, 118, 32 ) ) {
			return Cancel;
		}
		if ( chooseJedi && MenuRect( x, mouseY, 330, 45, 185, 28 ) ) {
			return Jedi;
		}
		if ( !jedi || AllocationDisabled( ) ) {
			return -1;
		}
		if ( MenuRect( x, mouseY, PresetLeft( ), FilenameTop( ) + 30, 185, 32 ) ) {
			return SaveTemplate;
		}
		if ( MenuRect( x, mouseY, academy ? 110 : 125, FilenameTop( ), 185, 30 ) ) {
			return Filename;
		}
		if ( PresetBar( unit ) ||
			 ( presetCount && MenuRect( x, mouseY, PresetLeft( ), 170, 168, 110 ) && PresetAtPointer( ) >= 0 ) ) {
			return Preset;
		}
		if ( MenuRect( x, mouseY, academy ? 131 : 135, 125, 175, 16 ) ) {
			return CanChangeSide( ) ? Side : -1;
		}
		for ( int power = 0; power < Rank; ++power ) {
			if ( Focusable( power ) && MenuRect( x, mouseY, 335, PowerTop( power ), 175, 15 ) ) {
				return power;
			}
		}
		return -1;
	}

	// Hover is separate from keyboard focus. Leaving a control restores
	// its colors even when no other item can take focus.
	constexpr int Highlight( float unit ) const {
		return pointer ? Hit( unit ) : selected;
	}

	constexpr bool BackspaceRank( ) const {
		return academy && selected >= 0 && selected < Rank && Focusable( selected );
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
const char *ForcePresetNameMP( int index );
void CloseForceMenuMP( );
} // namespace jkx
