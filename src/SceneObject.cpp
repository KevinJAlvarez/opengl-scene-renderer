#include "SceneObject.h"
#include "ShaderProgram.h"
#include <glm/ext.hpp>

// added model caching to improve frame rate
glm::mat4 SceneObject::buildModelMatrix() const {
	if (!dirty)
		return cachedModel;

	auto m{ glm::translate(glm::mat4{ 1 }, position) };
	m = glm::translate(m, center * scale);
	m = glm::rotate(m, orientation[2], glm::vec3{ 0, 0, 1 });
	m = glm::rotate(m, orientation[0], glm::vec3{ 1, 0, 0 });
	m = glm::rotate(m, orientation[1], glm::vec3{ 0, 1, 0 });
	m = glm::scale(m, scale);
	m = glm::translate(m, -center);
	m = m * baseTransform;

	cachedModel = m;
	dirty = false;
	return cachedModel;
}

void SceneObject::drawObject(ShaderProgram& program) const {
	drawObjectRecursive(glm::mat4{ 1 }, program);
}

void SceneObject::drawObjectRecursive(const glm::mat4& parentModel, ShaderProgram& program) const {
	glm::mat4 localModel{ buildModelMatrix() };

	glm::mat4 trueModel = parentModel * localModel;
	program.setUniform("model", trueModel);

	glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(trueModel)));
	program.setUniform("normalMatrix", normalMatrix);
	program.setUniform("material", material);

	// Render each *mesh* in the object.
	for (auto& mesh : meshes) {
		mesh.drawMesh(program);
	}

	for (auto& child : children) {
		child.drawObjectRecursive(trueModel, program);
	}

}