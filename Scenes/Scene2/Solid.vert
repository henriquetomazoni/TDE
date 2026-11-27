#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

// Repetição da textura (quantas vezes ela se repete na superfície)
uniform vec2 uTile = vec2(1.0, 1.0);

out vec3 Normal;
out vec2 TexCoord;

void main()
{
	// Matriz normal: mantém a iluminação correta mesmo com escala não uniforme
	Normal = mat3(transpose(inverse(model))) * aNormal;

	TexCoord = aTexCoord * uTile;

	gl_Position = projection * view * model * vec4(aPos, 1.0);
}