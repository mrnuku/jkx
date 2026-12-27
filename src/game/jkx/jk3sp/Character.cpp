// Jedi Academy SP g_client.cpp G_InitPlayerFromCvars and ui_main.cpp UI_SetSexandSoundForModel.
#include "../../../idlib/precompiled.h"
#pragma hdrstop
#include "../../Game_local.h"
#include "Character.h"
#include "CharacterChoice.h"
#include "../jk3mp/CharacterMenu.h"
#include "weapon/SaberMenu.h"
#include "../../anim/Anim_Library.h"
#include "../gamesys/Character.h"
#include "../gamesys/Face.h"
#include "../weapon/SaberPreview.h"
#include "MovementReset.h"
#include "../weapon/SaberMoveController.h"

namespace {
// G_InitCvars keeps the selected appearance across cvar_restart. The player
// and cinematic stand-ins carry their saved character through spawnArgs.
constexpr int flags = CVAR_GAME | CVAR_ARCHIVE | CVAR_NORESET;
idCVar		  charModel( "g_char_model", "jedi_tf", flags, "Academy character family" );
idCVar		  charHead( "g_char_skin_head", "head_a1", flags, "Academy head" );
idCVar		  charTorso( "g_char_skin_torso", "torso_a1", flags, "Academy torso" );
idCVar		  charLegs( "g_char_skin_legs", "lower_a1", flags, "Academy legs" );
idCVar		  charRed( "g_char_color_red", "255", flags | CVAR_INTEGER, "Academy red", 0, 255 );
idCVar		  charGreen( "g_char_color_green", "255", flags | CVAR_INTEGER, "Academy green", 0, 255 );
idCVar		  charBlue( "g_char_color_blue", "255", flags | CVAR_INTEGER, "Academy blue", 0, 255 );

idCVar charSound( "snd", "jaden_fmle", flags, "Academy character sound directory" );
idCVar charSex( "sex", "f", flags, "Academy character gender" );

bool ValidPart( const idStr &name ) {
	if ( name.IsEmpty( ) || name.Length( ) > 32 ) {
		return false;
	}
	for ( int i = 0; i < name.Length( ); ++i ) {
		if ( !idStr::CharIsAlpha( name[ i ] ) && !idStr::CharIsNumeric( name[ i ] ) && name[ i ] != '_' ) {
			return false;
		}
	}
	return true;
}
}

namespace jkx {
// UI_TalkingHead runs on the private character and Moves rigs. A quiet
// interval inside a line selects FACE_TALK0. Outside speech the body
// animation owns the face again. The arena UI omits this step.
void PreviewTalkingHeadJK3SP( const idPlayer &player, idAnimator &pose, int time ) {
	const idDeclModelDef *model = pose.ModelDef( );
	if ( !model || !model->NumJointsOnChannel( ANIMCHANNEL_HEAD ) ) {
		return;
	}
	const int		index	= player.GetSoundEmitter( );
	idSoundEmitter *emitter = index > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) : NULL;
	int				clip	= 0;
	if ( emitter && emitter->CurrentlyPlaying( SND_CHANNEL_VOICE ) ) {
		float peak = 0;
		emitter->AmplitudeHistory( SND_CHANNEL_VOICE, &peak, 1 );
		clip = model->GetSpecificAnim( va( "FACE_TALK%d", FaceTalkLevel( peak ) ) );
	}
	const idAnimBlend *head = pose.CurrentAnim( ANIMCHANNEL_HEAD );
	if ( clip ) {
		if ( !head || head->AnimNum( ) != clip ) {
			const frameBlend_t first = { 0, 0, 0, 1.0f, 0.0f };
			pose.SetFrame( ANIMCHANNEL_HEAD, clip, first );
		}
	} else if ( head && head->AnimNum( ) && !idStr::Icmpn( head->AnimFullName( ), "FACE_TALK", 9 ) ) {
		pose.Clear( ANIMCHANNEL_HEAD, time, 0 );
	}
}

bool UsesAcademyCharacter( const idEntity &actor ) {
	return GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK3SP &&
		   actor.spawnArgs.GetBool( "custom_character" );
}

void characterSelection_t::FromCvars( ) {
	model = charModel.GetString( );
	head  = charHead.GetString( );
	torso = charTorso.GetString( );
	legs  = charLegs.GetString( );
	color.Set( charRed.GetFloat( ), charGreen.GetFloat( ), charBlue.GetFloat( ) );
}

