// Copyright (C) 2026 JKX
#pragma once

class idPlayer;
class idModeCVar;

struct jk2ForceBinding_t {
	const char *name;
	const char *powerLevelKey;
	int			impulse;
	int			heldButton;
};

static constexpr int		   JK2_SELECTABLE_FORCE_COUNT = 7;
extern const jk2ForceBinding_t JK2_FORCE_BINDINGS[ JK2_SELECTABLE_FORCE_COUNT + 1 ];
static constexpr int		   JK2_FORCE_MAX_ENERGY = 100;

namespace jkx {
extern idModeCVar g_saberRestrictForce;
const jk2ForceBinding_t &ForceBinding( int power );
int SelectedForceMP( const char *name );
const char *SelectedForcePower( const idPlayer &player );
void StoreCampaignSelectors( idPlayer &player );
void RestoreCampaignSelectors( idPlayer &player );

// Jump is a direct campaign binding after the seven selectable powers.
// MP handles jumping through movement commands.
inline int FindForceBinding( const char *name, bool includeJump ) {
	const int count = JK2_SELECTABLE_FORCE_COUNT + ( includeJump ? 1 : 0 );
	for ( int i = 0; i < count; ++i ) {
		if ( idStr::Icmp( name, JK2_FORCE_BINDINGS[ i ].name ) == 0 ) {
			return i;
		}
	}
	return -1;
}
} // namespace jkx

inline int GetForcePower( const idDict &args, int maximum = JK2_FORCE_MAX_ENERGY ) {
	// A profile can have more than two ordinary crystal loads. The pickup
	// ceiling still belongs to the ammunition definition.
	return idMath::ClampInt( 0, Max( maximum, 2 * JK2_FORCE_MAX_ENERGY ), args.GetInt( "forcePower", "100" ) );
}
