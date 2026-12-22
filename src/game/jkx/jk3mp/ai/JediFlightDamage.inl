#include "../../mp/ThrownContact.h"

void jkxNPC::JediFlightDamageJK3MP( int direct, float distance ) {
	jkx::saberFlight_t &flight = jediFlightJK3MP;
	const int			now	   = gameLocal.time;
	if ( !gameLocal.isServer || !flight.rank || jediFlightWound > now ) {
		return;
	}
	const idDict *primary = ArenaHiltDefinition( spawnArgs, 0 );
	const bool	  spinning =
		jkx::SaberSpinMP( true, flight.returning, distance, primary && primary->GetBool( "returnDamage" ),
						  spawnArgs.GetInt( "saberHolstered" ) != 0 );
	jkx::thrownContactMP_t contact;
	if ( !jkx::ThrownContactMP( *this, flight, direct, spinning, primary, contact ) ) {
		return;
	}
	jediFlightWound = now + 500;
	if ( !flight.returning ) {
		flight.BeginReturn( now );
	}
}
