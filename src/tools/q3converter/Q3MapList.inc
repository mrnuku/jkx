// ID, retail BSP or parent ID, modes, recipe, lighting, release status, derived.
// The on-demand catalog consumes these three ordered recipes. Pit is also in standalone setup.
{ "jk2/pit", "maps/pit.bsp", "sp", "pit", "retail", "playable", false },
{ "jk3/yavin1b", "maps/yavin1b.bsp", "sp", "yavin1b", "grouped", "playable", false },
{ "jk3/yavin1", "maps/yavin1.bsp", "sp", "yavin1", "grouped", "playable", false },

// Standalone Post omits the Base transition. Pit2 applies authored changes to Pit.
{ "jk2/kejim_post", "maps/kejim_post.bsp", "sp", "standalone_post", "grouped", "playable", false },
{ "jk2/pit2", "jk2/pit", "sp", "standalone_pit2", "retail", "playable", true },

// Campaign continuation tests use separate scene and cast publication jobs.
{ "jk2/kejim_base", "maps/kejim_base.bsp", "sp", "base", "grouped", "experimental", false },
{ "jk3/academy1", "maps/academy1.bsp", "sp", "academy1", "grouped", "experimental", false },

// Arena modes follow the converted map declarations. These are development fixtures only.
{ "jk2/ffa_raven", "maps/ffa_raven.bsp", "ffa,duel,tdm", "arena", "grouped", "development", false },
{ "jk3/ffa2", "maps/mp/ffa2.bsp", "ffa,tdm", "arena", "grouped", "development", false },
{ "jk3/ctf1", "maps/mp/ctf1.bsp", "ctf,tdm", "arena", "grouped", "development", false },
{ "jk3/duel8", "maps/mp/duel8.bsp", "duel", "arena", "grouped", "development", false },
{ "jk3/siege_korriban", "maps/mp/siege_korriban.bsp", "siege", "arena", "grouped", "development", false },
