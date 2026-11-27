#include "Scene1.h"
#include <cmath>
#include <cstdlib>
#include <ctime>

// Regras do exercício
static const int   NUM_STACKS = 5;			// total de pilhas
static const int   STACK_CAPACITY = 10;		// cubos por pilha
static const float CUBE_SIZE = 1.0f;		// tamanho do cubo
static const float SPAWN_INTERVAL = 1.0f;	// 1 cubo a cada 1 segundo

// Visual
static const float STACK_SPACING = 1.5f;	// distância entre as pilhas (eixo X)
static const float DROP_HEIGHT = 12.0f;		// altura de onde o cubo começa a cair
static const float FALL_SPEED = 10.0f;		// velocidade da queda (unidades por segundo)

// Número aleatório entre a e b
static float RandRange(float a, float b)
{
	return a + (b - a) * ((float)rand() / (float)RAND_MAX);
}

Scene1::Scene1()
{
	// Cria a câmera
	pCamera = NULL;
	pCamera = new CCamera(glm::vec3(0.0f, 5.5f, 17.0f));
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
	pShader->LoadShader("Primitives", "Scenes/Scene1/Primitives.vert", "Scenes/Scene1/Primitives.frag");

	// Cria o cubo (tamanho 1)
	cube.generateCube(CUBE_SIZE);
	cube.setupBuffers();

	// Semente do gerador de números aleatórios
	srand((unsigned int)time(NULL));

	restarts = 0;
	ResetSimulation();
}

