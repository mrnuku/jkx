// Copyright (C) 2026 JKX
#pragma once

// These are rendering presets, not measured properties of the original art.
// Slot zero preserves absolute roughness for unclassified materials.
struct generatedProfile_t {
	const char *name;
	float		metallic;
	float		normalScale;
	int			minimum;
	int			maximum;
};

static const generatedProfile_t generatedProfiles[] = {
	{ "neutral", 0, 1, 0, 100 },	  { "metal", 0.55f, 0.85f, 24, 65 }, { "painted", 0, 0.80f, 30, 70 },
	{ "stone", 0, 1.20f, 55, 95 },	  { "concrete", 0, 1.10f, 60, 95 },	 { "soil", 0, 0.90f, 70, 100 },
	{ "wood", 0, 0.90f, 45, 85 },	  { "foliage", 0, 0.45f, 40, 80 },	 { "fabric", 0, 0.50f, 65, 95 },
	{ "skin", 0, 0.30f, 40, 75 },	  { "plastic", 0, 0.65f, 30, 75 },	 { "rubber", 0, 0.70f, 58, 90 },
	{ "polished", 0, 0.70f, 18, 50 }, { "armor", 0, 0.75f, 25, 65 },	 { "machinery", 0, 1, 25, 70 } };
