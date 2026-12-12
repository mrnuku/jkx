#pragma once

struct jk2ForceBinding_t {
	const char *name;
	const char *powerLevelKey;
	int			impulse;
	int			heldButton;
};

static constexpr int		   JK2_SELECTABLE_FORCE_COUNT = 7;
extern const jk2ForceBinding_t JK2_FORCE_BINDINGS[ JK2_SELECTABLE_FORCE_COUNT + 1 ];
static constexpr int		   JK2_FORCE_MAX_ENERGY = 100;

inline int GetForcePower( const idDict &args ) {
	return idMath::ClampInt( 0, 2 * JK2_FORCE_MAX_ENERGY, args.GetInt( "forcePower", "100" ) );
}