Scene1::~Scene1()
{
	cube.cleanup();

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


void Scene1::ResetSimulation()
{
	cubes.clear();

	for (int i = 0; i < NUM_STACKS; i++)
		stackCount[i] = 0;

	spawnTimer = 0.0f;
}


bool Scene1::AllStacksFull()
{
	for (int i = 0; i < NUM_STACKS; i++)
	{
		if (stackCount[i] < STACK_CAPACITY)
			return false;
	}
	return true;
}


void Scene1::SpawnCube()
{
	// Pilhas que ainda têm espaço
	std::vector<int> available;
	for (int i = 0; i < NUM_STACKS; i++)
	{
		if (stackCount[i] < STACK_CAPACITY)
			available.push_back(i);
	}

	if (available.empty())
		return;

	// Sorteia uma das pilhas disponíveis
	int stack = available[rand() % available.size()];

	StackCube c;
	c.stack = stack;

	// O cubo fica exatamente acima do último cubo da pilha (ou no chão, se estiver vazia)
	c.targetY = CUBE_SIZE * 0.5f + stackCount[stack] * CUBE_SIZE;
	c.y = DROP_HEIGHT;

	// Cor aleatória
	c.color = glm::vec3(RandRange(0.1f, 1.0f), RandRange(0.1f, 1.0f), RandRange(0.1f, 1.0f));

	cubes.push_back(c);
	stackCount[stack]++;
}


void Scene1::DrawScene(float deltaTime)
{
	// Update timer (must be called at start of frame)
	pTimer->Update();

	// Evita saltos grandes (por exemplo, ao arrastar a janela)
	float dt = deltaTime;
	if (dt > 0.25f)
		dt = 0.25f;

	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//                               ATUALIZA A SIMULAÇÃO
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// A cada 1 segundo gera um novo cubo; se todas as pilhas estão completas, reinicia
	spawnTimer += dt;
	if (spawnTimer >= SPAWN_INTERVAL)
	{
		spawnTimer -= SPAWN_INTERVAL;

		if (AllStacksFull())
		{
			ResetSimulation();
			restarts++;
		}
		else
		{
			SpawnCube();
		}
	}

	// Os cubos caem até a posição final
	for (size_t i = 0; i < cubes.size(); i++)
	{
		if (cubes[i].y > cubes[i].targetY)
		{
			cubes[i].y -= FALL_SPEED * dt;
			if (cubes[i].y < cubes[i].targetY)
				cubes[i].y = cubes[i].targetY;
		}
	}

	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//                               DESENHA A CENA
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	// Fundo preto
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glm::mat4 projection = glm::perspective(glm::radians(pCamera->Zoom), ASPECT_RATIO, Z_NEAR, Z_FAR);
	glm::mat4 view = pCamera->GetViewMatrix();

	pShader->Use("Primitives");
	pShader->SetBool("uLit", true);
	pShader->SetMat4("projection", projection);
	pShader->SetMat4("view", view);

	// Posição X da primeira e da última pilha
	float halfWidth = (NUM_STACKS - 1) * STACK_SPACING * 0.5f + 1.0f;

	// Estrutura cinza: base e duas paredes laterais
	glm::vec3 gray(0.45f, 0.45f, 0.45f);
	glm::mat4 m;

	// Base (a parte de cima fica em y = 0, onde apoia o primeiro cubo)
	m = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.15f, 0.0f));
	m = glm::scale(m, glm::vec3(halfWidth * 2.0f + 0.6f, 0.3f, 2.0f));
	DrawBox(m, gray);

	// Parede esquerda
	m = glm::translate(glm::mat4(1.0f), glm::vec3(-(halfWidth + 0.15f), 6.0f, 0.0f));
	m = glm::scale(m, glm::vec3(0.3f, 12.5f, 2.0f));
	DrawBox(m, gray);

	// Parede direita
	m = glm::translate(glm::mat4(1.0f), glm::vec3(halfWidth + 0.15f, 6.0f, 0.0f));
	m = glm::scale(m, glm::vec3(0.3f, 12.5f, 2.0f));
	DrawBox(m, gray);

	// Cubos das pilhas
	for (size_t i = 0; i < cubes.size(); i++)
	{
		float x = (cubes[i].stack - (NUM_STACKS - 1) * 0.5f) * STACK_SPACING;

		m = glm::translate(glm::mat4(1.0f), glm::vec3(x, cubes[i].y, 0.0f));
		DrawBox(m, cubes[i].color);
	}

	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//                               TEXTO NA TELA
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	glDisable(GL_DEPTH_TEST);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	projection = glm::ortho(0.0f, static_cast<float>(SCR_WIDTH), 0.0f, static_cast<float>(SCR_HEIGHT));

	pShader->Use("Text2D");
	pShader->SetMat4("projection", projection);
	pShader->SetVec3("textColor", 1.0f, 1.0f, 1.0f);

	pText->RenderText(std::format("CamPosition\tx: {0:.2f} \t y: {1:.2f} \t z: {2:.2f}", pCamera->Position.x, pCamera->Position.y, pCamera->Position.z), 5.0f, 100.0f, 0.3f);
	pText->RenderText(std::format("Cubos: {0} / {1}\tReinicios: {2}", (int)cubes.size(), NUM_STACKS * STACK_CAPACITY, restarts), 5.0f, 80.0f, 0.3f);
	pText->RenderText(std::format("Pilhas: {0} | {1} | {2} | {3} | {4}", stackCount[0], stackCount[1], stackCount[2], stackCount[3], stackCount[4]), 5.0f, 60.0f, 0.3f);
	pText->RenderText("[R] Reiniciar", 5.0f, 40.0f, 0.3f);
	pText->RenderText(std::format("FPS: {0:.0f}\tDeltatime: {1:.2f}ms\tTimer: {2:.2f}s", pTimer->GetFPS(), pTimer->GetDeltaTime(), pTimer->GetTime() / 1000), 5.0f, 10.0f, 0.3f);
	glEnable(GL_DEPTH_TEST);
}


void Scene1::ProcessSceneInput(GLFWwindow* window, float deltaTime)
{
	InputManager& input = InputManager::GetInstance();

	// Reinicia a simulação
	if (input.IsKeyJustPressed(GLFW_KEY_R))
		ResetSimulation();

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


void Scene1::DrawBox(const glm::mat4& model, const glm::vec3& color)
{
	pShader->SetMat4("model", model);
	pShader->SetVec4("Color", glm::vec4(color, 1.0f));
	cube.render();
}