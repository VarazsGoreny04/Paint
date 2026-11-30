#pragma once

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/transform.hpp>
#include <vector>
#include "Square.hpp"

class Canvas : public Square
{
protected:
	glm::u64vec2 bounds;
	std::vector<glm::vec3> colors;

	inline size_t Index(size_t row, size_t col) const { return row * this->bounds.x + col; }

	static const glm::u64vec4 CalculateBoundingBox(const glm::u64vec2& bounds, const glm::vec2& lineStart, const glm::vec2& lineEnd, const float brushSize)
	{
		const glm::u64vec4 boundsU(bounds.x, bounds.x, bounds.y, bounds.y);
		const glm::vec4 boundsF(boundsU);
		const glm::vec4 offset = (boundsF - 1.f) / boundsF;

		glm::vec4 indices(offset);

		indices += lineEnd.x > lineStart.x ?
			glm::vec4(lineStart.x, lineEnd.x, 0.f, 0.f) :
			glm::vec4(lineEnd.x, lineStart.x, 0.f, 0.f);

		indices += lineEnd.y > lineStart.y ?
			glm::vec4(0.f, 0.f, lineStart.y, lineEnd.y) :
			glm::vec4(0.f, 0.f, lineEnd.y, lineStart.y);

		indices = (indices + brushSize * glm::vec4(-1.f, 1.f, -1.f, 1.f)) / 2.f * boundsF + glm::vec4(1.f);

		return glm::clamp(glm::u64vec4(indices), glm::u64vec4(0), glm::u64vec4(boundsU));
	}

	inline static glm::vec2 IndexToCoordinates(const glm::vec2& bounds, const glm::mat4& world, const glm::vec2& indices)
	{
		return glm::vec4((indices * 2.f + 1.f) / bounds - 1.f, 0.f, 0.f) * world;
	}

	static glm::vec2 ProjectPointToLine(const glm::vec2& lineOrigin, const glm::vec2& normalizedLineDirection, const glm::vec2& point)
	{
		const glm::vec2 pointToOrigin = lineOrigin - point;

		return pointToOrigin - glm::dot(pointToOrigin, normalizedLineDirection) * normalizedLineDirection;
	}

public:
	Canvas(const glm::mat4& transform, const size_t rows, const size_t cols, const glm::vec3& color) : Square(transform, color)
	{
		this->bounds = glm::u64vec2(cols, rows);
		this->colors = std::vector<glm::vec3>(Index(rows, cols), color);
	}

	~Canvas() override = default;

	inline void SetColor(const size_t row, const size_t col, const glm::vec3& color, const float strength)
	{
		glm::vec3& matrixColor = this->colors[Index(col, row)];
		matrixColor = matrixColor * (1.f - strength) + color * strength;
	}

	void Render(const GLuint& programID) const override
	{
		const glm::mat4 temp = this->transform * glm::scale(glm::vec3(2.f / glm::vec2(this->bounds), 1.f));

		size_t i = 0;
		for (size_t y = 0; y < this->bounds.y; ++y)
		{
			for (size_t x = 0; x < this->bounds.x; ++x)
			{
				glProgramUniform3fv(programID, ul(programID, "color"), 1, glm::value_ptr(this->colors[i]));
				SceneObject::DrawObject(
					this->oglObject,
					glm::translate(glm::vec3(IndexToCoordinates(this->bounds, this->transform, glm::vec2(x, y)), 0.f)) * temp
				);

				++i;
			}
		}
	}

	void Render(const GLuint& programID, const glm::mat4 transform) const override
	{
		const glm::mat4 temp = transform * this->transform * glm::scale(glm::vec3(2.f / glm::vec2(this->bounds), 1.f));

		size_t i = 0;
		for (size_t y = 0; y < this->bounds.y; ++y)
		{
			for (size_t x = 0; x < this->bounds.x; ++x)
			{
				glProgramUniform3fv(programID, ul(programID, "color"), 1, glm::value_ptr(this->colors[i]));
				SceneObject::DrawObject(
					this->oglObject,
					glm::translate(glm::vec3(IndexToCoordinates(this->bounds, this->transform, glm::vec2(x, y)), 0.f)) * temp
				);

				++i;
			}
		}
	}

	void DrawLine(const glm::vec2& lineStart, const glm::vec2& lineEnd, const float brushSize, const glm::vec3& brushColor)
	{
		glm::mat4 worldInverse = glm::inverse(this->transform);
		const glm::vec2 relativeLineStart = glm::vec4(lineStart, 0.f, 0.f) * worldInverse;
		const glm::vec2 relativeLineEnd = glm::vec4(lineEnd, 0.f, 0.f) * worldInverse;
		const glm::vec2 lineDirection = glm::normalize(relativeLineEnd - relativeLineStart);

		glm::u64vec4 box = CalculateBoundingBox(this->bounds, relativeLineStart, relativeLineEnd, brushSize);

		for (size_t y = box.z; y < box.w; ++y)
		{
			for (size_t x = box.x; x < box.y; ++x)
			{
				SetColor(x, y, glm::vec3(0.f, 1.f, 0.f), 0.5f);

				const glm::vec2 coordinates = IndexToCoordinates(this->bounds, this->transform, glm::vec2(x, y));
				const float distance = glm::length(ProjectPointToLine(relativeLineStart, lineDirection, coordinates));
				
				if (distance <= brushSize)
				{
					const float strength = 1.f - (distance / (brushSize * 2.f));

					SetColor(x, y, brushColor, strength);
				}
			}
		}
	}
};