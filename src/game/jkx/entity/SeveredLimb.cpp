// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "SeveredLimb.h"
#include "ItemMotion.h"
#include "LimbMotion.h"
#include "../sp/ItemFlight.h"
#include "../weapon/HitLocation.h"
#include "../OutcastRandom.h"
#include "../weapon/SaberBlade.h"
#include "../weapon/WeaponSaber.h"
#include "../ai/Jedi.h"
#include "../combat/HitLocation.h"
#include "../sp/combat/ScriptDamage.h"
#include "../mp/Player.h"
#include "../mp/ClientLimb.h"
#include "../mp/ObjectContact.h"
#include "../../mp/match/MatchDeadline.h"
#include "../mp/Dismemberment.h"
#include "../weapon/SaberClash.h"
#include "../ai/AlertEvents.h"
#include "../ai/Capture.h"
#include "../sp/LookEnemy.h"

CLASS_DECLARATION( idAnimatedEntity, jkxSeveredLimb )
END_CLASS

static idCVar g_dismemberment( "g_dismemberment", "3", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
							   "Outcast dismemberment level (0 disables severed limbs)" );

static idCVar g_dismemberProbabilities( "g_dismemberProbabilities", "1", CVAR_GAME | CVAR_FLOAT | CVAR_ARCHIVE,
										"Outcast limb probability scale (zero or below uses location damage)" );

static idCVar g_dismember( "g_dismember", "0", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
						   "Server multiplayer dismemberment probability", 0, 100 );
static idCVar cg_dismember( "cg_dismember", "0", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
							"Multiplayer cuts: 0 off, 1 extremities, 2 include head and waist", 0, 2 );

namespace {
struct cutPart_t {
	const char *marker;
	const char *probability;
	const char *pivot;
	const char *piece;
	const char *body;
	int			playerChance;
	int			level;
	bool		holdsWeapon;
};

const cutPart_t *CutPart( jkx::hitLoc_t location ) {
	using namespace jkx;
	static const cutPart_t handR = {
		"*r_arm_cap_r_hand", "dismemberProbHands", "rhand", "_hand", "_wrist", 20, 1, true };
	static const cutPart_t handL = {
		"*l_arm_cap_l_hand", "dismemberProbHands", "lhand", "_l_hand", "_without_l_hand", 20, 1, false };
	static const cutPart_t armR = {
		"*torso_cap_r_arm", "dismemberProbArms", "rradius", "_r_arm", "_without_r_arm", 5, 1, true };
	static const cutPart_t armL = {
		"*torso_cap_l_arm", "dismemberProbArms", "lradius", "_l_arm", "_without_l_arm", 5, 1, false };
	static const cutPart_t legR = {
		"*hips_cap_r_leg", "dismemberProbLegs", "rtalus", "_r_leg", "_without_r_leg", 0, 2, false };
	static const cutPart_t legL = {
		"*hips_cap_l_leg", "dismemberProbLegs", "ltalus", "_l_leg", "_without_l_leg", 0, 2, false };
	static const cutPart_t torso = {
		"*hips_cap_torso", "dismemberProbWaist", "thoracic", "_torso", "_without_torso", 0, 3, true };
	static const cutPart_t head = {
		"*torso_cap_head", "dismemberProbHead", "cranium", "_head", "_without_head", 0, 3, false };
	switch ( location ) {
		case HL_HAND_RT:
			return &handR;
		case HL_HAND_LT:
			return &handL;
		case HL_ARM_RT:
		case HL_CHEST_RT:
		case HL_BACK_RT:
			return &armR;
		case HL_ARM_LT:
		case HL_CHEST_LT:
		case HL_BACK_LT:
			return &armL;
		case HL_LEG_RT:
			return &legR;
		case HL_LEG_LT:
			return &legL;
		case HL_WAIST:
			return &torso;
		case HL_HEAD:
			return &head;
		default:
			return NULL;
	}
}

bool VisibleCutSurface( const idRenderModel &model, unsigned int hidden, const char *name ) {
	for ( int i = 0; i < 32; ++i ) {
		const char *surface = model.GetHitSurfaceName( i );
		if ( !surface ) {
			break;
		}
		if ( !idStr::Icmp( surface, name ) ) {
			return ( hidden & ( 1u << i ) ) == 0;
		}
	}
	return false;
}

// A subsequent cut takes the intersection of the old body and the new partition.
// Keep an earlier stump only while its parent surface belongs to this partition.
bool CutSurfaceMask( const renderEntity_t &previous, const idRenderModel &partition, const idRenderModel &output,
					 unsigned int &hidden ) {
	hidden = 0;
	if ( output.GetHitSurfaceName( 32 ) || previous.hModel->GetHitSurfaceName( 32 ) ) {
		return false;
	}
	for ( int i = 0; i < 32; ++i ) {
		const char *surface = output.GetHitSurfaceName( i );
		if ( !surface ) {
			break;
		}
		const int  cap	   = idStr::FindText( surface, "_cap_" );
		bool	   present = VisibleCutSurface( partition, 0, surface );
		const bool old	   = VisibleCutSurface( *previous.hModel, previous.suppressSurfaceMask, surface );
		if ( cap >= 0 ) {
			const idStr parent( surface, 0, cap );
			present = ( present || old ) && VisibleCutSurface( partition, 0, parent ) &&
					  VisibleCutSurface( *previous.hModel, previous.suppressSurfaceMask, parent );
		} else {
			present = present && old;
		}
		if ( !present ) {
			hidden |= 1u << i;
		}
	}
	return true;
}
}

static jointHandle_t LimbPivotMP( idActor &actor, jkx::hitLoc_t region, const cutPart_t &part ) {
	// Both MP games rotate detached legs around the shin, not the SP ankle.
	const char *joint = region == jkx::HL_LEG_RT ? "rtibia" : region == jkx::HL_LEG_LT ? "ltibia" : part.pivot;
	return actor.GetAnimator( )->GetJointHandle( joint );
}