void characterSelection_t::Read( const idDict &args ) {
	model = args.GetString( "char_model" );
	head  = args.GetString( "char_head" );
	torso = args.GetString( "char_torso" );
	legs  = args.GetString( "char_legs" );
	color = args.GetVector( "char_color", "255 255 255" );
}

void characterSelection_t::Write( idDict &args ) const {
	args.Set( "char_model", model );
	args.Set( "char_head", head );
	args.Set( "char_torso", torso );
	args.Set( "char_legs", legs );
	args.SetVector( "char_color", color );
}

static void BindCharacterVoice( idDict &args, const idStr &voice ) {
	args.Set( "voice_profile", voice );
	const idDict *sounds = gameLocal.FindEntityDefDict( "voice_" + voice, false );
	if ( sounds ) {
		// Academy CG_NewClientinfo registers the selected basic and combat
		// banks. Their keys lack the snd_ prefix used by native precaching.
		// Leave map dialogue and NPC-specific lines to their own callers.
		static const char *const families[] = { "death",   "jump",	  "pain25", "pain50", "pain75",	 "pain100",
												"gurp",	   "drown",	  "gasp",	"land",	  "falling", "anger",
												"victory", "confuse", "pushed", "choke",  "ffwarn",	 "ffturn" };
		for ( const char *family : families ) {
			const char *shader = sounds->GetString( family );
			if ( *shader ) {
				declManager->FindSound( shader, false );
			}
		}
		const char *keys[][ 2 ] = { { "death", "snd_death" },		 { "choke", "snd_choke" },
									{ "jump", "snd_jump" },			 { "land", "snd_land_soft" },
									{ "land", "snd_land_hard" },	 { "pain25", "snd_pain_low_health" },
									{ "pain25", "snd_pain_huge" },	 { "pain50", "snd_pain_large" },
									{ "pain75", "snd_pain_medium" }, { "pain100", "snd_pain_small" } };
		for ( const char *const( &key )[ 2 ] : keys ) {
			// A partial replacement bank cannot inherit the last actor's samples.
			args.Set( key[ 1 ], sounds->GetString( key[ 0 ] ) );
		}
	}
}

// ClientUserinfoChanged -> CS_PLAYERS -> CG_NewClientinfo. Keep this
// campaign setting local instead of publishing snd in Q4 network userinfo.
void UpdatePlayerVoiceJK3SP( idPlayer &player, bool restoring ) {
	if ( !restoring && !charSound.IsModified( ) ) {
		return;
	}
	idDict					&args = player.spawnArgs;
	const voiceUpdateJK3SP_t update =
		VoiceUpdateJK3SP( restoring, charSound.IsModified( ), UsesAcademyCharacter( player ) );
	if ( update == voiceUpdateJK3SP_t::NONE ) {
		return;
	}
	const idStr saved = args.GetString( "voice_profile" );
	if ( update == voiceUpdateJK3SP_t::RESTORE ) {
		charSound.SetString( saved );
		charSex.SetString( args.GetString( "sex", "f" ) );
	} else {
		const idStr requested = charSound.GetString( );
		if ( saved.Icmp( requested ) ) {
			const idDict *voice =
				ValidPart( requested ) ? gameLocal.FindEntityDefDict( "voice_" + requested, false ) : NULL;
			if ( voice && voice->FindKey( "death" ) ) {
				BindCharacterVoice( args, requested );
			} else {
				gameLocal.Warning( "Unavailable Academy voice '%s'", requested.c_str( ) );
				charSound.SetString( saved );
			}
		}
	}
	charSound.ClearModified( );
}

void characterSelection_t::Apply( idEntity &actor ) const {
	idDict	  &args		 = actor.spawnArgs;
	const bool cinematic = args.GetBool( "cinematic" );
	Write( args );
	args.Set( "model", ( cinematic ? args.GetString( "cinematic_model_prefix", "cin_" ) : "" ) + model + "_model" );
	args.Set( "skin", SkinName( ) );
	args.Set( "sex", sex );
	args.SetVector( "_color", color / 255.0f );
	args.SetBool( "terrain_foot_placement", !cinematic );
	BindCharacterVoice( args, voice );
	// A cinematic double borrows the voice without changing the saved selection.
	if ( actor.IsType( idPlayer::Type ) ) {
		charSound.SetString( voice );
		charSound.ClearModified( );
		charSex.SetString( sex );
	}
	gameLocal.Printf( "Academy character %s %s voice=%s tint=%s\n", args.GetString( "model" ), SkinName( ).c_str( ),
					  voice.c_str( ), color.ToString( 0 ) );
}

