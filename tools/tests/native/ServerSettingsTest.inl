#include "src/game/jkx/mp/ServerSettings.h"

constexpr bool ServerSettingNoticesMP( ) {
	// Registration seeds the current revision. Two edits back to the
	// original value still produce exactly one notice on the next frame.
	jkx::settingChangesMP_t changes = { 7 };
	if ( changes.Sample( 7, false, false ) || !changes.Sample( 9, false, false ) ||
		 changes.Sample( 9, false, false ) ) {
		return false;
	}
	// Pending map settings have a changed request but the same effective
	// value. Publishing the request changes that value without a new edit.
	if ( changes.Sample( 10, true, false ) || !changes.Sample( 10, true, true ) || changes.Sample( 10, true, false ) ) {
		return false;
	}
	changes.count = ~0u;
	return changes.Sample( 0, false, false ) && !changes.Sample( 0, false, false );
}

static_assert( ServerSettingNoticesMP( ) );
