// Copyright (C) 2026 JKX
#pragma once
#include "../../sp/script/ForceRanks.h"
#include "../../sp/script/ObjectiveState.h"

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
	NpcInteger,
	NpcScalar,
	Lean,
	LockYaw,
	Face,
	NoAngles,
	WinterGear,
	Skin,
	Scale,
	FullName,
	Clean,
	Damage,
	CullRadius,
	Weapon,
	Item,
	Objective,
	ForceRank,
	Camera,
	HandProp,
	Vehicle,
	SecurityKey,
	SaberHilt,
	Music,
	ServerWarning
};

// Q3_AddLHandModel and Q3_AddRHandModel receive a GLM path, even when
// the script obtained it indirectly. Never interpret it as a native def.
inline int ScriptPropHand( const char *field ) {
	if ( !idStr::Icmp( field, "SET_ADDLHANDBOLT_MODEL" ) || !idStr::Icmp( field, "SET_REMOVELHANDBOLT_MODEL" ) ) {
		return 0;
	}
	return !idStr::Icmp( field, "SET_ADDRHANDBOLT_MODEL" ) || !idStr::Icmp( field, "SET_REMOVERHANDBOLT_MODEL" ) ? 1
																												 : -1;
}

inline const char *ScriptHandProp( const char *field, const char *model, bool academy ) {
	if ( !idStr::Icmpn( field, "SET_REMOVE", 10 ) ) {
		return "none";
	}
	if ( !idStr::Icmp( model, "models/map_objects/cinematics/comlink.glm" ) ) {
		return "comlink";
	}

	static const struct scriptProp_t {
		bool		academy;
		const char *model;
		const char *name;
	} props[] = { { true, "models/items/datapad.glm", "datapad" },
				  { true, "models/weapons2/sith_scepter/sith_scepter_w.glm", "scepter" },
				  { true, "models/weapons2/sith_scepter/sith_scepter_only.glm", "scepter_only" },
				  { false, "models/map_objects/nar_shaddar/beerglass.glm", "beerglass" },
				  { false, "models/map_objects/cinematics/crystal.glm", "crystal" } };

	for ( const scriptProp_t &prop : props ) {
		if ( academy == prop.academy && !idStr::Icmp( model, prop.model ) ) {
			return prop.name;
		}
	}
	return NULL;
}

inline const char *ScriptMusicState( const char *value ) {
	const char *const states[] = { "DM_AUTO", "DM_EXPLORE", "DM_ACTION", "DM_SILENCE", "DM_BOSS", "DM_DEATH" };
	for ( const char *state : states ) {
		if ( value && !idStr::Icmp( value, state ) ) {
			return state;
		}
	}
	return NULL;
}

// Q3_SetStatusText writes a STAT_* index that both clients subsequently
// read through missionFailedTable. Keep the ordinal pairing on both paths.
inline constexpr const char *campaignFailureNames[] = {
	"MISSIONFAILED_JAN",		  "MISSIONFAILED_LUKE",
	"MISSIONFAILED_LANDO",		  "MISSIONFAILED_R5D2",
	"MISSIONFAILED_WARDEN",		  "MISSIONFAILED_PRISONERS",
	"MISSIONFAILED_EMPLACEDGUNS", "MISSIONFAILED_LADYLUCK",
	"MISSIONFAILED_KYLECAPTURE",  "MISSIONFAILED_TOOMANYALLIESDIED" };

inline const char *ScriptStatusText( const char *name ) {
	static const char *const statuses[] = { "STAT_INSUBORDINATION",	  "STAT_YOUCAUSEDDEATHOFTEAMMATE",
											"STAT_DIDNTPROTECTTECH",  "STAT_DIDNTPROTECT7OF9",
											"STAT_NOTSTEALTHYENOUGH", "STAT_STEALTHTACTICSNECESSARY",
											"STAT_WATCHYOURSTEP",	  "STAT_JUDGEMENTMUCHDESIRED" };
	for ( int i = 0; i < int( sizeof( statuses ) / sizeof( statuses[ 0 ] ) ); ++i ) {
		if ( !idStr::Icmp( name, statuses[ i ] ) ) {
			return campaignFailureNames[ i ];
		}
	}
	return NULL;
}

inline int ScriptObjectiveAction( const char *field, bool academy ) {
	static const char *const fields[] = { "SET_OBJECTIVE_HIDE",
										  "SET_OBJECTIVE_SHOW",
										  "SET_OBJECTIVE_SUCCEEDED",
										  "SET_MISSIONFAILED",
										  "SET_OBJECTIVE_CLEARALL",
										  "SET_OBJECTIVE_FAILED",
										  "SET_OBJECTIVE_SUCCEEDED_NO_UPDATE",
										  "SET_MISSIONSTATUSTEXT" };
	static_assert( sizeof( fields ) / sizeof( fields[ 0 ] ) == OBJECTIVE_STATUS_TEXT + 1 );
	for ( int i = 0; i <= OBJECTIVE_STATUS_TEXT; ++i ) {
		if ( ( academy || i != OBJECTIVE_SUCCEED_SILENT ) && !idStr::Icmp( field, fields[ i ] ) ) {
			return i;
		}
	}
	return -1;
}