void jkxSeveredLimb::CheckForDismembermentMP( idActor &actor, jkx::hitLoc_t location, const idVec3 &impact, int damage,
											  const idVec3 *saberMotion, bool lockFinisher ) {
	if ( !gameLocal.isMultiplayer || gameLocal.isClient || !actor.IsType( jkxMultiplayerPlayer::Type ) ||
		 actor.health > 0 || !g_dismember.GetInteger( ) ) {
		return;
	}
	const bool academy = actor.GetGameTitle( ) == jkx::GAME_JK3;
	// Raven's duel-loss override still honors the server switch, but skips
	// the chance and damage tests and cuts the weapon hand.
	const bool weaponHand = academy && lockFinisher;
	if ( !weaponHand && !jkx::DismemberMP( academy, g_dismember.GetInteger( ),
										   jk2::RandomInteger( gameLocal.random, 101 ), damage ) ) {
		return;
	}
	if ( academy && !actor.IsActiveAF( ) ) {
		// G_UpdateClientAnims precedes the cut. A same-tick hand sample may
		// still have cached the living swing before Killed chose the death.
		actor.GetAnimator( )->CreateFrame( gameLocal.time, true );
	}
	if ( !academy || location == jkx::HL_NONE ) {
		location = jkx::GetHitLocation( actor, INVALID_JOINT, &impact );
	}
	idVec3		delta  = impact - actor.GetEyePosition( );
	const float height = delta.z;
	delta.z			   = 0;
	delta.Normalize( );
	const idMat3		yaw	   = idAngles( 0, actor.viewAxis[ 0 ].ToYaw( ), 0 ).ToMat3( );
	const jkx::hitLoc_t region =
		weaponHand ? jkx::HL_HAND_RT : jkx::LimbLocationMP( academy, location, height, -( delta * yaw[ 1 ] ) );
	DismemberMP( actor, region, saberMotion );
}

// G_Dismember is also called directly after a monster kill. Those
// callers already selected the part and do not roll saber damage gates.
void jkxSeveredLimb::DismemberMP( idActor &actor, jkx::hitLoc_t region, const idVec3 *saberMotion ) {
	if ( !gameLocal.isMultiplayer || gameLocal.isClient || actor.health > 0 ||
		 !actor.IsType( jkxMultiplayerPlayer::Type ) ) {
		return;
	}
	const bool			academy = actor.GetGameTitle( ) == jkx::GAME_JK3;
	const cutPart_t	   *part   = CutPart( region );
	if ( !part ) {
		return;
	}
	const jointHandle_t pivot = LimbPivotMP( actor, region, *part );
	idVec3				point;
	idMat3				axis;
	if ( pivot == INVALID_JOINT || !actor.GetJointWorldTransform( pivot, gameLocal.time, point, axis ) ) {
		return;
	}
	// G_GetDismemberBolt predicts the owner's position for the client.
	const idVec3 velocity = actor.GetPhysics( )->GetLinearVelocity( );
	idVec3		 offset	  = velocity;
	offset.Normalize( );
	point +=
		offset * ( 0.08f * ( idMath::Fabs( velocity.x ) + idMath::Fabs( velocity.y ) + idMath::Fabs( velocity.z ) ) );
	idVec3 direction = point - jkx::OutcastActorOrigin( actor );
	direction.Normalize( );
	idVec3 launch = velocity + direction * ( academy ? 80.0f : 100.0f );
	if ( academy ) {
		if ( region == jkx::HL_HEAD || region == jkx::HL_WAIST ) {
			launch.z += 10.0f;
		}
		if ( saberMotion ) {
			// A fresh saber base pair supplies direction and a minimum
			// horizontal speed while the victim's death pose is playing.
			launch = launch * 0.4f + *saberMotion * 1.2f;
			idVec3 horizontal( launch.x, launch.y, 0 );
			if ( horizontal.Normalize( ) < 40.0f ) {
				launch.x = horizontal.x * 40.0f;
				launch.y = horizontal.y * 40.0f;
			}
		}
	}
	static_cast<jkxMultiplayerPlayer &>( actor ).SeverLimbMP( region, point, launch );
}

jkxSeveredLimb *jkxSeveredLimb::LaunchJK2MP( idActor &actor, jkx::hitLoc_t region, const idVec3 &point,
											 const idVec3 &velocity, int seed ) {
	// G_Dismember creates a simulation object even if the viewer omits
	// the model. The cut event already owns presentation on each client.
	idDict args;
	args.SetVector( "origin", point );
	args.SetBool( "networkSync", false );
	args.SetBool( "neverDormant", true );
	jkxSeveredLimb *limb = static_cast<jkxSeveredLimb *>( gameLocal.SpawnEntityType( GetClassType( ), &args ) );
	if ( !limb ) {
		return NULL;
	}
	limb->SetInstance( actor.GetInstance( ) );
	limb->GetPhysics( )->SetContents( 0 );
	idRandom  random( seed );
	const int expire = gameLocal.time + 4000 + random.RandomInt( 4001 );
	limb->flight.LaunchJK2( point, velocity, actor.GetRenderEntity( )->axis[ 0 ].ToYaw( ), region == jkx::HL_HEAD,
							region == jkx::HL_WAIST, random, expire );
	limb->BecomeActive( TH_THINK );
	limb->PostEventMS( &EV_Remove, expire - gameLocal.time );
	return limb;
}

void jkxSeveredLimb::ThinkMatchPaused( int deltaMsec ) {
	idAnimatedEntity::ThinkMatchPaused( deltaMsec );
	if ( flight.expire && deltaMsec > 0 ) {
		mpMatchShiftTimeOrigin( flight.launchTime, deltaMsec );
		mpMatchShiftTimeOrigin( flight.trajectoryTime, deltaMsec );
		mpMatchShiftOptionalDeadline( flight.nextStep, deltaMsec );
		mpMatchShiftOptionalDeadline( flight.expire, deltaMsec );
	}
}

void jkxSeveredLimb::LimbThinkJK2MP( ) {
	if ( gameLocal.time < flight.nextStep || gameLocal.time >= flight.expire ) {
		return;
	}
	idClip *clip = gameLocal.GetEntityClipWorld( this );
	if ( !clip ) {
		return;
	}
	const int deadline = flight.expire;
	flight.RunObjectJK2( *clip );
	GetPhysics( )->SetOrigin( flight.worldOrigin );
	if ( flight.settled ) {
		BecomeInactive( TH_THINK );
		if ( flight.expire < deadline ) {
			PostEventMS( &EV_Remove, flight.expire - gameLocal.time );
		}
	}
	// G_SetOrigin zeroed the incoming missile delta before the residual
	// trace. Only a zero-gravity restart can supply a nonzero lift.
	if ( flight.impactEntity != ENTITYNUM_NONE ) {
		const float	 gravity = -gameLocal.GetGravity( ).z;
		const idVec3 delta( 0, 0, jkx::ObjectLift( gravity, true ) );
		jkx::ObjectContactMP( *this, *gameLocal.entities[ flight.impactEntity ], delta, gravity );
	}
}

