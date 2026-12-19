#include "Face.h"
#include "../vehicle/Emplaced.h"

namespace jkx {
static int FaceDeadline( idRandom &random, int minimum, int maximum ) {
	return gameLocal.time + minimum + int( random.RandomFloat( ) * ( maximum - minimum ) );
}

static void SetHeadBlink( idAnimator &animator, idDict &args, idRandom &random, bool academySP, bool dead ) {
	const int now	= gameLocal.time;
	int		  blink = args.GetInt( "facial_blink" );
	if ( !dead && blink > 0 && blink < now ) {
		// SET_FACEEYESCLOSED uses 1 to request a sustained blink.
		blink = -( now + ( blink == 1 ? 99999999 : 300 ) );
		args.SetInt( "facial_blink", blink );
		args.SetInt( "face_eye_start", now );
		args.SetBool( "face_wink",
					  ( gameLocal.isMultiplayer || !gameLocal.inCinematic ) && random.RandomFloat( ) > 0.95f );
	} else if ( blink < 0 && ( dead || !FaceActive( blink, now ) ) ) {
		blink = dead ? 0 : FaceDeadline( random, 4000, 8000 );
		args.SetInt( "facial_blink", blink );
		args.SetInt( "face_eye_start", now );
	}
	const int start = args.GetInt( "face_eye_start", "-1" );
	if ( start < 0 ) {
		return;
	}
	const bool	wink   = args.GetBool( "face_wink" );
	const float amount = dead ? 0.0f : BlinkFraction( blink < 0, wink, now - start );
	// G2_Generate_Matrix maps Raven's Y/Z/X postmultiplied eye yaw
	// to a pitch in the eye's local bind frame.
	const idMat3 axis	= idAngles( ( academySP ? -38.0f : -50.0f ) * amount, 0.0f, 0.0f ).ToMat3( );
	const char	*eyes[] = { "leye", "reye" };
	for ( const char *eye : eyes ) {
		const jointHandle_t joint = animator.GetJointHandle( eye );
		if ( joint == INVALID_JOINT || animator.GetChannelForJoint( joint ) != ANIMCHANNEL_HEAD ) {
			break;
		}
		if ( blink >= 0 && amount == 0.0f ) {
			animator.ClearJoint( joint );
		} else {
			animator.SetJointAxis( joint, JOINTMOD_LOCAL, axis );
		}
		if ( wink ) {
			break;
		}
	}
	if ( blink >= 0 && amount == 0.0f ) {
		args.Delete( "face_eye_start" );
	}
}

static bool FaceExpression( idDict &args, const char *key, idRandom &random, bool choose ) {
	const int until = args.GetInt( key );
	if ( until < 0 ) {
		if ( FaceActive( until, gameLocal.time ) ) {
			return true;
		}
		args.SetInt( key, FaceDeadline( random, 7000, 10000 ) );
	} else if ( until < gameLocal.time ) {
		if ( choose ) {
			args.SetInt( "facial_anim", random.RandomInt( 3 ) );
		}
		args.SetInt( key, -( gameLocal.time + 2000 ) );
		return true;
	}
	return false;
}

static const char *HeadExpression( idDict &args, idRandom &random, bool academySP, bool talking, int level ) {
	if ( level < 0 ) {
		return "FACE_DEAD";
	}
	// A gap in a sentence must not trigger an idle expression.
	if ( talking ) {
		if ( academySP ) {
			args.SetInt( "facial_aux", FaceDeadline( random, 2000, 7000 ) );
		}
		return level || academySP ? va( "FACE_TALK%d", level ) : NULL;
	}
	if ( !FaceExpression( args, "facial_aux", random, academySP ) ) {
		return NULL;
	}
	if ( academySP ) {
		const char *poses[] = { "FACE_ALERT", "FACE_SMILE", "FACE_FROWN" };
		return poses[ idMath::ClampInt( 0, 2, args.GetInt( "facial_anim" ) ) ];
	}
	// Outcast SP and Academy MP only test the frown inside an alert.
	return FaceExpression( args, "facial_frown", random, false ) ? "FACE_FROWN" : "FACE_ALERT";
}
} // namespace jkx

