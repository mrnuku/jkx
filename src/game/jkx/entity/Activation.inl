// Copyright (C) 2026 JKX
// JK2MP has ordinary target routing, but no matching inactive flag.
static bool SupportsInactiveFlag( const idEntity &entity ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( entity.GetGameTitle( ), gameLocal.isMultiplayer );
	return variant == jkx::gameVariant_t::JK2SP || variant == jkx::gameVariant_t::JK3SP ||
		   variant == jkx::gameVariant_t::JK3MP;
}

bool idEntity::IsUseInactive( ) const {
	return gameLocal.gameTitle != jkx::TITLE_UNSET && spawnArgs.GetBool( "inactive" ) && SupportsInactiveFlag( *this );
}

void idEntity::SetInactive( bool inactive ) {
	if ( gameLocal.isClient || !SupportsInactiveFlag( *this ) ) {
		return;
	}
	if ( IsType( jkxEmplaced::Type ) ) {
		static_cast<jkxEmplaced *>( this )->SetPowered( !inactive );
	} else {
		spawnArgs.SetBool( "inactive", inactive );
	}
}

void idEntity::SetActiveState( const char *target, bool active ) {
	if ( gameLocal.isClient || !SupportsInactiveFlag( *this ) ) {
		return;
	}
	// G_SetActiveState changes every matching targetname, including
	// inactive receivers. It never signals or calls the receiver's use.
	const idStr group( target );
	bool matched = false;
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL && !group.IsEmpty( ); ++i ) {
		idEntity *receiver = gameLocal.entities[ i ];
		if ( receiver && receiver->GetInstance( ) == GetInstance( ) &&
			 !group.Icmp( receiver->spawnArgs.GetString( "source_targetname" ) ) ) {
			receiver->SetInactive( !active );
			matched = true;
		}
	}
	if ( !matched ) {
		gameLocal.Warning( "JKX_SOURCE_ACTIVE_EMPTY %s: '%s'", GetName( ), group.c_str( ) );
	}
}

// Keep the event name used by previously translated campaign scripts.
// Q3_SetInactive addresses the script owner, not a named target group.
void idEntity::Event_SetTriggerInactive( float inactive ) {
	if ( gameLocal.world == NULL || gameLocal.isClient || !SupportsInactiveFlag( *this ) ||
		 ( inactive != 0 && inactive != 1 ) ) {
		idThread::ReturnFloat( 0 );
		return;
	}
	SetInactive( inactive != 0 );
	idThread::ReturnFloat( 1 );
}
