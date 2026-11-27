#include "Scene2.h"
#include <cmath>

// Índices das texturas (o nome de cada arquivo é o seu lugar na cena)
enum
{
	TEX_PAREDES = 0,
	TEX_TELHADO,
	TEX_PORTA,
	TEX_JANELA,
	TEX_CAIXA,
	TEX_GRAMA
};

// Medidas da casa
static const float HOUSE_WIDTH = 8.0f;		// largura (eixo X)
static const float HOUSE_DEPTH = 5.0f;		// profundidade (eixo Z)
static const float WALL_HEIGHT = 3.0f;		// altura das paredes
static const float ROOF_RISE = 2.0f;		// altura do telhado acima das paredes
static const float ROOF_OVERHANG = 0.5f;	// quanto o telhado passa da parede

// Tamanho, em unidades, que uma repetição de cada textura ocupa
static const float WALL_TEXTURE_SIZE = 2.0f;
static const float ROOF_TEXTURE_SIZE = 2.5f;
static const float GROUND_TEXTURE_SIZE = 4.0f;

Scene2::Scene2()
{
	// Cria a câmera (vê a casa de frente, um pouco pela esquerda)
	pCamera = NULL;
	pCamera = new CCamera(glm::vec3(-5.0f, 2.0f, 10.0f), glm::vec3(0.0f, 1.0f, 0.0f), -62.0f, -3.0f);
	pCamera->MovementSpeed = 100.0f;

	// Cria o Timer
	pTimer = NULL;
	pTimer = new CTimer();
	pTimer->Init();

	// Cria gerenciador de impressão de texto na tela
	pText = NULL;
	pText = new CText();
	pText->InitTextManager();

	// Cria os shaders
	pShader = NULL;
	pShader = new CShader();
	pShader->LoadShader("Text2D", "Scenes/Common/Text2D.vert", "Scenes/Common/Text2D.frag");
	pShader->LoadShader("Solid", "Scenes/Scene2/Solid.vert", "Scenes/Scene2/Solid.frag");

	// Cria o gerenciador de texturas
	pTextures = NULL;
	pTextures = new CTextures();
	pTextures->LoadTextureAnisotropic(TEX_PAREDES, "Scenes/Scene2/paredes.jpg");
	pTextures->LoadTextureAnisotropic(TEX_TELHADO, "Scenes/Scene2/telhado.bmp");
	pTextures->LoadTextureAnisotropic(TEX_PORTA, "Scenes/Scene2/porta.jpg");
	pTextures->LoadTextureAnisotropic(TEX_JANELA, "Scenes/Scene2/janela.bmp");
	pTextures->LoadTextureAnisotropic(TEX_CAIXA, "Scenes/Scene2/caixa.BMP");
	pTextures->LoadTextureAnisotropic(TEX_GRAMA, "Scenes/Scene2/grass.bmp");

	// Cubo de tamanho 1 (cada face recebe a textura inteira)
	cube.generateCube(1.0f);
	cube.setupBuffers();

	// Quadrado 1x1 no plano XY, de frente para +Z
	// 	  posição (x,y,z)      normal (x,y,z)    textura (s,t)
	float quadData[] =
	{
		-0.5f, -0.5f, 0.0f,		0.0f, 0.0f, 1.0f,	0.0f, 0.0f,
		 0.5f, -0.5f, 0.0f,		0.0f, 0.0f, 1.0f,	1.0f, 0.0f,
		 0.5f,  0.5f, 0.0f,		0.0f, 0.0f, 1.0f,	1.0f, 1.0f,

		 0.5f,  0.5f, 0.0f,		0.0f, 0.0f, 1.0f,	1.0f, 1.0f,
		-0.5f,  0.5f, 0.0f,		0.0f, 0.0f, 1.0f,	0.0f, 1.0f,
		-0.5f, -0.5f, 0.0f,		0.0f, 0.0f, 1.0f,	0.0f, 0.0f
	};
	CreateMesh(quad, quadData, 6);

	// Triângulo de base 1 e altura 1, de frente para +Z
	float gableData[] =
	{
		-0.5f, 0.0f, 0.0f,		0.0f, 0.0f, 1.0f,	0.0f, 0.0f,
		 0.5f, 0.0f, 0.0f,		0.0f, 0.0f, 1.0f,	1.0f, 0.0f,
		 0.0f, 1.0f, 0.0f,		0.0f, 0.0f, 1.0f,	0.5f, 1.0f
	};
	CreateMesh(gable, gableData, 3);
}