void idActor::UpdateHeadAnimation( bool dead ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant == jkx::gameVariant_t::NONE || variant == jkx::gameVariant_t::JK2MP || gameLocal.world == NULL ||
		 IsHidden( ) || head.GetEntity( ) || ( gameLocal.isClient && !gameLocal.isNewFrame ) ||
		 ( gameLocal.isMultiplayer && gameLocal.isServer && gameLocal.localClientNum < 0 ) ) {
		return;
	}
	const rvVehicle *seat = vehicleController.GetVehicle( );
	if ( seat && jkx::FaceLockedToWeapon( gameLocal.isMultiplayer, health, seat->IsType( jkxEmplaced::Type ) ) ) {
		return;
	}
	const idDeclModelDef *model = animator.ModelDef( );
	if ( !model || !model->NumJointsOnChannel( ANIMCHANNEL_HEAD ) ) {
		return;
	}
	const jointHandle_t face = animator.GetJointHandle( "face" );
	if ( face == INVALID_JOINT || animator.GetChannelForJoint( face ) != ANIMCHANNEL_HEAD ||
		 !model->GetSpecificAnim( "FACE_TALK1" ) ) {
		return;
	}
	const bool academySP = variant == jkx::gameVariant_t::JK3SP;
	if ( idStr::Icmp( spawnArgs.GetString( "face_model" ), model->GetName( ) ) ||
		 ( !dead && spawnArgs.GetInt( "face_level" ) < 0 ) ) {
		// Model swaps restore compatible animation names, not clip indices.
		// Release only an expression that was owned by this controller.
		const idAnimBlend *pose = animator.CurrentAnim( ANIMCHANNEL_HEAD );
		if ( spawnArgs.GetInt( "face_clip" ) && pose && !idStr::Icmpn( pose->AnimFullName( ), "FACE_", 5 ) ) {
			animator.Clear( ANIMCHANNEL_HEAD, gameLocal.time, 0 );
		}
		spawnArgs.Set( "face_model", model->GetName( ) );
		spawnArgs.SetInt( "face_clip", 0 );
		spawnArgs.SetInt( "face_level", 0 );
		spawnArgs.SetInt( "face_next", 0 );
		spawnArgs.Delete( "face_eye_start" );
		spawnArgs.Delete( "facial_aux" );
		spawnArgs.Delete( "facial_frown" );
		if ( spawnArgs.GetInt( "facial_blink" ) != 1 ) {
			spawnArgs.Delete( "facial_blink" );
		}
	}
	// Keep presentation draws local to the actor. A cosmetic wink must
	// never change an AI decision or consume the server's gameplay RNG.
	idRandom random( spawnArgs.GetInt( "face_seed", "0" ) );
	if ( !spawnArgs.FindKey( "face_seed" ) ) {
		random.SetSeed( gameLocal.time ^ entityNumber );
	}
	const int previousSeed = random.GetSeed( );
	if ( !dead && ( !spawnArgs.GetInt( "facial_blink" ) || !spawnArgs.FindKey( "facial_aux" ) ) ) {
		if ( spawnArgs.GetInt( "facial_blink" ) != 1 ) {
			spawnArgs.SetInt( "facial_blink", jkx::FaceDeadline( random, 4000, 8000 ) );
		}
		if ( !academySP ) {
			spawnArgs.SetInt( "facial_frown", jkx::FaceDeadline( random, 6000, 10000 ) );
		}
		spawnArgs.SetInt( "facial_aux", jkx::FaceDeadline( random, 6000, 10000 ) );
	}
	jkx::SetHeadBlink( animator, spawnArgs, random, academySP, dead );
	if ( previousSeed != random.GetSeed( ) ) {
		spawnArgs.SetInt( "face_seed", random.GetSeed( ) );
	}
	const int previousLevel = spawnArgs.GetInt( "face_level" );
	if ( gameLocal.time < spawnArgs.GetInt( "face_next" ) && dead == ( previousLevel < 0 ) ) {
		return;
	}
	spawnArgs.SetInt( "face_next", gameLocal.time + 50 );
	float peak	  = 0.0f;
	int	  level	  = dead ? -1 : 0;
	bool  talking = false;
	if ( !dead ) {
		const int		index	= GetSoundEmitter( );
		idSoundEmitter *emitter = index > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) : NULL;
		talking					= emitter && emitter->CurrentlyPlaying( SND_CHANNEL_VOICE );
		if ( talking ) {
			emitter->AmplitudeHistory( SND_CHANNEL_VOICE, &peak, 1 );
			level = jkx::FaceTalkLevel( peak );
		}
	}
	const int	seed	   = random.GetSeed( );
	const char *expression = jkx::HeadExpression( spawnArgs, random, academySP, talking, level );
	if ( seed != random.GetSeed( ) ) {
		spawnArgs.SetInt( "face_seed", random.GetSeed( ) );
	}
	const int		   clip			= expression ? model->GetSpecificAnim( expression ) : 0;
	const int		   previousClip = spawnArgs.GetInt( "face_clip" );
	const idAnimBlend *headPose		= animator.CurrentAnim( ANIMCHANNEL_HEAD );
	const int		   activeClip	= headPose ? headPose->AnimNum( ) : 0;
	if ( !clip ) {
		if ( !previousClip ) {
			return;
		}
		if ( previousClip == activeClip ) {
			animator.Clear( ANIMCHANNEL_HEAD, gameLocal.time, 0 );
		}
	} else {
		if ( clip == previousClip && clip == activeClip ) {
			return;
		}
		const frameBlend_t first = { 0, 0, 0, 1.0f, 0.0f };
		animator.SetFrame( ANIMCHANNEL_HEAD, clip, first );
	}
	spawnArgs.SetInt( "face_clip", clip );
	spawnArgs.SetInt( "face_level", level );
	if ( previousLevel != level && cvarSystem->GetCVarBool( "developer" ) ) {
		const idAnimBlend *torsoPose = animator.CurrentAnim( ANIMCHANNEL_TORSO );
		const idAnimBlend *legsPose	 = animator.CurrentAnim( ANIMCHANNEL_LEGS );
		// Retail face clips animate the mouth joints under a fixed face root.
		const jointHandle_t jaw = animator.GetJointHandle( "jaw" );
		idVec3				jawOrigin;
		idMat3				jawAxis;
		const bool			posed = jaw != INVALID_JOINT && animator.GetChannelForJoint( jaw ) == ANIMCHANNEL_HEAD &&
									animator.GetJointLocalTransform( jaw, gameLocal.time, jawOrigin, jawAxis );
		gameLocal.Printf( "JKX_FACE %s %d %.4f %s %s | %s | %s\n", GetName( ), level, peak,
						  torsoPose != NULL ? torsoPose->AnimFullName( ) : "-",
						  legsPose != NULL ? legsPose->AnimFullName( ) : "-", posed ? jawOrigin.ToString( 4 ) : "-",
						  posed ? jawAxis.ToAngles( ).ToString( 4 ) : "-" );
	}
}