void TauntSoundJK3( idActor &actor, taunt_t taunt, float &diversity ) {
	// G_TauntSound selects the event before CG_TryPlayCustomSound checks
	// the actor's bank. Even Jaden's missing numbered lines consume the
	// family and variant draws. Gloat always requests victory.
	if ( taunt == TAUNT_BOW || taunt == TAUNT_MEDITATE ) {
		return;
	}
	const bool	first = taunt != TAUNT_GLOAT && gameLocal.random.RandomInt( 2 );
	const char *bank  = TauntBankJK3( taunt, first );
	if ( !bank ) {
		return;
	}
	const int variant = 1 + gameLocal.random.RandomInt( 3 );
	// CG_NewClientInfo registers only basic and combat sounds for
	// players. Taunt, deflect and gloat belong to the NPC Jedi bank.
	const bool registered =
		!actor.IsType( idPlayer::Type ) || taunt == TAUNT_GLOAT || ( taunt == TAUNT_TAUNT && first );
	const char	 *profile = actor.spawnArgs.GetString( "voice_profile" );
	const idDict *voice =
		registered && *profile ? gameLocal.FindEntityDefDict( va( "voice_%s", profile ), false ) : NULL;
	const char			*name	  = voice ? voice->GetString( bank ) : "";
	const idSoundShader *shader	  = *name ? declManager->FindSound( name, false ) : NULL;
	int					 selected = -1;
	if ( shader ) {
		// CG_RegisterCustomSounds retries only the first numbered slot.
		// The separate unnumbered taunt in the same shader is not a match.
		const idStr wanted	 = va( "%s%d", bank, variant );
		const idStr fallback = va( "%s1", bank );
		for ( int i = 0; i < shader->GetNumSounds( ); ++i ) {
			idStr sample = shader->GetSound( i );
			sample.StripPath( );
			sample.StripFileExtension( );
			if ( !sample.Icmp( wanted ) ) {
				selected = i;
				break;
			}
			if ( !sample.Icmp( fallback ) ) {
				selected = i;
			}
		}
	}
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_TAUNT_VOICE actor=%s profile=%s bank=%s variant=%d sample=%d\n", actor.GetName( ),
						  profile, bank, variant, selected );
	}
	if ( selected >= 0 ) {
		const float previous = diversity;
		diversity			 = ( selected + 0.5f ) / shader->GetNumSounds( );
		actor.StartSoundShader( shader, SND_CHANNEL_VOICE, SSF_IS_VO, false, NULL );
		diversity = previous;
	}
}

void PlayAnimationVoice( idEntity &actor, const idStr &key, int chance ) {
	// CG_TryPlayCustomSound uses the animated client, even during a paired
	// attack. A missing custom sample must never borrow the player's voice.
	if ( GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) != gameVariant_t::JK3SP ) {
		return;
	}
	const char *profile = actor.spawnArgs.GetString( "voice_profile" );
	if ( !*profile ) {
		return;
	}
	const idDict *voice	 = gameLocal.FindEntityDefDict( va( "voice_%s", profile ), false );
	const char	 *shader = voice ? voice->GetString( key ) : "";
	if ( !*shader || !AnimationVoiceAdmitted( chance, chance ? gameLocal.random.RandomInt( 100 ) : 0 ) ) {
		return;
	}
	const idSoundShader *sample = declManager->FindSound( shader );
	if ( developer.GetBool( ) && g_showFrameCmds.GetBool( ) && sample && actor.GetAnimator( ) ) {
		const idAnimBlend *pose = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
		gameLocal.Printf( "JKX_FRAME_VOICE actor=%s profile=%s key=%s shader=%s torso=%s elapsed=%d step=%d\n",
						  actor.GetName( ), profile, key.c_str( ), sample->GetName( ), pose->AnimFullName( ),
						  gameLocal.time - pose->GetStartTime( ), gameLocal.time - gameLocal.previousTime );
	}
	actor.StartSoundShader( sample, SND_CHANNEL_ANY, 0, false, NULL );
}

