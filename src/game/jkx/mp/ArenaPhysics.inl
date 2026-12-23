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

static void BeginArenaPhysicsSettings( ) {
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
	for ( arenaPhysicsSetting_t &entry : arenaPhysicsSettings ) {
		entry.variable->RemoveFlag( CVAR_NETWORKSYNC );
		entry.variable->SetString( entry.value.c_str( ) );
		entry.variable->SetFlag( static_cast<cvarFlags_t>( entry.flags & ( CVAR_CHEAT | CVAR_NETWORKSYNC ) ) );
		entry.value.Clear( );
	}
	cvarSystem->SetModifiedFlags( CVAR_NETWORKSYNC );
}
}
