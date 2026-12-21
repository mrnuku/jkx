#pragma once

#include "../../ai/GalakMech.h"
#include "../../ai/GroundDroid.h"
#include "../../ai/ImperialProbe.h"
#include "../../ai/Interrogator.h"
#include "../../ai/Sentry.h"
#include "../../force/Powers.h"
#include "../LookEnemy.h"

namespace jkx {

// Converted subclasses can have a character-specific name in place of
// the class token. Check both the actual receiver and its class metadata.
inline bool MechanicalActorSP( const idEntity &target ) {
	return target.IsType( jkxGroundDroid::Type ) || target.IsType( jkxImperialProbe::Type ) ||
		   target.IsType( jkxInterrogator::Type ) || target.IsType( jkxSentry::Type ) ||
		   target.IsType( jkxGalakMech::Type ) || MechanicalForceTargetSP( target );
}

// Recheck on every held tick. A new mount or script restriction must
// release the original victim even if the caster still has energy.
inline bool GripVictimSP( const idActor &caster, const idEntity &target ) {
	return target.health > 0 && target.fl.takedamage && !target.IsHidden( ) && !target.GetBindMaster( ) &&
		   !MechanicalActorSP( target ) && !target.spawnArgs.GetBool( "emplaced" ) &&
		   !target.spawnArgs.GetBool( "force_immune" ) && !target.spawnArgs.GetBool( "no_force" ) &&
		   ( !AcademyForce( caster ) || CanHoldJK3( target, false ) ) && !ActiveRank( target, campaignPower_t::Absorb );
}

inline idEntity *ForceEnemySP( idActor &caster ) {
	if ( caster.IsType( idPlayer::Type ) ) {
		return PlayerLookEnemy( static_cast<idPlayer &>( caster ) );
	}
	return caster.IsType( idAI::Type ) ? static_cast<idAI &>( caster ).GetEnemy( ) : NULL;
}

} // namespace jkx
