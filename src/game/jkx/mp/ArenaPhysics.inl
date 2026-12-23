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

static void SetArenaGravity( const idDict &world ) {
	// Install the map default on both peers. A late joiner's authoritative
	// value arrives with the initial synchronized cvars after map load.
	g_mp_gravity.RemoveFlag( CVAR_NETWORKSYNC );
	g_mp_gravity.SetFloat( world.GetFloat( "gravity", "800" ) );
	g_mp_gravity.SetFlag( CVAR_NETWORKSYNC );
	cvarSystem->SetModifiedFlags( CVAR_NETWORKSYNC );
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
