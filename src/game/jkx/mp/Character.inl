// Copyright (C) 2026 JKX
// ClientUserinfoChanged and SetupGameGhoul2Model. Network userinfo
// names a retail model, never a declaration or file supplied by the client.
#include "../gamesys/Character.h"
#include "Character.h"
#include "ai/Bot.h"
#include "../jk3mp/Siege.h"

#include "ArenaVoice.h"
#include "../entity/SpeakerPolicy.h"

// CG_LoadCISounds registers the active character's mode-specific cues.
// They have no snd_ keys of their own and follow the selected voice, even
// after a deferred model replacement. Missing Duel variants remain silent.
static void RegisterPlayerVoiceMP( idDict &args, const idDict &voice ) {
	const idKeyValue *cue = NULL;
	while ( ( cue = voice.MatchPrefix( "snd_", cue ) ) != NULL ) {
		args.Set( cue->GetKey( ), cue->GetValue( ) );
	}
	const bool academy	= gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const bool duel		= gameLocal.gameType == GAME_DUEL;
	const bool team		= gameLocal.IsTeamGame( );
	const bool duelBank = jkx::SpeakerVoiceBank( academy, true, true, duel, team );
	if ( !duelBank && !jkx::SpeakerVoiceBank( academy, true, false, duel, team ) ) {
		return;
	}
	idStr bank = voice.GetString( "snd_death" );
	if ( bank.Last( '/' ) <= 0 ) {
		return;
	}
	bank.StripFilename( );
	if ( duelBank ) {
		const char *const groups[] = { "anger", "victory", "taunt", "deflect", "gloat" };
		for ( const char *group : groups ) {
			for ( int i = 1; i <= 3; ++i ) {
				declManager->FindSound( va( "%s/%s%d", bank.c_str( ), group, i ), false );
			}
		}
	} else {
		for ( const char *command : jkx::academyVoice ) {
			declManager->FindSound( va( "%s/%s", bank.c_str( ), command ), false );
		}
	}
}

static idCVar cg_deferPlayers( "cg_deferPlayers", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							   "Defer cold remote model changes until the scoreboard or loaddeferred" );
static idCVar cg_forceModel( "cg_forceModel", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							 "Display arena players with one model on a remote client" );

static idCVar		 modelMP( "model", "kyle", CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO, "Multiplayer model" );
static idCVar		 teamModelMP( "team_model", "kyle", CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO,
								  "Outcast multiplayer team model" );
static constexpr int tintFlagsMP = CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO | CVAR_INTEGER;
static idCVar		 redMP( "char_color_red", "255", tintFlagsMP, "Academy multiplayer red", 0, 255 );
static idCVar		 greenMP( "char_color_green", "255", tintFlagsMP, "Academy multiplayer green", 0, 255 );
static idCVar		 blueMP( "char_color_blue", "255", tintFlagsMP, "Academy multiplayer blue", 0, 255 );

static const char *ForcedPlayerModelMP( ) {
	return jkx::ForcedModelMP( gameLocal.GameVariant( ), gameLocal.isClient, gameLocal.isServer,
							   cg_forceModel.GetBool( ), gameLocal.IsTeamGame( ), modelMP.GetString( ) );
}

static idVec3 PlayerTintJK3MP( const idDict &info, const char *teamSkin ) {
	// BG_ValidateSkinForTeam keeps all three Jedi parts and changes the tint instead.
	if ( teamSkin ) {
		return !idStr::Icmp( teamSkin, "red" ) ? idVec3( 1, 0, 0 ) : idVec3( 0, 0, 1 );
	}
	const int red	= idMath::ClampInt( 0, 255, info.GetInt( "char_color_red", "255" ) );
	const int green = idMath::ClampInt( 0, 255, info.GetInt( "char_color_green", "255" ) );
	const int blue	= idMath::ClampInt( 0, 255, info.GetInt( "char_color_blue", "255" ) );
	// ClientUserinfoChanged rejects excessively dark player colors.
	if ( red + green + blue < 100 ) {
		return idVec3( 1, 1, 1 );
	}
	return idVec3( red, green, blue ) / 255.0f;
}

