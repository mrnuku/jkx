// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {
constexpr bool TrainRootAttachment( bool multiplayer, bool train, bool fighter, bool placed, bool skeletal ) {
	return !multiplayer && train && !fighter && !placed && skeletal;
}

// SP_func_static and SP_func_rotating in Academy MP send a ten-bit percentage. CG_Mover treats zero as
// unscaled. Bake it into model2, never into the brush or its collision.
constexpr float RotorModelScale( float percent ) {
	return percent < 1 ? 1.0f : ( percent >= 1023 ? 1023 : int( percent ) ) / 100.0f;
}

constexpr float MoverModelScale( bool academy, bool multiplayer, bool staticOrRotating, float percent ) {
	return academy && multiplayer && staticOrRotating ? RotorModelScale( percent ) : 1.0f;
}

constexpr bool MoverModelAttachment( bool multiplayer, bool fighterTrain, bool placedModel, bool skeletal ) {
	// SP fighter trains and rigid replacements already have a presentation
	// owner. A Ghoul2 model is not a rigid MD3 (Academy MP clears its index).
	return !placedModel && !skeletal && ( multiplayer || !fighterTrain );
}
}
