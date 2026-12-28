// Copyright (C) 2026 JKX
bool idPlayer::TrySaberGuard( const idVec3 &incoming, idVec3 &outgoing ) {
	if ( jkx::AcademyForce( *this ) && ( spawnArgs.GetInt( "saberDefenseDebounce" ) > gameLocal.time ||
										 jkx::ActiveRank( *this, jkx::campaignPower_t::Drain ) ||
										 spawnArgs.GetInt( "force_lightning_until" ) > gameLocal.time ) ) {
		return false;
	}
	if ( !IsJK2ForceWorld( ) || health <= 0 || noclip || IsInVehicle( ) || privateCameraView ||
		 gameLocal.GetCamera( ) != NULL || gameLocal.inCinematic || GuiActive( ) || !CanFire( ) || !weaponEnabled ||
		 hiddenWeapon || weapon == NULL || spawnArgs.GetInt( "saber_defense" ) < 1 ||
		 spawnArgs.GetBool( "script_unarmed" ) || spawnArgs.GetBool( "script_player_locked" ) ) {
		return false;
	}
	const idVec3 forward = viewAngles.ToForward( );
	idVec3		 source	 = -incoming;
	source.z			 = 0.0f;
	if ( source.Normalize( ) == 0.0f || !( forward * source > 0.2f ) || !weapon->GuardBolt( ) ) {
		return false;
	}
	outgoing = forward;
	return true;
}

bool idPlayer::TrySaberMeleeParry( idActor &attacker, const idVec3 &start, const idVec3 &contact ) {
	idVec3 crossing;
	if ( weapon == NULL || !weapon->IsType( jkxWeaponSaber::Type ) ||
		 !static_cast<jkxWeaponSaber *>( weapon )->InterceptsMelee( start, contact, crossing ) ) {
		return false;
	}
	const bool			  broken	= jkx::BreaksOrdinaryGuard( attacker, *this );
	const char			 *clip		= jkx::MeleeParryClip( *this, viewAngles.yaw, crossing, broken );
	const int			  animation = animator.GetAnim( clip );
	const idDeclModelDef *model		= animator.ModelDef( );
	if ( animation == 0 || torsoAnim.Disabled( ) || model == NULL ||
		 model->NumJointsOnChannel( ANIMCHANNEL_TORSO ) == 0 ) {
		return false;
	}
	const idVec3 incoming = GetPhysics( )->GetOrigin( ) - attacker.GetPhysics( )->GetOrigin( );
	idVec3		 outgoing;
	if ( !TrySaberGuard( incoming, outgoing ) || !static_cast<jkxWeaponSaber *>( weapon )->PlayGuard( clip, broken ) ) {
		return false;
	}
	jkx::BladeClashEffect( crossing );
	if ( !broken ) {
		attacker.spawnArgs.SetInt( "saber_stagger_until", gameLocal.time + jkx::SABER_STAGGER_MSEC );
	}
	if ( cvarSystem->GetCVarBool( "developer" ) ) {
		gameLocal.Printf( "JKX_SABER_%s %s %s %d %d\n", broken ? "GUARD_BREAK" : "PARRY", GetName( ),
						  attacker.GetName( ), animator.CurrentAnim( ANIMCHANNEL_TORSO )->GetEndTime( ),
						  attacker.spawnArgs.GetInt( "saber_stagger_until" ) );
	}
	return !broken;
}

bool idPlayer::StartSaberAttackPose( int animation, int blendMsec, bool fullBody, int previousAttack ) {
	const idDeclModelDef *model = animator.ModelDef( );
	const idAnimBlend	 *pose	= animator.CurrentAnim( ANIMCHANNEL_TORSO );
	if ( ( !IsJK2ForceWorld( ) && !IsType( jkxMultiplayerPlayer::Type ) ) || health <= 0 || animation == 0 ||
		 model == NULL || model->NumJointsOnChannel( ANIMCHANNEL_TORSO ) == 0 ||
		 ( torsoAnim.Disabled( ) && ( previousAttack == 0 || pose == NULL || pose->AnimNum( ) != previousAttack ) ) ) {
		return false;
	}
	torsoAnim.Disable( );
	animator.PlayAnim( ANIMCHANNEL_TORSO, animation, gameLocal.time, blendMsec );
	if ( fullBody ) {
		legsAnim.Disable( );
		animator.PlayAnim( ANIMCHANNEL_LEGS, animation, gameLocal.time, blendMsec );
	} else if ( previousAttack != 0 && legsAnim.Disabled( ) &&
				animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimNum( ) == previousAttack ) {
		legsAnim.Enable( 2 );
	}
	return true;
}

void idPlayer::StopSaberAttackPose( int animation ) {
	const idAnimBlend *pose	   = animator.CurrentAnim( ANIMCHANNEL_TORSO );
	const idAnimBlend *legPose = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	if ( legsAnim.Disabled( ) && legPose != NULL && legPose->AnimNum( ) == animation ) {
		legsAnim.Enable( 2 );
	}
	if ( torsoAnim.Disabled( ) ) {
		torsoAnim.Enable( 2 );
		if ( health > 0 && pose != NULL && pose->AnimNum( ) == animation ) {
			animator.SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, gameLocal.time, FRAME2MS( 2 ) );
		}
	}
}
