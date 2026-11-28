#include "../../Game_local.h"
#include "SaberMoveController.h"
#include "SaberBlade.h"
#include "SaberOffense.h"
#include "SaberModelTrace.h"
#include "WeaponSaber.h"
#include "../ai/Jedi.h"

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
	if ( Paired( ) || gameLocal.time < LockWeaponUntil( ) || move <= LS_READY || move >= LS_MOVE_MAX ) {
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
		case PARRY_COUNTER:
			return current >= LS_K1_T_ && current <= LS_PARRY_LL &&
				   ( Phase( move ) == PHASE_STRIKE || Phase( move ) == PHASE_TRANSITION ||
					 Phase( move ) == PHASE_START );
		case PREDICTED_GUARD:
			return Phase( ) == PHASE_GUARD || Phase( ) == PHASE_RETURN;
		default:
			return false;
	}
}

void jkxSaberMoveController::BindPose( idActor &actor, saberMoveName_t move, int style, bool civilian, bool both,
									   event_t event ) {
	static const char *const reasons[] = { "advance",	  "blade_contact",	 "bolt_contact",
										   "jump_attack", "predicted_guard", "parry_counter" };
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
	// PM_SetAnimFinal holds even a single source frame for one frameLerp at normal speed.
	if ( saberMoveData[ move ].flags == AFLAG_ACTIVE && torso->NumFrames( ) == 1 && rate == 1.0f ) {
		const idMD5Anim *clip = torso->Anim( )->MD5Anim( 0 );
		if ( clip && clip->FrameRate( ) > 0 ) {
			endTime = startTime + ( 1000 + clip->FrameRate( ) - 1 ) / clip->FrameRate( );
		}
	}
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
	out->WriteInt( lastBladeFrame );
	out->WriteInt( lastPassTime );
	out->WriteVec3( passBase );
	out->WriteVec3( passTip );
	partner.Save( out );
	out->WriteInt( lockPose );
	out->WriteInt( lockFrame );
	out->WriteInt( deadline );
	out->WriteInt( nextPress );
	out->WriteBool( pressed );
	out->WriteInt( releaseAnim );
	out->WriteInt( releaseEnd );
	out->WriteInt( weaponReadyAfterLock );
}

