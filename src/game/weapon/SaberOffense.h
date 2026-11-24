#ifndef __GAME_WEAPON_SABER_OFFENSE_H__
#define __GAME_WEAPON_SABER_OFFENSE_H__

#include "SaberSweep.h"

namespace jkx {

// PM_SaberFlipOverAttackMove uses the same launch for the stab and slash.
inline const char *FlipOverAttack( const idActor &actor, const idEntity &target, const idVec3 &forward,
								   idVec3 &velocity ) {
	const idBounds bounds = target.GetPhysics( )->GetBounds( );
	const float	   rise	  = target.GetPhysics( )->GetOrigin( ).z - actor.GetPhysics( )->GetOrigin( ).z;
	velocity			  = forward * 150.0f;
	velocity.z			  = idMath::ClampFloat( rise <= 0.0f ? 200.0f : 50.0f, 400.0f,
												( bounds[ 1 ].z - bounds[ 0 ].z ) * ( 250.0f / 64.0f ) + rise * 1.5f );
	return gameLocal.random.RandomInt( 2 ) == 0 ? "BOTH_JUMPFLIPSTABDOWN" : "BOTH_JUMPFLIPSLASHDOWN1";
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

inline bool ResolveDuelistContact( idEntity &target, const idVec3 &base, const idVec3 &tip, const char *damage,
								   int attackPower, trace_t &contact, float &scale ) {
	if ( target.IsType( idAI::Type ) && target.health > 0 && target.spawnArgs.GetBool( "saber_equipped" ) ) {
		modelTrace_t hitModel;
		if ( target.GetModelDefHandle( ) < 0 ||
			 !gameRenderWorld->ModelTrace( hitModel, target.GetModelDefHandle( ), base, tip, 2.0f ) ) {
			return false;
		}
		contact.c.point		  = hitModel.point;
		contact.c.normal	  = hitModel.normal;
		contact.c.material	  = hitModel.material;
		const idDict *def	  = gameLocal.FindEntityDefDict( damage, false );
		const float	  nominal = def != NULL ? def->GetFloat( "damage" ) : 0.0f;
		if ( nominal > 0.0f ) {
			const float fraction   = DuelHitFraction( *target.GetAnimator( ), hitModel.jointNumber );
			const float baseDamage = 2.5f * attackPower;
			const float cap		   = ( fraction > 0.0f ? 50.0f * fraction : 33.0f ) * baseDamage;
			scale				   = Min( scale, Max( 5.0f, idMath::Ceil( cap ) ) / nominal );
			if ( g_debugDamageDetails.GetBool( ) ) {
				gameLocal.Printf( "Saber duel contact %s: joint=%d location=%.2f power=%d damage=%.1f\n",
								  target.GetName( ), hitModel.jointNumber, fraction, attackPower, nominal * scale );
			}
		}
	}
	return true;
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

// The weapon owns this state and calls Sample once per authoritative frame
// from the *flash socket on its bound world hilt. The damage window comes from
// the length of the attack animation played by the weapon.
class saberOffense_t {
public:
	static constexpr int MAX_HITS = 64;

	bool Begin( int rank, int now, int duration ) {
		if ( !SaberOffenseSupported( rank ) || duration <= 0 || duration > SABER_MAX_SWING_MSEC ||
			 ( this->duration > 0 && now - started < this->duration ) ) {
			return false;
		}
		started		   = now;
		this->duration = duration;
		hits.Clear( );
		previous = false;
		return true;
	}

	bool IsActive( ) const {
		return duration > 0;
	}

	void Cancel( ) {
		duration = 0;
		previous = false;
		hits.Clear( );
	}

	void Sample( idPlayer &owner, int rank, const idVec3 &base, const idVec3 &tip, const char *damage,
				 float damageScale, bool phaseWindow, int attackPower ) {
		if ( !gameLocal.isNewFrame || gameLocal.isClient || gameLocal.isMultiplayer ) {
			return;
		}
		if ( !SaberOffenseSupported( rank ) || owner.health <= 0 || duration == 0 ||
			 gameLocal.time - started >= duration ) {
			Cancel( );
			return;
		}
		if ( ( !phaseWindow || SaberDamageWindow( gameLocal.time - started, duration ) ) && damage[ 0 ] != '\0' ) {
			// A world obstacle between the owner and a clipping weapon socket
			// must not turn a visible swing into damage through that obstacle.
			trace_t clearance;
			gameLocal.TracePoint( &owner, clearance, owner.GetPhysics( )->GetAbsBounds( ).GetCenter( ), base,
								  MASK_SOLID, &owner );
			if ( clearance.fraction == 1.0f ) {
				idBounds reach( base );
				reach.AddPoint( tip );
				if ( previous ) {
					reach.AddPoint( oldBase );
					reach.AddPoint( oldTip );
				}
				// A defending hilt can sit outside its owner's movement hull.
				reach.ExpandSelf( SABER_BLADE_LENGTH + 32.0f );
				idEntity *nearby[ MAX_GENTITIES ];
				const int count =
					gameLocal.EntitiesTouchingBounds( &owner, reach, CONTENTS_BODY, nearby, MAX_GENTITIES );
				strike_t strike = { owner, *this, damage, damageScale, attackPower, nearby, count };
				TraceSaberSweep( base, tip, oldBase, oldTip, previous, strike );
				if ( !IsActive( ) ) {
					return;
				}
				oldBase	 = base;
				oldTip	 = tip;
				previous = true;
				return;
			}
		}
		previous = false;
	}

	void Save( idSaveGame &out ) const {
		out.WriteInt( started );
		out.WriteInt( duration );
		out.WriteBool( previous );
		out.WriteVec3( oldBase );
		out.WriteVec3( oldTip );
		out.WriteInt( hits.Num( ) );
		for ( int i = 0; i < hits.Num( ); ++i ) {
			hits[ i ].Save( &out );
		}
	}

	void Restore( idRestoreGame &in ) {
		Cancel( );
		int count;
		in.ReadInt( started );
		in.ReadInt( duration );
		in.ReadBool( previous );
		in.ReadVec3( oldBase );
		in.ReadVec3( oldTip );
		in.ReadInt( count );
		if ( duration < 0 || duration > SABER_MAX_SWING_MSEC || count < 0 || count > MAX_HITS ) {
			in.Error( "Invalid saved JKX saber swing" );
			return;
		}
		hits.SetNum( count );
		for ( int i = 0; i < count; ++i ) {
			hits[ i ].Restore( &in );
		}
	}

private:
	struct strike_t {
		idPlayer	   &owner;
		saberOffense_t &swing;
		const char	   *damage;
		float			damageScale;
		int				attackPower;
		idEntity	  **nearby;
		int				count;

		bool operator( )( const idVec3 &base, const idVec3 &tip ) {
			if ( swing.hits.Num( ) == MAX_HITS ) {
				return false;
			}
			trace_t clearance;
			gameLocal.TracePoint( &owner, clearance, owner.GetPhysics( )->GetAbsBounds( ).GetCenter( ), base,
								  MASK_SOLID, &owner );
			if ( clearance.fraction != 1.0f ) {
				return true;
			}
			trace_t contact;
			gameLocal.TracePoint( &owner, contact, base, tip, MASK_SHOT_RENDERMODEL | CONTENTS_BODY, &owner );
			for ( int i = 0; i < count; ++i ) {
				idEntity *guard = nearby[ i ];
				if ( guard != &owner && guard->spawnArgs.GetBool( "saber_equipped" ) &&
					 TryBladeParry( *guard, owner, base, contact.endpos ) ) {
					swing.Cancel( );
					return false;
				}
			}
			if ( contact.fraction >= 1.0f || contact.c.entityNum < 0 || contact.c.entityNum >= ENTITYNUM_WORLD ) {
				return true;
			}
			idEntity *target = gameLocal.entities[ contact.c.entityNum ];
			if ( target == NULL || target == &owner || !target->fl.takedamage ) {
				return true;
			}
			for ( int i = 0; i < swing.hits.Num( ); ++i ) {
				if ( swing.hits[ i ].GetEntity( ) == target ) {
					return true;
				}
			}
			float scale = damageScale;
			if ( !ResolveDuelistContact( *target, base, tip, damage, attackPower, contact, scale ) ) {
				return true;
			}
			idEntityPtr<idEntity> hit;
			hit = target;
			swing.hits.Append( hit );
			PlaySaberEntitySparks( contact, *target, tip - base );
			target->Damage( &owner, &owner, ( tip - base ).ToNormal( ), damage, scale, INVALID_JOINT );
			return true;
		}
	};

	int											  started  = 0;
	int											  duration = 0;
	bool										  previous = false;
	idVec3										  oldBase  = vec3_origin;
	idVec3										  oldTip   = vec3_origin;
	idStaticList<idEntityPtr<idEntity>, MAX_HITS> hits;
};

} // namespace jkx

#endif
