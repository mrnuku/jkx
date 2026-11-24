#include "../Game_local.h"
#include "SaberMoveController.h"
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
	out->WriteInt( lastBladeFrame );
	out->WriteInt( lastPassTime );
	out->WriteVec3( passBase );
	out->WriteVec3( passTip );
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

namespace {
struct heldBlade_t {
	jkxSaberMoveController *controller;
	int						style;
	bool					canGuard;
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
	bool							  broken;
	idStaticList<victimContact_t, 15> victims;
	bladeGuard_t					  guard;
	bool							  blocked;
};

idList<heldBlade_t> heldBlades;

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
	trace_t		wall;
	gameLocal.TracePoint( owner, wall, start, start + direction * reach, MASK_SOLID, owner );
	const float distance = reach * wall.fraction;
	if ( distance <= 0.001f ) {
		return;
	}
	for ( int i = 0; i < heldBlades.Num( ); ++i ) {
		const heldBlade_t &other = heldBlades[ i ];
		idActor			  *guard = other.actor.GetEntity( );
		if ( guard == NULL || guard == owner || guard->team == owner->team ) {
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
			 ( victim->IsType( idActor::Type ) && static_cast<idActor *>( victim )->team == owner->team ) ) {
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
		const int				 n	   = jkx::TraceSaberBody( *victim, start, wall.endpos, spans, 32 );
		float					 depth = 0.0f;
		for ( int j = 0; j < n; ++j ) {
			depth += spans[ j ].exit - spans[ j ].enter;
		}
		if ( depth > 0.0f ) {
			AddBodySample( pass, *victim, depth, sweep.baseDamage * multiplier, spans[ 0 ].enter / reach,
						   spans[ 0 ].joint, start + direction * spans[ 0 ].enter, direction );
		}
	}
}

void CollectPass( const heldBlade_t &sweep, contactPass_t &pass ) {
	pass.guard.defender = -1;
	pass.guard.fraction = 1.0f;
	pass.broken			= false;
	pass.blocked		= false;
	if ( !sweep.due || sweep.actor.GetEntity( ) == NULL ) {
		return;
	}
	idActor *owner = sweep.actor.GetEntity( );
	trace_t	 clearance;
	gameLocal.TracePoint( owner, clearance, owner->GetPhysics( )->GetAbsBounds( ).GetCenter( ), sweep.base, MASK_SOLID,
						  owner );
	if ( clearance.fraction < 1.0f ) {
		return;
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

void ApplyPass( const heldBlade_t &sweep, const contactPass_t &pass ) {
	idActor *owner = sweep.actor.GetEntity( );
	if ( owner == NULL ) {
		return;
	}
	for ( int i = 0; i < pass.victims.Num( ); ++i ) {
		const victimContact_t &sample = pass.victims[ i ];
		idEntity			  *victim = sample.entity.GetEntity( );
		if ( victim == NULL ||
			 !SaberDamageBeforeGuard( sample.fraction, pass.guard.fraction, pass.blocked, pass.broken ) ) {
			continue;
		}
		const bool player = victim->IsType( idPlayer::Type );
		const bool armed =
			player ? ( static_cast<idPlayer *>( victim )->weapon != NULL &&
					   static_cast<idPlayer *>( victim )->weapon->spawnArgs.GetBool( "saber_player_attack" ) )
				   : victim->spawnArgs.GetBool( "saber_equipped" );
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

void jkxSaberMoveController::SubmitBlade( idActor &actor, const idVec3 &base, const idVec3 &tip, int style,
										  bool attackWindow ) {
	if ( gameLocal.isClient || gameLocal.isMultiplayer || !gameLocal.isNewFrame || actor.health <= 0 ||
		 lastBladeFrame == gameLocal.framenum ) {
		return;
	}
	const bool continuous = lastBladeFrame == gameLocal.framenum - 1 && lastPassTime >= 0 &&
							( base - passBase ).LengthSqr( ) <= jkx::SABER_MAX_POSE_STEP * jkx::SABER_MAX_POSE_STEP &&
							( tip - passTip ).LengthSqr( ) <= jkx::SABER_MAX_POSE_STEP * jkx::SABER_MAX_POSE_STEP;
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
	blade.due			  = continuous && gameLocal.time - lastPassTime >= 50;
	blade.power			  = style == 5 ? 2 : idMath::ClampInt( 1, 3, style );
	blade.baseDamage	  = attackWindow ? 2.5f * blade.power : ( Phase( ) == PHASE_TRANSITION ? 0.1f : 0.0f );
	if ( !continuous || blade.due ) {
		passBase	 = base;
		passTip		 = tip;
		lastPassTime = gameLocal.time;
	}
}

namespace {
struct reaction_t {
	saberMoveName_t move;
	int				attacker;
	bool			blocksOutgoing;
	bool			carriesThrough;
	bool			broken;
};

void DecideGuards( const idList<contactPass_t> &passes, bool reverse, idList<reaction_t> &reactions ) {
	reactions.SetNum( passes.Num( ) );
	for ( int i = 0; i < reactions.Num( ); ++i ) {
		reactions[ i ] = { LS_NONE, -1, false, false, false };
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

void jkxSaberMoveController::ResolveContacts( ) {
	if ( heldBlades.Num( ) == 0 ) {
		return;
	}
	heldBlades.Sort( CompareWielders );
	idList<contactPass_t> passes;
	passes.SetNum( heldBlades.Num( ) );
	for ( int i = 0; i < heldBlades.Num( ); ++i ) {
		CollectPass( heldBlades[ i ], passes[ i ] );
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
	for ( int j = 0; j < reactions.Num( ); ++j ) {
		passes[ j ].blocked = reactions[ j ].blocksOutgoing;
		passes[ j ].broken	= reactions[ j ].carriesThrough;
	}
	for ( int j = 0; j < reactions.Num( ); ++j ) {
		const reaction_t &reaction = reactions[ j ];
		const int		  i		   = reaction.attacker;
		if ( i < 0 ) {
			continue;
		}
		idActor	  *defender = heldBlades[ j ].actor.GetEntity( );
		idActor *attacker = heldBlades[ i ].actor.GetEntity( );
		const bool played =
			defender->IsType( jkxJedi::Type )
				? static_cast<jkxJedi *>( defender )->PlayBladeReaction( reaction.move, reaction.broken )
				: static_cast<jkxWeaponSaber *>( static_cast<idPlayer *>( defender )->weapon )
					  ->PlayBladeReaction( reaction.move );
		if ( !played ) {
			passes[ i ].blocked = false;
			continue;
		}
		if ( !reaction.broken ) {
			attacker->spawnArgs.SetInt( "saber_stagger_until", gameLocal.time + SABER_STAGGER_MSEC );
		}
		if ( i < j && reactions[ i ].attacker == j ) {
			continue;
		}
		const bladeGuard_t &guard = passes[ i ].guard;
		defender->StartSound( defender->IsType( idPlayer::Type ) ? "snd_block" : "snd_saber_block", SND_CHANNEL_WEAPON,
							  0, false, NULL );
		BladeClashEffect( guard.crossing, guard.end - guard.start );
	}
	for ( int i = 0; i < heldBlades.Num( ); ++i ) {
		ApplyPass( heldBlades[ i ], passes[ i ] );
	}
	heldBlades.SetNum( 0 );
}