void jkxSeveredLimb::DetachMP( idActor &actor, jkx::hitLoc_t location, const idVec3 &point, const idVec3 &velocity,
							   bool initial, const jkx::limbFlight_t *resume ) {
	const bool arenaNPC = actor.GetGameTitle( ) == jkx::GAME_JK3 && actor.IsType( jkxNPC::Type ) && actor.health <= 0;
	if ( !gameLocal.isMultiplayer || ( !actor.IsType( jkxMultiplayerPlayer::Type ) && !arenaNPC ) ||
		 !jkx::ShowLimbMP( cg_dismember.GetInteger( ), location ) || cvarSystem->GetCVarBool( "ui_iscensored" ) ||
		 actor.spawnArgs.FindKey( "limbOriginalMask" ) || !gameLocal.entities[ ENTITYNUM_CLIENT ] ) {
		return;
	}
	const cutPart_t *part	= CutPart( location );
	renderEntity_t	&visual = *actor.GetRenderEntity( );
	idAnimator		&pose	= *actor.GetAnimator( );
	if ( !part || !visual.hModel || visual.hModel != pose.ModelHandle( ) ) {
		return;
	}
	const jointHandle_t pivot = LimbPivotMP( actor, location, *part );
	const char		   *root  = location == jkx::HL_HAND_RT ? "r_hand" : part->piece + 1;
	if ( pivot == INVALID_JOINT || !VisibleCutSurface( *visual.hModel, visual.suppressSurfaceMask, root ) ) {
		return;
	}
	idStr stem = visual.hModel->Name( );
	stem.StripFileExtension( );
	// A joining observer can still see the cut corpse after its loose piece expired.
	idRenderModel *bodyModel = renderModelManager->CheckModel( stem + part->body + ".md5mesh" );
	unsigned int bodyMask  = 0;
	if ( !bodyModel || bodyModel->NumJoints( ) != pose.NumJoints( ) ||
		 ( visual.suppressSurfaceMask && !CutSurfaceMask( visual, *bodyModel, *bodyModel, bodyMask ) ) ) {
		return;
	}
	if ( !initial || ( resume && resume->expire > gameLocal.time ) ) {
		idRenderModel *piece	 = renderModelManager->CheckModel( stem + part->piece + ".md5mesh" );
		unsigned int   pieceMask = 0;
		if ( !piece || piece->NumJoints( ) != pose.NumJoints( ) ||
			 ( visual.suppressSurfaceMask && !CutSurfaceMask( visual, *piece, *piece, pieceMask ) ) ) {
			return;
		}
		idDict args;
		args.Set( "classname", "client_limb" );
		rvClientEntity *effect = NULL;
		if ( !gameLocal.SpawnClientEntityDef( args, &effect ) || !effect ) {
			return;
		}
		if ( !effect->IsType( jkxClientLimb::Type ) ||
			 !static_cast<jkxClientLimb *>( effect )->Launch( actor, *piece, pieceMask, pivot, point, velocity,
															  location == jkx::HL_WAIST, resume ) ) {
			effect->PostEventMS( &EV_Remove, 0 );
			return;
		}
	}
	actor.spawnArgs.SetInt( "limbOriginalMask", visual.suppressSurfaceMask );
	actor.spawnArgs.Set( "limbBodyModel", bodyModel->Name( ) );
	visual.hModel			   = bodyModel;
	visual.suppressSurfaceMask = bodyMask;
	actor.UpdateVisuals( );
	if ( !initial && location == jkx::HL_HAND_RT ) {
		jkx::BladeClashEffect( point );
	}
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		gameLocal.Printf( "SABER_LIMB_MP actor=%s model=%s piece=%s%s.md5mesh point=%s velocity=%s\n", actor.GetName( ),
						  bodyModel->Name( ), stem.c_str( ), part->piece, point.ToString( ), velocity.ToString( ) );
	}
}

void jkxSeveredLimb::CopyBodyMP( idAnimatedEntity &corpse, jkx::hitLoc_t location ) {
	// Reconstruct the surviving body against the client's own display
	// settings. The original limb event must not launch another piece.
	const cutPart_t *part	= CutPart( location );
	renderEntity_t	&visual = *corpse.GetRenderEntity( );
	if ( !part || !visual.hModel || !jkx::ShowLimbMP( cg_dismember.GetInteger( ), location ) ||
		 cvarSystem->GetCVarBool( "ui_iscensored" ) ) {
		return;
	}
	idStr stem = visual.hModel->Name( );
	stem.StripFileExtension( );
	idRenderModel *body = renderModelManager->CheckModel( stem + part->body + ".md5mesh" );
	unsigned int   mask = 0;
	if ( body && body->NumJoints( ) == corpse.GetAnimator( )->NumJoints( ) &&
		 ( !visual.suppressSurfaceMask || CutSurfaceMask( visual, *body, *body, mask ) ) ) {
		visual.hModel			   = body;
		visual.suppressSurfaceMask = mask;
	}
}

void jkxSeveredLimb::Reattach( idActor &actor ) {
	if ( !actor.spawnArgs.FindKey( "limbOriginalMask" ) ) {
		return;
	}
	renderEntity_t &visual = *actor.GetRenderEntity( );
	// A respawn may already have selected a different skin or model.
	if ( visual.hModel && actor.GetAnimator( )->ModelHandle( ) &&
		 !idStr::Icmp( visual.hModel->Name( ), actor.spawnArgs.GetString( "limbBodyModel" ) ) ) {
		visual.hModel			   = actor.GetAnimator( )->ModelHandle( );
		visual.suppressSurfaceMask = actor.spawnArgs.GetInt( "limbOriginalMask" );
		actor.UpdateVisuals( );
	}
	actor.spawnArgs.Delete( "limbOriginalMask" );
	actor.spawnArgs.Delete( "limbBodyModel" );
}

bool jkxSeveredLimb::MapTraceSurfaces( const renderEntity_t &body, const idRenderModel &trace, int &mask ) {
	if ( !body.hModel || body.hModel->GetHitSurfaceName( 32 ) || trace.GetHitSurfaceName( 32 ) ) {
		return false;
	}
	unsigned int hidden = 0;
	bool		 shared = false;
	for ( int i = 0; i < 32; ++i ) {
		const char *name = trace.GetHitSurfaceName( i );
		if ( !name ) {
			break;
		}
		if ( VisibleCutSurface( *body.hModel, body.suppressSurfaceMask, name ) ) {
			shared = true;
		} else {
			hidden |= 1u << i;
		}
	}
	mask = static_cast<int>( hidden );
	return shared;
}

