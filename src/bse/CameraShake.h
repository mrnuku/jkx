// Copyright (C) 2026 JKX
#pragma once

namespace openq4::bse {

// -1 means no shake yet. Multiple impulses and chained overrides are ambiguous.
constexpr int NativeShakeSlot( int previous, int index, float radius ) {
	return previous == -1 && radius == 0 ? index : -2;
}

// Descending ranges are intentional on several ship impacts. The FX
// scheduler passes a sampled integer radius to the client.
constexpr bool ValidCameraShake( float a, float b, float nearRadius, float farRadius ) {
	return a >= 0 && b >= 0 && a <= 65536 && b <= 65536 && nearRadius >= 1 && farRadius >= 1 && nearRadius <= 131072 &&
		   farRadius <= 131072;
}

// Outside the sphere, leave any previous shake alone. Exactly on the
// boundary the original event still replaces it, at zero amplitude.
constexpr float CameraShakeAmplitude( float intensity, int radius, float distance ) {
	return radius > 0 && distance <= radius ? intensity * ( 1.0f - distance / radius ) : -1.0f;
}

} // namespace openq4::bse
