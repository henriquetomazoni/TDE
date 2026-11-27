#version 330 core

out vec4 FragColor;

in vec3 Normal;
in vec3 FragPos;

uniform vec4 Color = vec4(1.0, 1.0, 1.0, 1.0);
uniform bool uUnlit = false;     // true: desenha só a cor (usado na neve)
uniform bool uGround = false;    // true: gradiente rosa -> branco do chão
uniform vec3 uCamPos = vec3(0.0);
uniform vec3 uLightDir = vec3(0.4, 0.8, 0.6);

void main()
{
	vec3 baseColor = Color.rgb;

	if (uGround)
	{
		// Rosa perto da câmera, branco ao longe
		float t = clamp(distance(FragPos, uCamPos) / 40.0, 0.0, 1.0);
		baseColor = mix(vec3(1.0, 0.55, 0.85), vec3(1.0, 1.0, 1.0), t);
	}

	if (uUnlit)
	{
		FragColor = vec4(baseColor, 1.0);
		return;
	}

	// Luz direcional simples: ambiente + difusa
	vec3 N = normalize(Normal);
	vec3 L = normalize(uLightDir);
	float diff = max(dot(N, L), 0.0);
	float light = min(0.35 + 0.75 * diff, 1.0);

	FragColor = vec4(baseColor * light, 1.0);
}