// G_GetHitLocFromSurfName tests the back against the opposite shoulder's marker.
bool jkxSeveredLimb::CanSever( idActor &actor, jkx::hitLoc_t location, const idVec3 &point, const idVec3 &travel,
							   const idVec3 &blade, bool realistic ) {
	const cutPart_t		*part  = CutPart( location );
	const idRenderModel *model = actor.GetAnimator( )->ModelHandle( );
	// G_GetHitLocFromSurfName still selects the damage location when visual cuts are disabled.
	if ( !part || !model ||
		 ( actor.GetRenderEntity( )->hModel != model && !realistic && g_dismemberment.GetInteger( ) < 11381138 ) ) {
		return false;
	}
	if ( realistic ) {
		return true;
	}
	if ( travel.LengthSqr( ) == 0.0f || blade.LengthSqr( ) == 0.0f ) {
		return false;
	}
	const int chance =
		actor.IsType( idPlayer::Type ) ? part->playerChance : actor.spawnArgs.GetInt( part->probability, "100" );
	const float scale = g_dismemberProbabilities.GetFloat( );
	if ( scale > 0.0f && g_dismemberment.GetInteger( ) < 11381138 &&
		 idMath::Floor( jk2::RandomFloat( gameLocal.random, 1, 100 ) * scale ) > 2.0f * chance ) {
		return false;
	}
	const idDict *markers = gameLocal.FindEntityDefDict( va( "hitMarkers/%s", model->Name( ) ), false );
	if ( !markers ) {
		return false;
	}
	const char *marker = part->marker;
	if ( location == jkx::HL_BACK_RT ) {
		marker = "*torso_cap_l_arm";
	} else if ( location == jkx::HL_BACK_LT ) {
		marker = "*torso_cap_r_arm";
	}
	const jointHandle_t joint = actor.GetAnimator( )->GetJointHandle( markers->GetString( va( "%s_joint", marker ) ) );
	idVec3				origin;
	idMat3				axis;
	if ( joint == INVALID_JOINT || !actor.GetJointWorldTransform( joint, gameLocal.time, origin, axis ) ) {
		return false;
	}
	idVec3 offset;
	idVec3 localNormal;
	if ( !markers->GetVector( va( "%s_origin", marker ), NULL, offset ) ||
		 !markers->GetVector( va( "%s_normal", marker ), NULL, localNormal ) ) {
		return false;
	}
	origin += offset * axis;
	const idVec3 normal	   = localNormal * axis;
	const float	 tolerance = part->level == 3 ? 0.25f : 0.5f;
	return ( point - origin ).LengthSqr( ) < 256.0f && idMath::Fabs( travel * normal ) < tolerance &&
		   idMath::Fabs( blade * normal ) < tolerance;
}

// Ordinary cuts use the damage accumulated at the selected retail location. Forced finishers bypass this gate.
bool jkxSeveredLimb::RecordLocationDamage( idActor &actor, jkx::hitLoc_t location, int damage, bool realistic ) {
	if ( location == jkx::HL_NONE ) {
		return false;
	}
	const idStr key	  = va( "locationDamage%d", int( location ) );
	int			total = actor.spawnArgs.GetInt( key );
	if ( damage > 0 ) {
		total += damage;
		actor.spawnArgs.SetInt( key, total );
	}
	if ( realistic || g_dismemberProbabilities.GetFloat( ) > 0.0f || g_dismemberment.GetInteger( ) >= 11381138 ) {
		return true;
	}
	const int maximum = actor.IsType( idPlayer::Type )
							? static_cast<idPlayer &>( actor ).inventory.maxHealth
							: actor.spawnArgs.GetInt( "max_health", actor.spawnArgs.GetString( "health", "100" ) );
	return total >= maximum * jkx::HitWeight( location ).healthFraction;
}

void jkxSeveredLimb::Capture( idActor &actor, pose_t &frame, bool severable ) {
	// WP_SaberApplyDamage also requests dismemberment on ordinary contacts in unrestricted mode.
	const int level = g_dismemberment.GetInteger( );
	if ( !gameLocal.isMultiplayer && actor.GetGameTitle( ) != jkx::TITLE_UNSET &&
		 actor.spawnArgs.GetBool( "dismembered" ) ) {
		if ( !jkx::ClearDismemberedSP( actor.GetGameTitle( ) == jkx::GAME_JK3, level,
									   cvarSystem->GetCVarBool( "g_saberRealisticCombat" ), severable ) ) {
			return;
		}
		actor.spawnArgs.Delete( "dismembered" );
	}
	if ( !level || ( !severable && level < 11381138 ) || cvarSystem->GetCVarBool( "ui_iscensored" ) ) {
		return;
	}
	if ( actor.GetRenderEntity( )->hModel != actor.GetAnimator( )->ModelHandle( ) ) {
		const bool unrestricted = level >= 11381138;
		// WP_SaberApplyDamage clears the dismembered flag on a qualifying contact.
		// With positive probabilities G_DoDismemberment skips G_Dismemberable2 altogether.
		if ( ( !unrestricted && !cvarSystem->GetCVarBool( "g_saberRealisticCombat" ) ) ||
			 ( !severable && g_dismemberProbabilities.GetFloat( ) <= 0.0f ) ) {
			return;
		}
	}
	idAnimator &pose = *actor.GetAnimator( );
	frame.joints.SetNum( pose.NumJoints( ) );
	for ( int i = 0; i < frame.joints.Num( ); ++i ) {
		idVec3 pos;
		idMat3 orientation;
		pose.GetJointTransform( static_cast<jointHandle_t>( i ), gameLocal.time, pos, orientation );
		frame.joints[ i ].SetRotation( orientation );
		frame.joints[ i ].SetTranslation( pos );
	}
	frame.origin	  = actor.GetRenderEntity( )->origin;
	frame.axis		  = actor.GetRenderEntity( )->axis;
	frame.velocity	  = actor.GetPhysics( )->GetLinearVelocity( );
	frame.actorOrigin = jkx::OutcastActorOrigin( actor );
	// G_Dismember copies the owner's enemy. A lethal hit can clear that
	// relationship before JKX swaps the two meshes, so capture it here.
	idEntity *enemy = NULL;
	if ( actor.IsType( idAI::Type ) ) {
		enemy = static_cast<idAI &>( actor ).GetEnemy( );
	} else if ( actor.IsType( idPlayer::Type ) ) {
		enemy = jkx::PlayerLookEnemy( static_cast<idPlayer &>( actor ) );
	}
	frame.enemySpawnId = enemy ? gameLocal.GetSpawnId( enemy ) : 0;
	if ( actor.IsType( idPlayer::Type ) && !actor.spawnArgs.GetBool( "saber_inflight" ) ) {
		rvWeapon *weapon = static_cast<idPlayer &>( actor ).weapon;
		if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			idAnimatedEntity *hilt = weapon->GetWorldModel( );
			if ( hilt && hilt->GetBindMaster( ) == &actor && hilt->GetBindJoint( ) != INVALID_JOINT &&
				 weapon->spawnArgs.GetVector( "saber_hand_origin", NULL, frame.hiltOrigin ) &&
				 weapon->spawnArgs.GetMatrix( "saber_hand_axis", NULL, frame.hiltAxis ) ) {
				frame.hiltModel = weapon->spawnArgs.GetString( "model_world" );
				frame.hiltJoint = hilt->GetBindJoint( );
			}
		}
	}
}

