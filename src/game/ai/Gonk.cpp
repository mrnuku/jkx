// Copyright (C) 2026 DarkMatter Productions
#include "../Game_local.h"

class idJKXGonk : public idAI {
public:
	CLASS_PROTOTYPE( idJKXGonk );

	void Spawn( );
	bool Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) override;

protected:
	bool CheckActions( ) override;
	void Postthink( ) override;
	void OnDeath( ) override;

private:
	void Event_Charge( idEntity *activator );
};

CLASS_DECLARATION( idAI, idJKXGonk )
EVENT( EV_Activate, idJKXGonk::Event_Charge )
END_CLASS

// Raven JK2 NPC_Begin and Add_Batteries use a separate equipment charge pool.
static const int JKX_GONK_BATTERY_CAPACITY = 2500;

void idJKXGonk::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int reserves[] = { 2000, 1875, 1250 };
	const int skill		 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	spawnArgs.SetInt( "jkx_battery_charge", reserves[ skill ] );
	fl.usable				= true;
	fl.notarget				= true;
	combat.fl.ignoreEnemies = true;
	allowJointMod			= false;
	allowEyeFocus			= false;
}

bool idJKXGonk::CheckActions( ) {
	return false;
}

bool idJKXGonk::Pain( idEntity *, idEntity *, int damage, const idVec3 &, int ) {
	if ( damage > 0 && health > 0 && !spawnArgs.GetBool( "jkx_ignore_pain" ) ) {
		StartSound( "snd_chatter", SND_CHANNEL_VOICE, 0, false, NULL );
	}
	return damage > 0;
}

void idJKXGonk::Postthink( ) {
	idAI::Postthink( );
	if ( !aifl.dead && move.fl.moving && gameLocal.time >= spawnArgs.GetInt( "jkx_gonk_noise_until" ) ) {
		StartSound( "snd_chatter", SND_CHANNEL_VOICE, 0, false, NULL );
		spawnArgs.SetInt( "jkx_gonk_noise_until", gameLocal.time + 2000 + gameLocal.random.RandomInt( 2001 ) );
	}
}

void idJKXGonk::OnDeath( ) {
	idAI::OnDeath( );
	fl.usable = false;
	GetPhysics( )->SetContents( 0 );
	StopSound( SND_CHANNEL_VOICE, false );
	const idVec3 center = GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 19 );
	gameLocal.PlayEffect( spawnArgs, "fx_gonk_death", center, GetPhysics( )->GetAxis( ) );
	int soundLength = 0;
	StartSound( "snd_gonk_death", SND_CHANNEL_ANY, 0, false, &soundLength );
	Hide( );
	PostEventMS( &EV_Remove, Max( 1000, soundLength ) );
}

void idJKXGonk::Event_Charge( idEntity *activator ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player == NULL || activator != player || player->health <= 0 || health <= 0 ||
		 spawnArgs.GetBool( "jkx_inactive" ) ) {
		return;
	}
	const int charge  = player->spawnArgs.GetInt( "jkx_battery_charge", "2500" );
	const int reserve = spawnArgs.GetInt( "jkx_battery_charge" );
	if ( charge < 0 || charge > JKX_GONK_BATTERY_CAPACITY || reserve < 0 || reserve > JKX_GONK_BATTERY_CAPACITY ) {
		gameLocal.Warning( "JKX: invalid equipment charge on Gonk '%s'", GetName( ) );
		return;
	}
	const int amount = Min( reserve, JKX_GONK_BATTERY_CAPACITY - charge );
	if ( amount == 0 ) {
		return;
	}
	const idSoundShader *cue = declManager->FindSound( spawnArgs.GetString( "snd_charge" ), false );
	if ( cue == NULL || cue->GetState( ) == DS_DEFAULTED ) {
		gameLocal.Warning( "JKX: missing Gonk charging cue on '%s'", GetName( ) );
		return;
	}
	player->spawnArgs.SetInt( "jkx_battery_charge", charge + amount );
	player->spawnArgs.SetInt( "jkx_battery_charge_until", gameLocal.time + 3000 );
	spawnArgs.SetInt( "jkx_battery_charge", reserve - amount );
	player->StartSoundShader( cue, SND_CHANNEL_ITEM, 0, false, NULL );
	gameLocal.Printf( "JKX_GONK_TRANSFER actor=%s amount=%d player=%d reserve=%d\n", GetName( ), amount,
					  charge + amount, reserve - amount );
}