const char *CharacterSound( const idEntity &actor, const char *name ) {
	if ( gameLocal.CampaignTitle( ) != GAME_JK3 || idStr::Icmpn( name, "sound/jk3/", 10 ) ) {
		return name;
	}
	const idEntity *speaker = UsesAcademyCharacter( actor ) ? &actor : gameLocal.GetLocalPlayer( );
	if ( !speaker || !UsesAcademyCharacter( *speaker ) ) {
		return name;
	}
	const idDict *voice =
		gameLocal.FindEntityDefDict( va( "voice_%s", speaker->spawnArgs.GetString( "voice_profile" ) ), false );
	return voice ? voice->GetString( name, name ) : name;
}

void InitPlayerFromCvars( idEntity &actor ) {
	if ( !UsesAcademyCharacter( actor ) ) {
		return;
	}
	characterSelection_t selection;
	selection.FromCvars( );
	if ( gameLocal.CampaignTitle( ) == GAME_JK3 ) {
		// Raven G_InitPlayerFromCvars distinguishes the client from an NPC playing Jaden.
		// The stand-in borrows the client's appearance without taking over its userinfo.
		const idPlayer *player = gameLocal.GetLocalPlayer( );
		const idDict   &saved  = player && player != &actor && UsesAcademyCharacter( *player )
									 ? player->spawnArgs
									 : gameLocal.persistentPlayerInfo[ 0 ];
		if ( saved.FindKey( "char_model" ) ) {
			selection.Read( saved );
		}
	}
	if ( !selection.Resolve( actor.spawnArgs.GetString( "cinematic_model_prefix", "cin_" ) ) ) {
		gameLocal.Warning( "Cannot resolve Academy character %s", selection.SkinName( ).c_str( ) );
		return;
	}
	selection.Apply( actor );
}

bool ChangePlayerModel( idPlayer &player, characterSelection_t &selection ) {
	if ( !selection.Resolve( ) ) {
		gameLocal.Warning( "Invalid Academy character %s", selection.SkinName( ).c_str( ) );
		return false;
	}
	const idStr name	= selection.model + "_model";
	const bool	replace = name.Icmp( player.spawnArgs.GetString( "model" ) ) != 0;
	if ( replace ) {
		const idDeclModelDef *def =
			static_cast<const idDeclModelDef *>( declManager->FindType( DECL_MODELDEF, name, false ) );
		const idDeclModelDef *old = player.GetAnimator( )->ModelDef( );
		if ( gameLocal.inCinematic || !old || !def || old->NumJoints( ) != def->NumJoints( ) ) {
			gameLocal.Warning( "Cannot replace this character rig now" );
			return false;
		}
		const int joint = jkx::IncompatibleJoint( *old, *def );
		if ( joint >= 0 ) {
			gameLocal.Warning( "Incompatible joint %d for %s", joint, name.c_str( ) );
			return false;
		}
	}
	selection.Apply( player );
	if ( replace ) {
		jkx::ResetMovementJK3( player );
		// G_ChangePlayerModel replaces the body on the existing player.
		// Rebind matching tracks in place. A full-body idle would mask both
		// the legs and torso even after they resume their own animations.
		idAnimator::modelPose_t pose;
		player.GetAnimator( )->CaptureModelPose( pose );
		jkxSaberMoveController::InvalidateHeldPose( player );
		player.SetModel( name );
		player.GetAnimator( )->RestoreModelPose( pose );
	}
	player.ApplyCharacterSkin( );
	selection.SavePreferences( );
	return true;
}

void characterSelection_t::SavePreferences( ) const {
	charModel.SetString( model );
	charHead.SetString( head );
	charTorso.SetString( torso );
	charLegs.SetString( legs );
	charRed.SetInteger( int( color.x ) );
	charGreen.SetInteger( int( color.y ) );
	charBlue.SetInteger( int( color.z ) );
}

// The front end has no idPlayer. Keep the draft in the retained document,
// separate from an active save, and resolve it against the same skin feeders
// as UI_UpdateCharacter before publishing the new campaign cvars.
static bool CreationSpecies( characterMenuJK3MP_t &draft, const idDict &page, int index, bool opening ) {
	characterSelection_t current;
	idStr				 parts;
	if ( opening ) {
		current.FromCvars( );
		for ( int i = 0; i < page.GetInt( "speciescount" ); ++i ) {
			if ( !current.model.Icmp( page.GetString( va( "species%d", i ) ) ) ) {
				index		= i;
				draft.color = current.color;
				parts		= current.model + "/" + current.head + "|" + current.torso + "|" + current.legs;
				break;
			}
		}
	}
	return draft.SelectSpecies( page, index, parts );
}

