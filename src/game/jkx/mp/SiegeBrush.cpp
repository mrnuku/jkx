#include "../../Game_local.h"
#include "../jk3mp/Siege.h"
#include "../jk3mp/BrushDamage.h"
#include "SiegeBrush.h"

static const idEventDef EV_SiegeBrushDie( "<siegeBrushDie>", "E" );

CLASS_DECLARATION( idEntity, jkxSiegeBrush )
EVENT( EV_Activate, jkxSiegeBrush::Event_Use )
EVENT( EV_SiegeBrushDie, jkxSiegeBrush::Event_DieGo )
END_CLASS

void jkxSiegeBrush::Spawn( ) {
	health		  = spawnArgs.GetInt( "health" );
	fl.takedamage = health > 0;
}

void jkxSiegeBrush::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							float damageScale, int location ) {
	if ( gameLocal.isClient || !fl.takedamage || !jkx::SiegeJK3MP( ) ) {
		return;
	}
	if ( attacker && attacker->IsType( idPlayer::Type ) ) {
		const int side = static_cast<idPlayer *>( attacker )->team == TEAM_MARINE ? 1 : 2;
		if ( spawnArgs.GetInt( "teamnodmg" ) == side ) {
			return;
		}
	}
	if ( !jkx::BrushDamageAllowed( damageDefName, !idStr::Icmp( spawnArgs.GetString( "damage_filter" ), "heavy" ) ) ) {
		return;
	}
	idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
}

bool jkxSiegeBrush::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	return jkx::BrushPain( *this, attacker, painDebounceTime );
}

void jkxSiegeBrush::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	Die( attacker );
}

void jkxSiegeBrush::Event_Use( idEntity *activator ) {
	if ( gameLocal.isClient || !jkx::SiegeJK3MP( ) || dying ) {
		return;
	}
	if ( spawnArgs.GetBool( "use_not_break" ) ) {
		const char *target = spawnArgs.GetString( "source_target" );
		if ( target[ 0 ] ) {
			ActivateNamedTargets( target, GetName( ), activator );
		}
		return;
	}
	Die( activator );
}

void jkxSiegeBrush::Die( idEntity *attacker ) {
	if ( dying ) {
		return;
	}
	// Raven funcBBrushDie stops further damage before scheduling the break.
	// A neighboring blast during the delay must not restart the chain reaction.
	dying			= true;
	fl.takedamage	= false;
	const int delay = SEC2MS( spawnArgs.GetFloat( "delay" ) );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SIEGE_BREAK entity=%s time=%d delay=%d\n", GetName( ), gameLocal.time, delay );
	}
	if ( delay ) {
		PostEventMS( &EV_SiegeBrushDie, delay, attacker );
	} else {
		Event_DieGo( attacker );
	}
}

void jkxSiegeBrush::SetBroken( ) {
	fl.takedamage = false;
	GetPhysics( )->SetContents( 0 );
	GetPhysics( )->DisableClip( );
	Hide( );
}

void jkxSiegeBrush::Event_DieGo( idEntity *attacker ) {
	SetBroken( );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SIEGE_OPEN entity=%s time=%d hidden=%d contents=%d\n", GetName( ), gameLocal.time,
						  IsHidden( ), GetPhysics( )->GetContents( ) );
	}
	const char *target = spawnArgs.GetString( "source_target" );
	if ( target[ 0 ] && attacker ) {
		ActivateNamedTargets( target, GetName( ), attacker );
	}
}

void jkxSiegeBrush::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteBits( Max( health, 0 ), 16 );
	msg.WriteBits( IsHidden( ), 1 );
}

void jkxSiegeBrush::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	health = msg.ReadBits( 16 );
	if ( msg.ReadBits( 1 ) && !IsHidden( ) ) {
		SetBroken( );
	}
}
