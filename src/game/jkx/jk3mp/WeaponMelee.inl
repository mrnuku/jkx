#include "../mp/Player.h"

#include "../mp/DamageContact.h"
#include "../weapon/WeaponFire.h"

// PM_Weapon and WP_FireMelee. Ordinary punches use the weaponData interval
// on either trigger. The optional debugMelee kick and grapple are separate.
static constexpr int punchInterval = 400;

int jkxWeaponMelee::ActivePunch( ) const {
	return punchDeadline == nextAttackTime && gameLocal.time < punchDeadline ? punchNumber : 0;
}

void jkxWeaponMelee::ReceivePunch( int punch, int deadline ) {
	if ( !owner || ( punch != 1 && punch != 2 ) || ( punchDeadline == deadline && punchNumber == punch ) ) {
		return;
	}
	punchNumber	  = punch;
	punchDeadline = deadline;
	owner->spawnArgs.Set( "melee_clip", punch == 2 ? "BOTH_MELEE2" : "BOTH_MELEE1" );
	owner->spawnArgs.SetBool( "melee_standing", false );
	owner->spawnArgs.SetInt( "body_shot_time", deadline - punchInterval );
	owner->spawnArgs.SetInt( "body_shot_weapon", owner->GetCurrentWeapon( ) );
}

void jkxWeaponMelee::FireMeleeJK3MP( bool alternate ) {
	const int punch = punchNumber == 1 && gameLocal.time - punchDeadline < gameLocal.GetMSec( ) ? 2 : 1;
	if ( !owner->GetAnimator( )->GetAnim( punch == 2 ? "BOTH_MELEE2" : "BOTH_MELEE1" ) ) {
		return;
	}
	nextAttackTime = gameLocal.time + punchInterval;
	ReceivePunch( punch, nextAttackTime );
	// WP_FireMelee rejects the contact after PM_Weapon has already
	// selected a hand. Leave that cadence intact so the other hand can hit.
	if ( owner->IsType( jkxMultiplayerPlayer::Type ) &&
		 static_cast<jkxMultiplayerPlayer *>( owner )->BrokenLimbsJK3( ) == ( punch == 2 ? jkx::ARM_RIGHT : jkx::ARM_LEFT ) ) {
		return;
	}
	if ( gameLocal.isClient ) {
		owner->inventory.ammoPredictTime = gameLocal.time;
	}
	if ( gameLocal.isNewFrame ) {
		owner->WeaponFireFeedback( &spawnArgs );
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_PUNCH slot=%d frame=%d punch=%d alt=%d deadline=%d\n", owner->entityNumber,
						  gameLocal.framenum, punch, int( alternate ), nextAttackTime );
	}
	if ( gameLocal.isClient ) {
		return;
	}
	trace_t		   trace;
	idEntity *hit = jkxWeaponFire::TraceMeleeJK3MP( *owner, trace );
	if ( hit && hit->fl.takedamage ) {
		// Raven WP_FireMelee rewards the second right hook. The swing, rather than
		// the trigger button, selects the higher damage.
		jkx::DamageAtContactMP( *hit, owner, owner, owner->viewAngles.ToForward( ), "damage_arena_punch", punch == 2 ? 12.0f : 10.0f,
								INVALID_JOINT, trace.endpos );
	}
}
