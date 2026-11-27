#version 330 core

out vec4 FragColor;

in vec3 Normal;
in vec2 TexCoord;

uniform sampler2D Texture0;
uniform vec3 uLightDir = vec3(0.4, 0.8, 0.6);

void main()
{
	vec4 texColor = texture(Texture0, TexCoord);

	// Luz direcional simples: ambiente + difusa
	float diff = max(dot(normalize(Normal), normalize(uLightDir)), 0.0);
	float light = min(0.55 + 0.6 * diff, 1.0);

	FragColor = vec4(texColor.rgb * light, 1.0);
}