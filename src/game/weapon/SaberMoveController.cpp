#include "../Game_local.h"
#include "SaberMoveController.h"

// Decision and playback rules adapted from Outcast SP PM_SetSaberMove,
// PM_SaberKataDone and PM_SpinningSaberAnim (Raven Software / OpenJK).
using namespace jkx;

static idCVar d_saberBattleLog( "d_saberBattleLog", "0", CVAR_GAME | CVAR_BOOL,
								"log actual held saber animation frames and world blade endpoints" );

void jkxSaberMoveController::Reset( ) {
	SetMove( LS_READY );
	startTime = 0;
	endTime	  = 0;
}

void jkxSaberMoveController::SetMove( saberMoveName_t move ) {
	current = move;
	if ( move == LS_READY || move == LS_A_FLIP_STAB || move == LS_A_FLIP_SLASH ) {
		chainCount = 0;
	} else if ( move >= LS_A_TL2BR && move <= LS_A_JUMP_T__B_ ) {
		++chainCount;
	}
}

bool jkxSaberMoveController::Committed( ) const {
	return current != LS_READY && gameLocal.time < endTime;
}

bool jkxSaberMoveController::MayStart( saberMoveName_t move, event_t event ) const {
	if ( move <= LS_READY || move >= LS_MOVE_MAX ) {
		return false;
	}
	if ( !Committed( ) ) {
		return true;
	}
	switch ( event ) {
		case BLADE_CONTACT:
			return Phase( move ) == PHASE_RECOIL || Phase( move ) == PHASE_GUARD;
		case JUMP_ATTACK:
			return ( Phase( ) == PHASE_STRIKE || Phase( ) == PHASE_TRANSITION ) &&
				   ( move == LS_A_FLIP_SLASH || move == LS_A_FLIP_STAB || move == LS_A_JUMP_T__B_ ) &&
				   gameLocal.time - startTime < 500;
		case PREDICTED_GUARD:
			return Phase( ) == PHASE_GUARD || Phase( ) == PHASE_RETURN;
		default:
			return false;
	}
}

void jkxSaberMoveController::BindPose( idActor &actor, saberMoveName_t move, int style, bool civilian, bool both,
									   event_t event ) {
	static const char *const reasons[] = { "advance", "blade_contact", "bolt_contact", "jump_attack",
										   "predicted_guard" };
	if ( Committed( ) && d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_REPLACE actor=%s old=%s new=%s end=%d time=%d event=%s\n", actor.GetName( ),
						  saberMoveData[ current ].name, saberMoveData[ move ].name, endTime, gameLocal.time,
						  reasons[ event ] );
	}
	SetMove( move );
	idAnimator	&animator = *actor.GetAnimator( );
	idAnimBlend *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO );
	idAnimBlend *legs  = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const float	 rate  = torso->GetPlaybackRate( ) * Rate( move, style, civilian );
	torso->SetPlaybackRate( gameLocal.time, rate );
	if ( legs->AnimNum( ) == torso->AnimNum( ) && legs->GetStartTime( ) == torso->GetStartTime( ) ) {
		legs->SetPlaybackRate( gameLocal.time, rate );
	}
	startTime = torso->GetStartTime( );
	endTime	  = torso->GetEndTime( );
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_BIND actor=%s move=%d clip=%s both=%d blend=%d rate=%.3f start=%d end=%d event=%s\n",
						  actor.GetName( ), int( move ), torso->AnimName( ), int( both ),
						  saberMoveData[ move ].blendTime, torso->GetPlaybackRate( ), startTime, endTime,
						  reasons[ event ] );
	}
}

void jkxSaberMoveController::Save( idSaveGame *out ) const {
	out->WriteInt( current );
	out->WriteInt( chainCount );
	out->WriteInt( startTime );
	out->WriteInt( endTime );
}

void jkxSaberMoveController::Restore( idRestoreGame *in ) {
	int saved;
	in->ReadInt( saved );
	in->ReadInt( chainCount );
	in->ReadInt( startTime );
	in->ReadInt( endTime );
	if ( saved < LS_NONE || saved >= LS_MOVE_MAX || chainCount < 0 ) {
		in->Error( "Invalid saved saber move" );
		return;
	}
	current = static_cast<saberMoveName_t>( saved );
}

saberMoveName_t jkxSaberMoveController::Cut( saberQuadrant_t start ) {
	for ( int i = LS_A_TL2BR; i <= LS_A_T2B; ++i ) {
		if ( saberMoveData[ i ].startQuad == start ) {
			return static_cast<saberMoveName_t>( i );
		}
	}
	return LS_NONE;
}

