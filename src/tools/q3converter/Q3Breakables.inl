// Copyright (C) 2026 JKX

static bool BrushCallbackSupported( const icarusView_t &script, const mapScriptRunner_t &runner ) {
	// A campaign brush owns ordinary entity events, not mover trajectories.
	// Check before translation, including nested dispatch that could otherwise
	// send MOVE, ROTATE, SET_Z_OFFSET or actor-only properties to this owner.
	int offset = icarusView_t::FIRST_INSTRUCTION;
	for ( int i = 0; i < script.Count( ); ++i ) {
		icarusInstruction_t op;
		if ( !script.ReadInstruction( offset, op ) ) {
			return false;
		}
		icarusMember_t field;
		icarusMember_t value;
		const bool clear = op.opcode == ravenIcarus::ID_SET && op.memberCount == 2 &&
						   script.ReadMember( op, 0, field ) && field.Text( ) &&
						   !idStr::Icmp( field.Text( ), "SET_USESCRIPT" ) && script.ReadMember( op, 1, value ) &&
						   value.Text( ) && !idStr::Icmp( value.Text( ), "null" );
		if ( !clear && op.opcode != ravenIcarus::ID_USE && op.opcode != ravenIcarus::ID_SOUND &&
			 op.opcode != ravenIcarus::ID_WAIT && op.opcode != ravenIcarus::ID_PRINT &&
			 op.opcode != ravenIcarus::ID_REMOVE && op.opcode != ravenIcarus::ID_EOF ) {
			common->Warning( "jkxQ3Convert: unsupported brush owner operation %u at %d in %s (entity %d)",
							 op.opcode, offset, runner.sourceScript, runner.sourceEntity );
			return false;
		}
		offset = op.nextOffset;
	}
	return true;
}

static bool LinkBreakableCallbacks( const entityView_t &entities, campaignRunContext_t &context, const char *scene,
									  campaignRunners_t &campaign, mapScriptRunner_t &runner ) {
	// Raven's misc_model_* dispatches on the prop itself. func_breakable uses
	// BSET_USE for the destruction sequence and has no separate BSET_DEATH.
	const char *fields[] = { "usescript", "painscript", "deathscript" };
	const char *roles[] = { "prop_use", "prop_pain", "prop_death" };
	char *functions[] = { runner.actorUseFunction, runner.actorPainFunction, runner.actorDeathFunction };
	const int i = runner.sourceEntity;
	const bool	brush		= runner.campaignBrush || runner.siegeBrush;
	for ( int j = 0; j < ( brush ? 2 : 3 ); ++j ) {
		if ( !entities.Find( i, fields[ j ] ) || ( !j && runner.usableCallback ) ) {
			continue;
		}
		mapScriptRunner_t link = { };
		link.sourceEntity = i;
		link.campaignBrush	   = brush;
		char callback[ 512 ];
		if ( !RunnerText( entities, i, fields[ j ], callback, sizeof( callback ) ) ) {
			return false;
		}
		if ( !callback[ 0 ] || !idStr::Icmp( callback, "null" ) ) {
			continue;
		}
		if ( !CanonicalIcarusPath( callback, link.sourceScript ) ) {
			return false;
		}
		const int before = campaign.script.Length( );
		if ( !LinkCampaignRunner( context, campaign, scene, link, roles[ j ] ) ) {
			if ( context.work == 0 || campaign.script.Length( ) != before ) {
				return false;
			}
			common->Warning( "jkxQ3Convert: deferred breakable %s '%s' on entity %d", fields[ j ], callback, i );
			continue;
		}
		idStr::snPrintf( functions[ j ], 64, "%sicarus_%s_%d", outputNamespace.academy ? "jk3::" : "", roles[ j ], i );
	}
	return true;
}

// AFFECT can animate a named prop from another entity's script. Inspect
// the winning member once per model, including on loose map conversions.
static bool ScriptedBreakableFrames( assetSet_t &assets, mapScriptRunner_t &runner, idDict &cache, uint64_t &work ) {
	const char *source = runner.placedSource;
	if ( !cache.FindKey( source ) ) {
		assetReference_t ref;
		idList<byte>	 bytes;
		if ( !assets.Find( source, ref ) || !assets.Read( ref, bytes ) || assets.Diagnostic( ).references > work ) {
			return false;
		}
		work -= assets.Diagnostic( ).references;
		const int frames = Md3DeclaredFrames( bytes.Ptr( ), bytes.Num( ) );
		if ( !frames ) {
			common->Warning( "jkxQ3Convert: invalid scripted breakable MD3 %s", source );
			return false;
		}
		cache.SetInt( source, frames );
	}
	if ( cache.GetInt( source ) > 1 ) {
		runner.modelFrames = -1;
	}
	return true;
}

