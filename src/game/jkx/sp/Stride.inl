#include "../gamesys/Footstep.h"

namespace jkx {
static void PlayerStride( idPlayer &player, const idPhysics_Player &physics, const usercmd_t &cmd, bool landed,
						  bool alreadyRolling ) {
	idDict &args = player.spawnArgs;
	// Keep Q4 camera bob independent. SP stops advancing the saved stride
	// when input ends and restarts it only on a fresh landing.
	if ( landed ) {
		args.Delete( "stride_cycle" );
	}
	const int			now		= gameLocal.time;
	const idAnimBlend  &legs	= *player.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
	const bool			rolling = now < args.GetInt( "roll_until" );
	const gameVariant_t variant = GameVariant( player.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( ( rolling && ( alreadyRolling || landed ) ) || jk2::InKnockdown( legs, now ) ||
		 ( legs.GetEndTime( ) > now && SpinningSaberAnim( legs.AnimFullName( ) ) ) ||
		 ( variant == gameVariant_t::JK3SP &&
		   ( args.GetInt( "force_drained_until" ) > now ||
			 ( args.GetInt( "force_drain_until" ) > now && args.GetInt( "force_drain_target" ) ) ) ) ) {
		return;
	}
	const idVec3 &feet	 = physics.GetOrigin( );
	const idVec3 &down	 = physics.GetGravityNormal( );
	const int	  water	 = physics.GetWaterLevel( );
	const bool	  moving = cmd.forwardmove || cmd.rightmove;
	const bool	  knees =
		water == WATERLEVEL_FEET && ( gameLocal.LiquidContentsAtPoint( feet - down * 8.0f, &player ) & MASK_WATER );
	const bool torso = water == WATERLEVEL_HEAD ||
					   ( water && ( gameLocal.LiquidContentsAtPoint( feet - down * 32.0f, &player ) & MASK_WATER ) );
	const strideSP_t stride =
		StrideSP( variant, physics.HasWalkableSupport( ), moving, cmd.upmove != 0, physics.IsCrouching( ) || rolling,
				  ( cmd.buttons & BUTTON_RUN ) != 0, physics.OnLadder( ),
				  idMath::Fabs( physics.GetLinearVelocity( ) * down ), water, knees, torso );
	if ( stride.rate == 0.0f ) {
		return;
	}
	if ( stride.quietOdds && ( rolling || jk2::RandomInteger( gameLocal.random, stride.quietOdds ) == 0 ) ) {
		// Academy gives a new running roll away immediately, but only
		// occasionally alerts nearby listeners to a slow walk or crouch.
		AddAlertEvent( player, feet - down * 24.0f, rolling ? 128.0f : 16.0f, alertLevel_t::MINOR, alertType_t::SOUND,
					   true );
	}
	int		   cycle   = args.GetInt( "stride_cycle" );
	const bool crossed = AdvanceStride( cycle, stride.rate, gameLocal.GetMSec( ) );
	args.SetInt( "stride_cycle", cycle );
	if ( !crossed || stride.contact == footfall_t::NONE ) {
		return;
	}
	const bool		  climbing = stride.contact == footfall_t::LADDER && !physics.HasWalkableSupport( );
	const idMaterial *surface  = !climbing && physics.GetNumContacts( ) ? physics.GetContact( 0 ).material : NULL;
	const bool		  metal	   = climbing || ( surface && surface->GetSurfaceType( ) == SURFTYPE_METAL );
	const bool		  noSteps  = surface && ( surface->GetSurfaceFlags( ) & SURF_NOSTEPS );
	const char		 *cue	   = StrideCueSP( stride.contact, FirstPersonKyle( player ), metal, noSteps );
	if ( cue ) {
		const char			*title	= variant == gameVariant_t::JK2SP ? "jk2" : "jk3";
		const idSoundShader *shader = declManager->FindSound( va( "%s/steps/%s", title, cue ), false );
		if ( shader ) {
			player.StartSoundShader( shader, SND_CHANNEL_BODY, 0, false, NULL );
		}
	}
	PlayerFootstepAlert( player, stride.contact, water );
}
}
