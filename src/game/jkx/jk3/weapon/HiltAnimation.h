// Copyright (C) 2026 JKX
#pragma once
#include "../../weapon/SaberStance.h"
#include "SaberEquipment.h"

namespace jkx {
// The maintained Academy parsers resolve animation names at load time.
// Check the native model's animation library before overriding a pose.
inline const char *HiltAnimation( const idAnimator &animator, const char *key, const idDict *primary,
								  const idDict *secondary ) {
	const idDict *hilts[] = { primary, secondary };
	for ( const idDict *hilt : hilts ) {
		const char *clip = hilt ? hilt->GetString( key ) : NULL;
		if ( clip && *clip && animator.GetAnim( clip ) ) {
			return clip;
		}
	}
	return NULL;
}

inline const char *HiltReadyJK3( const idPlayer &actor, int style, bool campaign ) {
	const idDict &args		= actor.spawnArgs;
	const idDict *primary	= SaberDefinition( args.GetString( "sab_primary" ) );
	const idDict *secondary = SaberDefinition( args.GetString( "sab_secondary" ) );
	const char	 *custom	= HiltAnimation( *actor.GetAnimator( ), "readyAnim", primary, secondary );
	if ( custom ) {
		return custom;
	}
	const char *type = primary && campaign ? primary->GetString( "saberType" ) : "";
	if ( !idStr::Icmp( type, "SABER_ARC" ) ) {
		return ReadyStance( 1 );
	}
	if ( secondary && args.GetInt( "sab_mask2" ) ) {
		return ReadyStance( 6 );
	}
	if ( !idStr::Icmp( type, "SABER_STAFF" ) &&
		 ( !primary->FindKey( "singleBladeStyle" ) || ( args.GetInt( "sab_mask1" ) & 2 ) ) ) {
		return ReadyStance( 7 );
	}
	if ( !idStr::Icmp( type, "SABER_LANCE" ) || !idStr::Icmp( type, "SABER_TRIDENT" ) ) {
		return "BOTH_STAND1";
	}
	return ReadyStance( style );
}
} // namespace jkx