void jkxSeveredLimb::Detach( idActor &actor, const pose_t &frame ) {
	const jointHandle_t hand = actor.GetAnimator( )->GetJointHandle( "rhand" );
	if ( hand != INVALID_JOINT && hand < frame.joints.Num( ) ) {
		Detach( actor, frame, jkx::HL_HAND_RT, frame.origin + frame.joints[ hand ].ToVec3( ) * frame.axis );
	}
}

static idAngles LimbSpinSP( int pitchLimit, int yawLimit ) {
	const float pitch = jk2::RandomInteger( gameLocal.random, 2 * pitchLimit + 1 ) - pitchLimit;
	const float yaw	  = jk2::RandomInteger( gameLocal.random, 2 * yawLimit + 1 ) - yawLimit;
	return idAngles( pitch, yaw, 0 );
}

void jkxSeveredLimb::Detach( idActor &actor, const pose_t &frame, jkx::hitLoc_t location, const idVec3 &impact ) {
	const cutPart_t *part = CutPart( location );
	if ( !part || g_dismemberment.GetInteger( ) < part->level ) {
		return;
	}
	// Outcast keeps the key-bearing left arm attached to its owner.
	if ( !actor.IsType( idPlayer::Type ) &&
		 ( actor.spawnArgs.GetString( "message" )[ 0 ] || actor.spawnArgs.GetString( "def_security_key" )[ 0 ] ) &&
		 ( location == jkx::HL_WAIST || location == jkx::HL_ARM_LT || location == jkx::HL_BACK_LT ||
		   location == jkx::HL_CHEST_LT ) ) {
		if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
			gameLocal.Printf( "SABER_KEY_PROTECT actor=%s part=%s\n", actor.GetName( ), part->piece );
		}
		return;
	}
	renderEntity_t	   &visual = *actor.GetRenderEntity( );
	idAnimator		   &pose   = *actor.GetAnimator( );
	const jointHandle_t pivot  = pose.GetJointHandle( part->pivot );
	if ( pivot == INVALID_JOINT || !visual.hModel || !pose.ModelHandle( ) ||
		 frame.joints.Num( ) != pose.NumJoints( ) ) {
		return;
	}
	idStr stem = pose.ModelHandle( )->Name( );
	stem.StripFileExtension( );
	const idStr	   limbPath	 = stem + part->piece + ".md5mesh";
	// Raven CG_Limb hides the old surface and its children on first draw. Resolve
	// both replacement meshes before changing the body so a missing limb leaves it intact.
	const idStr	   bodyPath	 = stem + part->body + ".md5mesh";
	idRenderModel *limbModel = renderModelManager->CheckModel( limbPath );
	idRenderModel *bodyModel = renderModelManager->CheckModel( bodyPath );
	if ( !limbModel || !bodyModel || limbModel->NumJoints( ) != pose.NumJoints( ) ||
		 bodyModel->NumJoints( ) != pose.NumJoints( ) ) {
		gameLocal.Warning( "No matching limb meshes %s and %s", limbPath.c_str( ), bodyPath.c_str( ) );
		return;
	}
	unsigned int limbHidden = 0;
	unsigned int bodyHidden = 0;
	// Use the GLM cut root, independent of the ordering of its child meshes.
	const char *root = location == jkx::HL_HAND_RT ? "r_hand" : part->piece + 1;
	if ( !VisibleCutSurface( *visual.hModel, visual.suppressSurfaceMask, root ) ) {
		return;
	}
	if ( visual.hModel != pose.ModelHandle( ) ) {
		idRenderModel *combined = renderModelManager->CheckModel( stem + "_cut_body.md5mesh" );
		idRenderModel *piece	= limbModel;
		for ( int i = 0; i < 32; ++i ) {
			const char *surface = visual.hModel->GetHitSurfaceName( i );
			if ( !surface ) {
				break;
			}
			const int cap = idStr::FindText( surface, "_cap_" );
			if ( cap >= 0 && !( static_cast<unsigned int>( visual.suppressSurfaceMask ) & ( 1u << i ) ) &&
				 VisibleCutSurface( *limbModel, 0, idStr( surface, 0, cap ) ) ) {
				piece = renderModelManager->CheckModel( stem + part->piece + "_cut.md5mesh" );
				break;
			}
		}
		if ( !combined || combined->NumJoints( ) != pose.NumJoints( ) || !piece ||
			 piece->NumJoints( ) != pose.NumJoints( ) || !CutSurfaceMask( visual, *bodyModel, *combined, bodyHidden ) ||
			 !CutSurfaceMask( visual, *limbModel, *piece, limbHidden ) ) {
			return;
		}
		bodyModel = combined;
		limbModel = piece;
	} else if ( visual.suppressSurfaceMask && ( !CutSurfaceMask( visual, *bodyModel, *bodyModel, bodyHidden ) ||
												!CutSurfaceMask( visual, *limbModel, *limbModel, limbHidden ) ) ) {
		return;
	}
	const idVec3	  local = frame.joints[ pivot ].ToVec3( );
	const idBounds	  bounds( idVec3( -3, -3, -6 ), idVec3( 3, 3, 6 ) );
	idVec3			  point = frame.origin + local * frame.axis;
	const idClipModel clearance( ( idTraceModel( bounds ) ) );
	for ( int i = 0; i < 3; ++i ) {
		if ( gameLocal.Contents( &actor, point, &clearance, mat3_identity, MASK_SOLID, &actor ) == 0 ) {
			break;
		}
		if ( i == 2 ) {
			return;
		}
		point.z += i == 0 ? 6.0f : -12.0f;
	}
	idDict args;
	// The animator needs the actor's model declaration for its joints and channel bindings.
	args.Set( "model", pose.ModelDef( )->GetName( ) );
	args.Set( "title", jkx::GameTitleName( actor.GetGameTitle( ) ) );
	args.SetVector( "origin", point );
	jkxSeveredLimb *limb = static_cast<jkxSeveredLimb *>( gameLocal.SpawnEntityType( GetClassType( ), &args ) );
	if ( !limb ) {
		return;
	}
	limb->renderEntity.hModel = limbModel;
	limb->renderEntity.suppressSurfaceMask = limbHidden;
	limb->modelOffset		  = -local;
	limb->wielder			  = &actor;
	if ( frame.enemySpawnId ) {
		limb->spawnArgs.SetInt( "limbEnemy", frame.enemySpawnId );
	}
	for ( int i = 0; i < pose.NumJoints( ); ++i ) {
		const jointHandle_t joint = static_cast<jointHandle_t>( i );
		limb->animator.SetJointPos( joint, JOINTMOD_WORLD_OVERRIDE, frame.joints[ i ].ToVec3( ) );
		limb->animator.SetJointAxis( joint, JOINTMOD_WORLD_OVERRIDE, frame.joints[ i ].ToMat3( ) );
	}
	idVec3 direction = impact - frame.actorOrigin;
	direction.Normalize( );
	int speed	   = 150;
	int pitchLimit = 200;
	int yawLimit   = 400;
	if ( location == jkx::HL_HAND_RT || location == jkx::HL_HAND_LT ) {
		speed	   = 200;
		pitchLimit = 300;
		yawLimit   = 800;
	} else if ( location == jkx::HL_WAIST || location == jkx::HL_LEG_RT || location == jkx::HL_LEG_LT ) {
		speed	   = 100;
		pitchLimit = 100;
		yawLimit   = 200;
	}
	limb->spawnArgs.SetBool( "limbHand", location == jkx::HL_HAND_RT || location == jkx::HL_HAND_LT );
	limb->spawnArgs.SetBool( "limbHead", location == jkx::HL_HEAD );
	limb->spawnArgs.SetBool( "limbTorso", location == jkx::HL_WAIST );
	const idAngles spin = LimbSpinSP( pitchLimit, yawLimit );
	limb->LaunchSP( actor, bounds, point, frame.velocity + direction * speed, frame.axis.ToAngles( ), spin );
	visual.hModel = bodyModel;
	visual.suppressSurfaceMask = bodyHidden;
	if ( !gameLocal.isMultiplayer && actor.GetGameTitle( ) != jkx::TITLE_UNSET ) {
		actor.spawnArgs.SetBool( "dismembered", true );
	}
	actor.UpdateVisuals( );
	const bool carriesHand = part->holdsWeapon && VisibleCutSurface( *limbModel, limbHidden, "r_hand" );
	bool	   heldHilt =
		carriesHand && actor.IsType( jkxJedi::Type ) && static_cast<jkxJedi &>( actor ).TransferHeldHilt( *limb );
	if ( carriesHand && !frame.hiltModel.IsEmpty( ) ) {
		idDict hiltArgs;
		hiltArgs.Set( "model", frame.hiltModel );
		hiltArgs.Set( "title", jkx::GameTitleName( actor.GetGameTitle( ) ) );
		idEntity *hilt = gameLocal.SpawnEntityType( idAnimatedEntity::GetClassType( ), &hiltArgs );
		if ( hilt ) {
			hilt->BindToJoint( limb, frame.hiltJoint, true );
			hilt->GetPhysics( )->SetContents( 0 );
			hilt->GetPhysics( )->SetOrigin( frame.hiltOrigin );
			hilt->GetPhysics( )->SetAxis( frame.hiltAxis );
			heldHilt = true;
		}
	}
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) ) {
		idVec3 sample;
		idMat3 sampleAxis;
		gameLocal.Printf( "SABER_CUT_BODY actor=%s model=%s hidden=%08x piece=%s pieceHidden=%08x\n", actor.GetName( ),
						  bodyModel->Name( ), bodyHidden, limbModel->Name( ), limbHidden );
		limb->GetJointWorldTransform( pivot, gameLocal.time, sample, sampleAxis );
		gameLocal.Printf( "SABER_LIMB_LAUNCH actor=%s part=%s speed=%.2f pitch=%.1f yaw=%.1f\n", actor.GetName( ),
						  part->piece, ( limb->body.GetLinearVelocity( ) - frame.velocity ).Length( ), spin.pitch,
						  spin.yaw );
		gameLocal.Printf( "SABER_HAND_DETACH actor=%s hand=%s wrist=%s joints=%d origin=%s poseError=%.4f hilt=%d\n",
						  actor.GetName( ), limbModel->Name( ), bodyModel->Name( ), limb->animator.NumJoints( ),
						  point.ToString( 2 ), ( sample - point ).Length( ), int( heldHilt ) );
	}
}

