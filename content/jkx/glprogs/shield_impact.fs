#version 120
// Copyright (C) 2026 JKX
uniform vec4 hitA;
uniform vec4 hitB;
varying vec3 modelPosition;
varying vec3 eyeNormal;
varying vec3 eyePosition;

vec3 ripple(vec4 hit, float rim) {
	if (hit.w < 0.0) return vec3(0.0);
	float age = hit.w;
	float d = length(modelPosition - hit.xyz);
	// The contact can face away from the viewer. Carry the response around the
	// suit while keeping the sharpest, brightest part at the travelling edge.
	float radius = mix(3.0, 64.0, 1.0 - (1.0 - age) * (1.0 - age));
	float ring = 1.0 - smoothstep(1.2, 4.8, abs(d - radius));
	float wake = smoothstep(-7.0, 1.0, radius - d) * exp(-max(radius - d, 0.0) / 16.0);
	float flash = (1.0 - smoothstep(2.0, 12.0, d)) * (1.0 - smoothstep(0.06, 0.35, age));
	float fresnel = rim * rim;
	float shell = (0.13 + 0.72 * fresnel) * (1.0 - smoothstep(0.09, 0.70, age));
	// Retail gfx/effects/p_shield.jpg, sampled at the 50th, 75th and 99th luminance percentiles.
	vec3 body = vec3(84.0, 95.0, 174.0) / 255.0;
	vec3 edge = vec3(119.0, 136.0, 242.0) / 255.0;
	vec3 peak = vec3(207.0, 230.0, 255.0) / 255.0;
	vec3 wave = body * (shell + 0.45 * wake) + edge * ring;
	return mix(wave, peak, flash) * (1.0 - smoothstep(0.55, 1.0, age));
}

void main() {
	float rim = 1.0 - abs(dot(normalize(eyeNormal), normalize(-eyePosition)));
	gl_FragColor = vec4(ripple(hitA, rim) + ripple(hitB, rim), 1.0);
}