static bool PlayerAppearanceJK3MP( const idDict &info, const char *modelRequest, const char *teamSkin, idStr &name,
								   idStr &voiceName, idStr &skinName, idVec3 &tint ) {
	const idDict *choices = gameLocal.FindEntityDefDict( "jk3mp_appearances", false );
	idStr		  request = modelRequest;
	if ( !choices || request.IsEmpty( ) || request.Length( ) >= 64 ) {
		return false;
	}
	request.ToLower( );
	const int	slash	   = request.Find( '/' );
	const idStr family	   = slash < 0 ? request : request.Left( slash );
	idStr		part	   = slash < 0 ? "default" : request.c_str( ) + slash + 1;
	if ( part == "menu" ) {
		return false;
	}
	const char *partsModel = choices->GetString( family + "/parts" );
	if ( *partsModel ) {
		if ( !part.Icmpn( "head_", 5 ) && part.Find( "|torso_" ) >= 0 && part.Find( "|lower_" ) >= 0 &&
			 strspn( part, "abcdefghijklmnopqrstuvwxyz0123456789_|" ) == size_t( part.Length( ) ) &&
			 part.Find( '|', part.Find( '|' ) + 1 ) == part.Last( '|' ) ) {
			part.Replace( "|", "_" );
			skinName = "jk3/" + family + "/" + part;
		} else {
			skinName = "jk3/" + family + "/model_default_model_default_model_default";
		}
		name = partsModel;
		tint = PlayerTintJK3MP( info, teamSkin );
	} else {
		const char *model = choices->GetString( family + "/" + part );
		if ( !*model ) {
			model = choices->GetString( family + "/default" );
		}
		if ( !*model ) {
			return false;
		}
		// The alternate skin's team meshes may belong to a roster profile.
		name = teamSkin ? "mp3bot_" + family + "_" + teamSkin + "_model" : idStr( model );
	}
	voiceName = "voice_player_bot_jk3_human_" + family;
	return true;
}

static idStr PlayerBodyMP( const char *request, const char *&skin ) {
	const bool	academy	 = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const char *fallback = academy ? "Kyle Katarn" : "Kyle";
	idStr	  model = request;
	const int slash = model.Find( '/' );
	if ( slash >= 0 && ( academy || idStr::Icmp( request + slash, "/default_mp" ) ) ) {
		const char *suffix = model.c_str( ) + slash;
		if ( !idStr::Icmp( suffix, "/red" ) ) {
			skin = "red";
		} else if ( !idStr::Icmp( suffix, "/blue" ) ) {
			skin = "blue";
		} else if ( ( !academy && idStr::Icmp( suffix, "/default" ) ) || !idStr::Icmp( suffix, "/menu" ) ) {
			return jkxBot::PlayerDefinition( fallback );
		}
		model.CapLength( slash );
	}
	const idDict *roster = gameLocal.FindEntityDefDict( academy ? "jk3mp_roster" : "jk2mp_roster", false );
	if ( roster ) {
		// Morgan's Outcast roster key includes the menu skin. Team colors
		// still select that character's model directory and voice profile.
		const idStr alternate = model + "/default_mp";
		for ( int i = 0; i < roster->GetInt( "count" ); ++i ) {
			const char	 *name	  = roster->GetString( va( "bot%d", i ) );
			const idDict *profile = jkxBot::FindProfile( name );
			if ( !profile ) {
				continue;
			}
			const char *candidate = profile->GetString( "bot_model" );
			if ( !model.Icmp( candidate ) || ( !academy && !alternate.Icmp( candidate ) ) ) {
				return jkxBot::PlayerDefinition( name );
			}
		}
	}
	skin = NULL;
	return jkxBot::PlayerDefinition( fallback );
}

static const idDeclModelDef *PlayerRigMP( const idDeclModelDef &current, const char *name, bool academy ) {
	const idDeclModelDef *next =
		static_cast<const idDeclModelDef *>( declManager->FindType( DECL_MODELDEF, name, false ) );
	if ( !next || !next->ModelHandle( ) || current.NumJoints( ) != next->NumJoints( ) ||
		 jkx::IncompatibleJoint( current, *next ) >= 0 ) {
		return NULL;
	}
	// CG_RegisterClientModelname needs both hands and the lumbar footstep
	// reference. Outcast's exported rig has a left hand but no second hilt tag.
	const char *bones[] = { "model_root",
							"upper_lumbar",
							"cranium",
							"Motion",
							"lower_lumbar",
							"rhang_tag_bone",
							academy ? "lhang_tag_bone" : "lhand" };
	for ( const char *bone : bones ) {
		if ( !next->FindJoint( bone ) ) {
			gameLocal.Warning( "Multiplayer model %s lacks %s", name, bone );
			return NULL;
		}
	}
	// Check the converted player's actual clips. GetAnim(name) can consume
	// a random draw when several aliases share a name.
	const char *clips[] = { "BOTH_STAND1", "BOTH_STAND2",	"BOTH_RUN1",
							"BOTH_WALK1",  "BOTH_A1_T__B_", academy ? "death" : "BOTH_DEATH1" };
	for ( const char *clip : clips ) {
		if ( !next->GetAnim( next->GetSpecificAnim( clip ) ) ) {
			gameLocal.Warning( "Multiplayer model %s lacks %s", name, clip );
			return NULL;
		}
	}
	return next;
}

