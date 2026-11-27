#include "Scene0.h"
#include <cmath>
#include <cstdlib>

// Ângulo máximo do balanço do boneco de neve (graus) e velocidade do balanço
static const float SNOWMAN_MAX_ANGLE = 45.0f;
static const float SNOWMAN_SWING_SPEED = 2.0f;

// Neve
static const int   FLAKE_COUNT = 250;
static const float SNOW_HEIGHT = 12.0f;

// Número aleatório entre a e b
static float RandRange(float a, float b)
{
	return a + (b - a) * ((float)rand() / (float)RAND_MAX);
}

Scene0::Scene0()
{
	// Cria a câmera
	pCamera = NULL;
	pCamera = new CCamera(glm::vec3(0.0f, 2.5f, 9.0f));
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
	pShader->LoadShader("Solid", "Scenes/Scene0/Solid.vert", "Scenes/Scene0/Solid.frag");

	// Cria as primitivas
	sphere.generateSphere(1.0f);
	sphere.setupBuffers();

	snowflake.generateSphere(1.0f, 8, 6);
	snowflake.setupBuffers();

	cylinderUnit.generateCylinder(1.0f, 1.0f);
	cylinderUnit.setupBuffers();

	coneUnit.generateCone(1.0f, 1.0f);
	coneUnit.setupBuffers();

	plane.generatePlane(200.0f, 200.0f);
	plane.setupBuffers();

	// Cria os flocos de neve em posições aleatórias (sempre a mesma sequência)
	srand(7);
	for (int i = 0; i < FLAKE_COUNT; i++)
	{
		Flake f;
		f.x = RandRange(-25.0f, 25.0f);
		f.z = RandRange(-30.0f, 8.0f);
		f.phase = RandRange(0.0f, 6.28f);
		f.speed = RandRange(0.8f, 1.6f);
		f.offset = RandRange(0.0f, SNOW_HEIGHT);
		flakes.push_back(f);
	}
}