void jkxSaberMoveController::Restore( idRestoreGame *in ) {
	int saved;
	in->ReadInt( saved );
	in->ReadInt( chainCount );
	in->ReadInt( startTime );
	in->ReadInt( endTime );
	in->ReadInt( lastBladeFrame );
	in->ReadInt( lastPassTime );
	in->ReadVec3( passBase );
	in->ReadVec3( passTip );
	partner.Restore( in );
	int pose;
	in->ReadInt( pose );
	if ( pose < LOCK_NONE || pose > LOCK_CCW ) {
		in->Error( "Invalid saved saber lock" );
		return;
	}
	lockPose = static_cast<saberLockPose_t>( pose );
	in->ReadInt( lockFrame );
	in->ReadInt( deadline );
	in->ReadInt( nextPress );
	in->ReadBool( pressed );
	in->ReadInt( releaseAnim );
	in->ReadInt( releaseEnd );
	in->ReadInt( weaponReadyAfterLock );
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
	if ( move >= LS_V1_BR && move <= LS_REFLECT_LL ) {
		return PHASE_GUARD;
	}
	if ( move >= LS_B1_BR && move <= LS_D1_B_ ) {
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
		if ( npc && chain && intent == LS_NONE ) {
			return data.chainAttack;
		}
		if ( chain && intent != LS_NONE ) {
			return Phase( intent ) == PHASE_STRIKE ? Start( saberMoveData[ intent ].startQuad ) : intent;
		}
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
			if ( npc && chain && intent == LS_NONE ) {
				return data.chainAttack;
			}
			if ( chain && Phase( intent ) == PHASE_SPECIAL ) {
				return CanChain( style, data.endQuad, next ) ? intent : data.chainIdle;
			}
			if ( chain && next != SABER_B && CanChain( style, data.endQuad, next ) ) {
				return Phase( intent ) == PHASE_TRANSITION ? intent : Chain( data.endQuad, next );
			}
			return data.chainIdle;
		case PHASE_RECOIL:
			if ( current == LS_D1_B_ && !chain ) {
				// PM_SaberInBounce excludes the downward deflection on attack release.
				return LS_READY;
			}
			if ( !chain && npc && ( style != 3 || chainCount <= gameLocal.random.RandomInt( 2 ) ) &&
				 ( style != 2 || chainCount <= 2 + gameLocal.random.RandomInt( 4 ) ) ) {
				return data.chainAttack;
			}
			if ( !chain || !CanChain( style, data.endQuad, next ) ) {
				return data.chainIdle;
			}
			if ( Phase( intent ) == PHASE_SPECIAL ) {
				return intent;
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

namespace {
struct heldBlade_t {
	jkxSaberMoveController *controller;
	int						style;
	bool					canGuard;
	bool					specialAttack;
	idEntityPtr<idActor> actor;
	idVec3				 base;
	idVec3				 tip;
	idVec3				 previousBase;
	idVec3				 previousTip;
	jkx::saberMoveName_t move;
	int					 power;
	float				 baseDamage;
	bool				 due;
};

struct victimContact_t {
	float				  damage;
	idEntityPtr<idEntity> entity;
	idVec3				  point;
	idVec3				  direction;
	float				  total;
	float				  location;
	float				  modifier;
	float				  fraction;
	int					  joint;
};

struct bladeGuard_t {
	idVec3 crossing;
	int	   defender;
	float  fraction;
	idVec3 start;
	idVec3 end;
};

struct contactPass_t {
	int								  sampleRays;
	int								  actorTests;
	bool							  hiltObstructed;
	bool							  broken;
	idStaticList<victimContact_t, 15> victims;
	bladeGuard_t					  guard;
	bool							  blocked;
};

idList<heldBlade_t> heldBlades;
// A single local SP player can have one saber in flight. Resolve it after all defenders submit their blades.
heldBlade_t playerThrow;
int			playerThrowFrame = -1;

int CompareWielders( const heldBlade_t *a, const heldBlade_t *b ) {
	return a->actor.GetEntityNum( ) - b->actor.GetEntityNum( );
}

void AddBodySample( contactPass_t &pass, idEntity &victim, float depth, float amount, float fraction, int joint,
					const idVec3 &point, const idVec3 &direction ) {
	int i = 0;
	while ( i < pass.victims.Num( ) && pass.victims[ i ].entity.GetEntity( ) != &victim ) {
		++i;
	}
	if ( i == pass.victims.Num( ) ) {
		if ( i == pass.victims.Max( ) ) {
			return;
		}
		victimContact_t &contact = *pass.victims.Alloc( );
		contact.total			 = 0.0f;
		contact.location		 = 0.0f;
		contact.entity			 = &victim;
		contact.point			 = point;
		contact.direction		 = direction;
		contact.joint			 = INVALID_JOINT;
		contact.modifier		 = 1.0f;
	}
	victimContact_t &contact = pass.victims[ i ];
	contact.total += idMath::Ceil( depth * amount );
	contact.fraction		   = fraction;
	const idAnimator *animator = victim.GetAnimator( );
	const float		  location = animator != NULL ? jkx::DuelHitFraction( *animator, joint ) : 0.0f;
	if ( location > contact.location || contact.joint == INVALID_JOINT ) {
		contact.location = location;
		contact.joint	 = joint;
		contact.modifier = 1.0f;
		if ( location == 0.10f ) {
			contact.modifier = 2.0f;
		} else if ( location == 0.20f ) {
			contact.modifier = 0.75f;
		} else if ( location == 0.01f ) {
			contact.modifier = 0.25f;
		} else if ( location == 0.05f && animator != NULL && joint >= 0 ) {
			const idDeclModelDef *model = animator->ModelDef( );
			contact.modifier			= 0.5f;
			for ( int bone = joint; model != NULL && bone >= 0 && bone < model->NumJoints( ); ) {
				const char *name = model->GetJointName( bone );
				if ( idStr::Icmp( name + 1, "talus" ) == 0 || idStr::Icmp( name + 1, "tarsal" ) == 0 ) {
					contact.modifier = 0.25f;
					break;
				}
				const int parent = model->JointParents( )[ bone ];
				if ( parent >= bone ) {
					break;
				}
				bone = parent;
			}
		}
	}
}

void SampleRay( const heldBlade_t &sweep, contactPass_t &pass, const idVec3 &start, const idVec3 &end, float multiplier,
				bool extrapolate ) {
	idActor	   *owner	  = sweep.actor.GetEntity( );
	idVec3		direction = end - start;
	const float length	  = direction.Normalize( );
	if ( length <= 0.001f || owner == NULL ) {
		return;
	}
	const float reach = length + ( extrapolate ? 16.0f : 0.0f );
	++pass.sampleRays;
	trace_t		wall;
	gameLocal.TracePoint( owner, wall, start, start + direction * reach, MASK_SOLID, owner );
	const float distance = reach * wall.fraction;
	if ( distance <= 0.001f ) {
		return;
	}
	for ( int i = 0; i < heldBlades.Num( ); ++i ) {
		const heldBlade_t &other = heldBlades[ i ];
		idActor			  *guard = other.actor.GetEntity( );
		if ( guard == NULL || guard == owner || jkxJedi::AreAllies( *guard, *owner ) ) {
			continue;
		}
		idVec3		cross;
		idVec3		nearest;
		const float	 physicalLength = Min( distance, length );
		const idVec3 physicalEnd	= start + direction * physicalLength;
		const float	 local	  = jkx::SaberClosestPoints( start, physicalEnd, other.base, other.tip, cross, nearest );
		const float	 fraction = local * physicalLength / reach;
		if ( ( cross - nearest ).LengthSqr( ) <= 4.0f && fraction < pass.guard.fraction ) {
			pass.guard = { cross, i, fraction, start, wall.endpos };
		}
	}
	idBounds bounds( start );
	bounds.AddPoint( wall.endpos );
	idEntity *nearby[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds(
		owner, bounds.Expand( 2.0f ), CONTENTS_BODY | CONTENTS_RENDERMODEL | CONTENTS_SOLID, nearby, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *victim = nearby[ i ];
		if ( victim == owner || victim->IsHidden( ) || !victim->fl.takedamage || victim->health <= 0 ||
			 ( victim->IsType( idActor::Type ) && jkxJedi::AreAllies( *static_cast<idActor *>( victim ), *owner ) ) ) {
			continue;
		}
		if ( !victim->IsType( idActor::Type ) ) {
			if ( victim == gameLocal.GetTraceEntity( wall ) ) {
				AddBodySample( pass, *victim, 1.0f, sweep.baseDamage * multiplier, wall.fraction, INVALID_JOINT,
							   wall.endpos, direction );
			}
			continue;
		}
		jkx::saberBodyInterval_t spans[ 32 ];
		++pass.actorTests;
		const int				 n	   = jkx::TraceSaberBody( *victim, start, wall.endpos, spans, 32 );
		if ( d_saberBattleLog.GetBool( ) && owner->IsType( idPlayer::Type ) && sweep.baseDamage >= 1.0f &&
			 victim->GetRenderEntity( ) && victim->GetModelDefHandle( ) >= 0 ) {
			const renderEntity_t &pose		 = *victim->GetRenderEntity( );
			const idVec3		  localStart = ( start - pose.origin ) * pose.axis.Transpose( );
			const idVec3		  localEnd	 = ( wall.endpos - pose.origin ) * pose.axis.Transpose( );
			modelTrace_t		  hit;
			const bool			  front =
				gameRenderWorld->ModelTrace( hit, victim->GetModelDefHandle( ), start, wall.endpos, 0.0f );
			const bool back =
				gameRenderWorld->ModelTrace( hit, victim->GetModelDefHandle( ), wall.endpos, start, 0.0f );
			gameLocal.Printf(
				"SABER_PLAYER_RAY t=%d target=%s localStart=(%s) localEnd=(%s) bounds=%d front=%d back=%d spans=%d\n",
				gameLocal.time, victim->GetName( ), localStart.ToString( 2 ), localEnd.ToString( 2 ),
				int( pose.bounds.LineIntersection( localStart, localEnd ) ), int( front ), int( back ), n );
		}
		float					 depth = 0.0f;
		int						 critical = 0;
		idAnimator				*animator = victim->GetAnimator( );
		for ( int j = 0; j < n; ++j ) {
			if ( j && animator &&
				 DuelHitFraction( *animator, spans[ j ].joint ) >
					 DuelHitFraction( *animator, spans[ critical ].joint ) ) {
				critical = j;
			}
			depth += spans[ j ].exit - spans[ j ].enter;
		}
		if ( depth > 0.0f ) {
			AddBodySample( pass, *victim, depth, sweep.baseDamage * multiplier, spans[ 0 ].enter / reach,
						   spans[ critical ].joint, start + direction * spans[ 0 ].enter, direction );
		}
	}
}

void CollectPass( const heldBlade_t &sweep, contactPass_t &pass, bool inFlight = false ) {
	pass.sampleRays		= 0;
	pass.actorTests		= 0;
	pass.hiltObstructed = false;
	pass.guard.defender = -1;
	pass.guard.fraction = 1.0f;
	pass.broken			= false;
	pass.blocked		= false;
	if ( !sweep.due || sweep.actor.GetEntity( ) == NULL ) {
		return;
	}
	idActor *owner = sweep.actor.GetEntity( );
	trace_t	 clearance;
	if ( !inFlight ) {
		gameLocal.TracePoint( owner, clearance, owner->GetPhysics( )->GetAbsBounds( ).GetCenter( ), sweep.base,
							  MASK_SOLID, owner );
		if ( clearance.fraction < 1.0f ) {
			pass.hiltObstructed = true;
			return;
		}
	}
	// Outcast WP_SaberDamageTrace traces the base, then samples moving
	// points along the blade at 8, 20, 32... units, and finally the tip.
	if ( sweep.base.Compare( sweep.previousBase, 0.001f ) && sweep.tip.Compare( sweep.previousTip, 0.001f ) ) {
		SampleRay( sweep, pass, sweep.base, sweep.tip, 4.0f, false );
		return;
	}
	SampleRay( sweep, pass, sweep.previousBase, sweep.base, 1.0f, true );
	idVec3		   before	 = sweep.previousTip - sweep.previousBase;
	idVec3		   after	 = sweep.tip - sweep.base;
	const float	   oldLength = before.Normalize( );
	const float	   length	 = after.Normalize( );
	const float	   cosine	 = before * after;
	const float	   arc	 = sweep.baseDamage > 0.1f && idMath::Fabs( cosine ) < 0.67f ? 0.33f / ( 1.0f - cosine ) : 1.0f;
	const idAngles from	 = before.ToAngles( );
	const idAngles delta = ( after.ToAngles( ) - from ).Normalize180( );
	idVec3		   previous = sweep.previousBase;
	float		   step		= 8.0f;
	for ( float t = arc;; t += arc ) {
		const float	 fraction = Min( t, 1.0f );
		const idVec3 base	  = sweep.previousBase + ( sweep.base - sweep.previousBase ) * fraction;
		const idVec3 axis	  = fraction == 1.0f ? after : ( from + delta * fraction ).ToForward( );
		for ( step = 8.0f; step < Min( length, oldLength ); step += 12.0f ) {
			SampleRay( sweep, pass, previous + before * step, base + axis * step, 1.0f, true );
		}
		if ( fraction == 1.0f ) {
			break;
		}
		before	 = axis;
		previous = base;
	}
	const float weight = idMath::ClampFloat( 0.0f, 1.0f, 1.0f - ( step - ( length + oldLength ) * 0.5f ) / 8.0f );
	SampleRay( sweep, pass, sweep.previousTip, sweep.tip, weight, false );
}

void PrepareDamage( const heldBlade_t &sweep, contactPass_t &pass ) {
	idActor *owner = sweep.actor.GetEntity( );
	if ( owner == NULL ) {
		return;
	}
	for ( int i = 0; i < pass.victims.Num( ); ++i ) {
		victimContact_t		  &sample = pass.victims[ i ];
		idEntity			  *victim = sample.entity.GetEntity( );
		sample.damage				  = -1.0f;
		if ( victim == NULL ||
			 !SaberDamageBeforeGuard( sample.fraction, pass.guard.fraction, pass.blocked, pass.broken ) ) {
			continue;
		}
		const bool player = victim->IsType( idPlayer::Type );
		const bool armed  = jkx::HasEquippedSaber( *victim );
		float amount = sample.total;
		if ( amount > 0.0f ) {
			if ( armed ) {
				const float cap = sample.location > 0.0f ? 50.0f * sample.location : 33.0f;
				amount			= Min( amount * sample.modifier, cap * sweep.baseDamage );
				amount			= idMath::ClampFloat( 5.0f, player ? 50.0f : 100.0f, amount );
			} else {
				amount = idMath::ClampFloat( 25.0f, 100.0f, amount );
			}
		}
		sample.damage = amount;
	}
}

void ApplyPass( const heldBlade_t &sweep, const contactPass_t &pass ) {
	idActor *owner = sweep.actor.GetEntity( );
	if ( !owner ) {
		return;
	}
	for ( int i = 0; i < pass.victims.Num( ); ++i ) {
		const victimContact_t &sample = pass.victims[ i ];
		idEntity			  *victim = sample.entity.GetEntity( );
		if ( !victim || sample.damage < 0.0f ) {
			continue;
		}
		const float amount = sample.damage;
		const bool	player = victim->IsType( idPlayer::Type );
		trace_t hit	 = { };
		hit.c.point	 = sample.point;
		hit.c.normal = -sample.direction;
		jkx::PlaySaberEntitySparks( hit, *victim, sample.direction );
		if ( amount <= 0.0f ) {
			continue;
		}
		const char	 *damage  = jkx::SaberStyleDamageDef( sweep.power );
		const idDict *def	  = gameLocal.FindEntityDefDict( damage, false );
		const float	  nominal = def == NULL ? 0.0f : def->GetFloat( "damage" );
		if ( nominal <= 0.0f ) {
			continue;
		}
		const int	before = victim->health;
		if ( owner->IsType( jkxJedi::Type ) ) {
			jkxJedi *duelist = static_cast<jkxJedi *>( owner );
			duelist->RecordSaberEvent( duelist->GetEnemy( ) == victim ? jk2::SEF_HITENEMY : jk2::SEF_HITOBJECT );
		}
		const float scale  = idMath::Ceil( amount ) / nominal;
		if ( player ) {
			static_cast<idPlayer *>( victim )->DamageAtContact( owner, owner, sample.direction, damage, scale,
																INVALID_JOINT, &sample.point );
		} else {
			victim->Damage( owner, owner, sample.direction, damage, scale, INVALID_JOINT );
		}
		if ( developer.GetBool( ) && before != victim->health ) {
			gameLocal.Printf(
				"JKX_DUELIST_HIT %s %s %d t=%d damage=%d power=%d point=%s fraction=%.4f total=%.2f move=%d\n",
				owner->GetName( ), victim->GetName( ), victim->health, gameLocal.time, before - victim->health,
				sweep.power, sample.point.ToString( 1 ), sample.fraction, sample.total, sweep.move );
		}
	}
}
}

void jkxSaberMoveController::ClearBladeHistory( ) {
	lastBladeFrame = -1;
	lastPassTime   = -1;
}

bool jkxSaberMoveController::SubmitPlayerThrow( idPlayer &actor, const idVec3 &base, const idVec3 &tip,
												const idVec3 &oldBase, const idVec3 &oldTip, bool previous,
												bool returning ) {
	if ( !previous || lastPassTime < 0 || ( base - oldBase ).LengthSqr( ) > Square( jkx::SABER_MAX_POSE_STEP ) ) {
		lastPassTime = gameLocal.time;
		return true;
	}
	if ( gameLocal.time - lastPassTime < 50 ) {
		return false;
	}
	playerThrow.controller	 = this;
	playerThrow.actor		 = &actor;
	playerThrow.previousBase = oldBase;
	playerThrow.previousTip	 = oldTip;
	playerThrow.base		 = base;
	playerThrow.tip			 = tip;
	playerThrow.move		 = LS_READY;
	playerThrow.power		 = 2;
	playerThrow.baseDamage	 = returning ? 0.1f : 10.0f;
	playerThrow.due			 = true;
	playerThrowFrame		 = gameLocal.framenum;
	lastPassTime			 = gameLocal.time;
	return true;
}

void jkxSaberMoveController::SubmitBlade( idActor &actor, const idVec3 &base, const idVec3 &tip, int style,
										  bool attackWindow ) {
	if ( Paired( ) || gameLocal.time < releaseEnd || gameLocal.isClient || gameLocal.isMultiplayer ||
		 !gameLocal.isNewFrame || actor.health <= 0 || lastBladeFrame == gameLocal.framenum ) {
		return;
	}
	// Rotation about the hand can move the tip by two blade lengths in one damage pass.
	// Detect discontinuous translation at the hilt; rotating the blade is the sweep itself.
	const bool continuous = lastBladeFrame == gameLocal.framenum - 1 && lastPassTime >= 0 &&
							( base - passBase ).LengthSqr( ) <= Square( jkx::SABER_MAX_POSE_STEP );
	lastBladeFrame		  = gameLocal.framenum;
	heldBlade_t &blade	  = heldBlades.Alloc( );
	blade.controller	  = this;
	blade.style			  = style;
	blade.canGuard		  = false;
	if ( actor.IsType( jkxJedi::Type ) ) {
		blade.canGuard = static_cast<jkxJedi &>( actor ).CanGuardHeldBlade( );
	} else if ( actor.IsType( idPlayer::Type ) ) {
		rvWeapon *weapon = static_cast<idPlayer &>( actor ).weapon;
		blade.canGuard	 = weapon != NULL && weapon->IsType( jkxWeaponSaber::Type ) &&
						   static_cast<jkxWeaponSaber *>( weapon )->CanGuardHeldBlade( );
	}
	blade.canGuard		  = blade.canGuard && Blocking( ) != jkx::BLK_NO;
	blade.actor			  = &actor;
	blade.base			  = base;
	blade.tip			  = tip;
	blade.previousBase	  = passBase;
	blade.previousTip	  = passTip;
	blade.move			  = current;
	blade.specialAttack = SpecialAttackClip( actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
	blade.due			  = continuous && gameLocal.time - lastPassTime >= 50;
	blade.power			  = style == 5 ? 2 : idMath::ClampInt( 1, 4, style );
	if ( current >= LS_A_BACKSTAB && current <= LS_A_FLIP_SLASH ) {
		blade.power = 3;
	}
	if ( actor.IsType( idPlayer::Type ) && actor.spawnArgs.GetInt( "force_speed_until" ) > gameLocal.time ) {
		blade.power = 3;
	}
	blade.baseDamage = attackWindow ? 2.5f * blade.power : 0.0f;
	if ( SaberInTransitionAny( current ) && Committed( ) ) {
		const idAnimBlend *pose = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
		if ( !idStr::Icmp( pose->AnimFullName( ), Clip( current, style ) ) ) {
			const bool powered = blade.power > 2 || FullBody( current, style ) ||
								 cvarSystem->GetCVarFloat( "timescale" ) * common->GetGameTimeScale( ) < 1.0f;
			blade.baseDamage   = powered ? 2.5f * blade.power : 0.1f;
		}
	}
	if ( !continuous || blade.due ) {
		passBase	 = base;
		passTip		 = tip;
		lastPassTime = gameLocal.time;
	}
}

namespace {
struct reaction_t {
	saberMoveName_t move;
	saberMoveName_t attackerRecoil;
	int				attacker;
	bool			blocksOutgoing;
	bool			carriesThrough;
	bool			broken;
};

// WP_GetSaberDeflectionAngle uses the normalized distance along the blade
// and extrapolates the defender's previous axis by oldDir - newDir.
float DeflectionDot( const heldBlade_t &swing, const heldBlade_t &guard, const bladeGuard_t &hit, idVec3 &direction ) {
	direction.Zero( );
	idVec3 oldAxis = swing.previousTip - swing.previousBase;
	oldAxis.Normalize( );
	idVec3		newAxis = swing.tip - swing.base;
	const float length	= newAxis.Normalize( );
	if ( length <= 0.0f ) {
		return 0.0f;
	}
	const idVec3 base	= swing.previousBase + hit.fraction * ( swing.base - swing.previousBase );
	const float	 along	= ( hit.crossing - base ).Length( ) / length;
	idVec3		 motion = ( swing.base + along * newAxis ) - ( swing.previousBase + along * oldAxis );
	motion.Normalize( );
	idVec3 previous = guard.previousTip - guard.previousBase;
	previous.Normalize( );
	idVec3 current = guard.tip - guard.base;
	current.Normalize( );
	const idVec3 axis = previous + hit.fraction * ( previous - current );
	const float	 dot  = motion * axis;
	direction		  = dot * axis - motion;
	direction.Normalize( );
	return dot;
}

void DecideGuards( const idList<contactPass_t> &passes, bool reverse, idList<reaction_t> &reactions ) {
	reactions.SetNum( passes.Num( ) );
	for ( int i = 0; i < reactions.Num( ); ++i ) {
		reactions[ i ] = { LS_NONE, LS_NONE, -1, false, false, false };
	}
	for ( int k = 0; k < heldBlades.Num( ); ++k ) {
		const int			 i	  = reverse ? heldBlades.Num( ) - k - 1 : k;
		const contactPass_t &pass = passes[ i ];
		const int			 j	  = pass.guard.defender;
		if ( j < 0 || heldBlades[ i ].baseDamage <= 0 || !heldBlades[ j ].canGuard ) {
			continue;
		}
		idActor *attacker = heldBlades[ i ].actor.GetEntity( );
		idActor *defender = heldBlades[ j ].actor.GetEntity( );
		if ( attacker == NULL || defender == NULL ) {
			continue;
		}
		idVec3 source		= attacker->GetPhysics( )->GetOrigin( ) - defender->GetPhysics( )->GetOrigin( );
		source.z			= 0.0f;
		const idMat3 facing = defender->IsType( idPlayer::Type )
								  ? static_cast<idPlayer *>( defender )->viewAngles.ToMat3( )
								  : defender->viewAxis;
		if ( source.Normalize( ) == 0.0f || source * facing[ 0 ] <= 0.2f ) {
			continue;
		}
		const bool broken = BreaksOrdinaryGuard( *attacker, *defender );
		const bool recoil =
			!broken && jkxSaberMoveController::Phase( heldBlades[ j ].move ) == jkxSaberMoveController::PHASE_STRIKE;
		const char *clip = MeleeParryClip( defender->GetEyePosition( ), -facing[ 1 ], pass.guard.crossing, broken );
		const saberMoveName_t move =
			recoil ? heldBlades[ j ].controller->Bounce( ) : jkxSaberMoveController::Defense( clip, broken, false );
		if ( move == LS_NONE ||
			 defender->GetAnimator( )->GetAnim( jkxSaberMoveController::Clip( move, heldBlades[ j ].style ) ) == 0 ) {
			continue;
		}
		reactions[ i ].blocksOutgoing = !broken;
		reactions[ i ].carriesThrough = broken;
		if ( reactions[ j ].attacker < 0 || ( broken && !reactions[ j ].broken ) ||
			 ( broken == reactions[ j ].broken && i < reactions[ j ].attacker ) ) {
			reactions[ j ].move		= move;
			reactions[ j ].attacker = i;
			reactions[ j ].broken	= broken;
		}
	}
}
}

namespace {
jkxSaberMoveController *HeldController( idActor *actor ) {
	if ( !actor ) {
		return NULL;
	}
	if ( actor->IsType( jkxJedi::Type ) ) {
		return &static_cast<jkxJedi *>( actor )->HeldMoves( );
	}
	if ( actor->IsType( idPlayer::Type ) ) {
		rvWeapon *weapon = static_cast<idPlayer *>( actor )->weapon;
		if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			return &static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
		}
	}
	return NULL;
}

int LockStrength( idActor &actor ) {
	const int	skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	const char *type  = actor.GetEntityDefName( );
	const int	base  = ( !idStr::Icmp( type, "luke" ) || !idStr::Icmp( type, "desann" ) )
							? 5
							: actor.spawnArgs.GetInt( "saber_offense", "1" );
	return base + gameLocal.random.RandomInt( skill + 1 );
}

void AlignLock( idActor &actor, const idVec3 &direction, float distance ) {
	idPhysics *physics = actor.GetPhysics( );
	trace_t	   trace;
	physics->ClipTranslation( trace, direction * distance, NULL );
	actor.SetOrigin( trace.endpos );
	physics->SetLinearVelocity( vec3_origin );
	const idAngles facing( 0, direction.ToYaw( ), 0 );
	if ( actor.IsType( idPlayer::Type ) ) {
		static_cast<idPlayer &>( actor ).SetViewAngles( facing );
	} else {
		actor.SetAngles( facing );
		actor.viewAxis = facing.ToMat3( );
	}
}
}

// Controlled text fixture: submit a stationary segment through two live posed
// models without modifying the combat state or their health.
void jkxSaberMoveController::ProbeVictims( idActor &actor, idActor &first, idActor &second ) {
	const idVec3 a	  = first.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const idVec3 b	  = second.GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const idVec3 axis = ( b - a ).ToNormal( );
	for ( int mode = 0; mode < 3; ++mode ) {
		const idVec3 offset =
			mode == 2
				? idVec3( 0, 0,
						  first.GetPhysics( )->GetBounds( ).Size( ).z + second.GetPhysics( )->GetBounds( ).Size( ).z )
				: vec3_origin;
		heldBlade_t sweep  = { };
		sweep.actor		   = &actor;
		sweep.due		   = true;
		sweep.baseDamage   = mode == 0 ? 0.0f : 2.5f;
		sweep.previousBase = sweep.base = a - axis * 8.0f + offset;
		sweep.previousTip = sweep.tip = b + axis * 8.0f + offset;
		contactPass_t pass;
		CollectPass( sweep, pass );
		int	  hits	= 0;
		float total = 0;
		for ( int i = 0; i < pass.victims.Num( ); ++i ) {
			const victimContact_t &hit = pass.victims[ i ];
			if ( hit.entity.GetEntity( ) != &first && hit.entity.GetEntity( ) != &second ) {
				continue;
			}
			++hits;
			total += hit.total;
			gameLocal.Printf( "SABER_PROBE mode=%d victim=%s fraction=%.4f damage=%.1f\n", mode,
							  hit.entity.GetEntity( )->GetName( ), hit.fraction, hit.total );
		}
		gameLocal.Printf( "SABER_PROBE_TOTAL mode=%d victims=%d damage=%.1f\n", mode, hits, total );
	}
}

void jkxSaberMoveController::Discontinuity( idEntity &entity ) {
	if ( !entity.IsType( idActor::Type ) ) {
		return;
	}
	idActor				   &actor	   = static_cast<idActor &>( entity );
	jkxSaberMoveController *controller = HeldController( &actor );
	if ( controller ) {
		controller->HoldPair( actor, true );
		controller->ClearBladeHistory( );
	}
}

bool jkxSaberMoveController::InKnockaway( idEntity *entity ) {
	const jkxSaberMoveController *controller =
		entity && entity->IsType( idActor::Type ) ? HeldController( static_cast<idActor *>( entity ) ) : NULL;
	return controller && controller->Current( ) >= LS_K1_T_ && controller->Current( ) <= LS_K1_BL;
}

bool jkxSaberMoveController::IsPaired( idEntity *entity ) {
	if ( entity == NULL || !entity->IsType( idActor::Type ) ) {
		return false;
	}
	const jkxSaberMoveController *controller = HeldController( static_cast<idActor *>( entity ) );
	return controller != NULL && controller->Paired( );
}

// ForceThrow releases the caster's half before checking available Force energy.
bool jkxSaberMoveController::AllowForceThrow( idActor &actor, bool pull, int rank ) {
	jkxSaberMoveController *side = HeldController( &actor );
	if ( !side || !side->Paired( ) ) {
		return true;
	}
	if ( pull || rank < 3 ) {
		return false;
	}
	side->FinishPair( actor, LOCK_STALEMATE, false, false );
	return true;
}

void jkxSaberMoveController::ShowFrame( idActor &actor ) {
	idAnimator		  &anim	 = *actor.GetAnimator( );
	const int		   clip	 = anim.GetAnim( LockClip( lockPose ) );
	const int		   frame = idMath::ClampInt( 0, anim.NumFrames( clip ) - 1, lockFrame );
	const frameBlend_t pose	 = { 0, frame, frame, 1.0f, 0.0f };
	anim.SetFrame( ANIMCHANNEL_LEGS, clip, pose );
	anim.SetFrame( ANIMCHANNEL_TORSO, clip, pose );
}

bool jkxSaberMoveController::BeginPair( idActor &a, idActor &b, saberMoveName_t cut ) {
	jkxSaberMoveController *controllers[] = { HeldController( &a ), HeldController( &b ) };
	float					fraction;
	const saberLockPose_t	first = LockForCut( cut, fraction );
	if ( first == LOCK_NONE || jkxJedi::AreAllies( a, b ) || !a.GetPhysics( )->HasGroundContacts( ) ||
		 !b.GetPhysics( )->HasGroundContacts( ) ) {
		return false;
	}
	idVec3 direction = b.GetPhysics( )->GetOrigin( ) - a.GetPhysics( )->GetOrigin( );
	if ( idMath::Fabs( direction.z ) > 18.0f ) {
		return false;
	}
	direction.z					= 0;
	const float distance		= direction.Normalize( );
	const float distanceSquared = ( b.GetPhysics( )->GetOrigin( ) - a.GetPhysics( )->GetOrigin( ) ).LengthSqr( );
	if ( distanceSquared < 64 || distanceSquared > 6400 ) {
		return false;
	}
	const float			  ideal	   = first == LOCK_BF2 ? 32.0f : 48.0f;
	idActor				 *actors[] = { &a, &b };
	const saberLockPose_t poses[]  = { first, LockPair( first ) };
	for ( int i = 0; i < 2; ++i ) {
		idActor		&actor	 = *actors[ i ];
		const idVec3 forward = actor.IsType( idPlayer::Type ) ? static_cast<idPlayer &>( actor ).viewAngles.ToForward( )
															  : actor.viewAxis[ 0 ];
		if ( !controllers[ i ] || controllers[ i ]->Paired( ) ||
			 controllers[ i ]->LockWeaponUntil( ) > gameLocal.time || actor.health <= 0 || actor.IsHidden( ) ||
			 actor.GetPainDebounceTime( ) > gameLocal.time - 1000 ||
			 ( controllers[ i ]->current == LS_A_BACKSTAB && controllers[ i ]->endTime > gameLocal.time + 300 ) ||
			 !actor.GetAnimator( )->GetAnim( LockClip( poses[ i ] ) ) ||
			 idMath::Fabs( idMath::AngleNormalize180( forward.ToYaw( ) - ( i ? -direction : direction ).ToYaw( ) ) ) >
				 40.0f ) {
			return false;
		}
	}
	const int frame =
		idMath::Ftoi( a.GetAnimator( )->NumFrames( a.GetAnimator( )->GetAnim( LockClip( first ) ) ) * fraction );
	for ( int i = 0; i < 2; ++i ) {
		jkxSaberMoveController &controller = *controllers[ i ];
		idActor				   &actor	   = *actors[ i ];
		if ( controller.Committed( ) && d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "SABER_REPLACE actor=%s old=%s new=%s end=%d time=%d event=saber_lock\n",
							  actor.GetName( ), saberMoveData[ controller.current ].name, LockClip( poses[ i ] ),
							  controller.endTime, gameLocal.time );
		}
		controller.Reset( );
		controller.ClearBladeHistory( );
		controller.partner	 = actors[ 1 - i ];
		controller.lockPose	 = poses[ i ];
		controller.lockFrame = frame;
		controller.deadline	 = gameLocal.time + 10000;
		controller.nextPress = gameLocal.time + 100;
		controller.pressed =
			actor.IsType( idPlayer::Type ) && ( static_cast<idPlayer &>( actor ).usercmd.buttons & BUTTON_ATTACK );
		const float travel = i ? ( b.GetPhysics( )->GetOrigin( ) - a.GetPhysics( )->GetOrigin( ) ).Length( ) - ideal
							   : ( distance - ideal ) * 0.5f;
		AlignLock( actor, i ? -direction : direction, travel );
		controller.ShowFrame( actor );
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_LOCK time=%d actors=%s,%s clips=%s,%s frame=%d\n", gameLocal.time, a.GetName( ),
						  b.GetName( ), LockClip( first ), LockClip( poses[ 1 ] ), frame );
	}
	return true;
}

int jkxSaberMoveController::Pressure( idActor &actor, bool &push ) {
	bool attack;
	if ( actor.IsType( idPlayer::Type ) ) {
		attack = ( static_cast<idPlayer &>( actor ).usercmd.buttons & BUTTON_ATTACK ) != 0;
	} else {
		if ( gameLocal.time < nextPress ) {
			return 0;
		}
		nextPress					 = gameLocal.time + 100;
		const jk2::lockInput_t input = static_cast<jkxJedi &>( actor ).LockInput( deadline - gameLocal.time, pressed );
		push   = input == jk2::lockInput_t::PUSH && actor.spawnArgs.GetInt( "pushDebounce" ) <= gameLocal.time;
		attack = input == jk2::lockInput_t::ATTACK;
	}
	const bool tap = attack && !pressed;
	pressed		   = attack;
	return tap ? LockStrength( actor ) : 0;
}

// PM_SaberLockBreak uses SETANIM_FLAG_HOLD on both channels, including the last frame.
static int LockReleaseDuration( const idAnimator &animator, int animation ) {
	const idMD5Anim *clip = animator.GetAnim( animation )->MD5Anim( 0 );
	if ( !clip || clip->FrameRate( ) <= 0 ) {
		return animator.AnimLength( animation );
	}
	const int frameTime = ( 1000 + clip->FrameRate( ) - 1 ) / clip->FrameRate( );
	return clip->NumFrames( ) * frameTime;
}

void jkxSaberMoveController::FinishPair( idActor &actor, saberLockResult_t result, bool winner, bool animate,
										 lockFinisher_t finisher ) {
	const saberLockPose_t pose = lockPose;
	if ( animate && actor.IsType( jkxJedi::Type ) && result != LOCK_STALEMATE && winner &&
		 partner.GetEntity( ) != NULL ) {
		actor.spawnArgs.SetInt( "lock_won_enemy", gameLocal.GetSpawnId( partner.GetEntity( ) ) );
	}
	partner					   = NULL;
	lockPose				   = LOCK_NONE;
	ClearBladeHistory( );
	releaseEnd	= 0;
	releaseAnim = 0;
	if ( !animate || actor.health <= 0 || actor.IsHidden( ) ) {
		idAnimator &anim = *actor.GetAnimator( );
		const int	held = anim.GetAnim( LockClip( pose ) );
		for ( int i = 0; i < 2; ++i ) {
			const int channel = i ? ANIMCHANNEL_TORSO : ANIMCHANNEL_LEGS;
			if ( held && anim.CurrentAnim( channel )->AnimNum( ) == held ) {
				anim.Clear( channel, gameLocal.time, 0 );
			}
		}
		return;
	}
	idAnimator &anim = *actor.GetAnimator( );
	const char *clip = winner && pose == LOCK_BF2 && finisher != LOCK_FINISH_NONE
						   ? "BOTH_D1_TL___"
						   : LockReleaseClip( pose, result, winner );
	releaseAnim		 = anim.GetAnim( clip );
	if ( releaseAnim ) {
		anim.PlayAnim( ANIMCHANNEL_TORSO, releaseAnim, gameLocal.time, 0 );
		anim.PlayAnim( ANIMCHANNEL_LEGS, releaseAnim, gameLocal.time, 0 );
		releaseEnd = gameLocal.time + LockReleaseDuration( anim, releaseAnim );
		if ( winner && finisher != LOCK_FINISH_NONE && pose == LOCK_BF2 ) {
			SetMove( LS_D1_TL );
			startTime = gameLocal.time;
			endTime	  = releaseEnd;
		}
		if ( winner && finisher == LOCK_FINISH_HAND ) {
			weaponReadyAfterLock = releaseEnd + 500;
		}
	}
	if ( !winner && result != LOCK_STALEMATE ) {
		actor.SetPainDebounceTime( Max( gameLocal.time, releaseEnd ) + 500 );
	}
	if ( d_saberBattleLog.GetBool( ) ) {
		gameLocal.Printf( "SABER_RELEASE t=%d actor=%s result=%d initiator=%d clipEnd=%d painUntil=%d advantage=%d\n",
						  gameLocal.time, actor.GetName( ), int( result ), int( winner ), releaseEnd,
						  actor.GetPainDebounceTime( ), actor.spawnArgs.GetInt( "lock_won_enemy" ) );
	}
}

bool jkxSaberMoveController::HoldPair( idActor &actor, bool interrupted ) {
	if ( !Paired( ) ) {
		if ( interrupted ) {
			releaseEnd = 0;
		}
		if ( gameLocal.time >= releaseEnd || releaseAnim == 0 ) {
			return false;
		}
		idAnimator &anim  = *actor.GetAnimator( );
		const int	begin = releaseEnd - LockReleaseDuration( anim, releaseAnim );
		for ( int i = 0; i < 2; ++i ) {
			const int channel = i ? ANIMCHANNEL_TORSO : ANIMCHANNEL_LEGS;
			if ( anim.CurrentAnim( channel )->AnimNum( ) != releaseAnim ) {
				anim.PlayAnim( channel, releaseAnim, gameLocal.time, 0 );
				anim.CurrentAnim( channel )->SetStartTime( begin );
			}
		}
		return true;
	}
	idActor				   *other  = partner.GetEntity( );
	jkxSaberMoveController *peer   = HeldController( other );
	const bool				linked = peer && peer->Paired( ) && peer->partner.GetEntity( ) == &actor;
	if ( interrupted || actor.health <= 0 || !linked || other->health <= 0 || other->IsHidden( ) ||
		 !other->spawnArgs.GetBool( "saber_active", "1" ) ) {
		if ( d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "SABER_LOCK_INTERRUPTED t=%d actor=%s requested=%d health=%d linked=%d peerHealth=%d "
							  "peerHidden=%d peerActive=%d\n",
							  gameLocal.time, actor.GetName( ), int( interrupted ), actor.health, int( linked ),
							  other ? other->health : 0, int( other && other->IsHidden( ) ),
							  int( other && other->spawnArgs.GetBool( "saber_active", "1" ) ) );
		}
		if ( linked ) {
			peer->FinishPair( *other, LOCK_STALEMATE, false, false );
		}
		FinishPair( actor, LOCK_STALEMATE, false, false );
		return false;
	}
	if ( actor.entityNumber < other->entityNumber && gameLocal.isNewFrame ) {
		const int count = actor.GetAnimator( )->NumFrames( actor.GetAnimator( )->GetAnim( LockClip( lockPose ) ) );
		if ( d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "SABER_LOCK_TICK t=%d actor=%s peer=%s frame=%d end=%d hp=%d,%d\n", gameLocal.time,
							  actor.GetName( ), other->GetName( ), lockFrame, deadline, actor.health, other->health );
		}
		const bool expired	= gameLocal.time + 500 >= deadline;
		int		   strength = 0;
		bool	   winner	= true;
		bool	   won		= false;
		if ( !expired ) {
			const int peerCount =
				other->GetAnimator( )->NumFrames( other->GetAnimator( )->GetAnim( LockClip( peer->lockPose ) ) );
			for ( int i = 0; i < 2; ++i ) {
				jkxSaberMoveController &side	 = i ? *peer : *this;
				jkxSaberMoveController &opposing = i ? *this : *peer;
				idActor				   &fighter	 = i ? *other : actor;
				idActor				   &opponent = i ? actor : *other;
				bool					push	 = false;
				strength						 = side.Pressure( fighter, push );
				if ( push ) {
					side.FinishPair( fighter, LOCK_STALEMATE, false, false );
					const bool cast = static_cast<jkxJedi &>( fighter ).PushLockOpponent( opponent );
					if ( d_saberBattleLog.GetBool( ) ) {
						gameLocal.Printf( "SABER_LOCK_PUSH t=%d actor=%s peer=%s remaining=%d cast=%d\n",
										  gameLocal.time, fighter.GetName( ), opponent.GetName( ),
										  deadline - gameLocal.time, int( cast ) );
					}
					return true;
				}
				won = AdvanceLockFrame( side.lockPose, strength, i ? peerCount : count, i ? count : peerCount,
										side.lockFrame, opposing.lockFrame );
				if ( won ) {
					winner = i == 0;
					break;
				}
			}
		}
		if ( won || expired ) {
			saberLockResult_t result = LOCK_VICTORY;
			if ( !won ) {
				const int a = LockStrength( actor );
				const int b = LockStrength( *other );
				result = a > 1 && b > 1 && gameLocal.random.RandomInt( idMath::Abs( a - b ) + 2 ) == 0 ? LOCK_DRAW
																									   : LOCK_STALEMATE;
			}
			// On timeout the actor processing PM_SaberLockBreak takes the initiating side of the draw.
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "SABER_UNLOCK time=%d actors=%s,%s result=%d frame=%d winner=%s strength=%d\n",
								  gameLocal.time, actor.GetName( ), other->GetName( ), int( result ),
								  winner ? lockFrame : peer->lockFrame,
								  won ? ( winner ? actor.GetName( ) : other->GetName( ) ) : "none", strength );
			}
			idActor		  &victor	= winner ? actor : *other;
			idActor		  &loser	= winner ? *other : actor;
			lockFinisher_t finisher = LOCK_FINISH_NONE;
			if ( won && loser.IsType( jkxJedi::Type ) ) {
				const char *type = loser.GetEntityDefName( );
				const bool	master =
					!idStr::Icmp( type, "luke" ) || !idStr::Icmp( type, "desann" ) || !idStr::Icmp( type, "tavion" );
				finisher = LockFinisher( winner ? lockPose : peer->lockPose, victor.spawnArgs.GetInt( "saber_offense" ),
										 strength, false, master, loser.health, []( int bound ) {
											 return gameLocal.random.RandomInt( bound );
										 } );
			}
			peer->FinishPair( *other, result, !winner, true, finisher );
			FinishPair( actor, result, winner, true, finisher );
			if ( finisher != LOCK_FINISH_NONE ) {
				jkxJedi		&jedi = static_cast<jkxJedi &>( loser );
				const idVec3 impulse( 0, 0, 350 );
				bool		 applied;
				if ( finisher == LOCK_FINISH_DISARM ) {
					applied = jedi.LoseHeldSaber( impulse, "lock" );
				} else {
					const char *clip	 = "BOTH_RIGHTHANDCHOPPEDOFF";
					const idStr previous = jedi.spawnArgs.GetString( "death_anim" );
					const bool	hadDeath = jedi.spawnArgs.FindKey( "death_anim" ) != NULL;
					if ( jedi.GetAnimator( )->GetAnim( clip ) ) {
						jedi.spawnArgs.Set( "death_anim", clip );
					}
					jedi.ApplyDamage( &victor, &victor, impulse, jedi.health + 10,
									  jedi.GetAnimator( )->GetJointHandle( "rhand" ) );
					if ( hadDeath ) {
						jedi.spawnArgs.Set( "death_anim", previous );
					} else {
						jedi.spawnArgs.Delete( "death_anim" );
					}
					applied = jedi.health <= 0;
				}
				if ( d_saberBattleLog.GetBool( ) ) {
					const int	deathAnim = jedi.spawnArgs.GetInt( "death_anim_index" );
					const char *clipName  = deathAnim > 0 ? jedi.GetAnimator( )->GetAnim( deathAnim )->FullName( ) : "";
					gameLocal.Printf( "SABER_LOCK_FINISH t=%d victor=%s loser=%s outcome=%s applied=%d hp=%d clip=%s\n",
									  gameLocal.time, victor.GetName( ), loser.GetName( ),
									  finisher == LOCK_FINISH_DISARM ? "disarm" : "hand", int( applied ), loser.health,
									  clipName );
				}
			}
			return true;
		}
		peer->ShowFrame( *other );
	}
	ShowFrame( actor );
	return true;
}

