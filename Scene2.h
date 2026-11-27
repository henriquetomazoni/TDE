#pragma once
#pragma once
#include "Engine/CSceneBase.h"
#include "Engine/CCamera.h"
#include "Engine/CShader.h"
#include "Engine/CTextures.h"
#include "Engine/CTimer.h"
#include "Engine/CText.h"

#include "Engine/CPrimitives.h"


// Exercício 3: casa de madeira e caixotes, todos com textura (pasta Exer3)
class Scene2 : public CSceneBase
{
public:
	Scene2();
	~Scene2();

	virtual void DrawScene(float deltaTime);
	virtual void ProcessSceneInput(GLFWwindow* window, float deltaTime);

	void DrawGround();
	void DrawHouse();
	void DrawCrates();

private:

	// Malha simples (triângulos com posição, normal e coordenada de textura)
	struct Mesh
	{
		unsigned int VAO;
		unsigned int VBO;
		int vertexCount;
	};

	void CreateMesh(Mesh& mesh, const float* data, int vertexCount);
	void DestroyMesh(Mesh& mesh);

	// Desenha uma malha com a matriz de modelagem, a textura e a repetição (tile) informadas
	void DrawMesh(Mesh& mesh, const glm::mat4& model, unsigned int textureId, glm::vec2 tile);

	// Desenha um cubo texturizado
	void DrawBox(const glm::mat4& model, unsigned int textureId);

	// Camera
	CCamera* pCamera;

	// Shader
	CShader* pShader;

	// Textures
	CTextures* pTextures;

	// Timer
	CTimer* pTimer;

	// Texto
	CText* pText;

	// Primitivas
	CPrimitives cube;		// cubo de tamanho 1 (caixotes)
	Mesh quad;				// quadrado 1x1 no plano XY (paredes, telhado, chão, porta e janela)
	Mesh gable;				// triângulo (empena da casa)
};