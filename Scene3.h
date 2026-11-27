#pragma once
#include "Engine/CSceneBase.h"
#include "Engine/CCamera.h"
#include "Engine/CShader.h"
#include "Engine/CTextures.h"
#include "Engine/CTimer.h"
#include "Engine/CText.h"

#include "CCasaLoader.h"


// Exercício 4: loader do arquivo Casa.txt
class Scene3 : public CSceneBase
{
public:
	Scene3();
	~Scene3();

	virtual void DrawScene(float deltaTime);
	virtual void ProcessSceneInput(GLFWwindow* window, float deltaTime);

	void DrawGround();
	void DrawHouse();

private:

	// Quadrado 1x1 no plano XY (usado no chão)
	void CreateQuad();
	void DestroyQuad();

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

	// Casa carregada do arquivo Casa.txt
	CCasaLoader casa;

	// Chão (posição e tamanho calculados a partir da casa)
	unsigned int quadVAO, quadVBO;
	glm::vec3 groundPos;
	float groundSize;
	float groundTileSize;

	// Escala da velocidade da câmera (proporcional ao tamanho da casa)
	float moveScale;
};