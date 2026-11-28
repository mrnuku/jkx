#ifndef __GAME_WEAPON_SABER_OFFENSE_H__
#define __GAME_WEAPON_SABER_OFFENSE_H__

#include "../ai/AlertEvents.h"
#include "SaberSweep.h"
#include "SaberClash.h"

namespace jkx {

// PM_SaberJumpAttackMove launches along view yaw, independently of the opponent.
inline const char *StrongJumpAttack( const idVec3 &forward, idVec3 &velocity ) {
	velocity   = forward * 200.0f;
	velocity.z = 180.0f;
	return "BOTH_FORCELEAP2_T__B_";
}

// PM_SaberFlipOverAttackMove uses the same launch for the stab and slash.
inline idVec3 FlipOverVelocity( const idActor &actor, const idEntity &target, const idVec3 &forward ) {
	const idBounds bounds = target.GetPhysics( )->GetBounds( );
	const float	   rise	  = target.GetPhysics( )->GetOrigin( ).z - actor.GetPhysics( )->GetOrigin( ).z;
	idVec3		   velocity = forward * 150.0f;
	velocity.z			  = idMath::ClampFloat( rise <= 0.0f ? 200.0f : 50.0f, 400.0f,
												( bounds[ 1 ].z - bounds[ 0 ].z ) * ( 250.0f / 64.0f ) + rise * 1.5f );
	return velocity;
}

inline const char *FlipOverAttack( const idActor &actor, const idEntity &target, const idVec3 &forward,
								   idVec3 &velocity ) {
	velocity = FlipOverVelocity( actor, target, forward );
	return gameLocal.random.RandomInt( 2 ) != 0 ? "BOTH_JUMPFLIPSTABDOWN" : "BOTH_JUMPFLIPSLASHDOWN1";
}

// Outcast wp_saber.cpp's near-blade contact tolerance, in map units.
inline float SaberContactTolerance( ) {
	return ( 4.0f + idMath::ClampInt( 0, 3, g_skill.GetInteger( ) ) ) * 2.0f;
}

inline bool SpecialAttackClip( const char *name ) {
	const char *specialMoves[] = { "BOTH_A2_STABBACK1",		  "BOTH_ATTACK_BACK",	  "BOTH_CROUCHATTACKBACK1",
								   "BOTH_BUTTERFLY_LEFT",	  "BOTH_BUTTERFLY_RIGHT", "BOTH_FJSS_TR_BL",
								   "BOTH_FJSS_TL_BR",		  "BOTH_LUNGE2_B__T_",	  "BOTH_FORCELEAP2_T__B_",
								   "BOTH_JUMPFLIPSLASHDOWN1", "BOTH_JUMPFLIPSTABDOWN" };
	for ( const char *clip : specialMoves ) {
		if ( !idStr::Icmp( name, clip ) ) {
			return true;
		}
	}
	return false;
}

// PM_PowerLevelForSaberAnim reads the playing torso clip. WP_SaberDamageTrace
// lowers a special strike against the three master classes before resolving contact.
inline bool BreaksOrdinaryGuard( idActor &attacker, const idActor &defender ) {
	const idAnimBlend *pose = attacker.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
	if ( pose == NULL || pose->AnimNum( ) == 0 || pose->IsDone( gameLocal.time ) ) {
		return false;
	}
	const char *name		  = pose->AnimFullName( );
	const char *strongMoves[] = { "BOTH_A3_", "BOTH_T3_", "BOTH_S3_", "BOTH_R3_", "BOTH_B3_", "BOTH_D3_",
								  "BOTH_A4_", "BOTH_T4_", "BOTH_S4_", "BOTH_R4_", "BOTH_B4_", "BOTH_D4_" };
	for ( const char *prefix : strongMoves ) {
		if ( idStr::Icmpn( name, prefix, 8 ) == 0 ) {
			return true;
		}
	}
	const bool speed =
		attacker.IsType( idPlayer::Type ) && attacker.spawnArgs.GetInt( "force_speed_until" ) > gameLocal.time;
	const char *type = defender.GetEntityDefName( );
	const bool	master =
		defender.IsType( idAI::Type ) &&
		( !idStr::Icmp( type, "desann" ) || !idStr::Icmp( type, "tavion" ) || !idStr::Icmp( type, "luke" ) );
	if ( !idStr::Icmp( name, "BOTH_JUMPFLIPSLASHDOWN1" ) || !idStr::Icmp( name, "BOTH_JUMPFLIPSTABDOWN" ) ) {
		return !master && ( speed || FlipDamageWindow( gameLocal.time, pose->GetStartTime( ), pose->GetEndTime( ) ) );
	}
	if ( SpecialAttackClip( name ) ) {
		return !master;
	}
	return speed || !idStr::Icmpn( name, "BOTH_K1_S1_", 11 );
}

// WP_SaberBlockNonRandom and the Outcast LS_PARRY_* animation table.
inline const char *MeleeParryClip( const idVec3 &eye, const idVec3 &right, const idVec3 &contact, bool broken ) {
	idVec3		side   = contact - eye;
	const float height = side.z;
	side.z			   = 0.0f;
	side.Normalize( );
	const float dot = side * right;
	if ( height <= -22.0f ) {
		return dot >= 0.0f ? ( broken ? "BOTH_H1_S1_BL" : "BOTH_P1_S1_BL" )
						   : ( broken ? "BOTH_H1_S1_BR" : "BOTH_P1_S1_BR" );
	}
	const float threshold = height > -5.0f ? 0.3f : 0.1f;
	if ( dot > threshold ) {
		return broken ? "BOTH_H1_S1_TR" : "BOTH_P1_S1_TR";
	}
	if ( dot < -threshold ) {
		return broken ? "BOTH_H1_S1_TL" : "BOTH_P1_S1_TL";
	}
	return broken ? "BOTH_H1_S1_T_" : SABER_PARRY_ANIM;
}

inline bool TryBladeParry( idEntity &target, idActor &attacker, const idVec3 &start, const idVec3 &contact ) {
	if ( target.IsType( idPlayer::Type ) ) {
		return static_cast<idPlayer &>( target ).TrySaberMeleeParry( attacker, start, contact );
	}
	return target.IsType( idAI::Type ) && static_cast<idAI &>( target ).TrySaberMeleeParry( attacker, start, contact );
}

inline void PlaySaberEntitySparks( const trace_t &contact, const idEntity &target, const idVec3 &bladeDirection,
								   bool fleshContact = true ) {
	if ( contact.c.material != NULL && ( contact.c.material->GetSurfaceFlags( ) & SURF_NOIMPACT ) != 0 ) {
		return;
	}
	idVec3 normal = contact.c.normal;
	if ( normal.Normalize( ) == 0.0f ) {
		normal = -bladeDirection.ToNormal( );
		if ( normal.LengthSqr( ) == 0.0f ) {
			return;
		}
	}
	const char *defaultBleed = idStr::Icmp( target.spawnArgs.GetString( "death_af" ), "jk2_humanoid" ) == 0 ? "1" : "0";
	const bool	flesh = target.IsType( idPlayer::Type ) ||
						( contact.c.material != NULL && contact.c.material->GetSurfaceType( ) == SURFTYPE_FLESH ) ||
						target.spawnArgs.GetBool( "bleed", defaultBleed );
	// Retail blood_sparks runs blaster/flesh_impact on organic bodies.
	const bool	  organic = fleshContact && flesh && target.IsType( idActor::Type );
	const char	 *name	  = organic ? "effects/saber_flesh_smoke" : "effects/saber_entity_sparks";
	const idDecl *effect  = declManager->FindType( DECL_EFFECT, name, false );
	if ( effect != NULL ) {
		const idVec4 tint = flesh && !organic ? idVec4( 1.0f, 0.55f, 0.37f, 1.0f ) : vec4_one;
		gameLocal.PlayEffect( effect, contact.c.point, normal.ToMat3( ), false, vec3_origin, false, false, EC_IMPACT,
							  tint );
	}
}

inline bool HitBreakableWithHilt( idActor &owner, const trace_t &trace, const idVec3 &direction ) {
	idEntity *target = gameLocal.GetTraceEntity( trace );
	if ( target == NULL || !target->fl.takedamage || target->health <= 0 ||
		 !target->spawnArgs.GetBool( "breakable" ) ) {
		return false;
	}
	const int before = target->health;
	const int amount = before > 50 && !target->spawnArgs.GetBool( "breakable_glass" ) ? 20 : 2 * before;
	target->Damage( &owner, &owner, direction, "damage_saber_brush", amount, INVALID_JOINT );
	jkx::PlaySaberEntitySparks( trace, *target, direction );
	if ( owner.IsType( idPlayer::Type ) ) {
		jk2::AddAlertEvent( owner, trace.endpos, 256.0f, jk2::alertLevel_t::DISCOVERED, jk2::alertType_t::SOUND );
		jk2::AddAlertEvent( owner, trace.endpos, 512.0f, jk2::alertLevel_t::DISCOVERED, jk2::alertType_t::SIGHT, false,
							50.0f );
	}
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "SABER_HILT_BRUSH t=%d owner=%s target=%s damage=%d health=%d before=%d\n", gameLocal.time,
						  owner.GetName( ), target->GetName( ), amount, target->health, before );
	}
	return true;
}

// The weapon uses this attack timer to gate missile defense.
class saberOffense_t {
public:

	bool Begin( int rank, int now, int duration ) {
		if ( !SaberOffenseSupported( rank ) || duration <= 0 || duration > SABER_MAX_SWING_MSEC ||
			 ( this->duration > 0 && now - started < this->duration ) ) {
			return false;
		}
		started		   = now;
		this->duration = duration;
		return true;
	}

	bool IsActive( ) const {
		return duration > 0;
	}

	void Cancel( ) {
		duration = 0;
	}

	void Save( idSaveGame &out ) const {
		out.WriteInt( started );
		out.WriteInt( duration );
	}

	void Restore( idRestoreGame &in ) {
		Cancel( );
		in.ReadInt( started );
		in.ReadInt( duration );
		if ( duration < 0 || duration > SABER_MAX_SWING_MSEC ) {
			in.Error( "Invalid saved saber swing" );
		}
	}

private:
	int started	 = 0;
	int duration = 0;
};

} // namespace jkx

#endif