inline bool AcademyBooleanOrder( const char *field ) {
	return !idStr::Icmp( field, "SET_FIRE_WEAPON_NO_ANIM" ) || !idStr::Icmp( field, "SET_SAFE_REMOVE" ) ||
		   !idStr::Icmp( field, "SET_BOBA_JET_PACK" );
}

inline bool ScriptRequiresBoolean( const char *field, bool academy ) {
	if ( academy && AcademyBooleanOrder( field ) ) {
		return true;
	}
	return !idStr::Icmp( field, "SET_NOTARGET" ) || !idStr::Icmp( field, "SET_DONTFIRE" ) ||
		   !idStr::Icmp( field, "SET_DONTSHOOT" ) || !idStr::Icmp( field, "SET_FIRE_WEAPON" ) ||
		   !idStr::Icmp( field, "SET_LOCKED_ENEMY" ) || !idStr::Icmp( field, "SET_IGNOREPAIN" ) ||
		   !idStr::Icmp( field, "SET_IGNOREALERTS" ) || !idStr::Icmp( field, "SET_IGNOREENEMIES" );
}

// Q3_Face in both Raven campaigns. Extra named expressions in later
// OpenJK builds are not present in the released ICARUS tables.
inline bool ScriptFaceOrder( const char *field ) {
	return !idStr::Icmp( field, "SET_FACEEYESCLOSED" ) || !idStr::Icmp( field, "SET_FACEEYESOPENED" ) ||
		   !idStr::Icmp( field, "SET_FACEAUX" ) || !idStr::Icmp( field, "SET_FACEBLINK" ) ||
		   !idStr::Icmp( field, "SET_FACEBLINKFROWN" ) || !idStr::Icmp( field, "SET_FACEFROWN" ) ||
		   !idStr::Icmp( field, "SET_FACENORMAL" );
}

// Q3_Set compares the resolved text, so a numeric operand cancels a lean.
inline int ScriptLeanSP( const char *value ) {
	return !idStr::Icmp( value, "right" ) ? 1 : !idStr::Icmp( value, "left" ) ? -1 : 0;
}

// Keep the atoi/atof split from Q3_Set. In particular turn rate and
// follow distance may be fractional even though gait speeds are integral.
inline immediateSet_t ScriptNpcField( const char *field ) {
	if ( !idStr::Icmp( field, "SET_LEAN" ) ) {
		return immediateSet_t::Lean;
	}
	if ( !idStr::Icmp( field, "SET_FACE_MOVE_DIR" ) ) {
		return immediateSet_t::ActorOrder;
	}
	if ( !idStr::Icmp( field, "SET_WALKSPEED" ) || !idStr::Icmp( field, "SET_RUNSPEED" ) ||
		 !idStr::Icmp( field, "SET_AIM" ) || !idStr::Icmp( field, "SET_AGGRESSION" ) ||
		 !idStr::Icmp( field, "SET_SHOT_SPACING" ) || !idStr::Icmp( field, "SET_HFOV" ) ||
		 !idStr::Icmp( field, "SET_VFOV" ) ) {
		return immediateSet_t::NpcInteger;
	}
	if ( !idStr::Icmp( field, "SET_YAWSPEED" ) || !idStr::Icmp( field, "SET_FOLLOWDIST" ) ||
		 !idStr::Icmp( field, "SET_SHOOTDIST" ) || !idStr::Icmp( field, "SET_VISRANGE" ) ||
		 !idStr::Icmp( field, "SET_EARSHOT" ) || !idStr::Icmp( field, "SET_VIGILANCE" ) ) {
		return immediateSet_t::NpcScalar;
	}
	return immediateSet_t::Unsupported;
}

