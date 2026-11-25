#ifndef __GAME_WEAPON_SABER_OFFENSE_H__
#define __GAME_WEAPON_SABER_OFFENSE_H__

#include "SaberSweep.h"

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

// Ordinary strong swings and butterflies overpower a normal parry in
// WP_SaberApplyDamage's collision resolution. Read the attacker's current
// animation; Tavion uses style 5 but her ordinary swings have medium power.
inline bool BreaksOrdinaryGuard( idActor &attacker, const idActor &defender ) {
	const idAnimBlend *pose = attacker.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
	if ( pose == NULL || pose->AnimNum( ) == 0 || pose->IsDone( gameLocal.time ) ) {
		return false;
	}
	const char *name		  = pose->AnimName( );
	const char *strongMoves[] = { "BOTH_A3_", "BOTH_T3_", "BOTH_S3_", "BOTH_R3_", "BOTH_B3_", "BOTH_D3_" };
	for ( const char *prefix : strongMoves ) {
		if ( idStr::Icmpn( name, prefix, 8 ) == 0 ) {
			return true;
		}
	}
	// Outcast lowers special attack power against its master NPCs.
	if ( defender.IsType( idAI::Type ) && defender.spawnArgs.GetBool( "saber_equipped" ) ) {
		const int style = defender.spawnArgs.GetInt( "saber_style", "-1" );
		if ( style == 0 || style == 4 || style == 5 ) {
			return false;
		}
	}
	return idStr::Icmp( name, "BOTH_BUTTERFLY_LEFT" ) == 0 || idStr::Icmp( name, "BOTH_BUTTERFLY_RIGHT" ) == 0;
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

// MD5 traces identify a joint on the struck triangle. Walk its parents so
// finger, face and twist joints inherit the retail hit-location group.
inline float DuelHitFraction( const idAnimator &animator, int joint ) {
	const idDeclModelDef *model = animator.ModelDef( );
	if ( model == NULL ) {
		return 0.0f;
	}
	const int *parents = model->JointParents( );
	while ( joint >= 0 && joint < model->NumJoints( ) ) {
		const char *name = model->GetJointName( joint );
		if ( idStr::Icmp( name, "rhand" ) == 0 || idStr::Icmp( name, "lhand" ) == 0 ) {
			return 0.01f;
		}
		if ( idStr::Icmp( name, "cranium" ) == 0 || idStr::Icmp( name, "cervical" ) == 0 ) {
			return 0.10f;
		}
		if ( name[ 0 ] == 'r' || name[ 0 ] == 'l' ) {
			if ( idStr::Icmpn( name + 1, "femur", 5 ) == 0 || idStr::Icmp( name + 1, "tibia" ) == 0 ) {
				return 0.20f;
			}
			if ( idStr::Icmpn( name + 1, "humerus", 7 ) == 0 || idStr::Icmpn( name + 1, "radius", 6 ) == 0 ||
				 idStr::Icmp( name + 1, "talus" ) == 0 || idStr::Icmp( name + 1, "tarsal" ) == 0 ) {
				return 0.05f;
			}
			if ( idStr::Icmp( name + 1, "clavical" ) == 0 ) {
				return 0.15f;
			}
		}
		if ( idStr::Icmp( name, "pelvis" ) == 0 || idStr::Icmp( name, "thoracic" ) == 0 ||
			 idStr::Icmp( name, "upper_lumbar" ) == 0 || idStr::Icmp( name, "lower_lumbar" ) == 0 ) {
			return 0.30f;
		}
		if ( parents == NULL || parents[ joint ] >= joint ) {
			break;
		}
		joint = parents[ joint ];
	}
	return 0.0f;
}

inline bool TryBladeParry( idEntity &target, idActor &attacker, const idVec3 &start, const idVec3 &contact ) {
	if ( target.IsType( idPlayer::Type ) ) {
		return static_cast<idPlayer &>( target ).TrySaberMeleeParry( attacker, start, contact );
	}
	return target.IsType( idAI::Type ) && static_cast<idAI &>( target ).TrySaberMeleeParry( attacker, start, contact );
}

inline void BladeClashEffect( const idVec3 &point, const idVec3 &direction ) {
	const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/saber_entity_sparks", false );
	if ( effect != NULL && direction.LengthSqr( ) > 0.0f ) {
		gameLocal.PlayEffect( effect, point, direction.ToNormal( ).ToMat3( ) );
	}
}

inline void PlaySaberEntitySparks( const trace_t &contact, const idEntity &target, const idVec3 &bladeDirection,
								   bool fleshContact = true ) {
	if ( contact.c.material != NULL && ( contact.c.material->GetSurfaceFlags( ) & SURF_NOIMPACT ) != 0 ) {
		return;
	}
	const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/saber_entity_sparks", false );
	if ( effect == NULL ) {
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
	const idVec4 tint = flesh ? idVec4( 1.0f, 0.55f, 0.37f, 1.0f ) : vec4_one;
	gameLocal.PlayEffect( effect, contact.c.point, normal.ToMat3( ), false, vec3_origin, false, false, EC_IMPACT,
						  tint );
	// Retail blood_sparks invokes blaster/flesh_impact on living actors.
	// Blade parries and mechanical targets keep their spark-only contact.
	if ( fleshContact && flesh && target.IsType( idActor::Type ) ) {
		const idDecl *smoke = declManager->FindType( DECL_EFFECT, "effects/saber_flesh_smoke", false );
		if ( smoke != NULL ) {
			gameLocal.PlayEffect( smoke, contact.c.point, normal.ToMat3( ) );
		}
	}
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
