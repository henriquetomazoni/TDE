#pragma once
#include <GL/glew.h>
#include <glm/glm.hpp>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <locale>


// Loader do arquivo Casa.txt
//
// Formato do arquivo (um vértice = 2 linhas; 3 vértices = 1 triângulo):
//
//     10.48, 7.46, -5.48,		<- posição  (x, y, z)
//     0.50, 0.22,				<- textura  (s, t)
//
// Linhas em branco são ignoradas. Uma linha que começa com '#' troca a textura usada
// pelos triângulos seguintes, por exemplo:   # B1.jpg
//
// Se o arquivo não tiver nenhuma linha '#', o loader escolhe a textura sozinho:
// faces voltadas para cima (telhado) usam a textura do telhado, as demais usam a da parede.
class CCasaLoader
{
public:

	// Um grupo de triângulos que usa a mesma textura
	struct Group
	{
		std::string texture;			// nome do arquivo de textura (ex.: "B1.jpg")
		std::vector<float> data;		// por vértice: x y z nx ny nz s t
		unsigned int VAO;
		unsigned int VBO;
		int vertexCount;

		Group() : VAO(0), VBO(0), vertexCount(0) {}
	};

	CCasaLoader() : boundsMin(0.0f), boundsMax(0.0f) {}
	~CCasaLoader() { Cleanup(); }

