// Copyright (C) 2026 JKX
#ifndef __GAME_WEAPON_SABER_OFFENSE_H__
#define __GAME_WEAPON_SABER_OFFENSE_H__

#include "../OutcastRandom.h"
#include "../ai/AlertEvents.h"
#include "SaberMoveData.h"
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

inline saberMoveName_t FlipOverMove( ) {
	return jk2::RandomInteger( gameLocal.random, 2 ) ? LS_A_FLIP_STAB : LS_A_FLIP_SLASH;
}

inline const char *FlipOverAttack( const idActor &actor, const idEntity &target, const idVec3 &forward,
								   idVec3 &velocity ) {
	velocity = FlipOverVelocity( actor, target, forward );
	return saberMoveData[ FlipOverMove( ) ].anim;
}

// Outcast wp_saber.cpp's near-blade contact tolerance, in map units.
inline float SaberContactTolerance( ) {
	return ( 4.0f + idMath::ClampInt( 0, 3, g_skill.GetInteger( ) ) ) * 2.0f;
}

inline bool SaberInSpecialAttack( const char *name ) {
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

// Academy PM_SaberInSpecialAttack and BG_SaberInSpecialAttack extend
// Outcast's torso test. Only campaign play includes the hanging strike
// and winning super-break animations.
inline bool SpecialAttackForVariant( const char *name, gameVariant_t variant ) {
	if ( SaberInSpecialAttack( name ) ) {
		return true;
	}
	if ( variant != gameVariant_t::JK3SP && variant != gameVariant_t::JK3MP ) {
		return false;
	}
	static const char *const specials[] = { "BOTH_ROLL_STAB",
											"BOTH_BUTTERFLY_FL1",
											"BOTH_BUTTERFLY_FR1",
											"BOTH_JUMPATTACK6",
											"BOTH_JUMPATTACK7",
											"BOTH_SPINATTACK6",
											"BOTH_SPINATTACK7",
											"BOTH_FORCELONGLEAP_ATTACK",
											"BOTH_VS_ATR_S",
											"BOTH_VS_ATL_S",
											"BOTH_VT_ATR_S",
											"BOTH_VT_ATL_S",
											"BOTH_A7_KICK_F",
											"BOTH_A7_KICK_B",
											"BOTH_A7_KICK_R",
											"BOTH_A7_KICK_L",
											"BOTH_A7_KICK_S",
											"BOTH_A7_KICK_BF",
											"BOTH_A7_KICK_RL",
											"BOTH_A7_KICK_F_AIR",
											"BOTH_A7_KICK_B_AIR",
											"BOTH_A7_KICK_R_AIR",
											"BOTH_A7_KICK_L_AIR",
											"BOTH_STABDOWN",
											"BOTH_STABDOWN_STAFF",
											"BOTH_STABDOWN_DUAL",
											"BOTH_A6_SABERPROTECT",
											"BOTH_A7_SOULCAL",
											"BOTH_A1_SPECIAL",
											"BOTH_A2_SPECIAL",
											"BOTH_A3_SPECIAL",
											"BOTH_FLIP_ATTACK7",
											"BOTH_PULL_IMPALE_STAB",
											"BOTH_PULL_IMPALE_SWING",
											"BOTH_ALORA_SPIN_SLASH",
											"BOTH_A6_FB",
											"BOTH_A6_LR",
											"BOTH_A7_HILT" };
	for ( const char *clip : specials ) {
		if ( !idStr::Icmp( name, clip ) ) {
			return true;
		}
	}
	if ( variant == gameVariant_t::JK3SP ) {
		static const char *const campaign[] = {
			"BOTH_HANG_ATTACK",		  "BOTH_LK_S_DL_S_SB_1_W",	"BOTH_LK_S_DL_T_SB_1_W",  "BOTH_LK_S_ST_S_SB_1_W",
			"BOTH_LK_S_ST_T_SB_1_W",  "BOTH_LK_S_S_S_SB_1_W",	"BOTH_LK_S_S_T_SB_1_W",	  "BOTH_LK_DL_DL_S_SB_1_W",
			"BOTH_LK_DL_DL_T_SB_1_W", "BOTH_LK_DL_ST_S_SB_1_W", "BOTH_LK_DL_ST_T_SB_1_W", "BOTH_LK_DL_S_S_SB_1_W",
			"BOTH_LK_DL_S_T_SB_1_W",  "BOTH_LK_ST_DL_S_SB_1_W", "BOTH_LK_ST_DL_T_SB_1_W", "BOTH_LK_ST_ST_S_SB_1_W",
			"BOTH_LK_ST_ST_T_SB_1_W", "BOTH_LK_ST_S_S_SB_1_W",	"BOTH_LK_ST_S_T_SB_1_W" };
		for ( const char *clip : campaign ) {
			if ( !idStr::Icmp( name, clip ) ) {
				return true;
			}
		}
	}
	return false;
}

inline bool SpinningSaberAnim( const char *name ) {
	static const char *const clips[] = {
		"BOTH_T1_BR_BL",		   "BOTH_T1__R__L",			"BOTH_T1__R_BL",	   "BOTH_T1_TR_BL",
		"BOTH_T1_BR_TL",		   "BOTH_T1_BR__L",			"BOTH_T1_TL_BR",	   "BOTH_T1__L_BR",
		"BOTH_T1__L__R",		   "BOTH_T1_BL_BR",			"BOTH_T1_BL__R",	   "BOTH_T1_BL_TR",
		"BOTH_T2_BR__L",		   "BOTH_T2_BR_BL",			"BOTH_T2__R_BL",	   "BOTH_T2__L_BR",
		"BOTH_T2_BL_BR",		   "BOTH_T2_BL__R",			"BOTH_T3_BR__L",	   "BOTH_T3_BR_BL",
		"BOTH_T3__R_BL",		   "BOTH_T3__L_BR",			"BOTH_T3_BL_BR",	   "BOTH_T3_BL__R",
		"BOTH_T4_BR__L",		   "BOTH_T4_BR_BL",			"BOTH_T4__R_BL",	   "BOTH_T4__L_BR",
		"BOTH_T4_BL_BR",		   "BOTH_T4_BL__R",			"BOTH_T5_BR_BL",	   "BOTH_T5__R__L",
		"BOTH_T5__R_BL",		   "BOTH_T5_TR_BL",			"BOTH_T5_BR_TL",	   "BOTH_T5_BR__L",
		"BOTH_T5_TL_BR",		   "BOTH_T5__L_BR",			"BOTH_T5__L__R",	   "BOTH_T5_BL_BR",
		"BOTH_T5_BL__R",		   "BOTH_T5_BL_TR",			"BOTH_ATTACK_BACK",	   "BOTH_CROUCHATTACKBACK1",
		"BOTH_FJSS_TR_BL",		   "BOTH_FJSS_TL_BR",		"BOTH_BUTTERFLY_LEFT", "BOTH_BUTTERFLY_RIGHT",
		"BOTH_JUMPFLIPSLASHDOWN1", "BOTH_JUMPFLIPSTABDOWN",
	};
	for ( const char *clip : clips ) {
		if ( !idStr::Icmp( name, clip ) ) {
			return true;
		}
	}
	return false;
}

// Raven Academy SP bg_pmove.cpp. Leaping transitions bypass the spin penalty.
inline bool LeapingSaberAnim( const char *legs ) {
	static const char *const clips[] = { "BOTH_T7_BR_TL", "BOTH_T7__L_BR", "BOTH_T7__L__R",
										 "BOTH_T7_BL_BR", "BOTH_T7_BL__R", "BOTH_T7_BL_TR" };
	for ( const char *clip : clips ) {
		if ( !idStr::Icmp( legs, clip ) ) {
			return true;
		}
	}
	return false;
}

// Raven PM_SpinningSaberAnim and BG_SpinningSaberAnim both include the
// leaping spins. Only SP ClientAlterSpeed exempts those from the penalty.
inline bool SpinningSaberMovement( const char *legs, bool academy ) {
	if ( SpinningSaberAnim( legs ) ) {
		return true;
	}
	if ( !academy || ( idStr::Icmpn( legs, "BOTH_T6_", 8 ) && idStr::Icmpn( legs, "BOTH_T7_", 8 ) ) ) {
		return academy && !idStr::Icmp( legs, "BOTH_V7_BL_S7" );
	}
	static const char *const clips[] = {
		"BOTH_T6_BR_TL", "BOTH_T6__R_TL", "BOTH_T6__R__L", "BOTH_T6__R_BL", "BOTH_T6_TR_TL", "BOTH_T6_TR__L",
		"BOTH_T6_TR_BL", "BOTH_T6_T__TL", "BOTH_T6_T__BL", "BOTH_T6_TL_BR", "BOTH_T6__L_BR", "BOTH_T6__L__R",
		"BOTH_T6_TL__R", "BOTH_T6_TL_TR", "BOTH_T6__L_TR", "BOTH_T6__L_T_", "BOTH_T6_BL_T_", "BOTH_T6_BR__L",
		"BOTH_T6_BR_BL", "BOTH_T6_BL_BR", "BOTH_T6_BL__R", "BOTH_T6_BL_TR", "BOTH_T7_BR__L", "BOTH_T7_BR_BL",
		"BOTH_T7__R__L", "BOTH_T7__R_BL", "BOTH_T7_TR__L", "BOTH_T7_T___R", "BOTH_T7_TL_BR", "BOTH_T7_TL_TR",
		"BOTH_T7_T__BR", "BOTH_T7__L_TR" };
	for ( const char *clip : clips ) {
		if ( !idStr::Icmp( legs, clip ) ) {
			return true;
		}
	}
	return LeapingSaberAnim( legs );
}

// WP_SaberDamageTrace and PM_InSpecialJump read the current torso even during flight.
inline bool InSpecialJump( const char *torso ) {
	static const char *const jumps[] = {
		"BOTH_WALL_RUN_RIGHT",	 "BOTH_WALL_RUN_RIGHT_STOP", "BOTH_WALL_RUN_RIGHT_FLIP",
		"BOTH_WALL_RUN_LEFT",	 "BOTH_WALL_RUN_LEFT_STOP",	 "BOTH_WALL_RUN_LEFT_FLIP",
		"BOTH_WALL_FLIP_RIGHT",	 "BOTH_WALL_FLIP_LEFT",		 "BOTH_FLIP_BACK1",
		"BOTH_FLIP_BACK2",		 "BOTH_FLIP_BACK3",			 "BOTH_WALL_FLIP_BACK1",
		"BOTH_BUTTERFLY_LEFT",	 "BOTH_BUTTERFLY_RIGHT",	 "BOTH_FJSS_TR_BL",
		"BOTH_FJSS_TL_BR",		 "BOTH_FORCELEAP2_T__B_",	 "BOTH_JUMPFLIPSLASHDOWN1",
		"BOTH_JUMPFLIPSTABDOWN", "BOTH_ARIAL_LEFT",			 "BOTH_ARIAL_RIGHT",
		"BOTH_ARIAL_F1",		 "BOTH_CARTWHEEL_LEFT",		 "BOTH_CARTWHEEL_RIGHT" };
	for ( const char *jump : jumps ) {
		if ( !idStr::Icmp( jump, torso ) ) {
			return true;
		}
	}
	return false;
}

inline bool SaberSweepUsesArc( saberMoveName_t move, const char *torso, bool slowed, bool academy = false ) {
	if ( ( move >= LS_A_TL2BR && move <= LS_A_FLIP_SLASH ) || ( slowed && SaberInTransitionAny( move, academy ) ) ||
		 SpecialAttackForVariant( torso, academy ? gameVariant_t::JK3SP : gameVariant_t::JK2SP ) ||
		 SpinningSaberAnim( torso ) ) {
		return true;
	}
	return InSpecialJump( torso );
}

inline bool SpinFlipOrRollPose( const char *name ) {
	static const char *const clips[] = {
		"BOTH_FLIP_F",
		"BOTH_FLIP_B",
		"BOTH_FLIP_L",
		"BOTH_FLIP_R",
		"BOTH_WALL_RUN_RIGHT_FLIP",
		"BOTH_WALL_RUN_LEFT_FLIP",
		"BOTH_WALL_FLIP_RIGHT",
		"BOTH_WALL_FLIP_LEFT",
		"BOTH_FLIP_BACK1",
		"BOTH_FLIP_BACK2",
		"BOTH_FLIP_BACK3",
		"BOTH_WALL_FLIP_BACK1",
		"BOTH_WALL_RUN_RIGHT",
		"BOTH_WALL_RUN_LEFT",
		"BOTH_WALL_RUN_RIGHT_STOP",
		"BOTH_WALL_RUN_LEFT_STOP",
		"BOTH_ARIAL_LEFT",
		"BOTH_ARIAL_RIGHT",
		"BOTH_ARIAL_F1",
		"BOTH_CARTWHEEL_LEFT",
		"BOTH_CARTWHEEL_RIGHT",
		"BOTH_BUTTERFLY_LEFT",
		"BOTH_BUTTERFLY_RIGHT",
		"BOTH_JUMPFLIPSLASHDOWN1",
		"BOTH_JUMPFLIPSTABDOWN",
		"BOTH_ROLL_F",
		"BOTH_ROLL_B",
		"BOTH_ROLL_L",
		"BOTH_ROLL_R",
		"BOTH_ROLL_FR",
		"BOTH_ROLL_FL",
		"BOTH_ROLL_BR",
		"BOTH_ROLL_BL",
	};
	for ( const char *clip : clips ) {
		if ( !idStr::Icmp( name, clip ) ) {
			return true;
		}
	}
	return jkx::SpinningSaberAnim( name );
}

inline bool MasterSaberDefender( const idActor &actor ) {
	const char *type = actor.spawnArgs.GetString( "npc_class", actor.GetEntityDefName( ) );
	return actor.IsType( idAI::Type ) &&
		   ( !idStr::Icmp( type, "luke" ) || !idStr::Icmp( type, "desann" ) || !idStr::Icmp( type, "tavion" ) );
}

// PM_PowerLevelForSaberAnim, using the converted Outcast torso clip names.
inline int PowerLevelForSaberAnim( const char *name, bool special, int now, int start, int end ) {
	if ( special ) {
		if ( !idStr::Icmp( name, "BOTH_JUMPFLIPSLASHDOWN1" ) || !idStr::Icmp( name, "BOTH_JUMPFLIPSTABDOWN" ) ) {
			return FlipDamageWindow( now, start, end ) ? 3 : 0;
		}
		return 3;
	}
	if ( idStr::Icmpn( name, "BOTH_", 5 ) || !name[ 5 ] || name[ 6 ] < '1' || name[ 6 ] > '5' || name[ 7 ] != '_' ) {
		return 0;
	}
	const int group = name[ 6 ] - '0';
	switch ( idStr::ToUpper( name[ 5 ] ) ) {
		case 'A':
		case 'T':
		case 'S':
		case 'R':
		case 'B':
		case 'D':
			return group == 5 ? 2 : group;
		case 'P':
		case 'K':
		case 'V':
		case 'H':
			return group == 1 ? 1 : 0;
		default:
			return 0;
	}
}

inline bool BreaksOrdinaryGuard( idActor &attacker, const idActor &defender ) {
	const idAnimBlend *pose = attacker.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
	if ( pose == NULL || pose->AnimNum( ) == 0 || pose->IsDone( gameLocal.time ) ) {
		return false;
	}
	const char *name	= pose->AnimFullName( );
	const bool	special = SaberInSpecialAttack( name );
	const bool	speed =
		attacker.IsType( idPlayer::Type ) && attacker.spawnArgs.GetInt( "force_speed_until" ) > gameLocal.time;
	const int power =
		speed ? 3 : PowerLevelForSaberAnim( name, special, gameLocal.time, pose->GetStartTime( ), pose->GetEndTime( ) );
	return power > 2 && !( power == 3 && special && MasterSaberDefender( defender ) );
}

const char *MeleeParryClip( idActor &actor, float yaw, const idVec3 &contact, bool broken );

inline bool TryBladeParry( idEntity &target, idActor &attacker, const idVec3 &start, const idVec3 &contact ) {
	if ( target.IsType( idPlayer::Type ) ) {
		return static_cast<idPlayer &>( target ).TrySaberMeleeParry( attacker, start, contact );
	}
	return target.IsType( idAI::Type ) && static_cast<idAI &>( target ).TrySaberMeleeParry( attacker, start, contact );
}

bool SaberFleshContact( const idEntity &target, const idMaterial *material );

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
	const bool flesh = SaberFleshContact( target, contact.c.material );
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

// The weapon uses this attack timer to gate missile defense.
class saberOffense_t {
public:
	bool Begin( int rank, int now, int duration, bool academySP = false ) {
		if ( !SaberOffenseSupported( rank, academySP ) || duration <= 0 || duration > SABER_MAX_SWING_MSEC ||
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
