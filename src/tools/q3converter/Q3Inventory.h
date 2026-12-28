// Copyright (C) 2026 JKX
#pragma once

#include "../../idlib/Str.h"

namespace q3converter {
struct inventoryPlan_t {
	const char *type;
	const char *disposition;
	const char *reason;
};

// Plan a job from an archive's normalized logical path. Validation of the
// actual bytes, dependencies and available handlers belongs to the job.
inline inventoryPlan_t InventoryPlan( const char *path ) {
	if ( !path || !*path ) {
		return { "unknown", "unsupported", "empty_path" };
	}
	const char *leaf	  = path;
	const char *extension = "";
	for ( const char *p = path; *p; ++p ) {
		if ( *p == '/' ) {
			leaf	  = p + 1;
			extension = "";
		} else if ( *p == '.' ) {
			extension = p;
		}
	}
	if ( !idStr::Icmp( extension, ".bsp" ) ) {
		return { "bsp", "whitelist", "map_selection" };
	}
	if ( !idStr::Icmpn( extension, ".dm_", 4 ) || !idStr::Icmpn( path, "demos/", 6 ) ) {
		return { "demo", "excluded", "legacy_protocol" };
	}

	// Animation, character and NPC data share the suffix used by the
	// executable console configs. Only accept the known data locations.
	if ( !idStr::Icmpn( path, "models/", 7 ) ) {
		if ( !idStr::Icmp( leaf, "animation.cfg" ) ) {
			return { "animation", "convert", "clip_table" };
		}
		if ( !idStr::Icmp( leaf, "animevents.cfg" ) || !idStr::Icmp( leaf, "animsounds.cfg" ) ) {
			return { "animation", "convert", "clip_events" };
		}
		if ( !idStr::Icmp( leaf, "sounds.cfg" ) || !idStr::Icmp( leaf, "playerchoice.txt" ) ) {
			return { "model", "convert", "character_profile" };
		}
	}
	if ( !idStr::Icmp( path, "ext_data/npcs.cfg" ) ) {
		return { "npc", "convert", "npc_profiles" };
	}
	if ( !idStr::Icmp( path, "ext_data/dms.dat" ) ) {
		return { "music", "convert", "dynamic_music" };
	}
	if ( !idStr::Icmp( path, "ext_data/items.dat" ) || !idStr::Icmp( path, "ext_data/weapons.dat" ) ) {
		return { "weapon", "convert", "arsenal_table" };
	}
	if ( !idStr::Icmp( path, "ext_data/mp/netf_overrides.txt" ) ||
		 !idStr::Icmp( path, "ext_data/mp/psf_overrides.txt" ) ) {
		return { "config", "excluded", "legacy_protocol" };
	}
	if ( !idStr::Icmp( leaf, "thumbs.db" ) ) {
		return { "metadata", "excluded", "thumbnail_cache" };
	}
	if ( !idStr::Icmp( path, "productid.txt" ) ) {
		return { "metadata", "excluded", "product_id" };
	}
	if ( !idStr::Icmp( path, "sound/sound.txt" ) ) {
		return { "audio", "convert", "sound_sets" };
	}
	if ( !idStr::Icmp( path, "scripts/arenas.txt" ) ) {
		return { "arena", "convert", "arena_list" };
	}
	if ( !idStr::Icmp( path, "botfiles/bots.txt" ) ) {
		return { "bot", "convert", "bot_list" };
	}
	if ( !idStr::Icmpn( path, "ui/", 3 ) &&
		 ( !idStr::Icmp( extension, ".txt" ) || !idStr::Icmp( leaf, "menudef.h" ) ) ) {
		return { "menu", "convert", "ui_data" };
	}
	if ( !idStr::Icmpn( path, "fonts/", 6 ) && !idStr::Icmp( extension, ".dat" ) ) {
		return { "font", "convert", "glyph_table" };
	}
	if ( !idStr::Icmp( extension, ".mp3" ) ) {
		return { !idStr::Icmpn( path, "music/", 6 ) ? "music" : "audio", "convert", "decode_mp3" };
	}

	struct rule_t {
		const char	   *suffix;
		inventoryPlan_t plan;
	};

	// WriteRetailWave expands 8-bit PCM. The suffix alone cannot guarantee
	// that a WAV will pass through unchanged.
	static constexpr rule_t rules[] = { { ".wav", { "audio", "convert", "wave_pcm" } },
										{ ".jpg", { "image", "copy", "jpeg" } },
										{ ".jpeg", { "image", "copy", "jpeg" } },
										{ ".png", { "image", "copy", "png" } },
										{ ".tga", { "image", "copy", "tga" } },
										{ ".roq", { "video", "copy", "roq" } },
										{ ".md3", { "model", "convert", "md3" } },
										{ ".glm", { "model", "convert", "ghoul_mesh" } },
										{ ".gla", { "animation", "convert", "ghoul_animation" } },
										{ ".skin", { "skin", "convert", "surface_bindings" } },
										{ ".shader", { "shader", "convert", "material_stages" } },
										{ ".efx", { "effect", "convert", "effect_graph" } },
										{ ".ibi", { "script", "convert", "icarus" } },
										{ ".rof", { "motion", "convert", "roff" } },
										{ ".sp", { "strings", "convert", "string_package" } },
										{ ".str", { "strings", "convert", "string_table" } },
										{ ".fontdat", { "font", "convert", "font_metrics" } },
										{ ".menu", { "menu", "convert", "menu_layout" } },
										{ ".npc", { "npc", "convert", "npc_profiles" } },
										{ ".sab", { "weapon", "convert", "saber_profile" } },
										{ ".veh", { "vehicle", "convert", "vehicle_profile" } },
										{ ".vwp", { "vehicle", "convert", "vehicle_weapon" } },
										{ ".siege", { "siege", "convert", "siege_objectives" } },
										{ ".scl", { "siege", "convert", "siege_class" } },
										{ ".team", { "siege", "convert", "siege_team" } },
										{ ".arena", { "arena", "convert", "arena_modes" } },
										{ ".fcf", { "force", "convert", "force_preset" } },
										{ ".jkb", { "bot", "convert", "bot_personality" } },
										{ ".wnt", { "navigation", "convert", "bot_routes" } },
										{ ".nav", { "navigation", "convert", "npc_routes" } },
										{ ".weather", { "weather", "unsupported", "weather_file" } },
										{ ".eal", { "audio", "unsupported", "eax_environment" } },
										{ ".ifr", { "haptics", "unsupported", "force_feedback" } },
										{ ".cfg", { "config", "excluded", "console_commands" } },

										{ ".qvm", { "binary", "excluded", "vm_code" } },
										{ ".dll", { "binary", "excluded", "native_code" } },
										{ ".exe", { "binary", "excluded", "native_code" } },
										{ ".so", { "binary", "excluded", "native_code" } },
										{ ".dylib", { "binary", "excluded", "native_code" } } };
	for ( const rule_t &rule : rules ) {
		if ( !idStr::Icmp( extension, rule.suffix ) ) {
			return rule.plan;
		}
	}
	return { "unknown", "unsupported", "unknown_format" };
}
} // namespace q3converter