saberMoveName_t jkxSaberMoveController::Start( saberQuadrant_t start ) {
	const saberMoveName_t cut = Cut( start );
	return cut == LS_NONE ? LS_NONE : static_cast<saberMoveName_t>( LS_S_TL2BR + cut - LS_A_TL2BR );
}

saberMoveName_t jkxSaberMoveController::Chain( saberQuadrant_t from, saberQuadrant_t to ) {
	const saberMoveName_t transition = transitionMove[ from ][ to ];
	return transition != LS_NONE ? transition : Cut( to );
}

bool jkxSaberMoveController::CanChain( int style, saberQuadrant_t from, saberQuadrant_t to ) const {
	if ( style == 2 ) {
		return chainCount <= 2 + gameLocal.random.RandomInt( 4 );
	}
	if ( style == 3 ) {
		if ( chainCount > 2 + gameLocal.random.RandomInt( 2 ) ) {
			return false;
		}
		static const int angles[ 8 ][ 8 ] = {
			{ 0, 45, 90, 135, 180, 215, 270, 45 }, { 45, 0, 45, 90, 135, 180, 215, 90 },
			{ 90, 45, 0, 45, 90, 135, 180, 135 },  { 135, 90, 45, 0, 45, 90, 135, 180 },
			{ 180, 135, 90, 45, 0, 45, 90, 135 },  { 215, 180, 135, 90, 45, 0, 45, 90 },
			{ 270, 215, 180, 135, 90, 45, 0, 45 }, { 45, 90, 135, 180, 135, 90, 45, 0 },
		};
		const int angle = angles[ from ][ to ];
		return chainCount == 0 || ( angle >= 135 && angle <= 215 && chainCount <= ( angle == 180 ? 1 : 2 ) );
	}
	return true;
}

idStr jkxSaberMoveController::Clip( saberMoveName_t move, int style ) {
	idStr clip = saberMoveData[ move ].anim;
	if ( move == LS_READY ) {
		if ( style == 1 || style == 5 ) {
			return "BOTH_SABERFAST_STANCE";
		}
		if ( style == 3 ) {
			return "BOTH_SABERSLOW_STANCE";
		}
	}
	if ( ( move >= LS_A_TL2BR && move <= LS_A_T2B ) || ( move >= LS_S_TL2BR && move <= LS_D1_B_ ) ) {
		clip[ 6 ] = '0' + style;
	}
	return clip;
}

float jkxSaberMoveController::Rate( saberMoveName_t move, int style, bool civilian ) {
	if ( civilian && style == 1 &&
		 ( Phase( move ) == PHASE_START || Phase( move ) == PHASE_STRIKE || Phase( move ) == PHASE_RETURN ||
		   Phase( move ) == PHASE_TRANSITION || ( move >= LS_B1_BR && move <= LS_D1_B_ ) ) ) {
		return FullBody( move, style ) ? 1.0f : 0.75f;
	}
	if ( move >= LS_T1_BR__R && move <= LS_T1_BL__L ) {
		if ( style == 1 || style == 5 ) {
			return 1.5f;
		}
		if ( style == 3 ) {
			return 0.75f;
		}
	}
	return 1.0f;
}

bool jkxSaberMoveController::FullBody( saberMoveName_t move, int style ) {
	if ( move >= LS_A_BACKSTAB && move <= LS_A_FLIP_SLASH ) {
		return true;
	}
	switch ( move ) {
		case LS_T1_BR__L:
		case LS_T1_BR_BL:
		case LS_T1__R_BL:
		case LS_T1__L_BR:
		case LS_T1_BL_BR:
		case LS_T1_BL__R:
			return true;
		case LS_T1__R__L:
		case LS_T1_TR_BL:
		case LS_T1_BR_TL:
		case LS_T1_TL_BR:
		case LS_T1__L__R:
		case LS_T1_BL_TR:
			return style == 1 || style == 5;
		default:
			return false;
	}
}

jkxSaberMoveController::phase_t jkxSaberMoveController::Phase( saberMoveName_t move ) {
	if ( move >= LS_S_TL2BR && move <= LS_S_T2B ) {
		return PHASE_START;
	}
	if ( move >= LS_A_TL2BR && move <= LS_A_T2B ) {
		return PHASE_STRIKE;
	}
	if ( move >= LS_A_BACKSTAB && move <= LS_A_FLIP_SLASH ) {
		return PHASE_SPECIAL;
	}
	if ( move >= LS_T1_BR__R && move <= LS_T1_BL__L ) {
		return PHASE_TRANSITION;
	}
	if ( move >= LS_H1_T_ && move <= LS_REFLECT_LL ) {
		return PHASE_GUARD;
	}
	if ( move >= LS_B1_BR && move <= LS_B1_BL ) {
		return PHASE_RECOIL;
	}
	if ( move >= LS_R_TL2BR && move <= LS_R_T2B ) {
		return PHASE_RETURN;
	}
	return PHASE_NONE;
}