static void PublishCreation( idUserInterface &gui, const idDict &page, const characterMenuJK3MP_t &draft, int first ) {
	gui.SetStateInt( "jk.family", draft.species );
	gui.SetStateInt( "jk.tab", draft.tab );
	gui.SetStateInt( "jk.first", first );
	// Item_ListBox_Paint reserves the two arrow widths, the thumb and
	// the border. A four-cell row has no scroll controls until it overflows.
	const int overflow = draft.count[ draft.tab ] - 4;
	gui.SetStateBool( "jk.scrollable", overflow > 0 );
	gui.SetStateInt( "jk.thumb", overflow > 0 ? Min( 288, 47 + 242 * first / overflow ) : 47 );
	gui.SetStateString( "jk.skin", draft.Skin( ) );
	gui.SetStateString( "jk.body", draft.family + "_model" );
	gui.SetStateString( "jk.species",
						common->GetLocalizedString( page.GetString( va( "species%d_text", draft.species ) ) ) );
	for ( int i = 0; i < 4; ++i ) {
		gui.SetStateInt( va( "jk.chosen%d", i ), draft.selected[ i ] );
		const char *choice = draft.Choice( draft.tab, first + i );
		const idStr image  = *choice ? "q4-decl/jk3/portraits/" + draft.family + "/" + choice : idStr( );
		gui.SetStateString( va( "jk.part%d", i ), image );
	}
	for ( int i = 0; i < 3; ++i ) {
		gui.SetStateFloat( va( "jk.tint%d", i ), draft.color[ i ] / 255.0f );
	}
	for ( int i = 0; i < 9; ++i ) {
		const idStr material = page.GetString( va( "swatch_%s_%d", draft.family.c_str( ), i ) );
		gui.SetStateString( va( "jk.swatch%d", i ), material.IsEmpty( ) ? "" : va( "q4-decl/%s", material.c_str( ) ) );
	}
}

