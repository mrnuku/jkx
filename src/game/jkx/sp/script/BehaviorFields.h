#pragma once

namespace jkx {
// A computed SET names its channel only after both GETs on the receiver.
// The VM consumes these results before it runs another command. Existing
// synchronous setters keep their boolean return values.
enum computedSetResult_t {
	COMPUTED_SET_FAILED,
	COMPUTED_SET_COMPLETE,
	COMPUTED_SET_END_FRAME,
	COMPUTED_SET_ANIM_FRAME,
	COMPUTED_SET_SOLID,
	COMPUTED_SET_ADVANCE,
	COMPUTED_SET_NAV,
	COMPUTED_SET_FACING,
	COMPUTED_SET_ANIM,
	COMPUTED_SET_LOCATION,
	COMPUTED_SET_TELEPORT
};

// jkxGetTextVar also resolves string-typed SET operands on the receiver.
inline constexpr int SCRIPT_TEXT_OPERAND = 3;

// Q3_SetBehaviorSet stores the authored path. Keep it alongside the
// validated native callback so later GETs never expose a Q4 function name.
// USE and DELAYED have receiver-specific bindings and are handled separately.
struct campaignBehaviorField_t {
	const char *original;
	const char *binding;
	bool		readable;

	const char *Field( ) const {
		return original + sizeof( "scriptName_" ) - 1;
	}

	const char *SpawnKey( ) const {
		return original + sizeof( "scriptName_SET_" ) - 1;
	}
};

// Both SP Q3_GetString tables omit BSET_MINDTRICK even though SET accepts it.
inline constexpr campaignBehaviorField_t campaignBehaviorFields[] = {
	{ "scriptName_SET_BLOCKEDSCRIPT", "blocked_function", true },
	{ "scriptName_SET_FFDEATHSCRIPT", "ffdeath_function", true },
	{ "scriptName_SET_SPAWNSCRIPT", "spawn_function", true },
	{ "scriptName_SET_AWAKESCRIPT", "awakescript", true },
	{ "scriptName_SET_ANGERSCRIPT", "anger_function", true },
	{ "scriptName_SET_ATTACKSCRIPT", "attack_function", true },
	{ "scriptName_SET_VICTORYSCRIPT", "victory_function", true },
	{ "scriptName_SET_LOSTENEMYSCRIPT", "lostenemyscript", true },
	{ "scriptName_SET_PAINSCRIPT", "actor_pain_function", true },
	{ "scriptName_SET_FLEESCRIPT", "fleescript", true },
	{ "scriptName_SET_DEATHSCRIPT", "death_function", true },
	{ "scriptName_SET_FFIRESCRIPT", "ffire_function", true },
	{ "scriptName_SET_MINDTRICKSCRIPT", "mindtrick_function", false },
};

inline const campaignBehaviorField_t *CampaignBehaviorField( const char *field ) {
	if ( field ) {
		for ( const campaignBehaviorField_t &slot : campaignBehaviorFields ) {
			if ( !idStr::Icmp( field, slot.Field( ) ) ) {
				return &slot;
			}
		}
	}
	return nullptr;
}
} // namespace jkx