saberMoveName_t jkxSaberMoveController::Special( const char *clip ) {
	for ( int i = LS_A_BACKSTAB; i <= LS_A_FLIP_SLASH; ++i ) {
		if ( idStr::Icmp( saberMoveData[ i ].anim, clip ) == 0 ) {
			return static_cast<saberMoveName_t>( i );
		}
	}
	return LS_NONE;
}

saberMoveName_t jkxSaberMoveController::Successor( bool chain, saberQuadrant_t next, int style, saberMoveName_t intent,
												   bool npc ) const {
	const saberMoveData_t &data = saberMoveData[ current ];
	if ( current == LS_READY ) {
		return chain ? Start( next ) : LS_READY;
	}
	if ( intent != LS_NONE ) {
		next = saberMoveData[ intent ].startQuad;
	}
	switch ( Phase( current ) ) {
		case PHASE_START:
		case PHASE_TRANSITION:
			return data.chainAttack;
		case PHASE_STRIKE:
			if ( chain && next != SABER_B && CanChain( style, data.endQuad, next ) ) {
				return Phase( intent ) == PHASE_TRANSITION ? intent : Chain( data.endQuad, next );
			}
			return data.chainIdle;
		case PHASE_RECOIL:
			if ( !chain && npc && ( style != 3 || chainCount <= gameLocal.random.RandomInt( 2 ) ) &&
				 ( style != 2 || chainCount <= 2 + gameLocal.random.RandomInt( 4 ) ) ) {
				return data.chainAttack;
			}
			if ( !chain || !CanChain( style, data.endQuad, next ) ) {
				return data.chainIdle;
			}
			return next == data.endQuad ? data.chainAttack : Cut( next );
		case PHASE_GUARD:
			if ( chain && current >= LS_PARRY_UP ) {
				return intent == LS_NONE ? Cut( data.endQuad ) : intent;
			}
			return LS_READY;
		case PHASE_SPECIAL:
			return current == LS_A_JUMP_T__B_ ? LS_R_T2B : data.chainIdle;
		default:
			return LS_READY;
	}
}

saberMoveName_t jkxSaberMoveController::Reflect( const idVec3 &offset, const idVec3 &left ) {
	const float side = offset * left;
	if ( offset.z < 0.0f ) {
		return side >= 0.0f ? LS_REFLECT_LL : LS_REFLECT_LR;
	}
	if ( idMath::Fabs( side ) > 4.0f ) {
		return side >= 0.0f ? LS_REFLECT_UR : LS_REFLECT_UL;
	}
	return LS_REFLECT_UP;
}

saberMoveName_t jkxSaberMoveController::Defense( const char *clip, bool broken, bool missile ) {
	const int first = broken ? LS_H1_T_ : ( missile ? LS_REFLECT_UP : LS_PARRY_UP );
	const int last	= broken ? LS_H1_BL : ( missile ? LS_REFLECT_LL : LS_PARRY_LL );
	for ( int i = first; i <= last; ++i ) {
		if ( idStr::Icmp( saberMoveData[ i ].anim, clip ) == 0 ) {
			return static_cast<saberMoveName_t>( i );
		}
	}
	return LS_NONE;
}

saberMoveName_t jkxSaberMoveController::Bounce( ) const {
	return static_cast<saberMoveName_t>( LS_B1_BR + saberMoveData[ current ].startQuad );
}

jkxSaberMoveController::phase_t jkxSaberMoveController::Phase( ) const {
	return Phase( current );
}

void jkxSaberMoveController::TracePose( idActor &actor, const idVec3 &base, const idVec3 &tip ) const {
	if ( !d_saberBattleLog.GetBool( ) || !gameLocal.isNewFrame ) {
		return;
	}
	const idAnimBlend *torso = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
	const idAnimBlend *legs	 = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	gameLocal.Printf(
		"SABER_POSE t=%d actor=%s move=%d torso=%s frame=%d start=%d end=%d legs=%s frame=%d base=%s tip=%s\n",
		gameLocal.time, actor.GetName( ), int( current ), torso->AnimName( ), torso->GetFrameNumber( gameLocal.time ),
		torso->GetStartTime( ), torso->GetEndTime( ), legs->AnimName( ), legs->GetFrameNumber( gameLocal.time ),
		base.ToString( 2 ), tip.ToString( 2 ) );
}
