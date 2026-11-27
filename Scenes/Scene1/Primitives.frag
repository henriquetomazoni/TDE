#version 330 core

out vec4 FragColor;

in vec3 Normal;
in vec2 TexCoord;

uniform sampler2D Texture0;
uniform vec4 Color = vec4(1.0, 1.0, 1.0, 1.0);
uniform bool isTextured = false;

// Iluminação simples (desligada por padrão, para não alterar as outras cenas)
uniform bool uLit = false;
uniform vec3 uLightDir = vec3(0.4, 0.8, 0.6);

void main()
{
	vec4 baseColor;

	if (isTextured)
		baseColor = texture(Texture0, TexCoord);
	else
		baseColor = Color;

	if (uLit)
	{
		// Luz direcional: ambiente + difusa (cada face do cubo fica com um tom)
		float diff = max(dot(normalize(Normal), normalize(uLightDir)), 0.0);
		float light = min(0.35 + 0.75 * diff, 1.0);
		baseColor = vec4(baseColor.rgb * light, baseColor.a);
	}

	FragColor = baseColor;
}