Scene2::~Scene2()
{
	cube.cleanup();
	DestroyMesh(quad);
	DestroyMesh(gable);

	if (pCamera)
	{
		delete pCamera;
		pCamera = NULL;
	}

	if (pShader)
	{
		delete pShader;
		pShader = NULL;
	}

	if (pTextures)
	{
		delete pTextures;
		pTextures = NULL;
	}

	if (pTimer)
	{
		delete pTimer;
		pTimer = NULL;
	}

	if (pText)
	{
		delete pText;
		pText = NULL;
	}
}


void Scene2::CreateMesh(Mesh& mesh, const float* data, int vertexCount)
{
	mesh.vertexCount = vertexCount;

	glGenVertexArrays(1, &mesh.VAO);
	glGenBuffers(1, &mesh.VBO);

	glBindVertexArray(mesh.VAO);
	glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);
	glBufferData(GL_ARRAY_BUFFER, vertexCount * 8 * sizeof(float), data, GL_STATIC_DRAW);

	int stride = 8 * sizeof(float);

	// Atributo 0: Posição do vértice
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
	glEnableVertexAttribArray(0);

	// Atributo 1: Normal
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	// Atributo 2: Coordenada de textura
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
	glEnableVertexAttribArray(2);

	glBindVertexArray(0);
}


void Scene2::DestroyMesh(Mesh& mesh)
{
	glDeleteVertexArrays(1, &mesh.VAO);
	glDeleteBuffers(1, &mesh.VBO);
}


void Scene2::DrawMesh(Mesh& mesh, const glm::mat4& model, unsigned int textureId, glm::vec2 tile)
{
	pShader->SetMat4("model", model);
	pShader->SetVec2("uTile", tile);

	glActiveTexture(GL_TEXTURE0);
	pTextures->ApplyTexture(textureId);
	pShader->SetInt("Texture0", 0);

	glBindVertexArray(mesh.VAO);
	glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
	glBindVertexArray(0);
}


void Scene2::DrawBox(const glm::mat4& model, unsigned int textureId)
{
	pShader->SetMat4("model", model);
	pShader->SetVec2("uTile", glm::vec2(1.0f, 1.0f));

	glActiveTexture(GL_TEXTURE0);
	pTextures->ApplyTexture(textureId);
	pShader->SetInt("Texture0", 0);

	cube.render();
}


void Scene2::DrawScene(float deltaTime)
{
	// Update timer (must be called at start of frame)
	pTimer->Update();

	// Céu preto
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glm::mat4 projection = glm::perspective(glm::radians(pCamera->Zoom), ASPECT_RATIO, Z_NEAR, Z_FAR);
	glm::mat4 view = pCamera->GetViewMatrix();

	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//                               DESENHA OS OBJETOS DA CENA (INÍCIO)
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	pShader->Use("Solid");
	pShader->SetMat4("projection", projection);
	pShader->SetMat4("view", view);

	DrawGround();
	DrawHouse();
	DrawCrates();

	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//                               DESENHA OS OBJETOS DA CENA (FIM)
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	// Draw text on the screen (disable depth test and use orthographic projection)
	glDisable(GL_DEPTH_TEST);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	projection = glm::ortho(0.0f, static_cast<float>(SCR_WIDTH), 0.0f, static_cast<float>(SCR_HEIGHT));

	pShader->Use("Text2D");
	pShader->SetMat4("projection", projection);
	pShader->SetVec3("textColor", 1.0f, 1.0f, 1.0f);

	pText->RenderText(std::format("CamPosition\tx: {0:.2f} \t y: {1:.2f} \t z: {2:.2f}", pCamera->Position.x, pCamera->Position.y, pCamera->Position.z), 5.0f, 100.0f, 0.3f);
	pText->RenderText(std::format("CamFoward\tx: {0:.2f} \t y: {1:.2f} \t z: {2:.2f}", pCamera->Front.x, pCamera->Front.y, pCamera->Front.z), 5.0f, 80.0f, 0.3f);
	pText->RenderText(std::format("FPS: {0:.0f}\tDeltatime: {1:.2f}ms\tTimer: {2:.2f}s", pTimer->GetFPS(), pTimer->GetDeltaTime(), pTimer->GetTime() / 1000), 5.0f, 10.0f, 0.3f);
	glEnable(GL_DEPTH_TEST);
}


