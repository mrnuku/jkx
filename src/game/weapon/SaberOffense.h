#ifndef __GAME_WEAPON_SABER_OFFENSE_H__
#define __GAME_WEAPON_SABER_OFFENSE_H__

#include "SaberSweep.h"

namespace jkx {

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
				 float damageScale, bool phaseWindow ) {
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
				strike_t strike = { owner, *this, damage, damageScale };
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
			idEntityPtr<idEntity> hit;
			hit = target;
			swing.hits.Append( hit );
			if ( target->IsType( idAI::GetClassType( ) ) &&
				 static_cast<idAI *>( target )->TrySaberMeleeParry( owner ) ) {
				swing.Cancel( );
				return false;
			}
			PlaySaberEntitySparks( contact, *target, tip - base );
			target->Damage( &owner, &owner, ( tip - base ).ToNormal( ), damage, damageScale, INVALID_JOINT );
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