void jkxSeveredLimb::DetachSpeederFront( idActor &actor, const idVec3 &velocity ) {
	renderEntity_t &visual = *actor.GetRenderEntity( );
	idAnimator	   &pose   = *actor.GetAnimator( );
	if ( !visual.hModel || !pose.ModelDef( ) || !pose.GetAnim( "BOTH_A1_BL_TR" ) ) {
		return;
	}
	// Academy G_Damage roots the new model at lfront. These are its
	// descendant surfaces in the swoop GLM, independent of MD5 mesh order.
	const char *const pieces[] = { "lfront", "rfront", "rfin", "lfin", "front_cap" };
	unsigned		  front	   = 0;
	bool			  root	   = false;
	for ( int i = 0; i < 32; ++i ) {
		const char *name = visual.hModel->GetHitSurfaceName( i );
		if ( !name ) {
			break;
		}
		for ( const char *part : pieces ) {
			if ( !idStr::Icmp( name, part ) ) {
				front |= 1u << i;
				root |= part == pieces[ 0 ] && !( visual.suppressSurfaceMask & ( 1u << i ) );
				break;
			}
		}
	}
	if ( !root ) {
		return;
	}
	const unsigned hidden = visual.suppressSurfaceMask | ~front;
	visual.suppressSurfaceMask |= front;
	actor.UpdateVisuals( );

	// The crash still removes the front if the loose piece starts embedded.
	const idBounds	  bounds( idVec3( -3, -3, -6 ), idVec3( 3, 3, 6 ) );
	const idClipModel clearance( ( idTraceModel( bounds ) ) );
	idVec3			  point = actor.GetPhysics( )->GetOrigin( );
	for ( int i = 0; i < 3; ++i ) {
		if ( !gameLocal.Contents( &actor, point, &clearance, mat3_identity, MASK_SOLID, &actor ) ) {
			break;
		}
		if ( i == 2 ) {
			return;
		}
		point.z += i == 0 ? -bounds[ 0 ].z : bounds[ 0 ].z;
	}
	idDict args;
	args.Set( "model", pose.ModelDef( )->GetName( ) );
	args.Set( "title", jkx::GameTitleName( actor.GetGameTitle( ) ) );
	args.SetVector( "origin", point );
	args.SetBool( "limbSpeeder", true );
	jkxSeveredLimb *limb = static_cast<jkxSeveredLimb *>( gameLocal.SpawnEntityType( GetClassType( ), &args ) );
	if ( !limb ) {
		return;
	}
	limb->renderEntity.suppressSurfaceMask = hidden;
	limb->wielder						   = &actor;
	limb->animator.PlayAnim( ANIMCHANNEL_ALL, limb->animator.GetAnim( "BOTH_A1_BL_TR" ), gameLocal.time, 0 );
	limb->LaunchSP( actor, bounds, point, velocity, visual.axis.ToAngles( ), LimbSpinSP( 300, 800 ) );
}

