// Copyright (C) 2026 JKX
// Included by Q3Convert.cpp after the primary SP actor and mover importers.
static bool CollectKeyMedia( assetSet_t &assets, campaignSoundContext_t &sounds, mapScriptRunner_t &runner,
							 const char *member, const char *cue ) {
	assetReference_t ref;
	if ( !assets.Find( member, ref ) ||
		 ( cue && !CollectCampaignSound( cue, 0, ICARUS_SOUND_DEFAULT, runner.keyPickupSound, &sounds ) ) ) {
		common->Warning( "jkxQ3Convert: missing inventory model or cue for %s on entity %d", member,
						 runner.sourceEntity );
		return false;
	}
	idStr::Copynz( runner.placedSource, member, sizeof( runner.placedSource ) );
	runner.placedScenery = outputNamespace.academy;
	for ( int axis = 0; axis < 3; ++axis ) {
		runner.placedScale[ axis ] = 1;
	}
	return true;
}

static bool ReadCampaignKeys( const bspView_t &bsp, assetSet_t &assets, const char *scene, campaignRunners_t &campaign,
							  uint64_t &work ) {
	entityView_t	 entities;
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	if ( !entities.Open( bsp, limits ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	idList<int> assigned;
	assigned.SetNum( entities.Count( ) );
	for ( int i = 0; i < assigned.Num( ); ++i ) {
		assigned[ i ] = -1;
	}
	campaignSoundContext_t sounds = { assets, scene, campaign.sounds };
	for ( int j = 0; j < campaign.entries.Num( ); ++j ) {
		mapScriptRunner_t &runner = campaign.entries[ j ];
		const int		   i	  = runner.sourceEntity;
		if ( i < 1 || i >= assigned.Num( ) ) {
			continue;
		}
		assigned[ i ] = j;
		if ( runner.pickupKind == MAP_PICKUP_BATTERY ) {
			// FinishSpawningItem assigns item->quantity even if count was set.
			runner.pickupCount = 1000;
		}
		if ( ( runner.slidingDoor || runner.binaryButton || runner.platform ) && !runner.doorSupplyKey ) {
			int flags = 0;
			if ( !ArenaBrushInt( entities, i, "spawnflags", flags ) ) {
				return false;
			}
			if ( flags & 32 ) {
				runner.doorSupplyKey	 = true;
				const char *const cues[] = { "sound/movers/goodie_fail.mp3", "sound/movers/goodie_pass.mp3" };
				for ( int k = 0; k < 2; ++k ) {
					if ( !CollectCampaignSound( cues[ k ], 0, ICARUS_SOUND_DEFAULT, runner.doorSupplySounds[ k ],
												&sounds ) ) {
						common->Warning( "jkxQ3Convert: unavailable supply cue %s on entity %d", cues[ k ], i );
						runner.doorSupplySounds[ k ][ 0 ] = '\0';
					}
				}
			}
		}
		if ( ( runner.actorKind == MAP_ACTOR_NONE && !runner.actorSpawnDef[ 0 ] ) ||
			 runner.actorKind == MAP_ACTOR_BASE_SECURITY_OFFICER || !entities.Find( i, "message" ) ) {
			continue;
		}
		if ( !RunnerText( entities, i, "message", runner.keyMessage, sizeof( runner.keyMessage ) ) ) {
			return false;
		}
		if ( !runner.keyMessage[ 0 ] ) {
			continue;
		}
		if ( runner.placedSource[ 0 ] || runner.placedModel[ 0 ] ) {
			common->Warning( "jkxQ3Convert: separate key model required for actor %d", i );
			continue;
		}
		if ( !CollectKeyMedia( assets, sounds, runner, "models/items/key.md3", "sound/weapons/key_pkup.mp3" ) ) {
			return false;
		}
		runner.campaignCarrier = true;
	}
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type || assigned[ i ] >= 0 ) {
			continue;
		}
		const bool panel	= entities.Equal( *type, "misc_security_panel" );
		const bool security = entities.Equal( *type, "item_security_key" );
		const bool battery	= entities.Equal( *type, "item_battery" );
		const bool medpac = entities.Equal( *type, "item_medpak_instant" );
		// Academy's suspended display hilt already belongs to the scenery
		// pass. Only unassigned weapons are independent item recipients.
		const bool saber = entities.Equal( *type, "weapon_saber" );
		char name[ 128 ];
		if ( !entities.CopyString( *type, name, sizeof( name ) ) ) {
			continue;
		}
		const campaignSupply_t *supply = CampaignSupply( name );
		const int				holocron = CampaignHolocron( name );
		if ( holocron < 0 && !panel && !security && !battery && !medpac && !saber && !supply &&
			 !entities.Equal( *type, "item_goodie_key" ) ) {
			continue;
		}
		mapScriptRunner_t runner = { };
		runner.sourceEntity		 = i;
		runner.campaignPickup	 = true;
		runner.baseSecurityPanel = panel;
		bool found;
		// Academy's G_SpawnGEntityFromSpawnVars leaves an omitted item
		// origin zeroed. FinishSpawningItem still raises and traces it.
		if ( !entities.Vector( i, "origin", runner.origin, found ) || ( !found && ( !outputNamespace.academy || panel ) ) ) {
			common->Warning( "jkxQ3Convert: campaign entity %d (%s) invalid origin", i, name );
			return false;
		}
		if ( campaign.entries.Num( ) >= 4096 ||
			 !entities.CopyString( *type, runner.sourceModelClass, sizeof( runner.sourceModelClass ) ) ||
			 !RunnerText( entities, i, "message", runner.keyMessage, sizeof( runner.keyMessage ) ) ||
			 !RunnerText( entities, i, "targetname", runner.targetName, sizeof( runner.targetName ) ) ||
			 !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
			 !ArenaBrushInt( entities, i, "spawnflags", runner.modelFlags ) ||
			 !entities.Vector( i, "angles", runner.placedAngles, found ) ||
			 ( !found && !entities.Scalar( i, "angle", runner.placedAngles[ 1 ], found ) ) ) {
			return false;
		}
		if ( ( panel || security ) && !runner.keyMessage[ 0 ] ) {
			common->Warning( "jkxQ3Convert: omitted key or panel %d without a message", i );
			continue;
		}
		runner.excludedSkills = ( runner.modelFlags >> 8 ) & 7;
		if ( panel ) {
			if ( !CollectKeyMedia( assets, sounds, runner, "models/map_objects/kejim/sec_panel.md3", NULL ) ||
				 !CollectCampaignSound( "sound/movers/sec_panel_pass.mp3", 0, ICARUS_SOUND_DEFAULT, runner.keyPassSound,
										&sounds ) ||
				 !CollectCampaignSound( "sound/movers/sec_panel_fail.mp3", 0, ICARUS_SOUND_DEFAULT, runner.keyFailSound,
										&sounds ) ) {
				return false;
			}
		} else if ( holocron >= 0 ) {
			const char *leaf  = holocron == 1 ? "jump" : name + sizeof( "holocron_force_" ) - 1;
			const idStr model = va( "models/map_objects/force_holocrons/%s.md3", leaf );
			if ( !CollectKeyMedia( assets, sounds, runner, model, "sound/player/holocron.wav" ) ) {
				continue;
			}
		} else if ( supply ) {
			const char *cue = !idStr::Icmp( name, "ammo_force" ) ? "sound/player/enlightenment.wav" : "sound/weapons/w_pkup.wav";
			if ( supply->model[ 0 ]
					 ? !CollectKeyMedia( assets, sounds, runner, supply->model, cue )
					 : !CollectCampaignSound( cue, 0, ICARUS_SOUND_DEFAULT, runner.keyPickupSound, &sounds ) ) {
				return false;
			}
		} else if ( medpac || saber ) {
			// Both titles use the default g_itemLoad pickup sound.
			const char *model = saber ? "models/weapons2/saber/saber_w.md3" : "models/items/medpac.md3";
			if ( !CollectKeyMedia( assets, sounds, runner, model, "sound/weapons/w_pkup.wav" ) ) {
				return false;
			}
		} else if ( battery ) {
			runner.pickupKind  = MAP_PICKUP_BATTERY;
			runner.pickupCount = 1000;
			if ( !CollectKeyMedia( assets, sounds, runner, "models/items/battery.md3",
								   "sound/interface/pickup_battery.mp3" ) ) {
				return false;
			}
		} else if ( !CollectKeyMedia( assets, sounds, runner, "models/items/key.md3", "sound/weapons/key_pkup.mp3" ) ) {
			return false;
		}
		campaign.entries.Append( runner );
	}
	return true;
}
