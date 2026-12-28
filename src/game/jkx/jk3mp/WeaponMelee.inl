// Copyright (C) 2026 JKX
#include "../mp/Player.h"
#include "../mp/DuelContact.h"

#include "../mp/DamageContact.h"
#include "../entity/SeveredLimb.h"
#include "../weapon/WeaponFire.h"
#include "../weapon/Strike.h"
#include "Siege.h"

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
	if ( alternate && owner->IsType( jkxMultiplayerPlayer::Type ) &&
		 static_cast<jkxMultiplayerPlayer *>( owner )->TryMeleeSpecialMP( ) ) {
		return;
	}
	const int punch = punchNumber == 1 && gameLocal.time - punchDeadline < gameLocal.GetMSec( ) ? 2 : 1;
	if ( !owner->GetAnimator( )->GetAnim( punch == 2 ? "BOTH_MELEE2" : "BOTH_MELEE1" ) ) {
		return;
	}
	nextAttackTime = gameLocal.time + punchInterval;
	ReceivePunch( punch, nextAttackTime );
	// WP_FireMelee rejects the contact after PM_Weapon has already
	// selected a hand. Leave that cadence intact so the other hand can hit.
	if ( owner->IsType( jkxMultiplayerPlayer::Type ) &&
		 ( static_cast<jkxMultiplayerPlayer *>( owner )->BrokenLimbsJK3( ) &
		   ( punch == 2 ? jkx::ARM_RIGHT : jkx::ARM_LEFT ) ) ) {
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
	PunchJK3MP( *owner, owner->GetEyePosition( ), owner->viewAngles.ToMat3( ), punch );
}

void jkxWeaponMelee::PunchJK3MP( idEntity &attacker, const idVec3 &eye, const idMat3 &axis, int punch ) {
	trace_t		   trace;
	idEntity	  *hit = jkxWeaponFire::TraceMeleeMP( attacker, eye, axis, trace );
	if ( !hit ) {
		return;
	}
	// WP_FireMelee plays contact on the attacker, even against the world.
	attacker.StartSound( va( "snd_kick%d", 1 + gameLocal.random.RandomInt( 4 ) ), SND_CHANNEL_ANY, 0, true, NULL );
	if ( hit->fl.takedamage && !( hit->IsType( idPlayer::Type ) && jkx::DuelIsolatedMP( attacker, *hit ) ) ) {
		// Raven WP_FireMelee rewards the second right hook. The swing, rather than
		// the trigger button, selects the higher damage.
		const bool heavy  = jkx::HeavyMeleeJK3MP( &attacker );
		const int  damage = jkx::PunchDamageJK3MP( punch, heavy );
		const int  before = hit->health;
		jkx::DamageAtContactMP( *hit, &attacker, &attacker, axis[ 0 ], "damage_arena_punch", float( damage ),
								INVALID_JOINT, trace.endpos );
		// player_die admits heavy melee claws alongside saber kills. A punch
		// supplies the contact point but no saber sweep velocity.
		if ( heavy && before > 0 && hit->health <= 0 && hit->IsType( jkxMultiplayerPlayer::Type ) ) {
			jkxSeveredLimb::CheckForDismembermentMP( *static_cast<jkxMultiplayerPlayer *>( hit ), jkx::HL_NONE,
													 trace.endpos, before - hit->health, NULL );
		}
	}
}