void CampaignCreationJK3( idUserInterface &gui ) {
	const idDict *page = gameLocal.FindEntityDefDict( "jk3/hud/character", false );
	if ( !page || page->GetInt( "speciescount" ) <= 0 ) {
		gameLocal.Warning( "Missing Academy character menu" );
		return;
	}
	const idDict &state	  = gui.State( );
	const int	  stage	  = state.GetInt( "jk.stage" );
	const idStr	  action  = state.GetString( "jk.action" );
	const int	  option  = state.GetInt( "jk.option" );
	const bool	  opening = stage == 0;
	const int	  count	  = page->GetInt( "speciescount" );
	int			  species = opening ? 0 : state.GetInt( "jk.family" );
	const bool	  cycle	  = stage == 1 && action == "species";
	if ( cycle && species >= 0 && species < count ) {
		// Academy Item_Multi_HandleKey walks backward on the secondary mouse button.
		species = option < 0 ? ( species == 0 ? count - 1 : species - 1 ) : ( species + 1 ) % count;
	}
	characterMenuJK3MP_t draft;
	if ( species < 0 || species >= count || !CreationSpecies( draft, *page, species, opening ) ) {
		gameLocal.Warning( "Invalid Academy character family" );
		return;
	}
	draft.tab = opening ? 1 : state.GetInt( "jk.tab" );
	if ( stage == 1 && action == "tab" ) {
		draft.tab = option;
	}
	if ( draft.tab < 0 || draft.tab > 2 ) {
		return;
	}
	int first = opening || cycle || action == "tab" ? 0 : state.GetInt( "jk.first" );
	if ( !opening && !cycle ) {
		for ( int i = 0; i < 4; ++i ) {
			const int selected = state.GetInt( va( "jk.chosen%d", i ) );
			if ( selected < 0 || selected >= draft.count[ i ] ) {
				return;
			}
			draft.selected[ i ] = selected;
		}
		// Keep a custom playerTint even when no palette swatch matches it.
		for ( int i = 0; i < 3; ++i ) {
			draft.color[ i ] =
				idMath::ClampInt( 0, 255, idMath::Ftoi( state.GetFloat( va( "jk.tint%d", i ) ) * 255.0f + .5f ) );
		}
	}
	if ( opening || action == "tab" ) {
		first = Max( 0, draft.selected[ draft.tab ] - 3 );
	}
	if ( stage == 1 && action == "scroll" ) {
		first += option;
	}
	first = idMath::ClampInt( 0, Max( 0, draft.count[ draft.tab ] - 4 ), first );
	if ( stage == 1 && action == "part" && option >= 0 && option < 4 && first + option < draft.count[ draft.tab ] ) {
		draft.selected[ draft.tab ] = first + option;
	}
	if ( stage == 1 && action == "tint" && option >= 0 && option < draft.count[ 3 ] ) {
		draft.selected[ 3 ] = option;
		draft.color			= draft.profile->GetVector( va( "tint_%d", option ) );
	}
	if ( !declManager->FindSkin( draft.Skin( ), false ) ) {
		return;
	}
	if ( opening || ( stage == 1 && action != "next" ) || ( stage == 2 && action == "back" ) ) {
		PublishCreation( gui, *page, draft, first );
		gui.SetStateInt( "jk.stage", 1 );
		return;
	}
	// The initial saber.menu offers a single hilt and the five light-side
	// colors. The later reward menus own staff, dual and style selection.
	campaignSaberMenu_t saber = { };
	if ( stage == 1 ) {
		saber.ResetHiltPreferences( );
		for ( int i = 0; i < 5; ++i ) {
			saber.color[ 0 ] = i;
			if ( !idStr::Icmp( saber.Color( 0 ), cvarSystem->GetCVarString( "g_saber_color" ) ) ) {
				break;
			}
		}
	} else if ( stage == 2 ) {
		saber.hilt[ 0 ]	 = state.GetInt( "jk.hilt" );
		saber.color[ 0 ] = state.GetInt( "jk.blade" );
		if ( action == "hilt" ) {
			saber.hilt[ 0 ] = ( saber.hilt[ 0 ] + ( option < 0 ? 8 : 1 ) ) % 9;
		} else if ( action == "blade" ) {
			saber.color[ 0 ] = option;
		}
	} else {
		return;
	}
	if ( saber.hilt[ 0 ] < 0 || saber.hilt[ 0 ] >= 9 || saber.color[ 0 ] < 0 || saber.color[ 0 ] >= 5 ) {
		return;
	}
	const idStr	  hilt = saber.Hilt( 0 );
	const idDict *def  = gameLocal.FindEntityDefDict( "jk3_saber_" + hilt, false );
	if ( !def || !*def->GetString( "hilt" ) ) {
		gameLocal.Warning( "Missing Academy hilt %s", hilt.c_str( ) );
		return;
	}
	// saber.menu saves the draft on Escape. Its clickable Back button skips updatesabercvars.
	if ( stage == 2 && action == "escape" ) {
		saber.SavePreferences( );
		PublishCreation( gui, *page, draft, first );
		gui.SetStateInt( "jk.stage", 1 );
		return;
	}
	if ( stage == 2 && action == "begin" ) {
		characterSelection_t choice;
		choice.model = draft.family;
		choice.head	 = draft.Choice( 0, draft.selected[ 0 ] );
		choice.torso = draft.Choice( 1, draft.selected[ 1 ] );
		choice.legs	 = draft.Choice( 2, draft.selected[ 2 ] );
		choice.color = draft.color;
		if ( !choice.Resolve( ) ) {
			gameLocal.Warning( "Invalid campaign skin %s", choice.SkinName( ).c_str( ) );
			return;
		}
		choice.SavePreferences( );
		charSound.SetString( choice.voice );
		charSex.SetString( choice.sex );
		saber.SavePreferences( );
		gui.SetStateBool( "jk.ready", true );
		return;
	}
	gui.SetStateInt( "jk.hilt", saber.hilt[ 0 ] );
	gui.SetStateString( "jk.hiltModel", def->GetString( "hilt" ) );
	gui.SetStateString( "jk.hiltName", common->GetLocalizedString( va( "#str_%d", 91200510 + saber.hilt[ 0 ] ) ) );
	gui.SetStateInt( "jk.blade", saber.color[ 0 ] );
	gui.SetStateInt( "jk.stage", 2 );
}

static const idDict *CharacterProfile( const idStr &model ) {
	return ValidPart( model ) ? gameLocal.FindEntityDefDict( "appearance_" + model, false ) : NULL;
}

static void CharacterSpecies( idStrList &names ) {
	const int count = declManager->GetNumDecls( DECL_ENTITYDEF );
	for ( int i = 0; i < count; ++i ) {
		const idDecl *decl = declManager->DeclByIndex( DECL_ENTITYDEF, i, false );
		if ( !decl || decl->IsImplicit( ) || idStr::Icmpn( decl->GetName( ), "appearance_", 11 ) ) {
			continue;
		}
		const idStr	  model	  = decl->GetName( ) + 11;
		const idDict *profile = CharacterProfile( model );
		if ( profile && profile->FindKey( "head_0" ) && profile->FindKey( "torso_0" ) &&
			 profile->FindKey( "lower_0" ) && profile->FindKey( "tint_0" ) ) {
			names.Append( model );
		}
	}
	names.Sort( );
}