void jkxSeveredLimb::LaunchSP( idActor &actor, const idBounds &bounds, const idVec3 &point, const idVec3 &velocity,
							   const idAngles &angles, const idAngles &spin ) {
	idPhysics_RigidBody &physics = body;
	physics.SetSelf( this );
	physics.SetClipModel( new idClipModel( idTraceModel( bounds ) ), 1.0f );
	physics.SetOrigin( point );
	// LimbThink traces an axis-aligned box while the frozen pose spins.
	physics.SetAxis( mat3_identity );
	physics.GetClipModel( )->SetOwner( &actor );
	// TR_GRAVITY follows the world, not a flying or custom-gravity owner.
	physics.SetGravity( gameLocal.GetGravity( ) );
	physics.SetContents( CONTENTS_CORPSE );
	physics.SetClipMask( MASK_SOLID );
	physics.SetFriction( 0.0f, 0.0f, 0.0f );
	SetPhysics( &physics );
	physics.SetLinearVelocity( velocity );
	spawnArgs.SetInt( "limbFlightTime", gameLocal.time );
	spawnArgs.SetInt( "limbNextThink", gameLocal.time + jkx::LimbThinkDelaySP( false, false ) );
	spawnArgs.SetInt( "limbAngleTime", gameLocal.time );
	spawnArgs.SetAngles( "limbAngleBase", angles );
	spawnArgs.SetAngles( "limbAngleDelta", spin );
	BecomeActive( TH_THINK | TH_PHYSICS );
	UpdateVisuals( );
}

void jkxSeveredLimb::ThrowSP( const idVec3 &velocity, float yaw ) {
	spawnArgs.Delete( "limbBounceLead" );
	spawnArgs.SetInt( "limbFlightTime", gameLocal.time );
	spawnArgs.SetAngles( "limbAngleBase", LimbAngles( ) );
	spawnArgs.SetAngles( "limbAngleDelta", idAngles( 0, yaw, 0 ) );
	spawnArgs.SetInt( "limbAngleTime", gameLocal.time );
	spawnArgs.Delete( "limbSettled" );
	spawnArgs.SetInt( "limbNextThink", gameLocal.time + 100 );
	body.SetLinearVelocity( velocity );
	BecomeActive( TH_THINK | TH_PHYSICS );
}

bool jkxSeveredLimb::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	origin = modelOffset;
	axis   = LimbAngles( ).ToMat3( );
	return true;
}

idAngles jkxSeveredLimb::LimbAngles( ) const {
	int elapsed = gameLocal.time - spawnArgs.GetInt( "limbAngleTime" );
	if ( spawnArgs.GetBool( "limbSettled" ) ) {
		elapsed = Min( elapsed, 1000 );
	}
	return spawnArgs.GetAngles( "limbAngleBase" ) + spawnArgs.GetAngles( "limbAngleDelta" ) * MS2SEC( elapsed );
}

bool jkxSeveredLimb::Collide( const trace_t &collision, const idVec3 &velocity ) {
	if ( !limbContact ) {
		return idAnimatedEntity::Collide( collision, velocity );
	}
	*limbContact = collision;
	return true;
}

