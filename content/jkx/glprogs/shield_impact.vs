#version 120
varying vec3 modelPosition;
varying vec3 eyeNormal;
varying vec3 eyePosition;
void main() {
	modelPosition = gl_Vertex.xyz;
	eyeNormal = gl_NormalMatrix * gl_Normal;
	eyePosition = (gl_ModelViewMatrix * gl_Vertex).xyz;
	gl_Position = ftransform();
}
