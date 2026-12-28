// Copyright (C) 2026 JKX
static void AppendBeamLine( idStr &effects, const char *root, const char *layer, float duration, int width,
							const char *tint ) {
	effects += va( "spawner \"%s\" { count 1,1 locked\n"
				   "line { duration %.3f,%.3f blend add material \"%s_%s\"\n"
				   "start { size { point 0.1 } tint { point %s } fade { point 1 } "
				   "length { line 0,0,0,0,0,0 useEndOrigin } }\n"
				   "motion { size { envelope linear } fade { envelope linear } }\n"
				   "end { size { point %d } fade { point 0 } }\n}\n}\n",
				   layer, duration, duration, root, layer, tint, width );
}