void Scene2::ProcessSceneInput(GLFWwindow* window, float deltaTime)
{
	InputManager& input = InputManager::GetInstance();

	// Camera movement
	if (input.IsKeyPressed(GLFW_KEY_W))
		pCamera->ProcessKeyboard(FORWARD, deltaTime);
	if (input.IsKeyPressed(GLFW_KEY_S))
		pCamera->ProcessKeyboard(BACKWARD, deltaTime);
	if (input.IsKeyPressed(GLFW_KEY_A))
		pCamera->ProcessKeyboard(LEFT, deltaTime);
	if (input.IsKeyPressed(GLFW_KEY_D))
		pCamera->ProcessKeyboard(RIGHT, deltaTime);
	if (input.IsKeyPressed(GLFW_KEY_E))
		pCamera->ProcessKeyboard(UP, deltaTime);
	if (input.IsKeyPressed(GLFW_KEY_Q))
		pCamera->ProcessKeyboard(DOWN, deltaTime);

	// Increase/decrease movement speed
	if (input.IsKeyPressed(GLFW_KEY_LEFT_SHIFT))
		pCamera->MovementSpeed = SPEED_MULTIPLIER;
	else
		pCamera->MovementSpeed = SPEED;

	// Process mouse movement
	glm::vec2 mouseDelta = input.GetMouseDelta();
	if (mouseDelta.x != 0.0f || mouseDelta.y != 0.0f)
	{
		pCamera->ProcessMouseMovement(mouseDelta.x, mouseDelta.y);
	}

	// Process scroll
	float scrollOffset = input.GetScrollOffset();
	if (scrollOffset != 0.0f)
	{
		pCamera->ProcessMouseScroll(scrollOffset);
	}
}


// Chão de grama: quadrado de 100 x 100 deitado no plano XZ, com a textura repetida
void Scene2::DrawGround()
{
	float size = 100.0f;

	glm::mat4 model = glm::mat4(1.0f);
	model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
	model = glm::scale(model, glm::vec3(size, size, 1.0f));

	float repeat = size / GROUND_TEXTURE_SIZE;
	DrawMesh(quad, model, TEX_GRAMA, glm::vec2(repeat, repeat));
}


