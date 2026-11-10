#include "../Game_local.h"
#include "../Weapon.h"
#include "JKXSaberOffense.h"

static idCVar jkx_saberStyle( "jkx_saberStyle", "2", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
							  "JK2 saber stance: 1 fast, 2 medium, 3 strong", 1, 3 );

class rvWeaponJKXSaber : public rvWeapon {
public:
	CLASS_PROTOTYPE( rvWeaponJKXSaber );

	~rvWeaponJKXSaber( ) override;
	void Spawn( );
	void Think( ) override;
	void CleanupWeapon( ) override;
	bool GuardJKXBolt( ) override;
	void Save( idSaveGame *savefile ) const;
	void Restore( idRestoreGame *savefile );

private:
	int OffenseRank( ) const;
	bool ReadBladeSocket( idVec3 &origin, idMat3 &axis );
	bool UpdateHandMount( );
	void StopSwing( );
	stateResult_t State_Raise( const stateParms_t &parms );
	stateResult_t State_Lower( const stateParms_t &parms );
	stateResult_t State_Idle( const stateParms_t &parms );
	stateResult_t State_Fire( const stateParms_t &parms );
	CLASS_STATES_PROTOTYPE( rvWeaponJKXSaber );

	jkx::saberOffense_t swing;
	int					actorAttack	   = 0;
	int					nextAttackTime = 0;
	bool				handMountReady = false;
};

CLASS_DECLARATION( rvWeapon, rvWeaponJKXSaber )
END_CLASS

CLASS_STATES_DECLARATION( rvWeaponJKXSaber )
STATE( "Raise", rvWeaponJKXSaber::State_Raise )
STATE( "Lower", rvWeaponJKXSaber::State_Lower )
STATE( "Idle", rvWeaponJKXSaber::State_Idle )
STATE( "Fire", rvWeaponJKXSaber::State_Fire )
END_CLASS_STATES

rvWeaponJKXSaber::~rvWeaponJKXSaber( ) {
	StopSwing( );
}

void rvWeaponJKXSaber::Spawn( ) {
	SetState( "Raise", 0 );
}

void rvWeaponJKXSaber::CleanupWeapon( ) {
	StopSwing( );
}

void rvWeaponJKXSaber::Think( ) {
	handMountReady = UpdateHandMount( );
	rvWeapon::Think( );
}

bool rvWeaponJKXSaber::GuardJKXBolt( ) {
	if ( !handMountReady || !IsReady( ) || IsHidden( ) || wfl.disabled || wsfl.lowerWeapon || swing.IsActive( ) ) {
		return false;
	}
	StartSound( "snd_block", SND_CHANNEL_WEAPON, 0, false, NULL );
	return true;
}

void rvWeaponJKXSaber::StopSwing( ) {
	swing.Cancel( );
	if ( actorAttack != 0 && owner != NULL ) {
		owner->StopJKXSaberAttackPose( actorAttack );
	}
	actorAttack = 0;
}

void rvWeaponJKXSaber::Save( idSaveGame *savefile ) const {
	swing.Save( *savefile );
	savefile->WriteInt( nextAttackTime );
	if ( spawnArgs.FindKey( "saber_player_attack" ) != NULL ) {
		savefile->WriteInt( actorAttack );
	}
}

void rvWeaponJKXSaber::Restore( idRestoreGame *savefile ) {
	swing.Restore( *savefile );
	savefile->ReadInt( nextAttackTime );
	if ( spawnArgs.FindKey( "saber_player_attack" ) != NULL ) {
		savefile->ReadInt( actorAttack );
	}
}

int rvWeaponJKXSaber::OffenseRank( ) const {
	if ( owner == NULL || owner->health <= 0 || gameLocal.isMultiplayer || gameLocal.world == NULL ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return 0;
	}
	return owner->spawnArgs.GetInt( "jkx_saber_offense" );
}

bool rvWeaponJKXSaber::UpdateHandMount( ) {
	if ( !spawnArgs.FindKey( "saber_player_attack" ) ) {
		return true; // The isolated hilt animation fixture uses its SDK mount.
	}
	idAnimatedEntity *hilt = GetWorldModel( );
	idVec3			  handOrigin;
	idMat3			  handAxis;
	if ( hilt == NULL || hilt->GetBindMaster( ) != owner || hilt->GetBindJoint( ) == INVALID_JOINT ||
		 !spawnArgs.GetVector( "saber_hand_origin", NULL, handOrigin ) ||
		 !spawnArgs.GetMatrix( "saber_hand_axis", NULL, handAxis ) ) {
		return false;
	}
	// The retail JK2 hilt's *parent is identity. These are the converted
	// *r_hand coordinates relative to the native joint_attach bone.
	hilt->GetPhysics( )->SetOrigin( handOrigin );
	hilt->GetPhysics( )->SetAxis( handAxis );
	hilt->UpdateVisuals( );
	return true;
}