// FindType and FindSkin parse on first use. Check residency without triggering the load.
static bool ResidentModelMP( const char *name, const idStr &skin ) {
	const idDeclModelDef *model =
		static_cast<const idDeclModelDef *>( declManager->FindDeclWithoutParsing( DECL_MODELDEF, name, false ) );
	if ( !model || model->GetState( ) != DS_PARSED || !model->ModelHandle( ) || !model->ModelHandle( )->IsLoaded( ) ) {
		return false;
	}
	if ( skin.IsEmpty( ) ) {
		return true;
	}
	const idDecl *parts = declManager->FindDeclWithoutParsing( DECL_SKIN, skin, false );
	return parts && parts->GetState( ) == DS_PARSED;
}

void jkxMultiplayerPlayer::LoadDeferredAfterAddBot( const char *name ) {
	if ( gameLocal.GameState( ) != GAMESTATE_ACTIVE ||
		 !jkx::DeferredBotLoadMP( gameLocal.isListenServer, bot_enable.GetBool( ), name, gameLocal.time ) ) {
		return;
	}
	// Raven broadcasts loaddefered after the command, even when G_AddBot
	// failed. The listen host binds immediately. Other clients can still
	// have cold player models queued, independent of the requested bot.
	idPlayer *host = gameLocal.GetLocalPlayer( );
	if ( host && host->IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer *>( host )->ServerSendEvent( EVENT_LOAD_DEFERRED, NULL, false, -1 );
	}
}

void jkxMultiplayerPlayer::LoadDeferredPlayers( ) {
	// CG_LoadDeferredPlayers only queues work. Never change a model during a draw.
	if ( !gameLocal.isClient || gameLocal.isServer ) {
		return;
	}
	idPlayer *local = gameLocal.GetLocalPlayer( );
	if ( local && local->IsType( jkxMultiplayerPlayer::Type ) ) {
		static_cast<jkxMultiplayerPlayer *>( local )->deferredLoad.pending = true;
	}
}

void jkxMultiplayerPlayer::ActualLoadDeferredPlayers( ) {
	if ( !deferredLoad.Consume( gameLocal.isNewFrame ) ) {
		return;
	}
	// Outcast scans at CG_Player, Academy before drawing the frame.
	// Native prediction owns pose transfer and retains stale/AF guards.
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *actor = gameLocal.GetClientByNum( i );
		if ( actor && actor->IsType( jkxMultiplayerPlayer::Type ) ) {
			jkxMultiplayerPlayer *player = static_cast<jkxMultiplayerPlayer *>( actor );
			player->queuedModel			 = player->deferredModel;
		}
	}
}

void jkxMultiplayerPlayer::ScoreboardFrame( bool visible ) {
	if ( gameLocal.isClient && !gameLocal.isServer ) {
		deferredLoad.Scoreboard( visible );
	}
}

static void RestoreClientModelMP( jkxMultiplayerPlayer &player ) {
	jkxSeveredLimb::Reattach( player );
	if ( player.GetGameTitle( ) == jkx::GAME_JK3 ) {
		// Academy rcg/ircg restores the original body and weapon after copying
		// the corpse. Our player owns both the body and head decal surfaces.
		jkxSaberMoveController::InvalidateHeldPose( player );
		const int handle = player.GetModelDefHandle( );
		if ( gameRenderWorld && handle >= 0 ) {
			gameRenderWorld->RemoveDecals( handle );
		}
	}
}

