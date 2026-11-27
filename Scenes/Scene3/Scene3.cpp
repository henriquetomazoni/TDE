#include "Scene3.h"
#include <cmath>

// Arquivos da cena
static const char* HOUSE_FILE = "Scenes/Scene3/Casa.txt";
static const char* TEXTURE_FOLDER = "Scenes/Scene3/";
static const char* WALL_TEXTURE = "B1.jpg";
static const char* ROOF_TEXTURE = "R1.bmp";
static const char* GROUND_TEXTURE = "grass.bmp";

// O chão e a câmera se ajustam ao tamanho da casa lido do arquivo.
// Aqui ficam só proporções, nenhuma medida da casa.
static const float GROUND_SCALE = 20.0f;			// o chão tem 20 vezes o tamanho da casa
static const float GRASS_TILES_PER_HOUSE = 3.0f;	// a grama se repete 3 vezes ao longo da casa
static const float CAMERA_SPEED_DIVISOR = 5.0f;		// velocidade da câmera = tamanho da casa / 5
static const glm::vec3 CAMERA_DIRECTION(-0.5f, 0.15f, 0.85f);	// por onde a câmera vê a casa (de frente, pela esquerda)

// A textura de índice 0 é a grama; as da casa vêm depois
static const unsigned int GROUND_TEXTURE_ID = 0;

Scene3::Scene3()
{
	pCamera = NULL;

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
	pShader->LoadShader("Solid", "Scenes/Scene3/Solid.vert", "Scenes/Scene3/Solid.frag");

	// Lê o arquivo Casa.txt
	casa.Load(HOUSE_FILE, WALL_TEXTURE, ROOF_TEXTURE);

	// Tamanho da casa, calculado a partir dos dados lidos do arquivo
	glm::vec3 center = casa.GetCenter();
	glm::vec3 size = casa.GetSize();
	float radius = glm::length(size) * 0.5f;		// raio da esfera que envolve a casa
	if (radius <= 0.0f)
		radius = 1.0f;								// arquivo não encontrado ou vazio
	float horizontal = (size.x > size.z) ? size.x : size.z;
	if (horizontal <= 0.0f)
		horizontal = 1.0f;

	// Cria a câmera, longe o bastante para enxergar a casa inteira
	float distance = radius / tanf(glm::radians(ZOOM) * 0.5f);
	glm::vec3 position = center + glm::normalize(CAMERA_DIRECTION) * distance;
	glm::vec3 front = glm::normalize(center - position);
	float yaw = glm::degrees(atan2f(front.z, front.x));
	float pitch = glm::degrees(asinf(front.y));
	pCamera = new CCamera(position, glm::vec3(0.0f, 1.0f, 0.0f), yaw, pitch);
	pCamera->MovementSpeed = 100.0f;

	// Chão: centrado embaixo da casa
	groundPos = glm::vec3(center.x, casa.GetMin().y, center.z);
	groundSize = horizontal * GROUND_SCALE;
	groundTileSize = horizontal / GRASS_TILES_PER_HOUSE;

	// A câmera anda mais rápido em casas maiores
	moveScale = radius / CAMERA_SPEED_DIVISOR;

	// Cria o gerenciador de texturas
	pTextures = NULL;
	pTextures = new CTextures();
	pTextures->LoadTextureAnisotropic(GROUND_TEXTURE_ID, (std::string(TEXTURE_FOLDER) + GROUND_TEXTURE).c_str());

	// Uma textura para cada grupo de triângulos da casa
	for (int i = 0; i < casa.GetGroupCount(); i++)
	{
		std::string path = std::string(TEXTURE_FOLDER) + casa.GetGroupTexture(i);
		pTextures->LoadTextureAnisotropic(GROUND_TEXTURE_ID + 1 + i, path.c_str());
	}

	CreateQuad();
}

Scene3::~Scene3()
{
	casa.Cleanup();
	DestroyQuad();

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


void Scene3::CreateQuad()
{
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

	glGenVertexArrays(1, &quadVAO);
	glGenBuffers(1, &quadVBO);

	glBindVertexArray(quadVAO);
	glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(quadData), quadData, GL_STATIC_DRAW);

	int stride = 8 * sizeof(float);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
	glEnableVertexAttribArray(0);

	glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
	glEnableVertexAttribArray(2);

	glBindVertexArray(0);
}


void Scene3::DestroyQuad()
{
	glDeleteVertexArrays(1, &quadVAO);
	glDeleteBuffers(1, &quadVBO);
}


void Scene3::DrawScene(float deltaTime)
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
	pText->RenderText(std::format("Casa.txt: {0} triangulos", casa.GetTriangleCount()), 5.0f, 60.0f, 0.3f);
	pText->RenderText(std::format("FPS: {0:.0f}\tDeltatime: {1:.2f}ms\tTimer: {2:.2f}s", pTimer->GetFPS(), pTimer->GetDeltaTime(), pTimer->GetTime() / 1000), 5.0f, 10.0f, 0.3f);
	glEnable(GL_DEPTH_TEST);
}


void Scene3::ProcessSceneInput(GLFWwindow* window, float deltaTime)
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

	// Increase/decrease movement speed (proporcional ao tamanho da casa)
	if (input.IsKeyPressed(GLFW_KEY_LEFT_SHIFT))
		pCamera->MovementSpeed = SPEED_MULTIPLIER * moveScale;
	else
		pCamera->MovementSpeed = SPEED * moveScale;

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


// Chão de grama: quadrado deitado no plano XZ, com a textura repetida
void Scene3::DrawGround()
{
	glm::mat4 model = glm::translate(glm::mat4(1.0f), groundPos);
	model = glm::rotate(model, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
	model = glm::scale(model, glm::vec3(groundSize, groundSize, 1.0f));

	float repeat = groundSize / groundTileSize;
	pShader->SetMat4("model", model);
	pShader->SetVec2("uTile", glm::vec2(repeat, repeat));

	glActiveTexture(GL_TEXTURE0);
	pTextures->ApplyTexture(GROUND_TEXTURE_ID);
	pShader->SetInt("Texture0", 0);

	glBindVertexArray(quadVAO);
	glDrawArrays(GL_TRIANGLES, 0, 6);
	glBindVertexArray(0);
}


// Casa lida do arquivo: um desenho por grupo de textura
void Scene3::DrawHouse()
{
	pShader->SetMat4("model", glm::mat4(1.0f));
	pShader->SetVec2("uTile", glm::vec2(1.0f, 1.0f));

	for (int i = 0; i < casa.GetGroupCount(); i++)
	{
		glActiveTexture(GL_TEXTURE0);
		pTextures->ApplyTexture(GROUND_TEXTURE_ID + 1 + i);
		pShader->SetInt("Texture0", 0);

		casa.DrawGroup(i);
	}
}