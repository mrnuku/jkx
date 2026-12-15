void idEntity::Event_SetActorUnsupported( const char *field, float value ) {
	gameLocal.Warning( "JKX_ACTOR_SET_REQUIRES_AI %s: '%s'", GetName( ), field );
	idThread::ReturnInt( 0 );
}

void idEntity::Event_LoopSound( const char *sample ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( sample[ 0 ] == '\0' ) {
		StopSound( SND_CHANNEL_AMBIENT, false );
		idThread::ReturnInt( 1 );
		return;
	}
	const idSoundShader *shader = declManager->FindSound( sample );
	idThread::ReturnInt( StartSoundShader( shader, SND_CHANNEL_AMBIENT, SSF_LOOPING, false, NULL ) );
}

void idEntity::Event_Objective( const char *id, int action ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player != NULL && player->SetObjective( id, action ) ) {
		idThread::ReturnInt( 1 );
		return;
	}
	gameLocal.Warning( "JKX_OBJECTIVE_INVALID on '%s' (objective '%s', action %d)", GetName( ), id, action );
	idThread::ReturnInt( 0 );
}

void idEntity::Event_SetBrushFrame( int setMode, float value ) {
	const int endFrame = spawnArgs.GetInt( "anim_end" );
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ||
		 !spawnArgs.GetBool( "shader_frames" ) || !( value >= 0 && value <= 65535 ) || endFrame < 0 ||
		 endFrame > 65535 || ( setMode < 0 || setMode > 2 ) || ( setMode == 1 && value != 0 && value != 1 ) ) {
		gameLocal.Warning( "JKX_BRUSH_FRAME_INVALID on '%s' (mode %d, value %g)", GetName( ), setMode, value );
		idThread::ReturnInt( 0 );
		return;
	}
	if ( setMode == 1 ) {
		SetShaderParm( 8, value );
	} else if ( setMode == 2 ) {
		spawnArgs.SetInt( "anim_end", int( value ) );
	} else {
		SetShaderParm( 9, idMath::ClampInt( 0, endFrame, int( value ) ) );
	}
	idThread::ReturnInt( 1 );
}

void idEntity::Event_CrystalProperty( int property, float value ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ||
		 !spawnArgs.GetBool( "cinematic_crystal" ) ||
		 !( ( property == 0 && value == 0.25f && spawnArgs.GetBool( "roff_mover" ) ) ||
			( property == 1 && ( value == 0.0f || value == 1.0f ) ) ) ) {
		gameLocal.Warning( "JKX_CRYSTAL_PROPERTY_INVALID on '%s' (property %d, value %g)", GetName( ), property,
						   value );
		idThread::ReturnInt( 0 );
		return;
	}
	if ( property == 0 ) {
		// Raven writes to integer entityState::scale; its MD3 renderer reads modelScale instead.
		spawnArgs.SetInt( "legacy_crystal_scale", int( value ) );
	} else if ( value == 1.0f ) {
		Hide( );
	} else {
		Show( );
	}
	idThread::ReturnInt( 1 );
}

// Both SP versions of Q3_SetInvisible clear contents on hide. Revealing
// leaves solidity to SET_SOLID. Avoid idAI::Hide cancelling a movement task.
void idEntity::Event_SetScriptInvisible( float invisible ) {
	if ( !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET || !GetPhysics( ) ||
		 ( invisible != 0 && invisible != 1 ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	const int contents = GetPhysics( )->GetContents( );
	if ( IsType( idActor::Type ) ) {
		idActor *actor = static_cast<idActor *>( this );
		if ( invisible ) {
			actor->idActor::Hide( );
		} else {
			actor->idActor::Show( );
		}
	} else if ( invisible ) {
		idEntity::Hide( );
	} else {
		idEntity::Show( );
	}
	GetPhysics( )->SetContents( invisible ? 0 : contents );
	idThread::ReturnInt( 1 );
}

// Q3_SetSolid and SpotWouldTelefrag2. The requesting script thread owns
// the retry, so cancellation cannot leave behind a delayed solidification.
void idEntity::Event_TrySolid( ) {
	if ( !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET || !GetPhysics( ) ) {
		idThread::ReturnInt( -1 );
		return;
	}
	idEntity *touching[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( this, GetPhysics( )->GetAbsBounds( ), CONTENTS_BODY, touching,
														MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		if ( touching[ i ] != this && ( touching[ i ]->GetPhysics( )->GetContents( ) & CONTENTS_BODY ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
	}
	GetPhysics( )->SetContents( CONTENTS_BODY );
	GetPhysics( )->SetClipMask( GetPhysics( )->GetClipMask( ) | CONTENTS_BODY );
	idThread::ReturnInt( 1 );
}

void idEntity::Event_MakeNonSolid( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET || GetPhysics( ) == NULL ) {
		idThread::ReturnInt( 0 );
		return;
	}
	// Q3_SetSolid retains projectile contact on a visible non-blocking model.
	GetPhysics( )->SetContents( IsHidden( ) ? 0 : CONTENTS_CORPSE );
	idThread::ReturnInt( 1 );
}

void idEntity::Event_SetBrushVisible( float value ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ||
		 !spawnArgs.GetBool( "shader_frames" ) || ( value != 0 && value != 1 ) ) {
		gameLocal.Warning( "JKX_BRUSH_VISIBILITY_INVALID on '%s' (value %g)", GetName( ), value );
		idThread::ReturnInt( 0 );
		return;
	}
	// A hidden aim control also needs its clip restored when the script reveals it.
	if ( spawnArgs.GetBool( "aim_use" ) ) {
		if ( value == 1 ) {
			Show( );
		} else {
			Hide( );
		}
	} else if ( value == 1 ) {
		// This authored command normally changes rendering only.
		idEntity::Show( );
	} else {
		idEntity::Hide( );
	}
	idThread::ReturnInt( 1 );
}

void idEntity::Event_NavGoalUnsupported( const char *goalName ) {
	gameLocal.Warning( "JKX_NAVGOAL_REQUIRES_AI %s: '%s'", GetName( ), goalName );
	idThread::ReturnInt( -1 );
}
