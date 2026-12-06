#pragma once

// GLM
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/transform.hpp>

// GLEW
#include <GL/glew.h>

// SDL
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>

// ImGui
#include <imgui.h>

// Includes
#include "Includes/GLUtils.hpp"
#include "Includes/SDL_GLDebugMessageCallback.hpp"

// This
#include "App.hpp"
#include "Camera.hpp"
#include "Canvas.hpp"
#include "Circle.hpp"
#include "ImageHandler.hpp"
#include "SceneObject.hpp"
#include "Square.hpp"

struct SUpdateInfo
{
	float ElapsedTimeInSec = 0.0f;
	float DeltaTimeInSec = 0.0f;
};

struct Intersection
{
	glm::vec2 uv;
	float t;
};

class App
{
protected:
	// App

	glm::uvec2 windowSize = glm::uvec2(0, 0);
	Camera camera;
	float elapsedTimeInSec = 0.0f;

	// Mouse

	bool mouseDown = false;

	glm::vec2 mousePosition = glm::vec2(0.f, 0.f);
	glm::vec2 prevMousePosition = glm::vec2(0.f, 0.f);

	// File

	char fileName[100] = "image";
	int fileNumber = 0;
	const char* fileExtension = ".bmp";

	// Canvas

	int imageSize = 30;
	int nextImageSize = imageSize;

	Canvas* canvas = nullptr;

	// Brush

	SceneObject* brush = nullptr;
	float brushSize = 0.05f;
	glm::vec3 brushColor = glm::vec3(0.f, 0.f, 0.f);
	std::vector<SceneObject*> objects;

	// Shader

	GLuint programID = 0;

	// Texture

	GLuint samplerID = 0;

public:
	App() {}

	~App() {}

	void SetupDebugCallback()
	{
		GLint context_flags;
		glGetIntegerv(GL_CONTEXT_FLAGS, &context_flags);
		if (context_flags & GL_CONTEXT_FLAG_DEBUG_BIT) {
			glEnable(GL_DEBUG_OUTPUT);
			glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
			glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
			glDebugMessageControl(GL_DONT_CARE, GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR, GL_DONT_CARE, 0, nullptr, GL_FALSE);
			glDebugMessageCallback(SDL_GLDebugMessageCallback, nullptr);
		}
	}

	void InitShaders()
	{
		programID = glCreateProgram();
		AttachShader(programID, GL_VERTEX_SHADER, "Shaders/Vert.vert");
		AttachShader(programID, GL_FRAGMENT_SHADER, "Shaders/Frag.frag");
		LinkProgram(programID);
	}

	inline void CleanShaders() const { glDeleteProgram(programID); }

	inline void InitGeometry() {}

	inline void CleanGeometry() {}