Scene0::~Scene0()
{
	sphere.cleanup();
	snowflake.cleanup();
	cylinderUnit.cleanup();
	coneUnit.cleanup();
	plane.cleanup();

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

void Scene0::DrawScene(float deltaTime)
{
	// Update timer (must be called at start of frame)
	pTimer->Update();

	// Céu preto
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glm::mat4 projection = glm::perspective(glm::radians(pCamera->Zoom), ASPECT_RATIO, Z_NEAR, Z_FAR);
	glm::mat4 view = pCamera->GetViewMatrix();

	float time = (float)glfwGetTime();

	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
	//                               DESENHA OS OBJETOS DA CENA (INÍCIO)
	/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

	pShader->Use("Solid");
	pShader->SetMat4("projection", projection);
	pShader->SetMat4("view", view);
	pShader->SetVec3("uCamPos", pCamera->Position);
	pShader->SetBool("uUnlit", false);

	// Chão (rosa perto da câmera, branco ao longe)
	pShader->SetBool("uGround", true);
	DrawPart(plane, glm::mat4(1.0f), glm::vec3(1.0f));
	pShader->SetBool("uGround", false);

	// Árvores: posição (x,y,z) e escala (x,y,z)
	DrawTree(glm::vec3(-4.5f, 0.0f, 2.0f), glm::vec3(1.6f, 2.0f, 1.6f));
	DrawTree(glm::vec3(-8.0f, 0.0f, -3.0f), glm::vec3(1.5f, 1.8f, 1.5f));
	DrawTree(glm::vec3(-3.0f, 0.0f, -8.0f), glm::vec3(1.3f, 1.6f, 1.3f));
	DrawTree(glm::vec3(1.0f, 0.0f, -6.0f), glm::vec3(1.2f, 1.9f, 1.2f));
	DrawTree(glm::vec3(7.0f, 0.0f, -5.0f), glm::vec3(1.4f, 1.7f, 1.4f));
	DrawTree(glm::vec3(9.0f, 0.0f, -11.0f), glm::vec3(1.6f, 2.2f, 1.6f));
	DrawTree(glm::vec3(-9.0f, 0.0f, -13.0f), glm::vec3(1.8f, 2.4f, 1.8f));
	DrawTree(glm::vec3(2.0f, 0.0f, -16.0f), glm::vec3(1.5f, 2.0f, 1.5f));
	DrawTree(glm::vec3(-14.0f, 0.0f, -6.0f), glm::vec3(1.4f, 1.8f, 1.4f));
	DrawTree(glm::vec3(14.0f, 0.0f, -2.0f), glm::vec3(1.5f, 2.0f, 1.5f));

	// Boneco de neve balançando da esquerda para a direita (variação de 45 graus)
	float angle = SNOWMAN_MAX_ANGLE * sinf(time * SNOWMAN_SWING_SPEED);
	DrawSnowman(glm::vec3(3.0f, 0.0f, 1.0f), angle);

	// Neve caindo
	DrawSnow(time);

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
	pText->RenderText(std::format("Boneco de neve: {0:.1f} graus", angle), 5.0f, 60.0f, 0.3f);
	pText->RenderText(std::format("FPS: {0:.0f}\tDeltatime: {1:.2f}ms\tTimer: {2:.2f}s", pTimer->GetFPS(), pTimer->GetDeltaTime(), pTimer->GetTime() / 1000), 5.0f, 10.0f, 0.3f);
	glEnable(GL_DEPTH_TEST);
}


void Scene0::ProcessSceneInput(GLFWwindow* window, float deltaTime)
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


void Scene0::DrawPart(CPrimitives& prim, const glm::mat4& model, const glm::vec3& color)
{
	pShader->SetMat4("model", model);
	pShader->SetVec4("Color", glm::vec4(color, 1.0f));
	prim.render();
}


// Árvore: tronco (cilindro laranja) + duas copas (cones verdes).
// Na escala 1 ela tem 3 unidades de altura, com a base em y = pos.y.
void Scene0::DrawTree(glm::vec3 pos, glm::vec3 scale)
{
	glm::mat4 base = glm::translate(glm::mat4(1.0f), pos);
	base = glm::scale(base, scale);

	glm::vec3 trunkColor(1.0f, 0.5f, 0.0f);
	glm::vec3 leafColor(0.0f, 0.75f, 0.0f);

	// Tronco: raio 0.2, altura 1.0 (de y = 0 até y = 1)
	glm::mat4 m = glm::translate(base, glm::vec3(0.0f, 0.5f, 0.0f));
	m = glm::scale(m, glm::vec3(0.2f, 1.0f, 0.2f));
	DrawPart(cylinderUnit, m, trunkColor);

	// Copa de baixo: raio 1.0, altura 1.6 (de y = 0.8 até y = 2.4)
	m = glm::translate(base, glm::vec3(0.0f, 1.6f, 0.0f));
	m = glm::scale(m, glm::vec3(1.0f, 1.6f, 1.0f));
	DrawPart(coneUnit, m, leafColor);

	// Copa de cima: raio 0.75, altura 1.4 (de y = 1.6 até y = 3.0)
	m = glm::translate(base, glm::vec3(0.0f, 2.3f, 0.0f));
	m = glm::scale(m, glm::vec3(0.75f, 1.4f, 0.75f));
	DrawPart(coneUnit, m, leafColor);
}


// Boneco de neve. O balanço gira em torno do eixo Z, com o pivô nos pés.
void Scene0::DrawSnowman(glm::vec3 pos, float angle)
{
	glm::mat4 base = glm::translate(glm::mat4(1.0f), pos);
	base = glm::rotate(base, glm::radians(angle), glm::vec3(0.0f, 0.0f, 1.0f));

	glm::vec3 white(1.0f, 1.0f, 1.0f);
	glm::mat4 m;

	// Corpo (3 esferas)
	m = glm::translate(base, glm::vec3(0.0f, 0.9f, 0.0f));
	m = glm::scale(m, glm::vec3(0.9f));
	DrawPart(sphere, m, white);

	m = glm::translate(base, glm::vec3(0.0f, 2.15f, 0.0f));
	m = glm::scale(m, glm::vec3(0.65f));
	DrawPart(sphere, m, white);

	m = glm::translate(base, glm::vec3(0.0f, 3.1f, 0.0f));
	m = glm::scale(m, glm::vec3(0.45f));
	DrawPart(sphere, m, white);

	// Chapéu azul: aba + copa
	glm::vec3 hatColor(0.2f, 0.2f, 1.0f);
	m = glm::translate(base, glm::vec3(0.0f, 3.5f, 0.0f));
	m = glm::scale(m, glm::vec3(0.5f, 0.06f, 0.5f));
	DrawPart(cylinderUnit, m, hatColor);

	m = glm::translate(base, glm::vec3(0.0f, 3.8f, 0.0f));
	m = glm::scale(m, glm::vec3(0.3f, 0.5f, 0.3f));
	DrawPart(cylinderUnit, m, hatColor);

	// Nariz (cone laranja apontando para frente, +Z)
	m = glm::translate(base, glm::vec3(0.0f, 3.1f, 0.6f));
	m = glm::rotate(m, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
	m = glm::scale(m, glm::vec3(0.07f, 0.3f, 0.07f));
	DrawPart(coneUnit, m, glm::vec3(1.0f, 0.5f, 0.0f));

	// Olhos
	glm::vec3 black(0.0f, 0.0f, 0.0f);
	m = glm::translate(base, glm::vec3(-0.15f, 3.22f, 0.39f));
	m = glm::scale(m, glm::vec3(0.05f));
	DrawPart(sphere, m, black);

	m = glm::translate(base, glm::vec3(0.15f, 3.22f, 0.39f));
	m = glm::scale(m, glm::vec3(0.05f));
	DrawPart(sphere, m, black);

	// Botões vermelhos
	glm::vec3 red(1.0f, 0.0f, 0.0f);
	m = glm::translate(base, glm::vec3(0.0f, 2.4f, 0.62f));
	m = glm::scale(m, glm::vec3(0.06f));
	DrawPart(sphere, m, red);

	m = glm::translate(base, glm::vec3(0.0f, 2.15f, 0.66f));
	m = glm::scale(m, glm::vec3(0.06f));
	DrawPart(sphere, m, red);

	m = glm::translate(base, glm::vec3(0.0f, 1.9f, 0.62f));
	m = glm::scale(m, glm::vec3(0.06f));
	DrawPart(sphere, m, red);
}


// Neve: pequenos flocos brancos (sem iluminação) que caem e se repetem
void Scene0::DrawSnow(float time)
{
	pShader->SetBool("uUnlit", true);

	for (size_t i = 0; i < flakes.size(); i++)
	{
		const Flake& f = flakes[i];

		float y = SNOW_HEIGHT - fmodf(f.offset + time * f.speed, SNOW_HEIGHT);
		float x = f.x + 0.3f * sinf(time + f.phase);

		glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, f.z));
		m = glm::scale(m, glm::vec3(0.04f));
		DrawPart(snowflake, m, glm::vec3(1.0f));
	}

	pShader->SetBool("uUnlit", false);
}