void jkxSeveredLimb::RunLimb( ) {
	const int frame = gameLocal.time - gameLocal.previousTime;
	const int lead	= spawnArgs.GetInt( "limbBounceLead" );
	const int start = gameLocal.previousTime - lead;
	int		  epoch;
	if ( !spawnArgs.GetInt( "limbFlightTime", "0", epoch ) ) {
		epoch = start;
		spawnArgs.SetInt( "limbFlightTime", epoch );
	}
	if ( frame <= 0 || epoch >= gameLocal.time ) {
		return;
	}
	const idVec3 gravity = gameLocal.GetGravity( );
	const idVec3 change	 = gravity - body.GetGravity( );
	if ( change != vec3_origin ) {
		body.SetGravity( gravity );
	}
	idVec3 incoming	 = body.GetLinearVelocity( );
	idVec3 sweepBias = vec3_origin;
	if ( GetBindMaster( ) || body.IsInWater( ) ) {
		// Native binding or buoyancy interrupts the free-flight segment.
		spawnArgs.SetInt( "limbFlightTime", gameLocal.time );
	} else {
		// LimbThink evaluates from trTime even after a change of gravity.
		// The first sweep after a bounce starts at hitTime - 10, so its
		// saved lead belongs to the new step, never to the prior age.
		const float age = MS2SEC( start - epoch );
		incoming		= jkx::GravityDelta( incoming, change, age );
		sweepBias		= jkx::ItemSweepBiasSP( gravity, change, age, MS2SEC( frame + lead ) );
		if ( sweepBias != vec3_origin || change != vec3_origin ) {
			body.SetLinearVelocity( incoming + sweepBias );
		}
	}
	trace_t		 hit;
	hit.fraction = 1.0f;
	limbContact	 = &hit;
	if ( lead ) {
		// The body is unbound and Think updates its visuals after this sweep.
		// Advance the native hull once, including the saved rebound interval.
		spawnArgs.Delete( "limbBounceLead" );
		body.Evaluate( frame + lead, gameLocal.time );
	} else {
		RunPhysics( );
	}
	limbContact = NULL;
	if ( hit.fraction == 1.0f && !body.IsAtRest( ) ) {
		if ( sweepBias != vec3_origin ) {
			body.SetLinearVelocity( body.GetLinearVelocity( ) - sweepBias );
		}
		return;
	}
	if ( hit.fraction < 1.0f ) {
		const int	 elapsed  = lead + static_cast<int>( frame * hit.fraction );
		const idVec3 velocity = jkx::GravityDelta( incoming, body.GetGravity( ), MS2SEC( elapsed ) );
		const idVec3 outgoing = jkx::BounceItem(
			velocity, hit.c.normal,
			jkx::LimbBounceSP( spawnArgs.GetBool( "limbHand" ) || spawnArgs.GetBool( "limbSpeeder" ) ) );
		if ( !jkx::LimbStopsSP( hit.c.normal.z, outgoing.z ) ) {
			const int nextLead = jkx::BounceLeadSP( frame, hit.fraction );
			spawnArgs.SetInt( "limbBounceLead", nextLead );
			spawnArgs.SetInt( "limbFlightTime", gameLocal.time - nextLead );
			body.SetOrigin( hit.endpos + hit.c.normal );
			body.SetAngularVelocity( vec3_origin );
			body.SetLinearVelocity( outgoing );
			return;
		}
		body.SetOrigin( hit.endpos );
	}
	body.PutToRest( );
	// SP lays the piece flat over a second. Only the head admits any
	// pitch and roll. This is separate from G_RunObject slope alignment.
	const idAngles angles = LimbAngles( );
	idAngles	   delta( 0, 0, 0 );
	if ( !spawnArgs.GetBool( "limbHead" ) ) {
		const idActor *owner		 = wielder.GetEntity( );
		const bool	   protocolTorso = spawnArgs.GetBool( "limbTorso" ) && owner &&
									   !idStr::Icmp( owner->spawnArgs.GetString( "npc_class" ), "protocol" );
		delta.pitch					 = jkx::LimbPitchSP( angles.pitch, protocolTorso ) - angles.pitch;
		delta.roll	= jkx::FlatLimbAngle( angles.roll ) - angles.roll;
		delta.Normalize180( );
	}
	spawnArgs.SetAngles( "limbAngleBase", angles );
	spawnArgs.SetAngles( "limbAngleDelta", delta );
	spawnArgs.SetInt( "limbAngleTime", gameLocal.time );
	spawnArgs.SetBool( "limbSettled", true );
	spawnArgs.SetInt( "limbNextThink",
					  gameLocal.time + jkx::LimbThinkDelaySP( true, spawnArgs.GetBool( "limbHand" ) ||
																		spawnArgs.GetBool( "limbSpeeder" ) ) );
}

void jkxSeveredLimb::Think( ) {
	if ( flight.expire ) {
		LimbThinkJK2MP( );
		return;
	}
	// Keep the sight pulse before the sweep, on the campaign think clock.
	// Physics and presentation still run on every native frame.
	if ( gameLocal.time >= spawnArgs.GetInt( "limbNextThink" ) ) {
		const int delay = jkx::LimbThinkDelaySP( false, false );
		spawnArgs.SetInt( "limbNextThink", gameLocal.time + delay );
		const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
		const idActor			*holder	 = variant == jkx::gameVariant_t::JK3SP && wielder.GetEntity( )
											   ? jkx::CapturingMonsterJK3( *wielder.GetEntity( ) )
											   : NULL;
		const jkx::limbThink_t	 action	 = jkx::LimbThinkSP(
			variant, holder && !idStr::Icmp( holder->spawnArgs.GetString( "npc_class" ), "rancor" ),
			spawnArgs.GetBool( "limbSettled" ), gameLocal.time - spawnArgs.GetInt( "limbAngleTime" ) );
		if ( action == jkx::limbThink_t::Captured ) {
			PostEventMS( &EV_Remove, delay );
			BecomeInactive( TH_THINK | TH_PHYSICS );
			return;
		}
		idEntityPtr<idEntity> enemy;
		if ( enemy.SetSpawnId( spawnArgs.GetInt( "limbEnemy" ) ) && enemy.GetEntity( ) ) {
			// Alert nearby allies to the sight of a piece of their friend.
			jkx::AddAlertEvent( *enemy.GetEntity( ), body.GetOrigin( ), 384, jkx::alertLevel_t::DISCOVERED,
								jkx::alertType_t::SIGHT );
		}
		if ( action == jkx::limbThink_t::Expire ) {
			const bool vehicle = spawnArgs.GetBool( "limbSpeeder" ) && wielder.GetEntity( );
			const int  roll	   = jk2::RandomInteger( gameLocal.random, vehicle ? 5001 : 10001 );
			PostEventMS( &EV_Remove, jkx::LimbLifetimeSP( vehicle, roll ) );
			BecomeInactive( TH_THINK );
		}
	}
	if ( !spawnArgs.GetBool( "limbSettled" ) ) {
		RunLimb( );
	} else if ( !body.IsAtRest( ) ) {
		body.PutToRest( );
	}
	UpdateVisuals( );
	UpdateAnimation( );
	Present( );
}

void jkxSeveredLimb::Save( idSaveGame *savefile ) const {
	savefile->WriteStaticObject( body );
	savefile->WriteVec3( modelOffset );
	wielder.Save( savefile );
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) && wielder.GetEntity( ) &&
		 wielder.GetEntity( )->GetRenderEntity( )->hModel ) {
		gameLocal.Printf( "SABER_HAND_SAVE wrist=%s origin=%s velocity=%s\n",
						  wielder.GetEntity( )->GetRenderEntity( )->hModel->Name( ), body.GetOrigin( ).ToString( 3 ),
						  body.GetLinearVelocity( ).ToString( 3 ) );
	}
}

void jkxSeveredLimb::Restore( idRestoreGame *savefile ) {
	savefile->ReadPhysicsObject( body, this );
	savefile->ReadVec3( modelOffset );
	wielder.Restore( savefile );
	RestorePhysics( &body );
	if ( cvarSystem->GetCVarBool( "d_saberBattleLog" ) && wielder.GetEntity( ) &&
		 wielder.GetEntity( )->GetRenderEntity( )->hModel ) {
		gameLocal.Printf( "SABER_HAND_RESTORE wrist=%s origin=%s velocity=%s\n",
						  wielder.GetEntity( )->GetRenderEntity( )->hModel->Name( ), body.GetOrigin( ).ToString( 3 ),
						  body.GetLinearVelocity( ).ToString( 3 ) );
	}
}