// Expose the converted UI feeders through the existing character commands.
// Enumeration and failed choices must not change userinfo or the live pose.
static bool CharacterChoice( idPlayer &player, const idCmdArgs &args, bool tint ) {
	const char *action = args.Argv( 1 );
	const bool	list   = !idStr::Icmp( action, "list" );
	const bool	select = !idStr::Icmp( action, "select" );
	const int	step   = !idStr::Icmp( action, "next" ) ? 1 : !idStr::Icmp( action, "prev" ) ? -1 : 0;
	if ( !list && !select && !step ) {
		return false;
	}
	const int expected = ( tint ? 2 : 3 ) + ( select ? 1 : 0 );
	if ( args.Argc( ) != expected && !( !tint && !select && args.Argc( ) == 2 ) ) {
		return true;
	}
	const char			*field	 = tint ? "tint" : args.Argc( ) == 2 ? "species" : args.Argv( 2 );
	const bool			 species = !idStr::Icmp( field, "species" );
	characterSelection_t draft;
	draft.Read( player.spawnArgs );
	idStr	   *part   = NULL;
	const char *prefix = NULL;
	if ( species ) {
		part = &draft.model;
	} else if ( tint ) {
		prefix = "tint";
	} else if ( !idStr::Icmp( field, "head" ) ) {
		part   = &draft.head;
		prefix = "head";
	} else if ( !idStr::Icmp( field, "torso" ) ) {
		part   = &draft.torso;
		prefix = "torso";
	} else if ( !idStr::Icmp( field, "legs" ) ) {
		part   = &draft.legs;
		prefix = "lower";
	} else {
		return true;
	}

	idStrList	  choices;
	const idDict *profile = CharacterProfile( draft.model );
	if ( species ) {
		CharacterSpecies( choices );
	} else if ( profile ) {
		for ( int i = 0; i < profile->GetNumKeyVals( ); ++i ) {
			const char *choice = profile->GetString( va( "%s_%d", prefix, i ) );
			if ( !*choice ) {
				break;
			}
			choices.Append( choice );
		}
	}
	int			current = -1;
	const idStr value	= tint ? draft.color.ToString( 0 ) : part->c_str( );
	for ( int i = 0; i < choices.Num( ); ++i ) {
		if ( !choices[ i ].Icmp( value ) && current < 0 ) {
			current = i;
		}
		if ( list ) {
			gameLocal.Printf( "%s %s %d %s%s\n", args.Argv( 0 ), field, i, choices[ i ].c_str( ),
							  i == current ? " *" : "" );
		}
	}
	if ( list ) {
		return true;
	}
	int index = -1;
	if ( select ) {
		const idStr row = args.Argv( expected - 1 );
		if ( row.IsEmpty( ) || row.Length( ) > 5 ) {
			return true;
		}
		for ( int i = 0; i < row.Length( ); ++i ) {
			if ( !idStr::CharIsNumeric( row[ i ] ) ) {
				return true;
			}
		}
		index = atoi( row );
	}
	index = CharacterChoiceIndexJK3SP( choices.Num( ), current, step, index );
	if ( index < 0 || index == current ) {
		return true;
	}
	if ( part ) {
		*part = choices[ index ];
	}
	if ( species ) {
		// UI_UpdateCharacter resets all four lists on a species change.
		// Part names and even the first palette color differ between families.
		profile = CharacterProfile( draft.model );
		if ( !profile ) {
			return true;
		}
		draft.head	= profile->GetString( "head_0" );
		draft.torso = profile->GetString( "torso_0" );
		draft.legs	= profile->GetString( "lower_0" );
	}
	if ( species || tint ) {
		if ( !profile || !profile->GetVector( va( "tint_%d", species ? 0 : index ), "", draft.color ) ) {
			return true;
		}
		for ( int i = 0; i < 3; ++i ) {
			if ( !( draft.color[ i ] >= 0 && draft.color[ i ] <= 255 ) ) {
				return true;
			}
		}
	}
	ChangePlayerModel( player, draft );
	return true;
}