void jkxMultiplayerPlayer::SetupGameModelMP( bool forceReload, bool loadNow ) {
	// Re-resolve the current userinfo at the safe point. A newer choice replaces
	// the previous one, and reconnects never inherit a slot-indexed request.
	const bool alreadyQueued		 = queuedModel;
	const bool wasDeferred			 = deferredModel;
	deferredModel					 = false;
	queuedModel						 = false;
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	const bool				 academy = variant == jkx::gameVariant_t::JK3MP;
	if ( !academy && variant != jkx::gameVariant_t::JK2MP ) {
		return;
	}
	const char *identity  = GetEntityDefName( );
	const bool	academyBot = !idStr::Icmpn( identity, "player_bot_jk3_", 15 );
	const bool	rosterBot  = !idStr::Icmpn( identity, "player_bot_", 11 ) && academyBot == academy;
	if ( !rosterBot && idStr::Icmp( identity, jkx::MultiplayerPlayerDefinition( variant ) ) ) {
		return;
	}
	const idDict		 *info	  = GetUserInfo( );
	const idDeclModelDef *current = GetAnimator( )->ModelDef( );
	if ( ( !info && !rosterBot ) || !current ) {
		return;
	}
	const bool	wasForced	  = !forcedModelRequest.IsEmpty( );
	const char *forcedRequest = ForcedPlayerModelMP( );
	// A userinfo update can arrive before the first frame after a cvar
	// change. Consume the forced replacement immediately in either order.
	loadNow				  = loadNow || forcedModelRequest.Icmp( forcedRequest ) != 0;
	requestedModelTeam	  = team;
	forcedModelRequest	  = forcedRequest;
	const bool	forced	  = !forcedModelRequest.IsEmpty( );
	const bool	siege	  = academy && jkx::SiegeJK3MP( );
	const char *key		  = !academy && gameLocal.IsTeamGame( ) ? "team_model" : "model";
	idStr		request	  = forced ? forcedModelRequest.c_str( ) : info ? info->GetString( key, "kyle" ) : "kyle";
	// Academy keeps the subject's team skin when substituting a family.
	// The normal appearance lookup validates parts and applies the team tint.
	if ( forced && academy && gameLocal.IsTeamGame( ) && info ) {
		const char *suffix = strchr( info->GetString( key ), '/' );
		if ( suffix ) {
			const int slash = request.Find( '/' );
			if ( slash >= 0 ) {
				request.CapLength( slash );
			}
			request += suffix;
		}
	}
	// CG_NewClientInfo applies the approved class after cg_forceModel.
	// The requested class in userinfo may still be waiting for respawn.
	const char *classModel = spawnArgs.GetString( "siege_model" );
	const char *classSkin  = spawnArgs.GetString( "siege_skin" );
	const bool	classBody  = siege && !spectating && ( *classModel || *classSkin );
	if ( classBody ) {
		const int	slash  = request.Find( '/' );
		const idStr family = *classModel ? idStr( classModel ) : slash < 0 ? request : request.Left( slash );
		const idStr suffix = *classSkin ? classSkin : slash < 0 ? "default" : request.c_str( ) + slash + 1;
		request			   = family + "/" + suffix;
		request.ToLower( );
	}
	const bool	useRoster = rosterBot && !forced && !classBody;
	const char *teamSkin = NULL;
	// CG_RegisterClientModelname and BG_ValidateSkinForTeam override the requested skin.
	if ( jkx::TeamAppearanceMP( gameLocal.gameType == GAME_TDM || gameLocal.gameType == GAME_CTF, academy, siege,
								gameLocal.serverInfo.GetBool( "g_jediVmerc" ) ) ) {
		if ( team == TEAM_MARINE ) {
			teamSkin = "red";
		} else if ( team == TEAM_STROGG ) {
			teamSkin = "blue";
		}
	}
	const bool remote	= gameLocal.isClient && !gameLocal.isServer && !IsLocalClient( ) && !IsSpectatedClient( ) &&
						  entityNumber != gameLocal.GetDemoFollowClient( );
	const bool teams	= gameLocal.IsTeamGame( );
	const bool canDefer = !loadNow && !rosterBot && health > 0 && !spectating && cg_deferPlayers.GetBool( ) &&
						  gameLocal.GameState( ) == GAMESTATE_ACTIVE && !cvarSystem->GetCVarBool( "com_makingBuild" ) &&
						  jkx::MayDeferModelMP( remote, forceReload, siege, !teams || teamSkin );
	idStr	   name;
	idStr	   voiceName;
	idStr	   skinName;
	idVec3	   tint( 1, 1, 1 );
	const bool appearance =
		!useRoster && academy &&
		PlayerAppearanceJK3MP( info ? *info : spawnArgs, request, teamSkin, name, voiceName, skinName, tint );
	jkxMultiplayerPlayer *donor = NULL;
	if ( canDefer ) {
		// CG_SetDeferredClientInfo can select this slot's previous appearance.
		// Team meshes bake the color in. Modular Jedi keep a separate parts skin.
		const char *requestedSkin = skinName.c_str( ) + ( skinName.Last( '/' ) + 1 );
		for ( int i = 0; i < gameLocal.numClients; ++i ) {
			idPlayer *actor = gameLocal.GetClientByNum( i );
			if ( !actor || !actor->IsType( jkxMultiplayerPlayer::Type ) ) {
				continue;
			}
			jkxMultiplayerPlayer *candidate = static_cast<jkxMultiplayerPlayer *>( actor );
			const bool			  pending	= candidate == this ? wasDeferred : candidate->deferredModel;
			// Compare the skin name, not the model family in its declaration path.
			const char *skin	 = candidate->spawnArgs.GetString( "skin" );
			const char *slash	 = strrchr( skin, '/' );
			const bool	sameSkin = !idStr::Icmp( requestedSkin, slash ? slash + 1 : skin );
			if ( candidate->modelVoiceDef.IsEmpty( ) || !candidate->GetAnimator( )->ModelDef( ) ||
				 !jkx::DeferredDonorMP( academy, teams, pending,
										candidate->team == team && candidate->modelTeam == team, sameSkin ) ) {
				continue;
			}
			donor = candidate;
			break;
		}
	}
	if ( !appearance ) {
		const char *skin = NULL;
		const idStr body = useRoster ? idStr( identity ) : PlayerBodyMP( request, skin );
		// An entityDef parse itself precaches its model and would defeat postponement.
		const idDeclEntityDef *cached =
			static_cast<const idDeclEntityDef *>( declManager->FindDeclWithoutParsing( DECL_ENTITYDEF, body, false ) );
		if ( !donor || ( cached && cached->GetState( ) == DS_PARSED ) ) {
			const idDict *definition = gameLocal.FindEntityDefDict( body, false );
			if ( !definition ) {
				return;
			}
			name = definition->GetString( "model" );
		}
		if ( !name.IsEmpty( ) && ( teamSkin || skin ) ) {
			name.StripTrailing( "_default_mp_model" );
			name.StripTrailing( "_default_model" );
			name += "_";
			name += teamSkin ? teamSkin : skin;
			name += "_model";
		}
		voiceName = "voice_" + body;
	}
	if ( classBody ) {
		// Class-only meshes retain the resolved family's voice, including
		// the fixed Siege versions of normally modular Jedi.
		const idDict *classes = gameLocal.FindEntityDefDict( "jk3mp_siege_appearances", false );
		const char	 *mesh	  = classes ? classes->GetString( request ) : "";
		if ( *mesh ) {
			name = mesh;
			skinName.Clear( );
			tint.Set( 1, 1, 1 );
		}
	}
	if ( donor && ( name.IsEmpty( ) || !ResidentModelMP( name, skinName ) ) ) {
		deferredModel = true;
		queuedModel	  = alreadyQueued;
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_MODEL_DEFER slot=%d current=%s donor=%d\n", entityNumber, current->GetName( ),
							  donor->entityNumber );
		}
		// Copy only identities, never another client's animator, weapon or
		// transient power-up skin. Reuse this actor's ordinary pose transfer.
		name	  = donor->GetAnimator( )->ModelDef( )->GetName( );
		voiceName = donor->modelVoiceDef;
		if ( academy ) {
			skinName = donor->spawnArgs.GetString( "skin" );
			tint	 = skinName.IsEmpty( ) ? idVec3( 1, 1, 1 ) : PlayerTintJK3MP( *info, teamSkin );
		}
	}
	if ( loadNow && d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_MODEL_LOAD slot=%d\n", entityNumber );
	}
	const idDeclSkin *parts = NULL;
	if ( !skinName.IsEmpty( ) ) {
		parts = declManager->FindSkin( skinName, false );
		if ( !parts ) {
			// CG_RegisterClientModelname retries the same model's default skin.
			skinName.StripFilename( );
			parts = declManager->FindSkin( skinName + "/model_default_model_default_model_default", false );
		}
	}
	const idDict *voice = !skinName.IsEmpty( ) && !parts ? NULL : gameLocal.FindEntityDefDict( voiceName, false );
	// Compare the saved appearance. Cloak and powerups can override the
	// current render skin without changing the player's selection.
	const bool manageSkin = academy && ( !rosterBot || forced || wasForced || siege );
	const bool sameSkin =
		!manageSkin || ( !idStr::Icmp( spawnArgs.GetString( "skin" ), parts ? parts->GetName( ) : "" ) &&
						 spawnArgs.GetVector( "char_color", "255 255 255" ).Compare( tint * 255.0f, 0.001f ) );
	if ( !idStr::Icmp( current->GetName( ), name ) && voice &&
		 ( modelVoiceDef.IsEmpty( ) || !modelVoiceDef.Icmp( voiceName ) ) &&
		 !idStr::Icmp( voice->GetString( "snd_death" ), spawnArgs.GetString( "snd_death" ) ) &&
		 !idStr::Icmp( voice->GetString( "snd_gasp" ), spawnArgs.GetString( "snd_gasp" ) ) && sameSkin ) {
		modelTeam = team;
		modelVoiceDef = voiceName;
		return;
	}
	const idDeclModelDef *next = PlayerRigMP( *current, name, academy );
	if ( !voice || !next ) {
		// Retry once, preserving team identity. Never tear down a working
		// animator if the fallback assets themselves are unavailable.
		gameLocal.Warning( "Unsupported multiplayer model %s, retrying Kyle", name.c_str( ) );
		name  = idStr( academy ? "mp3bot_kyle_" : "mpbot_kyle_" ) + ( teamSkin ? teamSkin : "default" ) + "_model";
		voiceName = academy ? "voice_player_bot_jk3_Kyle_Katarn" : "voice_player_bot_Kyle";
		voice	  = gameLocal.FindEntityDefDict( voiceName, false );
		next  = PlayerRigMP( *current, name, academy );
		if ( !voice || !next ) {
			return;
		}
		parts = NULL;
		tint.Set( 1, 1, 1 );
	}
	if ( idStr::Icmp( current->GetName( ), name ) ) {
		// CG_NewClientInfo carries the active pose through a live appearance
		// change. Spawn, spectator transitions and stale snapshots own a reset.
		const bool				preserve = !forceReload && !spectating && health > 0 && weapon;
		idAnimator::modelPose_t pose;
		if ( preserve ) {
			GetAnimator( )->CaptureModelPose( pose );
		}
		jkxSaberMoveController::InvalidateHeldPose( *this );
		// Restore the old mesh's surface mask while its identity still matches.
		jkxSeveredLimb::Reattach( *this );
		spawnArgs.Set( "model", name );
		SetModel( name );
		if ( preserve ) {
			// PlayerRigMP verified joint indices. Keep the existing weapon
			// binding and its effects, including an independently flying saber.
			const int restored = GetAnimator( )->RestoreModelPose( pose );
			if ( d_predictionLog.GetBool( ) ) {
				const idAnimatedEntity *world = GetWeaponWorldModel( );
				const jointHandle_t		hand  = GetAnimator( )->GetJointHandle( spawnArgs.GetString( "weapon_joint" ) );
				const bool				bound =
					world && hand != INVALID_JOINT && world->GetBindMaster( ) == this && world->GetBindJoint( ) == hand;
				const idAnimBlend *legs = GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
				gameLocal.Printf( "JKX_PLAYER_SWAP slot=%d model=%s restored=%d bound=%d legs=%s before=%d after=%d\n",
								  entityNumber, name.c_str( ), restored, int( bound ), legs->AnimFullName( ),
								  pose[ ANIMCHANNEL_LEGS ][ 0 ].GetStartTime( ), legs->GetStartTime( ) );
			}
		}
	}
	modelTeam = team;
	if ( manageSkin ) {
		// Init and power-up expiry restore idPlayer's saved base skin each frame.
		spawnArgs.Set( "skin", parts ? parts->GetName( ) : "" );
		spawnArgs.SetVector( "char_color", tint * 255.0f );
		ApplyCharacterSkin( );
	}
	// Academy's optional gasp belongs to the voice, not the player slot.
	if ( academy && !voice->FindKey( "snd_gasp" ) ) {
		spawnArgs.Delete( "snd_gasp" );
	}
	RegisterPlayerVoiceMP( spawnArgs, *voice );
	modelVoiceDef = voiceName;
	if ( d_predictionLog.GetBool( ) ) {
		if ( parts ) {
			idVec3 currentTint;
			GetColor( currentTint );
			gameLocal.Printf( "JKX_PLAYER_PARTS slot=%d skin=%s tint=%s\n", entityNumber, GetSkin( )->GetName( ),
							  ( currentTint * 255.0f ).ToString( 0 ) );
		}
		gameLocal.Printf( "JKX_PLAYER_BODY slot=%d model=%s voice=%s joints=%d\n", entityNumber,
						  GetAnimator( )->ModelDef( )->GetName( ), spawnArgs.GetString( "snd_death" ),
						  next->NumJoints( ) );
	}
}
