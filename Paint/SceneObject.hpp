#pragma once

#include <glm/gtc/type_ptr.hpp>
#include <initializer_list>

static std::initializer_list<VertexAttributeDescriptor> VertexAttribList =
{
	{0, offsetof(Vertex, position), 3, GL_FLOAT},
	{1, offsetof(Vertex, normal), 3, GL_FLOAT},
	{2, offsetof(Vertex, texcoord), 2, GL_FLOAT},
};

class SceneObject
{
protected:
	OGLObject oglObject;
	glm::mat4 transform;
	glm::vec3 color;

	glm::vec2 position;

	inline static glm::vec2 ReverseTransform(glm::vec2& point, glm::mat4& transform) { return glm::inverse(transform) * glm::vec4(point, 0.f, 0.f); }

	static void DrawObject(const OGLObject& obj, const glm::mat4& world) {
		glUniformMatrix4fv(ul("world"), 1, GL_FALSE, glm::value_ptr(world));
		glUniformMatrix4fv(ul("worldIT"), 1, GL_FALSE, glm::value_ptr(glm::transpose(glm::inverse(world))));
		glBindVertexArray(obj.vaoID);
		glDrawElements(GL_TRIANGLES, obj.count, GL_UNSIGNED_INT, nullptr);
	}

	static glm::vec2 GetXYPosition(glm::mat4& transform)
	{
		const float* source = static_cast<const float*>(glm::value_ptr(transform));
		const int lastRow = static_cast<const int>(transform.length() * (transform.length() - 1));

		return glm::vec2(source[lastRow], source[lastRow + 1]);
	}

public:
	SceneObject(const MeshObject<Vertex>& mesh, const glm::mat4& transform, const glm::vec3& color)
	{
		this->oglObject = CreateGLObjectFromMesh(mesh, VertexAttribList);
		this->transform = transform;
		this->color = color;

		this->position = GetXYPosition(this->transform);
	}

	virtual ~SceneObject() = default;

	inline glm::mat4 GetTransform() const { return this->transform; }

	inline void SetTransform(const glm::mat4& transform)
	{
		this->transform = transform;
		this->position = GetXYPosition(this->transform);
	}

	inline glm::vec2 GetPosition() const { return this->position; }

	inline glm::vec3 GetColor() const { return this->color; }

	inline void SetColor(const glm::vec3& color, const float strength) { this->color = this->color * (1.f - strength) + color * strength; }

	virtual bool IsHit(glm::vec2& point) = 0;

	virtual void Render(const GLuint& programID) const
	{
		glProgramUniform3fv(programID, ul(programID, "color"), 1, glm::value_ptr(this->color));
		SceneObject::DrawObject(this->oglObject, this->transform);
	}

	virtual void Render(const GLuint& programID, const glm::mat4 transform) const
	{
		glProgramUniform3fv(programID, ul(programID, "color"), 1, glm::value_ptr(this->color));
		SceneObject::DrawObject(this->oglObject, transform * this->transform);
	}
};