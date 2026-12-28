// Copyright (C) 2026 JKX
#include "Knockback.h"
#include "KnockbackPolicy.h"
#include "../weapon/SaberImpact.h"
#include "../force/Powers.h"
#include "../common/gamesys/Animation.h"

namespace jkx {

static bool InOnGroundAnim( idActor &target ) {
	const idAnimBlend &legs = *target.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const char *pose = legs.AnimFullName( );
	const int remaining = legs.GetEndTime( ) - gameLocal.time;
	const bool academy = target.GetGameTitle( ) == GAME_JK3;
	// A fall does not lie flat until its last half second. A get-up
	// remains horizontal for its first 400 ms.
	if ( !idStr::Icmpn( pose, "BOTH_KNOCKDOWN", 14 ) ||
		 ( academy && ( !idStr::Icmp( pose, "BOTH_LK_DL_ST_T_SB_1_L" ) || !idStr::Icmp( pose, "BOTH_RELEASED" ) ) ) ) {
		return remaining < 500;
	}
	if ( academy && !idStr::Icmp( pose, "BOTH_PLAYER_PA_3_FLY" ) ) {
		return remaining < 300;
	}
	if ( !idStr::Icmpn( pose, "BOTH_GETUP", 10 ) || !idStr::Icmpn( pose, "BOTH_FORCE_GETUP", 16 ) ) {
		return remaining > NominalAnimLength( *target.GetAnimator( ), legs.AnimNum( ) ) - 400;
	}
	if ( !idStr::Icmp( pose, "BOTH_SLEEP1" ) || !idStr::Icmp( pose, "BOTH_LYINGDEATH1" ) ||
		 !idStr::Icmp( pose, "BOTH_LYINGDEAD1" ) || !idStr::Icmpn( pose, "BOTH_DEAD", 9 ) ) {
		return true;
	}
	if ( !academy ) {
		static const char *const prone[] = {
			"BOTH_PAIN2WRITHE1", "BOTH_WRITHING1", "BOTH_WRITHING1RLEG", "BOTH_WRITHING1LLEG", "BOTH_WRITHING2",
			"BOTH_INJURED1", "BOTH_CRAWLBACK1", "BOTH_INJURED2", "BOTH_INJURED3", "BOTH_INJURED6",
			"BOTH_INJURED6ATTACKSTART", "BOTH_INJURED6ATTACKSTOP", "BOTH_INJURED6COMBADGE", "BOTH_INJURED6POINT",
			"BOTH_SLEEP2", "BOTH_SLEEP5", "BOTH_SLEEP_IDLE1", "BOTH_SLEEP_IDLE2", "BOTH_SLEEP1_NOSE", "BOTH_SLEEP2_SHIFT"
		};
		for ( const char *clip : prone ) {
			if ( !idStr::Icmp( pose, clip ) ) {
				return true;
			}
		}
	}
	return false;
}

static void ApplyKnockback( idActor &target, const damageImpulse_t &impulse ) {
	const float mass = target.spawnArgs.GetFloat( "physicsBounce" );
	const float force = g_knockback.GetFloat( ) * impulse.strength;
	idVec3 velocity = impulse.direction * ( force / ( mass > 0 ? mass : 200.0f ) );
	if ( g_gravity.GetFloat( ) > 0 ) {
		velocity *= 0.8f;
		velocity.z = impulse.direction.z * force / ( ( mass > 0 ? mass : 200.0f ) * 1.5f ) + 20.0f;
	}
	idPhysics *body = target.GetPhysics( );
	body->SetLinearVelocity( body->GetLinearVelocity( ) + velocity );
	const int hold = KnockbackTime( impulse.strength );
	// Damage may add velocity during a movement lock but cannot extend it.
	if ( target.IsType( idPlayer::Type ) ) {
		static_cast<idPhysics_Player *>( static_cast<idPlayer &>( target ).GetPlayerPhysics( ) )->SetKnockBack( hold );
	} else if ( target.spawnArgs.GetInt( "damageMoveUntil" ) <= gameLocal.time &&
				target.spawnArgs.GetInt( "dodgeMoveUntil" ) <= gameLocal.time ) {
		target.spawnArgs.SetInt( "damageMoveUntil", gameLocal.time + hold );
	}
}

static bool StandardHumanoid( idActor &target ) {
	if ( target.GetGameTitle( ) == GAME_JK3 ) {
		// Academy checks the model's GLA, including several rigs that
		// duplicate humanoid poses. Converted humanoids expose lower_lumbar.
		const char *kind = target.spawnArgs.GetString( "npc_class" );
		return target.GetAnimator( )->GetJointHandle( "lower_lumbar" ) != INVALID_JOINT ||
			   !idStr::Icmp( kind, "assassin_droid" ) || !idStr::Icmp( kind, "saber_droid" ) ||
			   !idStr::Icmp( kind, "hazardtrooper" ) || !idStr::Icmp( kind, "rockettrooper" ) ||
			   !idStr::Icmp( kind, "wampa" ) || !idStr::Icmp( kind, "protocol" );
	}
	if ( target.IsType( idPlayer::Type ) ) {
		return true;
	}
	// Outcast checks NPC_type, not merely the availability of a fall clip.
	const char *type = target.spawnArgs.GetString( "npc_type", target.GetEntityDefName( ) );
	if ( !idStr::Icmp( type, "default_imperial" ) ) {
		type = "imperial";
	}
	static const char *const prefixes[] = { "st", "imp", "gran", "rodian", "weequay", "reborn", "shadowtrooper",
		"swamptrooper", "bespincop", "rebel", "ugnaught", "morgan", "protocol", "jedi", "prisoner" };
	for ( const char *prefix : prefixes ) {
		if ( !idStr::Cmpn( type, prefix, idStr::Length( prefix ) ) ) {
			return true;
		}
	}
	static const char *const names[] = { "kyle", "rockettrooper", "bespin_cop", "tavion", "desann", "trandoshan",
		"jan", "luke", "lando", "reelo", "bartender", "monmothma", "chiss", "galak" };
	for ( const char *name : names ) {
		if ( !idStr::Icmp( type, name ) ) {
			return true;
		}
	}
	return false;
}

static void CheckKnockdown( idActor &target, idEntity *attacker, const idVec3 &direction ) {
	if ( !idStr::Icmp( target.spawnArgs.GetString( "npc_class" ), "protocol" ) ||
		 !StandardHumanoid( target ) || !target.GetPhysics( )->HasGroundContacts( ) ) {
		return;
	}
	if ( target.IsType( idPlayer::Type ) ) {
		idPlayer &player = static_cast<idPlayer &>( target );
		const bool zoom = player.IsZoomed( ) || player.spawnArgs.GetBool( "binoculars_active" ) ||
						  player.spawnArgs.GetBool( "goggles_active" );
		const int chance = PlayerKnockdownChance( g_skill.GetInteger( ), pm_thirdPerson.GetBool( ), zoom );
		if ( !chance || jk2::RandomInteger( gameLocal.random, chance ) ) {
			return;
		}
	}
	const idVec3 velocity = target.GetPhysics( )->GetLinearVelocity( );
	const float strength = velocity.Length( );
	if ( velocity.z > 100 && strength > 150 + jk2::RandomInteger( gameLocal.random, 201 ) &&
		 attacker && attacker->IsType( idActor::Type ) ) {
		jkxNPC::StaffKnockdown( target, direction, false, strength, attacker );
	}
}

damageImpulse_t DamageImpulse( idActor &target, idEntity *inflictor, idEntity *attacker, const idDict &definition,
							   const idVec3 &direction, int damage ) {
	const gameTitle_t title = CampaignTitle( target.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( title == TITLE_UNSET || damage <= 0 || target.fl.noknockback || target.health <= 0 ||
		 target.IsInVehicle( ) || direction == vec3_zero ) {
		return {};
	}
	const char *name = definition.GetString( "classname" );
	const float			saberScale = title == GAME_JK3 && !idStr::Icmpn( name, "damage_saber_", 13 )
										 ? saberImpact_t::ScaleSP( attacker, target )
										 : 0.0f;
	const impulseMode_t mode =
		saberScale > 0.0f ? impulseMode_t::DIRECT : ImpulseMode( title, name, target.radiusDamage );
	const bool sameTeam = attacker && attacker->IsType( idActor::Type ) && static_cast<idActor *>( attacker )->team == target.team;
	const impulseMode_t timing = TeamImpulse( title, mode, sameTeam, attacker && attacker->IsType( idPlayer::Type ) );
	if ( timing == impulseMode_t::NONE || InOnGroundAnim( target ) ) {
		return {};
	}
	if ( title == GAME_JK3 ) {
		const char *kind = target.spawnArgs.GetString( "npc_class" );
		if ( ActiveRank( target, campaignPower_t::Protect ) == 3 || !idStr::Icmp( kind, "atst" ) ||
			 !idStr::Icmp( kind, "rancor" ) || !idStr::Icmp( kind, "sand_creature" ) || !idStr::Icmp( kind, "wampa" ) ) {
			return {};
		}
	}
	damageImpulse_t impulse;
	impulse.direction = direction;
	impulse.direction.Normalize( );
	// Both SP games reflect downward impacts weakly upward, even in zero gravity.
	if ( impulse.direction.z <= 0.0f ) {
		impulse.direction.z += ( 0.0f - impulse.direction.z ) * 1.2f;
	}
	impulse.strength =
		KnockbackStrength( saberScale > 0.0f ? SaberImpulseStrengthSP( damage, saberScale ) : damage, mode );
	if ( !impulse.strength ) {
		return { };
	}
	if ( timing == impulseMode_t::DEATH || timing == impulseMode_t::FLECHETTE ) {
		return impulse;
	}
	ApplyKnockback( target, impulse );
	if ( target.radiusDamage || mode == impulseMode_t::EXTRA || !idStr::Icmp( name, "thermal_damage" ) ||
		 !idStr::Icmp( name, "flechette_grenade_damage" ) ) {
		CheckKnockdown( target, attacker, impulse.direction );
	}
	return {};
}

void DeathKnockback( idActor &target, const damageImpulse_t &impulse ) {
	if ( impulse.strength > 0 ) {
		ApplyKnockback( target, impulse );
	}
}

} // namespace jkx
