// Copyright (C) 2026 JKX
// Included by Q3Map.cpp. These are native item and actor fields, not display names.
static void WriteSupplyGate( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	out.Text( "\"supply_inventory_name\" \"#str_981114\"\n" );
	if ( runner.doorSupplySounds[ 0 ][ 0 ] ) {
		out.Text( "\"snd_supply_fail\" \"" );
		out.Text( runner.doorSupplySounds[ 0 ] );
		out.Text( "\"\n" );
	}
	if ( runner.doorSupplySounds[ 1 ][ 0 ] ) {
		out.Text( "\"snd_supply_pass\" \"" );
		out.Text( runner.doorSupplySounds[ 1 ] );
		out.Text( "\"\n" );
	}
}

static bool WriteCampaignCarrier( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	if ( !runner.campaignCarrier ) {
		return true;
	}
	if ( !runner.placedModel[ 0 ] || !runner.keyMessage[ 0 ] ) {
		return false;
	}
	out.Text( "\"message\" \"" );
	out.Text( runner.keyMessage );
	out.Text( "\"\n\"def_security_key\" \"campaign_key\"\n\"key_model\" \"" );
	out.Text( runner.placedModel );
	out.Text( "\"\n\"snd_key_pickup\" \"" );
	out.Text( runner.keyPickupSound );
	return out.Text( "\"\n" );
}

static bool WritePickupTeam( mapWriter_t &out, const mapSettings_t &settings, int source ) {
	if ( !settings.academyScene || settings.multiplayerArena || !settings.entities ) {
		return true;
	}
	// G_SpawnItem consumes team as a pickup restriction, then clears it
	// before team chaining. Q4 must never link these items as teammates.
	const entityString_t *team = settings.entities->Find( source, "team" );
	if ( !team ) {
		return true;
	}
	if ( settings.entities->Equal( *team, "free" ) || settings.entities->Equal( *team, "TEAM_FREE" ) ) {
		return false;
	}
	return WriteTargetString( out, *settings.entities, source, "team", "source_team" );
}

static void WritePickupActivation( mapWriter_t &out, const mapScriptRunner_t &runner, int flags ) {
	// G_SpawnItem defers a named item. Its first use finishes placement,
	// and ITMSF_INVISIBLE can still require a second use to reveal it.
	out.Text( "\"campaign_pickup\" \"1\"\n\"usable\" \"1\"\n" );
	if ( runner.targetName[ 0 ] || ( flags & 32 ) ) {
		out.Text( "\"start_off\" \"1\"\n\"triggerFirst\" \"1\"\n\"show_on_release\" \"1\"\n" );
	}
	if ( flags & 8 ) {
		out.Text( "\"no_touch\" \"1\"\n" );
	}
	if ( flags & 1 ) {
		out.Text( "\"nodrop\" \"1\"\n" );
	} else if ( runner.targetName[ 0 ] ) {
		out.Text( "\"drop_on_release\" \"1\"\n" );
	}
	if ( runner.actorUseFunction[ 0 ] ) {
		out.Text( "\"function\" \"" );
		out.Text( runner.actorUseFunction );
		out.Text( "\"\n" );
	}
}

static void WritePickupOrigin( mapWriter_t &out, const mapScriptRunner_t &runner ) {
	// Preserve the zero origin of inventory entities without a world placement.
	if ( mapWriter_t::ZeroOrigin( runner.origin ) ) {
		out.VectorKey( "origin", runner.origin );
		return;
	}
	// FinishSpawningItem raises the item before tracing to the floor.
	const float origin[] = { runner.origin[ 0 ], runner.origin[ 1 ], runner.origin[ 2 ] + 1.0f };
	out.VectorKey( "origin", origin );
}