bool rvWeaponJKXSaber::ReadBladeSocket( idVec3 &origin, idMat3 &axis ) {
	idAnimatedEntity *hilt = GetWorldModel( );
	if ( !handMountReady || hilt == NULL || hilt->GetBindMaster( ) != owner || hilt->IsHidden( ) ||
		 worldAnimator == NULL ) {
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
		StopSwing( );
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
	if ( wsfl.attack && gameLocal.time >= nextAttackTime && jkx::SaberOffenseSupported( OffenseRank( ) ) &&
		 gameLocal.time >= owner->spawnArgs.GetInt( "jkx_saber_stagger_until" ) &&
		 gameLocal.time >= owner->spawnArgs.GetInt( "jkx_saber_parry_until" ) ) {
		SetState( "Fire", 0 );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}

stateResult_t rvWeaponJKXSaber::State_Fire( const stateParms_t &parms ) {
	if ( wsfl.lowerWeapon ) {
		StopSwing( );
		SetState( "Lower", 0 );
		return SRESULT_DONE;
	}
	const int rank = OffenseRank( );
	idVec3	  origin;
	idMat3	  axis;
	if ( !jkx::SaberOffenseSupported( rank ) || !ReadBladeSocket( origin, axis ) ) {
		StopSwing( );
		// Wait for release after a missing asset so held attack cannot churn states.
		if ( wsfl.attack ) {
			return SRESULT_WAIT;
		}
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	const bool authored		= spawnArgs.FindKey( "saber_player_attack" ) != NULL;
	const bool directional	= authored && spawnArgs.GetBool( "saber_player_directional" );
	const bool styleEnabled = directional && spawnArgs.GetBool( "saber_player_styles" );
	int		   style		= 1;
	if ( styleEnabled ) {
		style =
			parms.stage == 0 ? jkx_saberStyle.GetInteger( ) : owner->spawnArgs.GetInt( "jkx_saber_swing_style", "1" );
	}
	const char *damage		   = styleEnabled ? jkx::SaberStyleDamageDef( style ) : spawnArgs.GetString( "def_damage" );
	idAnimator *attackAnimator = authored ? owner->GetAnimator( ) : worldAnimator;
	const int	attackChannel  = authored ? ANIMCHANNEL_TORSO : ANIMCHANNEL_ALL;
	if ( parms.stage == 0 ) {
		const bool	parity		= directional && owner->spawnArgs.GetBool( "jkx_saber_direction_parity" );
		const char *clip		= authored ? spawnArgs.GetString( "saber_player_attack" ) : "attack";
		if ( directional ) {
			clip = jkx::SaberDirectionalClip( owner->usercmd.forwardmove, owner->usercmd.rightmove, parity, style );
		}
		const int	attack	 = attackAnimator != NULL ? attackAnimator->GetAnim( clip ) : 0;
		const int	duration = attack != 0 ? attackAnimator->AnimLength( attack ) : 0;
		if ( !wsfl.attack || damage[ 0 ] == '\0' || !swing.Begin( rank, gameLocal.time, duration ) ||
			 ( authored && !owner->StartJKXSaberAttackPose( attack ) ) ) {
			StopSwing( );
			if ( wsfl.attack ) {
				return SRESULT_WAIT;
			}
			SetState( "Idle", 0 );
			return SRESULT_DONE;
		}
		if ( authored ) {
			actorAttack = attack;
			if ( directional ) {
				owner->spawnArgs.SetBool( "jkx_saber_direction_parity", !parity );
				if ( styleEnabled ) {
					owner->spawnArgs.SetInt( "jkx_saber_swing_style", style );
				}
				if ( cvarSystem->GetCVarBool( "developer" ) ) {
					gameLocal.Printf( "JKX_SABER_DIRECTION %s %d %d %d\n", clip, int( owner->usercmd.forwardmove ),
									  int( owner->usercmd.rightmove ), duration );
					if ( styleEnabled ) {
						gameLocal.Printf( "JKX_SABER_STYLE %d %s\n", style, damage );
					}
				}
			}
		} else {
			worldAnimator->PlayAnim( attackChannel, attack, gameLocal.time, 0 );
			const int viewAttack = viewAnimator != NULL ? viewAnimator->GetAnim( "attack" ) : 0;
			if ( viewAttack != 0 ) {
				viewAnimator->PlayAnim( ANIMCHANNEL_ALL, viewAttack, gameLocal.time, 0 );
			}
		}
		nextAttackTime = gameLocal.time + duration + jkx::SABER_RECOVERY_MSEC;
		StartSound( "snd_swing", SND_CHANNEL_WEAPON, 0, false, NULL );
		return SRESULT_STAGE( 1 );
	}
	const idAnimBlend *animation = attackAnimator != NULL ? attackAnimator->CurrentAnim( attackChannel ) : NULL;
	if ( animation == NULL || gameLocal.time >= animation->GetEndTime( ) ||
		 ( authored && animation->AnimNum( ) != actorAttack ) ) {
		StopSwing( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	swing.Sample( *owner, rank, origin, axis, damage );
	if ( !swing.IsActive( ) ) {
		StopSwing( );
		SetState( "Idle", 0 );
		return SRESULT_DONE;
	}
	return SRESULT_WAIT;
}
