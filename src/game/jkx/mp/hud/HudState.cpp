#include "../../../Game_local.h"
#include "../Player.h"
#include "HudState.h"

jkxHudState::jkxHudState( const jkxMultiplayerPlayer &view ) {
	const jkx::predictionState_t &state = view.predicted;
	const int					  now	= gameLocal.time;
	energy								= state.forcePower;
	style								= view.SaberDrawStyle( );
	speed								= jkx::SpeedActive( now, state.speedUntil );
	grip								= state.gripUntil > now;
	lightning							= state.lightningUntil > now;
	trick								= state.trickUntil > now;
	medpac								= state.medpac;
	binoculars							= state.binoculars;
	sentry								= state.sentry;
	zoom								= state.usingBinoculars || state.scope.active;
	const idPlayer *local				= gameLocal.GetLocalPlayer( );
	concealed = trick && local && ( state.trickTargets & jkx::MindTrickBit( local->entityNumber ) ) != 0;
}