void PlayerModel( const idCmdArgs &args ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player || !UsesAcademyCharacter( *player ) || CharacterChoice( *player, args, false ) ) {
		return;
	}
	characterSelection_t selection;
	selection.FromCvars( );
	if ( args.Argc( ) == 5 ) {
		selection.model = args.Argv( 1 );
		selection.head	= args.Argv( 2 );
		selection.torso = args.Argv( 3 );
		selection.legs	= args.Argv( 4 );
	} else if ( args.Argc( ) != 2 || idStr::Icmp( args.Argv( 1 ), "player" ) ) {
		selection.Read( player->spawnArgs );
		gameLocal.Printf( "playerModel %s %s %s %s\n", selection.model.c_str( ), selection.head.c_str( ),
						  selection.torso.c_str( ), selection.legs.c_str( ) );
		return;
	}
	ChangePlayerModel( *player, selection );
}

void PlayerTint( const idCmdArgs &args ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player || !UsesAcademyCharacter( *player ) || CharacterChoice( *player, args, true ) ) {
		return;
	}
	characterSelection_t selection;
	selection.Read( player->spawnArgs );
	if ( args.Argc( ) != 4 ) {
		gameLocal.Printf( "playerTint %s\n", selection.color.ToString( 0 ) );
		return;
	}
	for ( int i = 0; i < 3; ++i ) {
		const idStr value = args.Argv( i + 1 );
		if ( value.IsEmpty( ) || value.Length( ) > 3 ) {
			return;
		}
		for ( int j = 0; j < value.Length( ); ++j ) {
			if ( !idStr::CharIsNumeric( value[ j ] ) ) {
				return;
			}
		}
		selection.color[ i ] = idMath::ClampInt( 0, 255, atoi( value ) );
	}
	ChangePlayerModel( *player, selection );
}

idStr characterSelection_t::SkinName( ) const {
	return "jk3/" + model + "/" + head + "_" + torso + "_" + legs;
}

static bool HasPlayerBindings( const idDeclModelDef &model ) {
	// Academy identifies shared bolts from the GLA, independently of skin
	// names. Verify the converted channels before replacing a live rig.
	const char *const required[] = { "pelvis", "thoracic", "cervical", "cranium", "rhang_tag_bone", "lhang_tag_bone" };
	for ( const char *joint : required ) {
		if ( !model.FindJoint( joint ) ) {
			return false;
		}
	}
	const jointInfo_t *legs	 = model.FindJoint( "origin" );
	const jointInfo_t *torso = model.FindJoint( "lower_lumbar" );
	const jointInfo_t *jaw	 = model.FindJoint( "jaw" );
	if ( !legs || legs->channel != ANIMCHANNEL_LEGS || !torso || torso->channel != ANIMCHANNEL_TORSO || !jaw ||
		 jaw->channel != ANIMCHANNEL_HEAD ) {
		return false;
	}
	const char *const clips[] = { "ik_pose",	"walk",		  "run",		"death",
								  "FACE_TALK1", "FACE_TALK2", "FACE_TALK3", "FACE_TALK4" };
	for ( const char *clip : clips ) {
		if ( !model.GetSpecificAnim( clip ) ) {
			return false;
		}
	}
	return true;
}

bool characterSelection_t::Resolve( const char *cinematicPrefix ) {
	if ( !ValidPart( model ) || !ValidPart( head ) || !ValidPart( torso ) || !ValidPart( legs ) ) {
		return false;
	}
	const idDict *profile = CharacterProfile( model );
	if ( !profile || !declManager->FindSkin( SkinName( ), false ) ) {
		return false;
	}
	voice = profile->GetString( "voice" );
	sex	  = profile->GetString( "sex" );
	const idDeclModelDef *body = NULL;
	for ( int i = 0; i < 2; ++i ) {
		const idStr			  role = ( i ? cinematicPrefix : "" ) + model + "_model";
		const idDeclModelDef *def =
			static_cast<const idDeclModelDef *>( declManager->FindType( DECL_MODELDEF, role, false ) );
		if ( !def || !def->ModelHandle( ) || def->ModelHandle( )->IsDefaultModel( ) || !def->GetAnim( "idle" ) ) {
			return false;
		}
		if ( !HasPlayerBindings( *def ) || ( body && body->ModelHandle( ) != def->ModelHandle( ) ) ) {
			gameLocal.Warning( "Incompatible Academy player bindings on %s", role.c_str( ) );
			return false;
		}
		body = def;
	}
	return !voice.IsEmpty( ) && !sex.IsEmpty( );
}
}
