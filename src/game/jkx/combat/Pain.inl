#include "Pain.h"
#include "PainPose.h"
#include "HitLocation.h"
#include "../weapon/Blaster.h"
#include "../gamesys/Animation.h"

namespace jkx {
static int DrawPainPose( int bound ) {
	return jk2::RandomInteger( gameLocal.random, bound );
}

static int RandomPainAnim( idAnimator &animator, int first, int last ) {
	int anim = 0;
	for ( int i = 0; i < 1000 && !anim; ++i ) {
		const int pose = first + DrawPainPose( last - first + 1 );
		anim = animator.GetAnim( va( "BOTH_PAIN%d", pose ) );
	}
	return anim;
}

// PlayerPain and NPC_ChoosePainAnimation restrict saber wielders to the
// two long shoulder reactions that work with a hilt in hand.
int PickSaberPainAnim( idAnimator &animator ) {
	return RandomPainAnim( animator, 2, 3 );
}

hitLoc_t PainLocation( idActor &actor, idEntity *inflictor, int location ) {
	if ( actor.IsType( jkxNPC::Type ) ) {
		const hitLoc_t blade = static_cast<jkxNPC &>( actor ).SaberDamageRegion( );
		if ( blade != HL_NONE ) {
			return blade;
		}
	}
	if ( jk2::UsesBlasterImpact( inflictor ) ) {
		const hitLoc_t bolt = static_cast<jkxBoltProjectile *>( inflictor )->ImpactRegion( );
		if ( bolt != HL_NONE ) {
			return bolt;
		}
	}
	return GetHitLocation( actor, location );
}

void ChoosePainAnimation( idActor &actor, idStr &painAnim, const char *damageDefName, hitLoc_t region ) {
	// Jedi already resolve their flinch during virtual Pain. Droids and
	// creatures retain their own animation banks and damage reactions.
	if ( actor.IsType( jkxJedi::Type ) || !actor.IsType( jkxNPC::Type ) ||
		 actor.spawnArgs.GetInt( "staffFall" ) ||
		 actor.spawnArgs.GetInt( "force_grip_until" ) > gameLocal.time ) {
		return;
	}
	idAnimator &animator = *actor.GetAnimator( );
	if ( !animator.HasAnim( "BOTH_PAIN12" ) ) {
		return;
	}
	const jk2::painSource_t source = jkxNPC::ClassifyPainSource( damageDefName );
	int anim;
	if ( source == jk2::painSource_t::MELEE || !idStr::Icmp( damageDefName, "academy_melee_damage" ) ||
		 !idStr::Icmp( damageDefName, "academy_heavy_melee_damage" ) || HasEquippedSaber( actor ) ) {
		anim = PickSaberPainAnim( animator );
	} else {
		const int pose = source == jk2::painSource_t::ELECTROCUTION
							 ? -1
							 : PickPainAnim( actor.GetGameTitle( ), region, DrawPainPose );
		anim = pose < 0 ? RandomPainAnim( animator, 1, LastPainPose( actor.GetGameTitle( ) ) )
						: animator.GetAnim( va( "BOTH_PAIN%d", pose ) );
	}
	if ( anim ) {
		painAnim = animator.GetAnim( anim )->FullName( );
		actor.SetPainDebounceTime( gameLocal.time + NominalAnimLength( animator, anim ) );
	}
}
}

bool jkxNPC::CheckPainActions( ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET || !animator.HasAnim( "BOTH_PAIN12" ) ) {
		return idAI::CheckPainActions( );
	}
	// The SDK threshold is zero for actors with no authored Q4 pain action.
	// Only consume the flinch admitted by this frame's Damage callback.
	if ( !aifl.pain || !pain.takenThisFrame || painAnim.Icmpn( "BOTH_PAIN", 9 ) ||
		 aifl.scripted || cinematic || spawnArgs.GetBool( "ignore_pain" ) || spawnArgs.GetInt( "staffFall" ) ||
		 spawnArgs.GetInt( "force_grip_until" ) > gameLocal.time ||
		 spawnArgs.GetInt( "anim_hold_until" ) > gameLocal.time ||
		 spawnArgs.GetInt( "anim_hold_legs_until" ) > gameLocal.time ) {
		return false;
	}
	const idAnimBlend &legs = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const char *pose = legs.AnimFullName( );
	const bool cartwheel = !idStr::Icmp( pose, "BOTH_ARIAL_LEFT" ) || !idStr::Icmp( pose, "BOTH_ARIAL_RIGHT" ) ||
						   !idStr::Icmp( pose, "BOTH_ARIAL_F1" ) || !idStr::Icmp( pose, "BOTH_CARTWHEEL_LEFT" ) ||
						   !idStr::Icmp( pose, "BOTH_CARTWHEEL_RIGHT" );
	if ( ( !cartwheel && jkx::SpinFlipOrRollPose( pose ) ) || jk2::InKnockdown( legs, gameLocal.time ) ||
		 jkx::TimedLockedChannelJK3( *this, ANIMCHANNEL_TORSO ) || jkx::TimedLockedChannelJK3( *this, ANIMCHANNEL_LEGS ) ) {
		return false;
	}
	aifl.pain = false;
	if ( cartwheel || jk2::CrouchPose( pose ) ) {
		// NPC_ChoosePainAnimation deliberately leaves the torso alone.
		SetAnimState( ANIMCHANNEL_LEGS, "Legs_Pain", 0 );
		PostAnimState( ANIMCHANNEL_LEGS, "Legs_Idle", 2 );
		legsAnim.idleAnim = false;
		animator.PlayAnim( ANIMCHANNEL_LEGS, animator.GetAnim( painAnim ), gameLocal.time, 100 );
	} else {
		PerformAction( "Torso_Pain", 2, true );
	}
	return true;
}

stateResult_t jkxNPC::State_Legs_Pain( const stateParms_t &parms ) {
	const idAnimBlend &legs = *animator.CurrentAnim( ANIMCHANNEL_LEGS );
	return !legs.IsDone( gameLocal.time ) && !idStr::Icmp( legs.AnimFullName( ), painAnim ) ? SRESULT_WAIT : SRESULT_DONE;
}
