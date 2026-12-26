// ID, retail BSP or parent ID, modes, recipe, lighting, release status, derived.
// The on-demand catalog consumes these three ordered recipes. Pit is also in standalone setup.
{ "jk2/pit", "maps/pit.bsp", "sp", "pit", "retail", "playable", false },
{ "jk3/yavin1b", "maps/yavin1b.bsp", "sp", "yavin1b", "grouped", "playable", false },
{ "jk3/yavin1", "maps/yavin1.bsp", "sp", "yavin1", "grouped", "playable", false },

// Standalone Post omits the Base transition. Pit2 applies authored changes to Pit.
{ "jk2/kejim_post", "maps/kejim_post.bsp", "sp", "standalone_post", "grouped", "playable", false },
{ "jk2/pit2", "jk2/pit", "sp", "standalone_pit2", "retail", "playable", true },

// Campaign continuation tests use separate scene and cast publication jobs.
// Kejim Base still leaks in the standalone brush-world survey.
{ "jk2/kejim_base", "maps/kejim_base.bsp", "sp", "base", "grouped", "experimental", false },
{ "jk3/academy1", "maps/academy1.bsp", "sp", "academy1", "grouped", "experimental", false },

// Experimental JK2 brush worlds passed dmap flood and collision checks only.
// No campaign or match readiness implied. See docs/dev/jkx-map-survey.md.
{ "jk2/artus_mine", "maps/artus_mine.bsp", "sp", "brush_world", "grouped", "experimental", false },
{ "jk2/artus_topside", "maps/artus_topside.bsp", "sp", "brush_world", "retail", "experimental", false },
{ "jk2/bespin_platform", "maps/bespin_platform.bsp", "sp", "brush_world", "retail", "experimental", false },
{ "jk2/bespin_streets", "maps/bespin_streets.bsp", "sp", "brush_world", "retail", "experimental", false },
{ "jk2/bespin_undercity", "maps/bespin_undercity.bsp", "sp", "brush_world", "retail", "experimental", false },
{ "jk2/cairn_assembly", "maps/cairn_assembly.bsp", "sp", "brush_world", "grouped", "experimental", false },
{ "jk2/cairn_bay", "maps/cairn_bay.bsp", "sp", "brush_world", "grouped", "experimental", false },
{ "jk2/cairn_reactor", "maps/cairn_reactor.bsp", "sp", "brush_world", "grouped", "experimental", false },
{ "jk2/ns_hideout", "maps/ns_hideout.bsp", "sp", "brush_world", "grouped", "experimental", false },
{ "jk2/ns_starpad", "maps/ns_starpad.bsp", "sp", "brush_world", "retail", "experimental", false },
{ "jk2/ns_streets", "maps/ns_streets.bsp", "sp", "brush_world", "retail", "experimental", false },
{ "jk2/valley", "maps/valley.bsp", "sp", "brush_world", "retail", "experimental", false },
{ "jk2/yavin_canyon", "maps/yavin_canyon.bsp", "sp", "brush_world", "grouped", "experimental", false },
{ "jk2/yavin_final", "maps/yavin_final.bsp", "sp", "brush_world", "grouped", "experimental", false },
{ "jk2/yavin_swamp", "maps/yavin_swamp.bsp", "sp", "brush_world", "grouped", "experimental", false },

{ "jk2/ctf_bespin", "maps/ctf_bespin.bsp", "ctf,ffa,tdm", "arena", "retail", "experimental", false },
{ "jk2/ctf_imperial", "maps/ctf_imperial.bsp", "ctf,ffa,tdm", "arena", "retail", "experimental", false },
{ "jk2/ctf_ns_streets", "maps/ctf_ns_streets.bsp", "ctf,ffa,tdm", "arena", "retail", "experimental", false },
{ "jk2/ctf_yavin", "maps/ctf_yavin.bsp", "ctf,ffa,tdm", "arena", "retail", "experimental", false },
{ "jk2/duel_bay", "maps/duel_bay.bsp", "duel", "arena", "grouped", "experimental", false },
{ "jk2/duel_bespin", "maps/duel_bespin.bsp", "duel", "arena", "grouped", "experimental", false },
{ "jk2/duel_hangar", "maps/duel_hangar.bsp", "duel", "arena", "grouped", "experimental", false },
{ "jk2/duel_jedi", "maps/duel_jedi.bsp", "duel", "arena", "retail", "experimental", false },
{ "jk2/duel_pit", "maps/duel_pit.bsp", "duel", "arena", "grouped", "experimental", false },
{ "jk2/duel_temple", "maps/duel_temple.bsp", "duel", "arena", "grouped", "experimental", false },
{ "jk2/duel_training", "maps/duel_training.bsp", "duel", "arena", "grouped", "experimental", false },
{ "jk2/ffa_bespin", "maps/ffa_bespin.bsp", "ffa,tdm", "arena", "grouped", "experimental", false },
{ "jk2/ffa_imperial", "maps/ffa_imperial.bsp", "ffa,tdm", "arena", "grouped", "experimental", false },
{ "jk2/ffa_ns_streets", "maps/ffa_ns_streets.bsp", "ffa,tdm", "arena", "grouped", "experimental", false },
{ "jk2/ffa_yavin", "maps/ffa_yavin.bsp", "ffa,tdm", "arena", "grouped", "experimental", false },

// Arena modes follow the converted map declarations. These are development fixtures only.
{ "jk2/ffa_raven", "maps/ffa_raven.bsp", "ffa,duel,tdm", "arena", "grouped", "development", false },
{ "jk3/ffa2", "maps/mp/ffa2.bsp", "ffa,tdm", "arena", "grouped", "development", false },
{ "jk3/ctf1", "maps/mp/ctf1.bsp", "ctf,tdm", "arena", "grouped", "development", false },
{ "jk3/duel8", "maps/mp/duel8.bsp", "duel", "arena", "grouped", "development", false },
{ "jk3/siege_korriban", "maps/mp/siege_korriban.bsp", "siege", "arena", "grouped", "development", false },