// Casa: 4 paredes, 2 empenas (triângulos), 2 águas de telhado, porta e janela
void Scene2::DrawHouse()
{
	float halfW = HOUSE_WIDTH * 0.5f;
	float halfD = HOUSE_DEPTH * 0.5f;
	glm::mat4 model;

	// Parede da frente (+Z)
	model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, WALL_HEIGHT * 0.5f, halfD));
	model = glm::scale(model, glm::vec3(HOUSE_WIDTH, WALL_HEIGHT, 1.0f));
	DrawMesh(quad, model, TEX_PAREDES, glm::vec2(HOUSE_WIDTH / WALL_TEXTURE_SIZE, WALL_HEIGHT / WALL_TEXTURE_SIZE));

	// Parede de trás (-Z)
	model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, WALL_HEIGHT * 0.5f, -halfD));
	model = glm::rotate(model, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	model = glm::scale(model, glm::vec3(HOUSE_WIDTH, WALL_HEIGHT, 1.0f));
	DrawMesh(quad, model, TEX_PAREDES, glm::vec2(HOUSE_WIDTH / WALL_TEXTURE_SIZE, WALL_HEIGHT / WALL_TEXTURE_SIZE));

	// Parede da esquerda (-X)
	model = glm::translate(glm::mat4(1.0f), glm::vec3(-halfW, WALL_HEIGHT * 0.5f, 0.0f));
	model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	model = glm::scale(model, glm::vec3(HOUSE_DEPTH, WALL_HEIGHT, 1.0f));
	DrawMesh(quad, model, TEX_PAREDES, glm::vec2(HOUSE_DEPTH / WALL_TEXTURE_SIZE, WALL_HEIGHT / WALL_TEXTURE_SIZE));

	// Parede da direita (+X)
	model = glm::translate(glm::mat4(1.0f), glm::vec3(halfW, WALL_HEIGHT * 0.5f, 0.0f));
	model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	model = glm::scale(model, glm::vec3(HOUSE_DEPTH, WALL_HEIGHT, 1.0f));
	DrawMesh(quad, model, TEX_PAREDES, glm::vec2(HOUSE_DEPTH / WALL_TEXTURE_SIZE, WALL_HEIGHT / WALL_TEXTURE_SIZE));

	// Empena da esquerda (triângulo sobre a parede)
	model = glm::translate(glm::mat4(1.0f), glm::vec3(-halfW, WALL_HEIGHT, 0.0f));
	model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	model = glm::scale(model, glm::vec3(HOUSE_DEPTH, ROOF_RISE, 1.0f));
	DrawMesh(gable, model, TEX_PAREDES, glm::vec2(HOUSE_DEPTH / WALL_TEXTURE_SIZE, ROOF_RISE / WALL_TEXTURE_SIZE));

	// Empena da direita
	model = glm::translate(glm::mat4(1.0f), glm::vec3(halfW, WALL_HEIGHT, 0.0f));
	model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	model = glm::scale(model, glm::vec3(HOUSE_DEPTH, ROOF_RISE, 1.0f));
	DrawMesh(gable, model, TEX_PAREDES, glm::vec2(HOUSE_DEPTH / WALL_TEXTURE_SIZE, ROOF_RISE / WALL_TEXTURE_SIZE));

	// Telhado: duas águas que se encontram na cumeeira (y = WALL_HEIGHT + ROOF_RISE, z = 0)
	float run = halfD + ROOF_OVERHANG;							// distância horizontal da cumeeira até o beiral
	float slope = ROOF_RISE / halfD;							// inclinação (altura / distância)
	float drop = run * slope;									// quanto o beiral fica abaixo da cumeeira
	float roofLength = sqrtf(run * run + drop * drop);			// comprimento de cada água
	float roofWidth = HOUSE_WIDTH + 2.0f * ROOF_OVERHANG;		// largura do telhado (passa das paredes)
	float roofAngle = atanf(slope);							// ângulo do telhado (radianos)
	float ridgeY = WALL_HEIGHT + ROOF_RISE;
	float centerY = ridgeY - drop * 0.5f;
	float centerZ = run * 0.5f;

	glm::vec2 roofTile(roofWidth / ROOF_TEXTURE_SIZE, roofLength / ROOF_TEXTURE_SIZE);

	// Água da frente (+Z)
	model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, centerY, centerZ));
	model = glm::rotate(model, roofAngle - glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
	model = glm::scale(model, glm::vec3(roofWidth, roofLength, 1.0f));
	DrawMesh(quad, model, TEX_TELHADO, roofTile);

	// Água de trás (-Z)
	model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, centerY, -centerZ));
	model = glm::rotate(model, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	model = glm::rotate(model, roofAngle - glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
	model = glm::scale(model, glm::vec3(roofWidth, roofLength, 1.0f));
	DrawMesh(quad, model, TEX_TELHADO, roofTile);

	// Janela na parede da frente (um pouco à frente da parede, para não "brigar" com ela)
	model = glm::translate(glm::mat4(1.0f), glm::vec3(-1.6f, 1.7f, halfD + 0.02f));
	model = glm::scale(model, glm::vec3(1.5f, 1.5f, 1.0f));
	DrawMesh(quad, model, TEX_JANELA, glm::vec2(1.0f, 1.0f));

	// Porta na parede da frente (a textura tem proporção 1:2)
	model = glm::translate(glm::mat4(1.0f), glm::vec3(1.6f, 1.1f, halfD + 0.02f));
	model = glm::scale(model, glm::vec3(1.1f, 2.2f, 1.0f));
	DrawMesh(quad, model, TEX_PORTA, glm::vec2(1.0f, 1.0f));
}


// Três caixotes à direita da casa: dois no chão e um em cima
void Scene2::DrawCrates()
{
	glm::mat4 model;

	// Caixote grande (tamanho 2)
	model = glm::translate(glm::mat4(1.0f), glm::vec3(7.4f, 1.0f, -0.5f));
	model = glm::rotate(model, glm::radians(8.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	model = glm::scale(model, glm::vec3(2.0f));
	DrawBox(model, TEX_CAIXA);

	// Caixote médio (tamanho 1.5), na frente do grande
	model = glm::translate(glm::mat4(1.0f), glm::vec3(5.5f, 0.75f, 0.9f));
	model = glm::rotate(model, glm::radians(-6.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	model = glm::scale(model, glm::vec3(1.5f));
	DrawBox(model, TEX_CAIXA);

	// Caixote pequeno (tamanho 1), empilhado em cima do médio
	model = glm::translate(glm::mat4(1.0f), glm::vec3(5.5f, 2.0f, 0.9f));
	model = glm::rotate(model, glm::radians(12.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	DrawBox(model, TEX_CAIXA);
}