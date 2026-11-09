#include "../Game_local.h"
#include "../Weapon.h"
#include "JKXSaberOffense.h"

class rvWeaponJKXSaber : public rvWeapon {
public:
	CLASS_PROTOTYPE( rvWeaponJKXSaber );

	void Spawn( );
	void CleanupWeapon( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	int OffenseRank( ) const;
	bool ReadBladeSocket( idVec3 &origin, idMat3 &axis );
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	stateResult_t State_Fire( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( rvWeaponJKXSaber );

	jkx::saberOffense_t swing;
};

CLASS_DECLARATION( rvWeapon, rvWeaponJKXSaber )
END_CLASS

CLASS_STATES_DECLARATION( rvWeaponJKXSaber )
STATE( "Raise", rvWeaponJKXSaber::State_Raise )
STATE( "Lower", rvWeaponJKXSaber::State_Lower )
STATE( "Idle", rvWeaponJKXSaber::State_Idle )
STATE( "Fire", rvWeaponJKXSaber::State_Fire )
END_CLASS_STATES

void rvWeaponJKXSaber::Spawn( ) {
	SetState( "Raise", 0 );
}

void rvWeaponJKXSaber::CleanupWeapon( ) {
	swing.Cancel( );
}

void rvWeaponJKXSaber::Save( idSaveGame *savefile ) const {
	swing.Save( *savefile );
}

void rvWeaponJKXSaber::Restore( idRestoreGame *savefile ) {
	swing.Restore( *savefile );
}

int rvWeaponJKXSaber::OffenseRank( ) const {
	if ( owner == NULL || owner->health <= 0 || gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return 0;
	}
	return owner->spawnArgs.GetInt( "jkx_saber_offense" );
}

bool rvWeaponJKXSaber::ReadBladeSocket( idVec3 &origin, idMat3 &axis ) {
	idAnimatedEntity *hilt = GetWorldModel( );
	if ( hilt == NULL || hilt->GetBindMaster( ) != owner || hilt->IsHidden( ) || worldAnimator == NULL ) {
		return false;
	}
	const char		   *socket = spawnArgs.GetString( "saber_flash_joint" );
	const jointHandle_t joint  = worldAnimator->GetJointHandle( socket );
	if ( joint == INVALID_JOINT || !GetGlobalJointTransform( false, joint, origin, axis ) ) {
		return false;
	}
	idVec3 tagOrigin;
	idMat3 tagAxis;
	if ( !spawnArgs.GetVector( "saber_flash_origin", NULL, tagOrigin ) ||
		 !spawnArgs.GetMatrix( "saber_flash_axis", NULL, tagAxis ) ) {
		return false;
	}
	origin += tagOrigin * axis;
	axis = tagAxis * axis;
	return true;
}

stateResult_t rvWeaponJKXSaber::State_Raise( const stateParms_t &parms ) {
	SetStatus( WP_RISING );
	SetState( "Idle", parms.blendFrames );
	return SRESULT_DONE;
}

stateResult_t rvWeaponJKXSaber::State_Lower( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		swing.Cancel( );
		SetStatus( WP_LOWERING );
		SetStatus( WP_HOLSTERED );
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.raiseWeapon ) {
		SetState( "Raise", parms.blendFrames );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

stateResult_t rvWeaponJKXSaber::State_Idle( const stateParms_t &parms ) {
	if ( parms.stage == 0 ) {
		SetStatus( WP_READY );
		if ( viewAnimator != NULL && viewAnimator->GetAnim( "idle" ) != 0 ) {
			viewAnimator->CycleAnim( ANIMCHANNEL_ALL, viewAnimator->GetAnim( "idle" ), gameLocal.time, 0 );
		}
		if ( worldAnimator != NULL && worldAnimator->GetAnim( "idle" ) != 0 ) {
			worldAnimator->CycleAnim( ANIMCHANNEL_ALL, worldAnimator->GetAnim( "idle" ), gameLocal.time, 0 );
		}
		return SRESULT_STAGE( 1 );
	}
	if ( wsfl.lowerWeapon ) {
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	if ( wsfl.attack && jkx::SaberOffenseSupported( OffenseRank( ) ) ) {
		SetState( "Fire", 0 );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

stateResult_t rvWeaponJKXSaber::State_Fire( const stateParms_t &parms ) {
	if ( wsfl.lowerWeapon ) {
		swing.Cancel( );
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	const int rank = OffenseRank( );
	idVec3	  origin;
	idMat3	  axis;
	if ( !jkx::SaberOffenseSupported( rank ) || !ReadBladeSocket( origin, axis ) ) {
		swing.Cancel( );
		// Wait for release after a missing asset so held attack cannot churn states.
		if ( wsfl.attack ) {
			return SRESULT_WAIT;
		}
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	const char *damage = spawnArgs.GetString( "def_damage" );
	if ( parms.stage == 0 ) {
		const int worldAttack = worldAnimator->GetAnim( "attack" );
		const int duration	  = worldAttack != 0 ? worldAnimator->AnimLength( worldAttack ) : 0;
		if ( !wsfl.attack || damage[ 0 ] == '\0' || !swing.Begin( rank, gameLocal.time, duration ) ) {
			if ( wsfl.attack ) {
				return SRESULT_WAIT;
			}
			SetState( "Idle", 0 );
			return SRESULT_DONE;
		}
		worldAnimator->PlayAnim( ANIMCHANNEL_ALL, worldAttack, gameLocal.time, 0 );
		const int viewAttack = viewAnimator != NULL ? viewAnimator->GetAnim( "attack" ) : 0;
		if ( viewAttack != 0 ) {
			viewAnimator->PlayAnim( ANIMCHANNEL_ALL, viewAttack, gameLocal.time, 0 );
		}
		StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
		return SRESULT_STAGE( 1 );
	}
	const idAnimBlend *animation = worldAnimator->CurrentAnim( ANIMCHANNEL_ALL );
	if ( animation == NULL || gameLocal.time >= animation->GetEndTime( ) ) {
		swing.Cancel( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	swing.Sample( *owner, rank, origin, axis, damage );
	return SRESULT_WAIT;
}