	// Lê o arquivo e cria os buffers na GPU. Retorna false se o arquivo não pôde ser lido.
	bool Load(const std::string& fileName, const std::string& wallTexture, const std::string& roofTexture)
	{
		Cleanup();

		std::ifstream file(fileName);
		if (!file.is_open())
		{
			std::cout << "ERRO: nao foi possivel abrir '" << fileName << "'" << std::endl;
			return false;
		}

		// 1) Lê todos os números do arquivo, separados por grupo de textura
		bool hasMarkers = false;
		std::vector<std::string> names;
		std::vector<std::vector<float>> values;

		std::string line;
		while (std::getline(file, line))
		{
			size_t start = line.find_first_not_of(" \t\r\n");
			if (start == std::string::npos)
				continue;											// linha em branco

			if (line[start] == '#')									// troca de textura
			{
				std::string name = line.substr(start + 1);
				size_t a = name.find_first_not_of(" \t\r\n");
				size_t b = name.find_last_not_of(" \t\r\n");
				name = (a == std::string::npos) ? "" : name.substr(a, b - a + 1);

				hasMarkers = true;
				names.push_back(name);
				values.push_back(std::vector<float>());
				continue;
			}

			for (size_t i = 0; i < line.size(); i++)
			{
				if (line[i] == ',' || line[i] == ';')
					line[i] = ' ';
			}

			std::istringstream ss(line);
			ss.imbue(std::locale::classic());

			double number;
			while (ss >> number)
			{
				if (values.empty())
				{
					names.push_back("");
					values.push_back(std::vector<float>());
				}
				values.back().push_back((float)number);
			}
		}

		// 2) Centro do objeto (usado para garantir que as normais apontem para fora)
		glm::vec3 minPos(1e30f), maxPos(-1e30f);
		for (size_t g = 0; g < values.size(); g++)
		{
			for (size_t i = 0; i + 4 < values[g].size(); i += 5)
			{
				glm::vec3 p(values[g][i], values[g][i + 1], values[g][i + 2]);
				minPos = glm::min(minPos, p);
				maxPos = glm::max(maxPos, p);
			}
		}
		glm::vec3 center = (minPos + maxPos) * 0.5f;

		// Guarda a caixa que envolve a casa (a cena usa para posicionar a câmera e o chão)
		if (maxPos.x >= minPos.x)
		{
			boundsMin = minPos;
			boundsMax = maxPos;
		}

		// 3) Monta os triângulos
		for (size_t g = 0; g < values.size(); g++)
		{
			const std::vector<float>& v = values[g];

			size_t vertexCount = v.size() / 5;
			if (v.size() % 5 != 0)
				std::cout << "AVISO: numeros sobrando no arquivo '" << fileName << "'" << std::endl;
			if (vertexCount % 3 != 0)
				std::cout << "AVISO: o arquivo '" << fileName << "' nao tem triangulos completos" << std::endl;

			size_t triangleCount = vertexCount / 3;

			for (size_t t = 0; t < triangleCount; t++)
			{
				const float* a = &v[(t * 3 + 0) * 5];
				const float* b = &v[(t * 3 + 1) * 5];
				const float* c = &v[(t * 3 + 2) * 5];

				glm::vec3 p0(a[0], a[1], a[2]);
				glm::vec3 p1(b[0], b[1], b[2]);
				glm::vec3 p2(c[0], c[1], c[2]);

				// Normal do triângulo (para iluminação)
				glm::vec3 normal = glm::cross(p1 - p0, p2 - p0);
				if (glm::length(normal) > 1e-6f)
					normal = glm::normalize(normal);
				else
					normal = glm::vec3(0.0f, 1.0f, 0.0f);

				// Faz a normal apontar para fora do objeto
				glm::vec3 centroid = (p0 + p1 + p2) / 3.0f;
				if (glm::dot(normal, centroid - center) < 0.0f)
					normal = -normal;

				// Escolhe o grupo (textura) deste triângulo
				std::string texture;
				if (hasMarkers)
					texture = names[g].empty() ? wallTexture : names[g];
				else
					texture = (normal.y > 0.3f) ? roofTexture : wallTexture;

				Group* group = FindGroup(texture);

				const float* verts[3] = { a, b, c };
				for (int k = 0; k < 3; k++)
				{
					group->data.push_back(verts[k][0]);
					group->data.push_back(verts[k][1]);
					group->data.push_back(verts[k][2]);
					group->data.push_back(normal.x);
					group->data.push_back(normal.y);
					group->data.push_back(normal.z);
					group->data.push_back(verts[k][3]);
					group->data.push_back(verts[k][4]);
				}
			}
		}

		// 4) Cria VAO e VBO de cada grupo
		for (size_t i = 0; i < groups.size(); i++)
		{
			Group& g = groups[i];
			g.vertexCount = (int)(g.data.size() / 8);

			glGenVertexArrays(1, &g.VAO);
			glGenBuffers(1, &g.VBO);

			glBindVertexArray(g.VAO);
			glBindBuffer(GL_ARRAY_BUFFER, g.VBO);
			glBufferData(GL_ARRAY_BUFFER, g.data.size() * sizeof(float), g.data.data(), GL_STATIC_DRAW);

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

		std::cout << "Casa carregada: " << GetTriangleCount() << " triangulos em "
			<< groups.size() << " grupo(s) de textura" << std::endl;

		return !groups.empty();
	}

	void Cleanup()
	{
		for (size_t i = 0; i < groups.size(); i++)
		{
			if (groups[i].VAO != 0)
				glDeleteVertexArrays(1, &groups[i].VAO);
			if (groups[i].VBO != 0)
				glDeleteBuffers(1, &groups[i].VBO);
		}
		groups.clear();

		boundsMin = glm::vec3(0.0f);
		boundsMax = glm::vec3(0.0f);
	}

	// Caixa que envolve todos os vértices lidos do arquivo
	glm::vec3 GetMin() const { return boundsMin; }
	glm::vec3 GetMax() const { return boundsMax; }
	glm::vec3 GetCenter() const { return (boundsMin + boundsMax) * 0.5f; }
	glm::vec3 GetSize() const { return boundsMax - boundsMin; }

	int GetGroupCount() const { return (int)groups.size(); }

	const std::string& GetGroupTexture(int index) const { return groups[index].texture; }

	int GetTriangleCount() const
	{
		int total = 0;
		for (size_t i = 0; i < groups.size(); i++)
			total += (int)(groups[i].data.size() / 8) / 3;
		return total;
	}

	// Desenha os triângulos de um grupo (a textura deve ser ativada antes)
	void DrawGroup(int index) const
	{
		glBindVertexArray(groups[index].VAO);
		glDrawArrays(GL_TRIANGLES, 0, groups[index].vertexCount);
		glBindVertexArray(0);
	}

private:

	// Procura o grupo da textura; se não existir, cria
	Group* FindGroup(const std::string& texture)
	{
		for (size_t i = 0; i < groups.size(); i++)
		{
			if (groups[i].texture == texture)
				return &groups[i];
		}

		groups.push_back(Group());
		groups.back().texture = texture;
		return &groups.back();
	}

	std::vector<Group> groups;
	glm::vec3 boundsMin;
	glm::vec3 boundsMax;
};