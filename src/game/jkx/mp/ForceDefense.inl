// Copyright (C) 2026 JKX
#include "../force/Rage.h"

int jkxMultiplayerPlayer::RageFireTimeMP( int delay ) const {
	return jkx::RageFireTime( delay,
							  predicted.enhancement.rageUntil > 0 && predicted.enhancement.rageUntil >= gameLocal.time,
							  predicted.enhancement.rageRecovery > gameLocal.time );
}

int jkxMultiplayerPlayer::RageDamageMP( int damage, const idDict &def ) const {
	if ( !predicted.enhancement.rageUntil || predicted.enhancement.rageUntil < gameLocal.time ||
		 ( GetGameTitle( ) == jkx::GAME_JK3 && def.GetBool( "noProtection" ) ) ) {
		return damage;
	}
	return damage / 2;
}

int jkxMultiplayerPlayer::DefendDamageMP( int damage, idEntity *attacker, idEntity *inflictor, const idDict &def ) {
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( damage <= 0 || health <= 0 || gameLocal.isClient || ( academy && def.GetBool( "noProtection" ) ) ) {
		return damage;
	}
	const int now = gameLocal.time;
	if ( predicted.enhancement.protectUntil && predicted.enhancement.protectUntil >= now && predicted.forcePower ) {
		if ( !academy || now > forcePowerSoundDebounce ) {
			StartSound( "snd_protecthit", SND_CHANNEL_ANY, 0, true, NULL );
			if ( academy ) {
				forcePowerSoundDebounce = now + 400;
			}
		}
		damage =
			jkx::ProtectDamageMP( damage, ForceRank( "force_protect_level" ), HasForceBoon( ), predicted.forcePower );
	}
	// G_Damage halves the original hit before armor. Only client damage
	// gets the second, rank-based reduction and the one-health floor.
	if ( predicted.enhancement.rageUntil && predicted.enhancement.rageUntil >= now ) {
		const bool client =
			( attacker && attacker->IsType( idPlayer::Type ) ) || ( inflictor && inflictor->IsType( idPlayer::Type ) );
		damage = jkx::RageHealthDamageMP( damage, ForceRank( "force_rage_level" ), health, client );
	}
	return damage;
}

void jkxMultiplayerPlayer::AbsorbHitJK3MP( ) {
	if ( gameLocal.isServer && gameLocal.time > forcePowerSoundDebounce ) {
		StartSound( "snd_absorbhit", SND_CHANNEL_ANY, 0, true, NULL );
		SendTeamPowerMP( false, 1u << entityNumber, true );
		forcePowerSoundDebounce = gameLocal.time + 400;
	}
}

int jkxMultiplayerPlayer::AbsorbConversionMP( jkxMultiplayerPlayer &target, int rank, int spent ) {
	const int now = gameLocal.time;
	if ( !target.predicted.enhancement.absorbUntil || target.predicted.enhancement.absorbUntil < now ) {
		return -1;
	}
	const int residual =
		jkx::AbsorbConversionMP( rank, target.ForceRank( "force_absorb_level" ), spent, target.predicted.forcePower );
	if ( residual >= 0 && gameLocal.isServer ) {
		// Outcast plays this at the attacker. Academy shares a victim
		// sound deadline across protection, conversion and Drain.
		if ( target.GetGameTitle( ) == jkx::GAME_JK2 ) {
			StartSound( "snd_absorbhit", SND_CHANNEL_ANY, 0, true, NULL );
		} else {
			target.AbsorbHitJK3MP( );
		}
	}
	return residual;
}

// Server NPCs own cast availability and target acquisition. The receiving
// player still owns immunity, counters, energy and all replicated responses.
bool jkxMultiplayerPlayer::ArenaPowerTargetJK3MP( int rank ) const {
	return gameLocal.isServer && GetGameTitle( ) == jkx::GAME_JK3 && rank > 0 && rank <= 3 && !spectating &&
		   health > 0 && fl.takedamage && jkx::DuelOpponentMP( *this ) < 0;
}

void jkxMultiplayerPlayer::ReceiveThrowJK3MP( idActor &caster, int rank, bool pull ) {
	if ( ArenaPowerTargetJK3MP( rank ) && caster.GetInstance( ) == GetInstance( ) &&
		 AffectedByPowerMP( { true }, pull ? jkx::forceLoadout_t::Pull : jkx::forceLoadout_t::Push ) ) {
		ApplyThrowFromMP( caster, rank, pull );
	}
}

int jkxMultiplayerPlayer::ReceiveDrainJK3MP( int rank ) {
	const int now = gameLocal.time;
	if ( !ArenaPowerTargetJK3MP( rank ) || now <= 0 || predicted.forcePower <= 0 ||
		 !AffectedByPowerMP( { true }, jkx::forceLoadout_t::Drain ) ) {
		return 0;
	}
	const int amount		 = jkx::DrainAmountMP( rank, AbsorbConversionMP( *this, rank, 1 ) );
	predicted.forcePower	 = Max( 0, predicted.forcePower - amount );
	predicted.forceRegenTime = now + 800;
	if ( jkx::DrainSoundMP( true, now, forcePowerSoundDebounce ) ) {
		StartSound( "snd_drained", SND_CHANNEL_ANY, 0, true, NULL );
		forcePowerSoundDebounce = now + 400;
	}
	// The caster heals the nominal drain even on the last point of reserve.
	return amount;
}

void jkxMultiplayerPlayer::ReceiveLightningJK3MP( idActor &caster, int rank ) {
	if ( !ArenaPowerTargetJK3MP( rank ) || caster.GetInstance( ) != GetInstance( ) ) {
		return;
	}
	const idVec3 impact	   = GetPhysics( )->GetAbsBounds( ).GetCenter( );
	idVec3		 direction = impact - caster.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	direction.Normalize( );
	ApplyLightningFromMP( caster, rank, !idStr::Icmp( caster.spawnArgs.GetString( "npc_weapon" ), "WP_MELEE" ),
						  direction, impact );
}

int jkxMultiplayerPlayer::ReceiveGripJK3MP( idActor &caster, int rank ) {
	// ForcePowerUsableOn rejects an active Academy Absorb before
	// DoGripAction can convert any reserve. A surviving cast keeps its rank.
	if ( !ArenaPowerTargetJK3MP( rank ) || caster.GetInstance( ) != GetInstance( ) ||
		 !AffectedByPowerMP( { true }, jkx::forceLoadout_t::Grip ) ) {
		return 0;
	}
	gripOwner				 = &caster;
	predicted.grippedUntil	 = gameLocal.time + 1000;
	predicted.jetpack.active = false;
	predicted.lifted		 = rank > 1;
	return rank;
}
