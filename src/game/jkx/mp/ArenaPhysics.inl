// Copyright (C) 2026 JKX
namespace jkx {

// Both arena games allow the host to change gravity and knockback.
// Q4 normally considers these unflagged cvars cheats. Keep the exception
// local to a running arena and send changes through native cvar replication.
struct arenaPhysicsSetting_t {
	idCVar *variable;
	int		flags;
	idStr	value;
};

static arenaPhysicsSetting_t arenaPhysicsSettings[] = { { &g_mp_gravity }, { &g_knockback } };

// G_RegisterCvars gives these rules different ownership from the shared
// declarations. In particular, changing Outcast objective damage must not
// leave Academy with an operator edit that normally requires cheats.
struct arenaSetting_t {
	const char		 *name;
	const char		 *archive;
	transientRuleMP_t rule;
	idCVar			 *variable;
	int				  flags;
	bool			  savedNoReset;
	unsigned int	  retired;
	idStr			  original;
	idStr			  session;
};

static arenaSetting_t arenaSettings[] = { { "g_inactivity", "q4_g_inactivity", transientRuleMP_t::INACTIVITY },
										  { "g_dismember", "jk3_g_dismember", transientRuleMP_t::DISMEMBER },
										  { "g_ff_objectives", NULL, transientRuleMP_t::FRIENDLY_OBJECTIVES } };

void RestoreArenaPreferencesMP( ) {
	for ( const arenaSetting_t &entry : arenaSettings ) {
		if ( !entry.archive ) {
			continue;
		}
		const idCVar *saved = cvarSystem->Find( entry.archive );
		if ( RestoreArenaPreferenceMP( cvarSystem->Find( entry.name ) != NULL, saved != NULL,
									   saved && ( saved->GetFlags( ) & CVAR_ARCHIVE ) ) ) {
			cvarSystem->SetCVarString( entry.name, saved->GetString( ) );
		}
	}
}

static const cvarFlags_t arenaRuleFlags = static_cast<cvarFlags_t>( CVAR_ARCHIVE | CVAR_CHEAT | CVAR_NOCHEAT );

static void BeginArenaPhysicsSettings( ) {
	const bool outcast = gameLocal.GameVariant( ) == gameVariant_t::JK2MP;
	for ( arenaSetting_t &entry : arenaSettings ) {
		if ( !TransientRuleMP( entry.rule, outcast ) ) {
			continue;
		}
		entry.variable	= cvarSystem->Find( entry.name );
		idCVar &setting = *entry.variable;
		entry.flags		= setting.GetFlags( ) & arenaRuleFlags;
		entry.original	= setting.GetString( );
		// Config writes replace the whole archive, also during a match.
		// Protect only the inactive preference from a console cvar_restart.
		if ( entry.archive ) {
			const idCVar *saved = cvarSystem->Find( entry.archive );
			entry.savedNoReset	= saved && ( saved->GetFlags( ) & CVAR_NORESET );
			cvarSystem->SetCVarString( entry.archive, entry.original, CVAR_ARCHIVE | CVAR_NORESET );
		}
		setting.RemoveFlag( arenaRuleFlags );
		setting.SetFlag( CVAR_NOCHEAT );
		if ( ResumeArenaSettingMP( !entry.session.IsEmpty( ), entry.retired, setting.GetModificationCount( ) ) ) {
			setting.SetString( entry.session );
		}
	}
	for ( arenaPhysicsSetting_t &entry : arenaPhysicsSettings ) {
		entry.flags = entry.variable->GetFlags( );
		entry.value = entry.variable->GetString( );
		entry.variable->RemoveFlag( CVAR_CHEAT );
		entry.variable->SetFlag( CVAR_NETWORKSYNC );
	}
	cvarSystem->SetModifiedFlags( CVAR_NETWORKSYNC );
}

// SP_worldspawn sets both switches even on maps that omit them. The arena
// releases report changes, but their client dust and breath effects are inactive.
static idCVar g_enableDust( "g_enableDust", "0", CVAR_GAME | CVAR_INTEGER | CVAR_NOCHEAT, "Arena dust setting" );
static idCVar g_enableBreath( "g_enableBreath", "0", CVAR_GAME | CVAR_INTEGER | CVAR_NOCHEAT, "Arena breath setting" );

static void SetArenaGravity( const idDict &world ) {
	// Install the map default on both peers. A late joiner's authoritative
	// value arrives with the initial synchronized cvars after map load.
	g_mp_gravity.RemoveFlag( CVAR_NETWORKSYNC );
	g_mp_gravity.SetFloat( world.GetFloat( "gravity", "800" ) );
	g_mp_gravity.SetFlag( CVAR_NETWORKSYNC );
	cvarSystem->SetModifiedFlags( CVAR_NETWORKSYNC );
}

static void SetArenaWorldSettings( const idDict &world ) {
	SetArenaGravity( world );
	g_enableDust.SetInteger( world.GetInt( "enableDust", "0" ) );
	g_enableBreath.SetInteger( world.GetInt( "enableBreath", "0" ) );
}

static void EndArenaPhysicsSettings( ) {
	for ( arenaSetting_t &entry : arenaSettings ) {
		if ( !entry.variable ) {
			continue;
		}
		idCVar &setting = *entry.variable;
		entry.session	= setting.GetString( );
		setting.SetString( entry.original );
		entry.retired = setting.GetModificationCount( );
		setting.RemoveFlag( arenaRuleFlags );
		setting.SetFlag( static_cast<cvarFlags_t>( entry.flags ) );
		if ( entry.archive && !entry.savedNoReset ) {
			idCVar *saved = cvarSystem->Find( entry.archive );
			if ( saved ) {
				saved->RemoveFlag( CVAR_NORESET );
			}
		}
		entry.variable = NULL;
	}
	for ( arenaPhysicsSetting_t &entry : arenaPhysicsSettings ) {
		entry.variable->RemoveFlag( CVAR_NETWORKSYNC );
		entry.variable->SetString( entry.value.c_str( ) );
		entry.variable->SetFlag( static_cast<cvarFlags_t>( entry.flags & ( CVAR_CHEAT | CVAR_NETWORKSYNC ) ) );
		entry.value.Clear( );
	}
	cvarSystem->SetModifiedFlags( CVAR_NETWORKSYNC );
}
}
