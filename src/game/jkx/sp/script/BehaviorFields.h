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

// Synchronous SETs whose value can arrive through a GET or RANDOM.
// Q3_Set compares text even for flags. Some cases require an explicit
// "false" before clearing a flag, while others clear on any non-"true".
enum class immediateSet_t {
	Unsupported,
	ActorValue,
	ActorOrder,
	Scale,
	FullName,
	Clean,
	Damage,
	CullRadius,
	Weapon,
	Item
};

inline bool ScriptRequiresBoolean( const char *field ) {
	return !idStr::Icmp( field, "SET_NOTARGET" ) || !idStr::Icmp( field, "SET_DONTFIRE" ) ||
		   !idStr::Icmp( field, "SET_LOCKED_ENEMY" ) || !idStr::Icmp( field, "SET_IGNOREPAIN" ) ||
		   !idStr::Icmp( field, "SET_IGNOREALERTS" ) || !idStr::Icmp( field, "SET_IGNOREENEMIES" );
}

inline immediateSet_t ImmediateScriptField( const char *field, bool academy, bool arena ) {
	if ( !field ) {
		return immediateSet_t::Unsupported;
	}
	if ( !idStr::Icmp( field, "SET_SCALE" ) ) {
		return immediateSet_t::Scale;
	}
	if ( ( !academy || arena ) && !idStr::Icmp( field, "SET_FULLNAME" ) ) {
		return immediateSet_t::FullName;
	}
	if ( !idStr::Icmp( field, "SET_NO_KNOCKBACK" ) || !idStr::Icmp( field, "SET_NOTARGET" ) ||
		 ( arena && !idStr::Icmp( field, "SET_SABERACTIVE" ) ) ) {
		return immediateSet_t::ActorValue;
	}
	if ( !idStr::Icmp( field, "SET_PLAYER_USABLE" ) ) {
		return immediateSet_t::ActorOrder;
	}
	if ( arena ) {
		return immediateSet_t::Unsupported;
	}
	if ( !idStr::Icmp( field, "SET_CLEAN_DAMAGING_ENTS" ) ) {
		return immediateSet_t::Clean;
	}
	if ( !idStr::Icmp( field, "SET_WEAPON" ) ) {
		return immediateSet_t::Weapon;
	}
	if ( !idStr::Icmp( field, "SET_ITEM" ) ) {
		return immediateSet_t::Item;
	}
	if ( academy && !idStr::Icmp( field, "SET_DAMAGEENTITY" ) ) {
		return immediateSet_t::Damage;
	}
	if ( academy && !idStr::Icmp( field, "SET_RENDER_CULL_RADIUS" ) ) {
		return immediateSet_t::CullRadius;
	}
	if ( academy && !idStr::Icmp( field, "SET_NO_PVS_CULL" ) ) {
		return immediateSet_t::ActorOrder;
	}
	const char *const guards[] = {
		"SET_INVINCIBLE",		"SET_NO_IMPACT_DAMAGE",		  "SET_SHIELDS", "SET_DISMEMBERABLE", "SET_VAMPIRE",
		"SET_FORCE_INVINCIBLE", "SET_DMG_BY_HEAVY_WEAP_ONLY", "SET_SHIELDED" };
	for ( const char *guard : guards ) {
		if ( !idStr::Icmp( field, guard ) ) {
			return immediateSet_t::ActorValue;
		}
	}
	const char *const flags[] = { "SET_RUNNING",	   "SET_WALKING",	"SET_NOAVOID",		 "SET_CROUCHED",
								  "SET_SABERACTIVE",   "SET_MORELIGHT", "SET_CHASE_ENEMIES", "SET_LOOK_FOR_ENEMIES",
								  "SET_NO_RESPONSE",   "SET_NO_GROUPS", "SET_ALT_FIRE",		 "SET_DONT_FLEE",
								  "SET_USE_CP_NEAREST" };
	for ( const char *flag : flags ) {
		if ( !idStr::Icmp( field, flag ) ) {
			return immediateSet_t::ActorOrder;
		}
	}
	return ScriptRequiresBoolean( field ) ? immediateSet_t::ActorOrder : immediateSet_t::Unsupported;
}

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