static bool ReadBreakableModels( const bspView_t &bsp, assetSet_t &assets, const char *scene, bool multiplayer,
								 campaignRunners_t &campaign, uint64_t &work ) {
	if ( multiplayer && !outputNamespace.academy ) {
		return true;
	}
	entityView_t	 entities;
	entitySettings_t limits;
	limits.limits.maximumReferences = work;
	if ( !entities.Open( bsp, limits ) ) {
		return false;
	}
	work -= entities.Diagnostic( ).references;
	idList<int> byEntity;
	byEntity.SetNum( entities.Count( ) );
	for ( int i = 0; i < byEntity.Num( ); ++i ) {
		byEntity[ i ] = -1;
	}
	for ( int j = 0; j < campaign.entries.Num( ); ++j ) {
		const int i = campaign.entries[ j ].sourceEntity;
		if ( i > 0 && i < byEntity.Num( ) ) {
			byEntity[ i ] = j;
		}
	}
	campaignSoundContext_t sounds = { assets, scene, campaign.sounds };
	idDict				   scriptedFrames;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type ) {
			continue;
		}
		const bool brush  = !multiplayer && entities.Equal( *type, "func_breakable" );
		const bool cargo  = !multiplayer && entities.Equal( *type, "misc_model_cargo_small" );
		const bool barrel = !multiplayer && entities.Equal( *type, "object_cargo_barrel1" );
		const bool crate  = !multiplayer && entities.Equal( *type, "misc_exploding_crate" );
		const bool crystal	  = !multiplayer && entities.Equal( *type, "misc_crystal_crate" );
		const bool replicator = !multiplayer && entities.Equal( *type, "misc_replicator_item" );
		if ( !crystal && !replicator && !brush && !cargo && !crate && !barrel &&
			 !entities.Equal( *type, "misc_model_breakable" ) ) {
			continue;
		}
		mapScriptRunner_t  fresh  = { };
		const bool		   added  = byEntity[ i ] < 0;
		mapScriptRunner_t &runner = added ? fresh : campaign.entries[ byEntity[ i ] ];
		if ( !added && !multiplayer && ( runner.throwGravity || runner.throwTarget[ 0 ] ) ) {
			campaignRunContext_t context = { assets, work };
			if ( !LinkBreakableCallbacks( entities, context, scene, campaign, runner ) ) {
				return false;
			}
			continue;
		}
		// Animated props, mission-specific switches and thrown items retain their own execution.
		if ( !added && !runner.cargo && !( brush && runner.breakable && !runner.breakableGlass ) &&
			 !( multiplayer && runner.placedSource[ 0 ] && !runner.modelFrames ) ) {
			continue;
		}
		bool found;
		int	 flags;
		if ( !ArenaBrushInt( entities, i, "spawnflags", flags ) ||
			 !entities.Vector( i, "origin", runner.origin, found ) ) {
			return false;
		}
		runner.sourceEntity = i;
		if ( replicator ) {
			if ( !RunnerText( entities, i, "targetname", runner.targetName, sizeof( runner.targetName ) ) ||
				 !entities.CopyString( *type, runner.sourceModelClass, sizeof( runner.sourceModelClass ) ) ) {
				return false;
			}
		} else if ( brush ) {
			char model[ 32 ];
			if ( !RunnerText( entities, i, "model", model, sizeof( model ) ) || model[ 0 ] != '*' ||
				 !ModelIndex( model + 1, bsp.RecordCount( LUMP_MODELS ), runner.usableModel ) ||
				 runner.usableModel <= 0 ||
				 !RunnerText( entities, i, "targetname", runner.targetName, sizeof( runner.targetName ) ) ||
				 !RunnerText( entities, i, "script_targetname", runner.scriptTargetName,
							  sizeof( runner.scriptTargetName ) ) ||
				 !RunnerText( entities, i, "target", runner.relayTarget, sizeof( runner.relayTarget ) ) ||
				 !RunnerText( entities, i, "paintarget", runner.painTarget, sizeof( runner.painTarget ) ) ||
				 !ArenaBrushInt( entities, i, "health", runner.breakableHealth ) ) {
				return false;
			}
			runner.campaignBrush		= true;
			runner.breakable			= true;
			runner.breakableSaberOnly	= ( flags & 16 ) != 0;
			runner.breakableHeavy		= !runner.breakableSaberOnly && ( flags & 32 );
			runner.breakableNoExplosion = ( flags & 2048 ) != 0;
			float damage				= 0;
			if ( !entities.Scalar( i, "splashDamage", damage, found ) ) {
				return false;
			}
			if ( found && damage > 0 &&
				 !CollectCampaignSound( "sound/weapons/explosions/cargoexplode.wav", 0, ICARUS_SOUND_ATTENUATED,
										runner.triggerSound, &sounds ) ) {
				common->Warning( "jkxQ3Convert: missing explosion cue for brush %d", i );
			}
		} else {
			const char *preset = NULL;
			if ( crystal ) {
				preset = "models/map_objects/imp_mine/crate_open.md3";
			} else if ( crate ) {
				preset = "models/map_objects/nar_shaddar/crate_xplode.md3";
			} else if ( barrel ) {
				preset = ( flags & 8 )	 ? "models/mapobjects/cargo/barrel_wood2.md3"
						 : ( flags & 2 ) ? "models/mapobjects/scavenger/k_barrel.md3"
										 : "models/mapobjects/cargo/barrel0.md3";
			} else if ( cargo && !entities.Find( i, "model" ) ) {
				preset = "models/map_objects/kejim/cargo_small.md3";
			}
			assetReference_t ref;
			if ( !ReadPlacedModel( entities, i, false, 1, runner, preset ) ||
				 !assets.Find( runner.placedSource, ref ) ) {
				common->Warning( "jkxQ3Convert: missing or unsupported breakable model %d (%s)", i,
								 runner.placedSource );
				continue;
			}
			if ( !entities.CopyString( *type, runner.sourceModelClass, sizeof( runner.sourceModelClass ) ) ) {
				return false;
			}
			runner.placedScenery = outputNamespace.academy;
			runner.cargo		 = cargo;
			runner.cargoDrops	 = cargo ? flags & 15 : 0;
			runner.modelFlags	 = flags;
			if ( !outputNamespace.academy ) {
				runner.excludedSkills = ( flags >> 8 ) & 7;
			}
			if ( crystal ) {
				for ( int axis = 0; axis < 3; ++axis ) {
					runner.placedBounds[ 0 ][ axis ] = axis == 2 ? 0 : -34;
					runner.placedBounds[ 1 ][ axis ] = axis == 2 ? 44 : 34;
				}
			} else if ( cargo || barrel || crate ) {
				const bool smallBarrel = barrel && ( flags & 1 );
				const float width = cargo ? 14 : crate ? 24 : smallBarrel ? 8 : 16;
				for ( int side = 0; side < 2; ++side ) {
					if ( cargo && entities.Find( i, side ? "maxs" : "mins" ) ) {
						continue;
					}
					float *bounds = runner.placedBounds[ side ];
					bounds[ 0 ]	  = side ? width : -width;
					bounds[ 1 ]	  = bounds[ 0 ];
					bounds[ 2 ]	  = side ? ( cargo	 ? 30
											 : crate ? 64
											 : smallBarrel ? 8
													 : 29 )
										 : ( cargo	 ? -4
											 : crate ? 0
													 : -16 );
				}
			}
		}
		if ( crystal && !CollectCampaignSound( "sound/weapons/explosions/cargoexplode.wav", 0, ICARUS_SOUND_ATTENUATED,
											   runner.breakableSound, &sounds ) ) {
			common->Warning( "jkxQ3Convert: missing crystal explosion cue on %d", i );
		}
		if ( !multiplayer && entities.Find( i, "noise" ) && !runner.breakableSound[ 0 ] ) {
			char noise[ 256 ];
			if ( !RunnerText( entities, i, "noise", noise, sizeof( noise ) ) ||
				 !CollectCampaignSound( noise, 0, ICARUS_SOUND_ATTENUATED, runner.breakableSound, &sounds ) ) {
				common->Warning( "jkxQ3Convert: missing breakable cue on %d", i );
			}
		}
		if ( !multiplayer && ( brush || entities.Equal( *type, "misc_model_breakable" ) ) ) {
			campaignRunContext_t context = { assets, work };
			if ( !LinkBreakableCallbacks( entities, context, scene, campaign, runner ) ) {
				return false;
			}
			// Keep the original MD3 samples for animated switches. The static
			// LWO path discards the frames selected by SET_STARTFRAME/ENDFRAME.
			// AUTOANIMATE is independent of use scripts. CG_General uses the
			// global 10 Hz frame even for models that start hidden.
			if ( !brush && runner.placedScale[ 0 ] == runner.placedScale[ 1 ] &&
				 runner.placedScale[ 0 ] == runner.placedScale[ 2 ] ) {
				const bool use = entities.Find( i, "usescript" ) != NULL;
				if ( ( flags & 2 ) || ( outputNamespace.academy && use ) ) {
					runner.modelFrames = -1;
				} else if ( ( use || entities.Find( i, "script_targetname" ) || entities.Find( i, "targetname" ) ||
							  entities.Find( i, "painscript" ) || entities.Find( i, "deathscript" ) ) &&
							!ScriptedBreakableFrames( assets, runner, scriptedFrames, work ) ) {
					return false;
				}
			}
		} else if ( entities.Find( i, "painscript" ) || entities.Find( i, "deathscript" ) ||
			 ( entities.Find( i, "usescript" ) && !runner.usableCallback ) ) {
			common->Warning( "jkxQ3Convert: unresolved breakable callback on entity %d", i );
		}
		if ( added ) {
			if ( campaign.entries.Num( ) >= 4096 ) {
				return false;
			}
			campaign.entries.Append( runner );
		}
	}
	return true;
}
