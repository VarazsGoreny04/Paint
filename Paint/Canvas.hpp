#pragma once

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/transform.hpp>
#include <vector>
#include <iostream>
#include "Square.hpp"

class Canvas : public Square
{
protected:
	glm::u64vec2 bounds;
	std::vector<glm::vec3> colors;

	inline size_t Index(size_t row, size_t col) const { return row * this->bounds.x + col; }

	inline static glm::vec2 IndicesToCoordinates(const glm::vec2& bounds, const glm::mat4& world, const glm::vec2& indices)
	{
		return glm::vec4((indices * 2.f + 1.f) / bounds - 1.f, 0.f, 0.f) * world;
	}

	inline static glm::vec2 CoordinatesToIndices(const glm::vec2& bounds, const glm::mat4& worldInverse, const glm::vec2& coordinates)
	{
		return (glm::vec4(coordinates, 0.f, 0.f) * worldInverse + 1.f) * glm::vec4(bounds, 0.f, 0.f) / 2.f;
	}

	static const glm::u64vec4 CalculateBoundingBox(const glm::u64vec2& bounds, const glm::mat4& worldInverse, const glm::vec2& lineStart, const glm::vec2& lineEnd, const float brushSize)
	{
		const glm::vec2 brushOffset = glm::vec2(-1.f, 1.f) * brushSize;
		const glm::vec2 xLU = (lineEnd.x > lineStart.x ? glm::vec2(lineStart.x, lineEnd.x) : glm::vec2(lineEnd.x, lineStart.x)) + brushOffset;
		const glm::vec2 yLU = (lineEnd.y > lineStart.y ? glm::vec2(lineStart.y, lineEnd.y) : glm::vec2(lineEnd.y, lineStart.y)) + brushOffset;

		const glm::vec2 xLUIndices = CoordinatesToIndices(bounds, worldInverse, xLU);
		const glm::vec2 yLUIndices = CoordinatesToIndices(bounds, worldInverse, yLU);

		return glm::clamp(glm::u64vec4(xLUIndices, yLUIndices), glm::u64vec4(0ull), glm::u64vec4(bounds.x, bounds.x, bounds.y, bounds.y) - 1ull);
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
		this->colors = std::vector<glm::vec3>(rows * cols, color);
	}

	~Canvas() override = default;

	inline glm::u64vec2 GetBounds() const { return this->bounds; }

	inline std::vector<glm::vec3> GetColors() const { return this->colors; }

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
					glm::translate(glm::vec3(IndicesToCoordinates(this->bounds, this->transform, glm::vec2(x, y)), 0.f)) * temp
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
					glm::translate(glm::vec3(IndicesToCoordinates(this->bounds, this->transform, glm::vec2(x, y)), 0.f)) * temp
				);

				++i;
			}
		}
	}

	void DrawLine(const glm::vec2& lineStart, const glm::vec2& lineEnd, const float brushSize, const glm::vec3& brushColor)
	{
		const glm::mat4 worldInverse = glm::inverse(this->transform);
		const glm::vec2 lineDirection = glm::normalize(lineEnd - lineStart);

		glm::u64vec4 box = CalculateBoundingBox(this->bounds, worldInverse, lineStart, lineEnd, brushSize);

		for (size_t y = box.z; y <= box.w; ++y)
		{
			for (size_t x = box.x; x <= box.y; ++x)
			{
				const glm::vec2 coordinates = IndicesToCoordinates(this->bounds, this->transform, glm::vec2(x, y));
				const float distance = glm::length(ProjectPointToLine(lineStart, lineDirection, coordinates));
				
				if (distance <= brushSize)
				{
					const float strength = 1.f - (distance / (brushSize * 2.f));

					SetColor(x, y, brushColor, strength);
				}
			}
		}
	}

	void LoadData(const std::vector<std::shared_ptr<glm::vec3>>& data)
	{
		size_t dataSize = data.size();
		size_t sideLength = static_cast<size_t>(sqrt(dataSize));

		if (sideLength * sideLength != dataSize)
		{
			std::cerr << "The data is corrupted!" << std::endl;
			exit(1);
		}

		this->bounds = glm::vec2(sideLength, sideLength);
		this->colors.clear();

		for (const std::shared_ptr<glm::vec3> colorPtr : data)
			colors.push_back(*colorPtr.get());
	}
};