inline immediateSet_t ImmediateScriptField( const char *field, bool academy, bool arena ) {
	if ( !field ) {
		return immediateSet_t::Unsupported;
	}
	const immediateSet_t order = ScriptNpcField( field );
	if ( order != immediateSet_t::Unsupported ) {
		// Academy's shipped server only warns after evaluating these arguments.
		return arena ? immediateSet_t::ServerWarning : order;
	}
	if ( !idStr::Icmp( field, "SET_LOCKYAW" ) ) {
		return arena ? immediateSet_t::ServerWarning : immediateSet_t::LockYaw;
	}
	if ( !arena && ScriptFaceOrder( field ) ) {
		return immediateSet_t::Face;
	}
	if ( academy && !arena && !idStr::Icmp( field, "SET_NO_ANGLES" ) ) {
		return immediateSet_t::NoAngles;
	}
	if ( academy && !arena && !idStr::Icmp( field, "SET_WINTER_GEAR" ) ) {
		return immediateSet_t::WinterGear;
	}
	if ( academy && !arena && !idStr::Icmp( field, "SET_SKIN" ) ) {
		return immediateSet_t::Skin;
	}
	if ( ScriptPropHand( field ) >= 0 ) {
		return arena ? immediateSet_t::ServerWarning : immediateSet_t::HandProp;
	}
	if ( !idStr::Icmp( field, "SET_MUSIC_STATE" ) ) {
		return arena ? immediateSet_t::ServerWarning : immediateSet_t::Music;
	}
	if ( arena && ( !idStr::Icmp( field, "SET_ITEM" ) || !idStr::Icmp( field, "SET_WEAPON" ) ) ) {
		return immediateSet_t::ServerWarning;
	}
	if ( academy && !arena ) {
		if ( !idStr::Icmp( field, "SET_VEHICLE" ) ) {
			return immediateSet_t::Vehicle;
		}
		if ( !idStr::Icmp( field, "SET_SECURITY_KEY" ) ) {
			return immediateSet_t::SecurityKey;
		}
		if ( !idStr::Icmp( field, "SET_SABER1" ) || !idStr::Icmp( field, "SET_SABER2" ) ) {
			return immediateSet_t::SaberHilt;
		}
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
	if ( ScriptObjectiveAction( field, academy && !arena ) >= 0 ) {
		return arena ? immediateSet_t::ServerWarning : immediateSet_t::Objective;
	}
	if ( !idStr::Icmp( field, "SET_CAMERA_GROUP" ) || !idStr::Icmp( field, "SET_CAMERA_GROUP_TAG" ) ||
		 !idStr::Icmp( field, "SET_CAMERA_GROUP_Z_OFS" ) ) {
		return arena ? immediateSet_t::ServerWarning : immediateSet_t::Camera;
	}
	if ( ForceRankSP( field, 0, academy && !arena, false ) ) {
		return arena ? immediateSet_t::ServerWarning : immediateSet_t::ForceRank;
	}
	if ( !idStr::Icmp( field, "SET_NO_FORCE" ) || !idStr::Icmp( field, "SET_NO_ACROBATICS" ) ||
		 !idStr::Icmp( field, "SET_NO_MINDTRICK" ) ) {
		return arena ? immediateSet_t::ServerWarning : immediateSet_t::ActorOrder;
	}
	if ( arena ) {
		return immediateSet_t::Unsupported;
	}
	if ( academy && ( !idStr::Icmp( field, "SET_FORCE_PUSH" ) || !idStr::Icmp( field, "SET_FORCE_PULL" ) ||
					  !idStr::Icmp( field, "SET_FORCE_PUSH_FAKE" ) || !idStr::Icmp( field, "SET_FORCE_GRIP" ) ||
					  !idStr::Icmp( field, "SET_FORCE_LIGHTNING" ) ) ) {
		return immediateSet_t::ActorOrder;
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
	const char *const flags[] = {
		"SET_RUNNING",		 "SET_WALKING",		  "SET_NOAVOID",		  "SET_CROUCHED",	  "SET_SABERACTIVE",
		"SET_MORELIGHT",	 "SET_CHASE_ENEMIES", "SET_LOOK_FOR_ENEMIES", "SET_NO_RESPONSE",  "SET_NO_GROUPS",
		"SET_ALT_FIRE",		 "SET_DONT_FLEE",	  "SET_USE_CP_NEAREST",	  "SET_FORCED_MARCH", "SET_NO_COMBAT_TALK",
		"SET_NO_ALERT_TALK", "SET_GREET_ALLIES",  "SET_USE_SUBTITLES" };
	for ( const char *flag : flags ) {
		if ( !idStr::Icmp( field, flag ) ) {
			return immediateSet_t::ActorOrder;
		}
	}
	return ScriptRequiresBoolean( field, academy ) ? immediateSet_t::ActorOrder : immediateSet_t::Unsupported;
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

	const char *Binding( bool arena ) const {
		return arena && !idStr::Icmp( Field( ), "SET_SPAWNSCRIPT" ) ? "spawnscript" : binding;
	}
};

// Both campaigns and Academy MP omit BSET_MINDTRICK in Q3_GetString even though SET accepts it.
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

// The server interrogates BSET_LOSTENEMY and exposes it to GET, but
// Q3_Set does not dispatch that case to Q3_SetBehaviorSet.
inline const campaignBehaviorField_t *BehaviorSetter( const char *field, bool arena ) {
	return arena && field && !idStr::Icmp( field, "SET_LOSTENEMYSCRIPT" ) ? nullptr : CampaignBehaviorField( field );
}
} // namespace jkx