	void InitTextures()
	{
		glCreateSamplers(1, &samplerID);
		glSamplerParameteri(samplerID, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glSamplerParameteri(samplerID, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glSamplerParameteri(samplerID, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glSamplerParameteri(samplerID, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	}

	inline void CleanTextures() const { glDeleteSamplers(1, &samplerID); }

	inline void InitCanvas() { canvas = new Canvas(glm::scale(glm::vec3(0.8f, 0.8f, 1.f)), imageSize, imageSize, glm::vec3(1.f)); }

	inline void CleanCanvas() { delete canvas; }

	inline void RefreshCanvas()
	{
		CleanCanvas();
		InitCanvas();
	}

	inline void InitBrush() { brush = new Circle(glm::identity<glm::mat4>(), glm::vec3(1.f, 0.f, 0.f)); }

	inline void CleanBrush() { delete brush;	}

	inline void InitObjects() {}

	void CleanObjects()
	{
		for (const SceneObject* object : objects)
			delete object;

		objects.clear();
	}

	bool Init()
	{
		SetupDebugCallback();

		glClearColor(0.125f, 0.25f, 0.5f, 1.0f);

		InitShaders();
		InitGeometry();
		InitTextures();

		InitBrush();
		InitCanvas();
		InitObjects();

		glEnable(GL_CULL_FACE);
		glCullFace(GL_FRONT);

		glEnable(GL_DEPTH_TEST);

		return true;
	}

	void Clean()
	{
		CleanBrush();
		CleanCanvas();
		CleanObjects();

		CleanShaders();
		CleanGeometry();
		CleanTextures();
	}

	inline void Update(const SUpdateInfo& updateInfo) { elapsedTimeInSec = updateInfo.ElapsedTimeInSec; }

	inline void SetCommonUniforms() { glProgramUniformMatrix4fv(programID, ul(programID, "viewProj"), 1, GL_FALSE, glm::value_ptr(camera.GetViewProj())); }

	void Render()
	{
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		SetCommonUniforms();

		glUseProgram(programID);

		glBindSampler(0, samplerID);

		if (nextImageSize != imageSize)
		{
			imageSize = nextImageSize;

			RefreshCanvas();
		}

		brush->Render(programID, glm::translate(glm::vec3(mousePosition, 0.f)) * glm::scale(glm::vec3(brushSize * 2, brushSize * 2, 1.f)));

		canvas->Render(programID);

		for (const SceneObject* object : objects)
			object->Render(programID);

		glBindTextureUnit(0, 0);
		glBindSampler(0, 0);

		glBindVertexArray(0);

		glUseProgram(0);
	}
	
	void RenderGUI()
	{
		if (ImGui::Begin("Variables"))
		{
			if (ImGui::CollapsingHeader("Tutorial"))
			{
				ImGui::Text(
					"- Use default image and brush properties\n"
					"- File properties:\n"
					"  1. Write your name as file name\n"
					"  2. Choose a file number\n"
					"  3. Draw the chosen file number\n"
					"  4. Save by pressing the 'S' key\n"
					"\n(You can save with 'S' and load with 'L')\n"
				);
			}

			ImGui::Text("");
			if (ImGui::CollapsingHeader("Image properties", ImGuiTreeNodeFlags_DefaultOpen))
			{
				ImGui::Text("Image size");
				ImGui::SliderInt("##image_size", &nextImageSize, 1, 50);

				ImGui::Text("\nClear image");
				if (ImGui::Button("Clear"))
					RefreshCanvas();
			}

			ImGui::Text("");
			if (ImGui::CollapsingHeader("Brush properties", ImGuiTreeNodeFlags_DefaultOpen))
			{
				ImGui::Text("Brush size");
				ImGui::SliderFloat("##brush_size", &brushSize, 0.01f, 0.2f);

				ImGui::Text("\nBrush color");
				{
					if (ImGui::ColorButton("Black brush", ImVec4(0.f, 0.f, 0.f, 1.f)))
						brushColor = glm::vec3(0.f, 0.f, 0.f);
					ImGui::SameLine();
					if (ImGui::ColorButton("White brush", ImVec4(1.f, 1.f, 1.f, 1.f)))
						brushColor = glm::vec3(1.f, 1.f, 1.f);
				}
			}

			ImGui::Text("");
			if (ImGui::CollapsingHeader("File properties", ImGuiTreeNodeFlags_DefaultOpen))
			{
				ImGui::Text("File name");
				ImGui::InputText("##file_name", fileName, sizeof(fileName));

				ImGui::Text("\nFile number");
				{
					ImGui::Text("Current file number: %d", fileNumber);

					if (ImGui::BeginTable("file_number_table", 3, ImGuiTableFlags_SizingFixedFit))
					{
						ImGui::TableNextColumn();
						if (ImGui::Button("7"))
							fileNumber = 7;
						ImGui::TableNextColumn();
						if (ImGui::Button("8"))
							fileNumber = 8;
						ImGui::TableNextColumn();
						if (ImGui::Button("9"))
							fileNumber = 9;

						ImGui::TableNextRow();

						ImGui::TableNextColumn();
						if (ImGui::Button("4"))
							fileNumber = 4;
						ImGui::TableNextColumn();
						if (ImGui::Button("5"))
							fileNumber = 5;
						ImGui::TableNextColumn();
						if (ImGui::Button("6"))
							fileNumber = 6;

						ImGui::TableNextRow();

						ImGui::TableNextColumn();
						if (ImGui::Button("1"))
							fileNumber = 1;
						ImGui::TableNextColumn();
						if (ImGui::Button("2"))
							fileNumber = 2;
						ImGui::TableNextColumn();
						if (ImGui::Button("3"))
							fileNumber = 3;

						ImGui::TableNextRow();

						ImGui::TableSetColumnIndex(1);
						if (ImGui::Button("0"))
							fileNumber = 0;
					}
					ImGui::EndTable();

				}
			}
		}
		ImGui::End();
	}

	void KeyboardDown(const SDL_KeyboardEvent& key)
	{
		if (key.repeat == 0)
		{
			if (key.keysym.sym == SDLK_l)
			{
				std::string file = std::string(fileName).append("_").append(std::to_string(fileNumber)).append(fileExtension);

				try
				{
					std::vector<std::shared_ptr<glm::vec3>> data = *ImageHandler::LoadBMP(file.c_str()).get();

					canvas->LoadData(data);
				}
				catch (const std::exception& e)
				{
					std::cerr << e.what() << std::endl;
				}

				imageSize = static_cast<int>(canvas->GetBounds().x);
				nextImageSize = imageSize;
			}
			if (key.keysym.sym == SDLK_s)
			{
				std::vector<std::shared_ptr<glm::vec3>> data;

				for (glm::vec3 object : canvas->GetColors())
					data.push_back(std::make_shared<glm::vec3>(object));

				std::string file = std::string(fileName).append("_").append(std::to_string(fileNumber)).append(fileExtension);

				try
				{
					ImageHandler::SaveBMP(file.c_str(), data);
				}
				catch (const std::exception& e)
				{
					std::cerr << e.what() << std::endl;
				}
			}
			if (key.keysym.sym == SDLK_F5 && key.keysym.mod & KMOD_CTRL)
			{
				CleanShaders();
				InitShaders();
			}
			if (key.keysym.sym == SDLK_F1)
			{
				GLint polygonModeFrontAndBack[2] = {};

				glGetIntegerv(GL_POLYGON_MODE, polygonModeFrontAndBack);
				GLenum polygonMode = (polygonModeFrontAndBack[0] != GL_FILL ? GL_FILL : GL_LINE);

				glPolygonMode(GL_FRONT_AND_BACK, polygonMode);
			}
		}
	}

	inline void KeyboardUp(const SDL_KeyboardEvent& key) {}

	void MouseMove(const SDL_MouseMotionEvent& mouse)
	{
		prevMousePosition = mousePosition;
		mousePosition = camera.PositionToCenter(windowSize, glm::vec2(mouse.x, mouse.y));

		if (mouseDown)
			canvas->DrawLine(prevMousePosition, mousePosition, brushSize, brushColor);
	}

	inline void MouseDown(const SDL_MouseButtonEvent& mouse) { mouseDown = true; }

	inline void MouseUp(const SDL_MouseButtonEvent& mouse) { mouseDown = false; }

	inline void MouseWheel(const SDL_MouseWheelEvent& wheel) {}

	void Resize(int width, int height)
	{
		glViewport(0, 0, width, height);
		windowSize = glm::uvec2(width, height);
		camera.SetViewProj((float)width, (float)height);
	}

	inline void OtherEvent(const SDL_Event& ev) {}
};