#pragma once
#include "Engine/CSceneBase.h"
#include "Engine/CCamera.h"
#include "Engine/CGridAxis.h"
#include "Engine/CShader.h"
#include "Engine/CTextures.h"
#include "Engine/CTimer.h"
#include "Engine/CText.h"

#include "Engine/CPrimitives.h"


// Exercício 1: floresta com árvores, boneco de neve balançando e neve caindo
class Scene0 : public CSceneBase
{
public:
	Scene0();
	~Scene0();

	virtual void DrawScene(float deltaTime);
	virtual void ProcessSceneInput(GLFWwindow* window, float deltaTime);

	// Desenha uma árvore. Parâmetros: posição (x,y,z) e escala (x,y,z)
	void DrawTree(glm::vec3 pos, glm::vec3 scale);

	// Desenha o boneco de neve na posição indicada, inclinado "angle" graus
	void DrawSnowman(glm::vec3 pos, float angle);

	// Desenha os flocos de neve caindo
	void DrawSnow(float time);

private:

	// Desenha uma primitiva com a matriz de modelagem e a cor informadas
	void DrawPart(CPrimitives& prim, const glm::mat4& model, const glm::vec3& color);

	// Camera
	CCamera* pCamera;

	// Shader
	CShader* pShader;

	// Timer
	CTimer* pTimer;

	// Texto
	CText* pText;

	// Primitivas
	CPrimitives sphere;			// esfera de raio 1
	CPrimitives snowflake;		// esfera simples (poucos triângulos) para a neve
	CPrimitives cylinderUnit;	// cilindro de raio 1 e altura 1
	CPrimitives coneUnit;		// cone de raio 1 e altura 1
	CPrimitives plane;			// chão

	// Flocos de neve
	struct Flake
	{
		float x, z;
		float phase;
		float speed;
		float offset;
	};
	std::vector<Flake> flakes;
};