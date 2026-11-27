#pragma once
#include "Engine/CSceneBase.h"
#include "Engine/CCamera.h"
#include "Engine/CGridAxis.h"
#include "Engine/CShader.h"
#include "Engine/CTextures.h"
#include "Engine/CTimer.h"
#include "Engine/CText.h"

#include "Engine/CPrimitives.h"


// Exercício 2: empilhamento de cubos
//  - 5 pilhas, cada uma com capacidade para 10 cubos (tamanho 1)
//  - 1 cubo com cor aleatória é gerado a cada 1 segundo e inserido em uma pilha aleatória
//  - a simulação reinicia quando todas as pilhas estão completas
class Scene1 : public CSceneBase
{
public:
	Scene1();
	~Scene1();

	virtual void DrawScene(float deltaTime);
	virtual void ProcessSceneInput(GLFWwindow* window, float deltaTime);

	// Reinicia a simulação (esvazia todas as pilhas)
	void ResetSimulation();

	// Gera um cubo aleatório e o insere em uma das pilhas que ainda tem espaço
	void SpawnCube();

	// Retorna true quando todas as pilhas estão completas
	bool AllStacksFull();

private:

	// Desenha um cubo com a matriz de modelagem e a cor informadas
	void DrawBox(const glm::mat4& model, const glm::vec3& color);

	// Camera
	CCamera* pCamera;

	// Shader
	CShader* pShader;

	// Timer
	CTimer* pTimer;

	// Texto
	CText* pText;

	// Primitivas
	CPrimitives cube;		// cubo de tamanho 1

	// Cubo da simulação
	struct StackCube
	{
		int stack;			// pilha onde o cubo foi inserido
		float y;			// altura atual (centro do cubo)
		float targetY;		// altura final (centro do cubo)
		glm::vec3 color;	// cor aleatória
	};
	std::vector<StackCube> cubes;

	// Quantidade de cubos em cada pilha
	int stackCount[5];

	// Tempo acumulado desde o último cubo gerado
	float spawnTimer;

	// Quantas vezes a simulação reiniciou
	int restarts;
};