void jkxSaberMoveController::ResolveContacts( ) {
	if ( heldBlades.Num( ) == 0 && playerThrowFrame != gameLocal.framenum ) {
		return;
	}
	for ( int i = heldBlades.Num( ) - 1; i >= 0; --i ) {
		const heldBlade_t &blade = heldBlades[ i ];
		if ( HeldController( blade.actor.GetEntity( ) ) != blade.controller ||
			 blade.controller->lastBladeFrame != gameLocal.framenum ) {
			heldBlades.RemoveIndex( i );
		}
	}
	heldBlades.Sort( CompareWielders );
	idList<contactPass_t> passes;
	passes.SetNum( heldBlades.Num( ) );
	for ( int i = 0; i < heldBlades.Num( ); ++i ) {
		CollectPass( heldBlades[ i ], passes[ i ] );
		const heldBlade_t	&blade = heldBlades[ i ];
		const contactPass_t &pass  = passes[ i ];
		if ( d_saberBattleLog.GetBool( ) && blade.due && blade.actor.GetEntity( ) &&
			 blade.actor.GetEntity( )->IsType( idPlayer::Type ) ) {
			gameLocal.Printf( "SABER_PLAYER_SWEEP t=%d move=%d power=%d baseDamage=%.2f hiltBlocked=%d rays=%d "
							  "actorTests=%d victims=%d guard=%d\n",
							  gameLocal.time, int( blade.move ), blade.power, blade.baseDamage,
							  int( pass.hiltObstructed ), pass.sampleRays, pass.actorTests, pass.victims.Num( ),
							  int( pass.guard.defender >= 0 ) );
		}
	}
	idList<reaction_t> reactions;
	DecideGuards( passes, false, reactions );
	if ( d_saberBattleLog.GetBool( ) && heldBlades.Num( ) > 1 ) {
		idList<reaction_t> reversed;
		DecideGuards( passes, true, reversed );
		for ( int j = 0; j < reactions.Num( ); ++j ) {
			const reaction_t &a = reactions[ j ];
			const reaction_t &b = reversed[ j ];
			if ( a.move != b.move || a.attacker != b.attacker || a.broken != b.broken ||
				 a.blocksOutgoing != b.blocksOutgoing || a.carriesThrough != b.carriesThrough ) {
				gameLocal.Error( "Reversed held saber exchange disagreed at tick %d", gameLocal.framenum );
			}
		}
	}
	for ( int i = 0; i < heldBlades.Num( ); ++i ) {
		const int j = passes[ i ].guard.defender;
		if ( j < 0 || ( j < i && passes[ j ].guard.defender == i ) ) {
			continue;
		}
		const heldBlade_t &a	   = heldBlades[ i ];
		const heldBlade_t &b	   = heldBlades[ j ];
		const bool		   attackA = Phase( a.move ) == PHASE_STRIKE;
		const bool		   attackB = Phase( b.move ) == PHASE_STRIKE;
		if ( !attackA && !attackB ) {
			continue;
		}
		idActor *attacker = a.actor.GetEntity( );
		idActor *defender = b.actor.GetEntity( );
		if ( !attacker || !defender || a.controller->Paired( ) || b.controller->Paired( ) ) {
			continue;
		}
		const int offenseA = attacker->spawnArgs.GetInt( "saber_offense", "1" );
		const int offenseB = defender->spawnArgs.GetInt( "saber_offense", "1" );
		bool	  eligible = false;
		if ( attackA && attackB ) {
			eligible = a.power == b.power || ( a.power > 2 && b.power > 2 ) ||
					   ( a.power < 3 && b.power < 3 && offenseB > 2 && gameLocal.random.RandomInt( 3 ) ) ||
					   ( a.power < 2 && b.power < 3 && offenseB > 1 && gameLocal.random.RandomInt( 2 ) ) ||
					   ( b.power < 3 && a.power < 3 && offenseA > 2 && !gameLocal.random.RandomInt( 2 ) ) ||
					   ( b.power < 2 && a.power < 3 && offenseA > 1 && !gameLocal.random.RandomInt( 2 ) );
		} else {
			const heldBlade_t &swing   = attackA ? a : b;
			const heldBlade_t &guard   = attackA ? b : a;
			const int		   defense = guard.actor.GetEntity( )->spawnArgs.GetInt( "saber_defense", "0" );
			eligible = guard.canGuard && ( guard.move == LS_READY || Phase( guard.move ) == PHASE_GUARD ) &&
					   gameLocal.random.RandomInt( 3 ) == 0 &&
					   ( guard.move != LS_READY || swing.power - defense < gameLocal.random.RandomInt( 7 ) - 6 ) &&
					   ( ( swing.power < 3 && defense > 2 ) || ( swing.power < 2 && defense > 1 ) ||
						 ( swing.power < 3 && defense > 0 &&
						   !gameLocal.random.RandomInt( Max( 1, ( swing.power - defense + 1 ) * 2 + 1 ) ) ) );
		}
		if ( !eligible ) {
			continue;
		}
		static const saberMoveName_t priority[] = { LS_A_BR2TL, LS_A_BL2TR, LS_A_L2R, LS_A_R2L,
													LS_A_TR2BL, LS_A_TL2BR, LS_A_T2B };
		bool						 locked		= false;
		for ( int cut = 0; cut < 7; ++cut ) {
			if ( a.move == priority[ cut ] ) {
				locked = BeginPair( *attacker, *defender, a.move );
				break;
			}
			if ( b.move == priority[ cut ] ) {
				locked = BeginPair( *defender, *attacker, b.move );
				break;
			}
		}
		if ( locked ) {
			BladeClashEffect( passes[ i ].guard.crossing );
		}
	}
	// WP_SaberApplyDamage tests knockaway after lock eligibility, on an actual blade interception.
	for ( int j = 0; j < reactions.Num( ); ++j ) {
		reaction_t &reaction = reactions[ j ];
		const int	i		 = reaction.attacker;
		if ( i < 0 || reaction.broken || reaction.move < LS_PARRY_UP || reaction.move > LS_PARRY_LL ) {
			continue;
		}
		const heldBlade_t &guard = heldBlades[ j ];
		const heldBlade_t &swing = heldBlades[ i ];
		if ( guard.controller->Paired( ) || swing.controller->Paired( ) || reactions[ i ].attacker >= 0 ) {
			continue;
		}
		idActor *defender = guard.actor.GetEntity( );
		idActor *attacker = swing.actor.GetEntity( );
		// Retail ready and ordinary parry poses have power zero and one respectively.
		const int defense = defender->spawnArgs.GetInt( "saber_defense" );
		if ( !CanKnockAwayCut( swing.move, swing.power, guard.move, guard.style, defense ) ||
			 gameLocal.random.RandomInt( guard.style + 1 ) == 0 ) {
			if ( swing.move < LS_A_TL2BR || swing.move > LS_A_T2B || swing.power >= 3 ||
				 !( guard.move == LS_READY || ( guard.move >= LS_PARRY_UP && guard.move <= LS_PARRY_LL ) ) ) {
				continue;
			}
			idVec3		direction;
			const float dot = DeflectionDot( swing, guard, passes[ i ].guard, direction );
			if ( dot <= -0.25f || dot >= 0.25f ) {
				const float	 yaw		= attacker->IsType( idPlayer::Type )
											  ? static_cast<idPlayer *>( attacker )->viewAngles.yaw
											  : attacker->viewAxis[ 0 ].ToYaw( );
				const idMat3 facing		= idAngles( 0.0f, yaw, 0.0f ).ToMat3( );
				const float	 right		= direction * -facing[ 1 ];
				reaction.attackerRecoil = DeflectionMove( right, direction.z );
				if ( d_saberBattleLog.GetBool( ) ) {
					gameLocal.Printf( "DUEL_GLANCE t=%d actor=%s dot=%.6f right=%.6f up=%.6f move=%d\n", gameLocal.time,
									  attacker->GetName( ), dot, right, direction.z, int( reaction.attackerRecoil ) );
				}
				continue;
			}
			bool		follow;
			if ( !WeakGuardBreak( dot, swing.power, defense, attacker->spawnArgs.GetInt( "saber_offense", "1" ), follow,
								  []( int count ) {
									  return gameLocal.random.RandomInt( count );
								  } ) ) {
				reaction.attackerRecoil = swing.controller->Bounce( );
				continue;
			}
			// PM_BrokenParryForParry keys off the pose already held by the defender.
			static const saberMoveName_t brokenSide[] = { LS_H1_TR, LS_H1_TL, LS_H1_BR, LS_H1_BL };
			reaction.move							  = LS_H1_B_;
			if ( guard.move == LS_PARRY_UP && !gameLocal.random.RandomInt( 2 ) ) {
				reaction.move = LS_H1_T_;
			} else if ( guard.move >= LS_PARRY_UR && guard.move <= LS_PARRY_LL ) {
				reaction.move = brokenSide[ guard.move - LS_PARRY_UR ];
			}
			reaction.broken				  = true;
			reactions[ i ].blocksOutgoing = !follow;
			reactions[ i ].carriesThrough = follow;
			reaction.attackerRecoil		  = follow ? LS_NONE : swing.controller->Bounce( );
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf(
					"DUEL_GUARD_BREAK t=%d attacker=%s defender=%s power=%d defense=%d dot=%.3f follow=%d\n",
					gameLocal.time, attacker->GetName( ), defender->GetName( ), swing.power, defense, dot,
					int( follow ) );
			}
			continue;
		}
		const saberMoveName_t knockaway = static_cast<saberMoveName_t>( LS_K1_T_ + reaction.move - LS_PARRY_UP );
		const saberMoveName_t recoil = static_cast<saberMoveName_t>( LS_V1_BR + saberMoveData[ swing.move ].startQuad );
		if ( !defender->GetAnimator( )->GetAnim( Clip( knockaway, guard.style ) ) ||
			 !attacker->GetAnimator( )->GetAnim( Clip( recoil, swing.style ) ) ) {
			continue;
		}
		reaction.move			= knockaway;
		reaction.attackerRecoil = recoil;
	}
	for ( int j = 0; j < reactions.Num( ); ++j ) {
		passes[ j ].blocked = reactions[ j ].blocksOutgoing;
		passes[ j ].broken	= reactions[ j ].carriesThrough;
	}
	for ( int j = 0; j < reactions.Num( ); ++j ) {
		const reaction_t &reaction = reactions[ j ];
		const int		  i		   = reaction.attacker;
		if ( i < 0 || heldBlades[ j ].controller->Paired( ) || heldBlades[ i ].controller->Paired( ) ) {
			continue;
		}
		idActor	  *defender = heldBlades[ j ].actor.GetEntity( );
		idActor *attacker = heldBlades[ i ].actor.GetEntity( );
		jkxJedi				 *jedi		= defender->IsType( jkxJedi::Type ) ? static_cast<jkxJedi *>( defender ) : NULL;
		const heldBlade_t	 &swing		= heldBlades[ i ];
		const saberMoveName_t guardMove = heldBlades[ j ].move;
		const bool disarm		 = jedi && reaction.broken &&
								   BrokenGuardDisarm( swing.move, swing.power, swing.specialAttack, guardMove,
													  !attacker->IsType( idPlayer::Type ),
													  defender->spawnArgs.GetInt( "saber_defense" ), []( int count ) {
												   return gameLocal.random.RandomInt( count );
													  } );
		const bool ordinaryParry = reaction.move >= LS_PARRY_UP && reaction.move <= LS_PARRY_LL;
		const bool fall			 = jedi && ( reaction.broken || ordinaryParry ) &&
								   AttackAgainstGuard( swing.move, swing.power, swing.specialAttack, guardMove ) &&
								   ParryKnockdown( swing.style, reaction.broken, disarm, guardMove,
												   []( int count ) {
											  return gameLocal.random.RandomInt( count );
												   } ) &&
								   jedi->PlayParryKnockdown( );
		if ( fall && d_saberBattleLog.GetBool( ) ) {
			gameLocal.Printf( "DUEL_PARRY_FALL t=%d actor=%s attacker=%s guard=%d style=%d broken=%d disarm=%d\n",
							  gameLocal.time, defender->GetName( ), attacker->GetName( ), int( guardMove ), swing.style,
							  int( reaction.broken ), int( disarm ) );
		}
		const bool played =
			fall || ( jedi ? jedi->PlayBladeReaction( reaction.move, reaction.broken )
						   : static_cast<jkxWeaponSaber *>( static_cast<idPlayer *>( defender )->weapon )
								 ->PlayBladeReaction( reaction.move ) );
		if ( !played ) {
			passes[ i ].blocked = false;
			continue;
		}
		if ( disarm ) {
			idVec3 eye;
			idMat3 view;
			attacker->GetViewPos( eye, view );
			const saberMoveData_t &cut = saberMoveData[ heldBlades[ i ].move ];
			const idVec3 velocity = CutDisarmVelocity( cut.startQuad, cut.endQuad, view[ 0 ], -view[ 1 ], view[ 2 ] );
			const bool	 released = static_cast<jkxJedi *>( defender )->LoseHeldSaber( velocity, "broken-guard" );
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf(
					"DUEL_BROKEN_GUARD_DISARM t=%d attacker=%s cut=%d defender=%s reaction=%d released=%d\n",
					gameLocal.time, attacker->GetName( ), int( heldBlades[ i ].move ), defender->GetName( ),
					int( reaction.move ), int( released ) );
			}
		}
		if ( reaction.attackerRecoil != LS_NONE ) {
			const bool bound =
				attacker->IsType( jkxJedi::Type )
					? static_cast<jkxJedi *>( attacker )->PlayBladeReaction( reaction.attackerRecoil, true )
					: static_cast<jkxWeaponSaber *>( static_cast<idPlayer *>( attacker )->weapon )
						  ->PlayBladeReaction( reaction.attackerRecoil );
			const bool knockaway = reaction.move >= LS_K1_T_ && reaction.move <= LS_K1_BL;
			if ( bound && knockaway && attacker->IsType( jkxJedi::Type ) &&
				 attacker->spawnArgs.GetInt( "saber_defense" ) < 2 ) {
				// PM_VelocityForBlockedMove uses the defender's view-relative impact quadrant.
				idVec3 eye;
				idMat3 view;
				defender->GetViewPos( eye, view );
				const int side = reaction.move == LS_K1_TR || reaction.move == LS_K1_BR
									 ? -1
									 : ( reaction.move == LS_K1_TL || reaction.move == LS_K1_BL ? 1 : 0 );
				const int height =
					reaction.move == LS_K1_T_ ? 2 : ( reaction.move == LS_K1_BR || reaction.move == LS_K1_BL ? -1 : 1 );
				static_cast<jkxJedi *>( attacker )
					->LoseHeldSaber( 250.0f * ( 2.0f * view[ 0 ] + side * view[ 1 ] + height * view[ 2 ] ),
									 "knockaway" );
			}
			if ( knockaway && d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "DUEL_KNOCKAWAY t=%d defender=%s move=%d attacker=%s cut=%d recoil=%d bound=%d\n",
								  gameLocal.time, defender->GetName( ), int( reaction.move ), attacker->GetName( ),
								  int( heldBlades[ i ].move ), int( reaction.attackerRecoil ), int( bound ) );
			}
			if ( !reaction.broken && !knockaway && d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "DUEL_DEFLECTION t=%d actor=%s cut=%d recoil=%d bound=%d\n", gameLocal.time,
								  attacker->GetName( ), int( heldBlades[ i ].move ), int( reaction.attackerRecoil ),
								  int( bound ) );
			}
		}
		if ( !reaction.broken ) {
			attacker->spawnArgs.SetInt( "saber_stagger_until", gameLocal.time + SABER_STAGGER_MSEC );
			if ( attacker->IsType( jkxJedi::Type ) ) {
				static_cast<jkxJedi *>( attacker )->RecordSaberEvent( jk2::SEF_BLOCKED );
			}
		}
		if ( i < j && reactions[ i ].attacker == j ) {
			continue;
		}
		const bladeGuard_t &guard = passes[ i ].guard;
		defender->StartSound( defender->IsType( idPlayer::Type ) ? "snd_block" : "snd_saber_block", SND_CHANNEL_WEAPON,
							  0, false, NULL );
		BladeClashEffect( guard.crossing );
	}
	for ( int i = 0; i < heldBlades.Num( ); ++i ) {
		if ( heldBlades[ i ].controller->Paired( ) ) {
			passes[ i ].blocked = true;
			passes[ i ].broken	= false;
		}
		PrepareDamage( heldBlades[ i ], passes[ i ] );
	}
	for ( int i = 0; i < heldBlades.Num( ); ++i ) {
		ApplyPass( heldBlades[ i ], passes[ i ] );
	}
	if ( playerThrowFrame == gameLocal.framenum ) {
		playerThrowFrame = -1;
		idActor *owner	 = playerThrow.actor.GetEntity( );
		if ( owner != NULL && owner->health > 0 && HeldController( owner ) == playerThrow.controller ) {
			contactPass_t pass;
			CollectPass( playerThrow, pass, true );
			if ( pass.guard.defender >= 0 ) {
				idActor *guard = heldBlades[ pass.guard.defender ].actor.GetEntity( );
				if ( guard != NULL && jkx::TryBladeParry( *guard, *owner, pass.guard.start, pass.guard.crossing ) ) {
					pass.blocked = true;
					static_cast<jkxWeaponSaber *>( static_cast<idPlayer *>( owner )->weapon )->ReturnThrow( );
				}
			}
			PrepareDamage( playerThrow, pass );
			if ( d_saberBattleLog.GetBool( ) ) {
				gameLocal.Printf( "SABER_PLAYER_FLIGHT t=%d baseDamage=%.2f victims=%d blocked=%d\n", gameLocal.time,
								  playerThrow.baseDamage, pass.victims.Num( ), int( pass.blocked ) );
			}
			ApplyPass( playerThrow, pass );
		}
	}
	heldBlades.SetNum( 0 );
}