static bool WriteCampaignPickup( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	const campaignSupply_t *supply = CampaignSupply( runner.sourceModelClass );
	if ( settings.multiplayerArena || ( !runner.placedModel[ 0 ] && ( !supply || supply->model[ 0 ] ) ) ) {
		return false;
	}
	const bool panel = runner.baseSecurityPanel;
	const int				holocron = CampaignHolocron( runner.sourceModelClass );
	const bool armor = supply && !idStr::Icmp( supply->grant, "inv_armor" );
	const bool battery = runner.pickupKind == MAP_PICKUP_BATTERY;
	const bool medpac = !idStr::Icmp( runner.sourceModelClass, "item_medpak_instant" );
	const bool saber = !idStr::Icmp( runner.sourceModelClass, "weapon_saber" );
	out.Text( "{\n\"classname\" \"" );
	out.Text( holocron >= 0 ? "campaign_supply"
			  : supply		? ( armor ? "campaign_shield" : "campaign_ammo" )
			  : panel		? "campaign_panel"
			  : battery		? "campaign_battery"
			  : medpac		? "campaign_medpac"
			  : saber		? "campaign_saber"
							: "campaign_key" );
	out.Text( "\"\n\"name\" \"q3_inventory_" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( runner.sourceEntity );
	out.Text( "\"\n\"source_classname\" \"" );
	out.Text( runner.sourceModelClass );
	out.Text( "\"\n\"model\" \"" );
	out.Text( runner.placedModel );
	out.Text( "\"\n\"source_targetname\" \"" );
	out.Text( runner.targetName );
	out.Text( "\"\n\"source_target\" \"" );
	out.Text( runner.relayTarget );
	out.Text( "\"\n\"source_spawnflags\" \"" );
	out.Integer( runner.modelFlags );
	out.Text( "\"\n" );
	if ( panel ) {
		out.Text( "\"security_key\" \"" );
		out.Text( runner.keyMessage );
		out.Text( "\"\n\"snd_pass\" \"" );
		out.Text( runner.keyPassSound );
		out.Text( "\"\n\"snd_fail\" \"" );
		out.Text( runner.keyFailSound );
		out.Text( "\"\n" );
		if ( !settings.entities ||
			 !WriteTargetString( out, *settings.entities, runner.sourceEntity, "target2", "source_target2" ) ) {
			return false;
		}
		if ( runner.modelFlags & 128 ) {
			out.Text( "\"inactive\" \"1\"\n" );
		}
	} else {
		if ( !WritePickupTeam( out, settings, runner.sourceEntity ) ) {
			return false;
		}
		out.Text( "\"snd_acquire\" \"" );
		out.Text( runner.keyPickupSound );
		out.Text( "\"\n" );
		if ( holocron >= 0 || supply || medpac || saber ) {
			// FinishSpawningItem only replaces count on ammunition and batteries.
			if ( settings.entities &&
				 ( !WriteTargetString( out, *settings.entities, runner.sourceEntity, "count", "count" ) ||
				   !WriteTargetString( out, *settings.entities, runner.sourceEntity, "script_targetname",
									   "source_script_targetname" ) ) ) {
				return false;
			}
			if ( holocron >= 0 ) {
				out.Text( "\"holocron_power\" \"" );
				out.Integer( holocron );
				out.Text( "\"\n\"mins\" \"-8 -8 0\"\n\"maxs\" \"8 8 16\"\n" );
			} else if ( supply ) {
				out.Text( "\"" );
				out.Text( supply->grant );
				out.Text( "\" \"" );
				out.Integer( supply->quantity );
				if ( supply->label[ 0 ] ) {
					out.Text( "\"\n\"inv_name\" \"" );
					out.Text( supply->label );
				}
				out.Text( "\"\n\"mins\" \"-" );
				out.Integer( supply->width );
				out.Text( " -" );
				out.Integer( supply->width );
				out.Text( " " );
				out.Integer( armor && !settings.academyScene ? -4 : supply->lower );
				out.Text( "\"\n\"maxs\" \"" );
				out.Integer( supply->width );
				out.Text( " " );
				out.Integer( supply->width );
				out.Text( " 16\"\n" );
			} else if ( saber ) {
				out.Text( "\"mins\" \"-16 -16 -8\"\n\"maxs\" \"16 16 16\"\n" );
				if ( settings.academyScene && settings.entities ) {
					// g_spawn aliases these to NPC_type, NPC_targetname and
					// alt_fire. An absent type differs from an explicit hilt.
					const entityView_t &source = *settings.entities;
					const int index = runner.sourceEntity;
					const char *const fields[][ 2 ] = { { "saberType", "NPC_type" }, { "saberColor", "NPC_targetname" },
														{ "saberSolo", "linear" } };
					for ( const char *const ( &field )[ 2 ] : fields ) {
						const char *key = source.Find( index, field[ 0 ] ) ? field[ 0 ] : field[ 1 ];
						if ( !WriteTargetString( out, source, index, key, field[ 0 ] ) ) {
							return false;
						}
					}
				}
			} else {
				out.Text( settings.academyScene ? "\"mins\" \"-8 -8 -3\"\n" : "\"mins\" \"-8 -8 -4\"\n" );
				out.Text( "\"maxs\" \"8 8 16\"\n" );
			}
		} else if ( battery ) {
			out.Text( "\"battery_pickup\" \"" );
			out.Integer( runner.pickupCount );
			out.Text( "\"\n" );
		} else if ( !idStr::Icmp( runner.sourceModelClass, "item_goodie_key" ) ) {
			out.Text( "\"inv_name\" \"#str_981114\"\n\"inv_goodie_key\" \"1\"\n" );
		} else {
			out.Text( "\"inv_security_key\" \"" );
			out.Text( runner.keyMessage );
			out.Text( "\"\n" );
		}
		if ( runner.targetName[ 0 ] && settings.entities && GiveOnlyItem( *settings.entities, runner.targetName ) ) {
			out.Text( "\"no_respawn\" \"1\"\n" );
		}
		WritePickupActivation( out, runner, runner.modelFlags );
		WritePickupOrigin( out, runner );
	}
	if ( panel ) {
		out.VectorKey( "origin", runner.origin );
	}
	if ( settings.academyScene ) {
		out.VectorKey( "angles", runner.placedAngles );
	}
	return WriteBehaviorNames( out, settings, runner.sourceEntity ) && out.SkillExclusions( runner.excludedSkills ) &&
		   out.Text( "}\n" );
}
