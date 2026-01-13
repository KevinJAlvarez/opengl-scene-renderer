#include <glad/glad.h>
#include "Mesh.h"
#include <cstdint>

Mesh Mesh::square(std::vector<Texture> textures) {
	Mesh m{
		{
			{ 0.5, 0.5, 0, 1, 0, 0, 0, 1 },    // TR
			{ 0.5, -0.5, 0, 1, 1, 0, 0, 1 },   // BR
			{ -0.5, -0.5, 0, 0, 1, 0, 0, 1 },  // BL
			{ -0.5, 0.5, 0, 0, 0, 0, 0, 1 },   // TL
		},
		{
			2, 1, 3,
			3, 1, 0,
		},
		std::move(textures)
	};
	return m;
}

Mesh::Mesh(const std::vector<Vertex3D> &vertices, const std::vector<uint32_t> &faces, 
	std::vector<Texture> meshTextures)
	: faceCount{ static_cast<uint32_t>(faces.size()) }, textures{std::move(meshTextures)}
{
	// Generate a vertex array object on the GPU.
	glGenVertexArrays(1, &vao);
	// "Bind" the newly-generated vao, which makes future functions operate on that specific object.
	glBindVertexArray(vao);

	// Generate a vertex buffer object on the GPU.
	uint32_t vbo;
	glGenBuffers(1, &vbo);

	// "Bind" the newly-generated vbo, which makes future functions operate on that specific object.
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	// This vbo is now associated with m_vao.
	// Copy the contents of the vertices list to the buffer that lives on the GPU.
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex3D), &vertices[0], GL_STATIC_DRAW);

	// Position (location = 0) - matches shader
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex3D), (void*)0);
	glEnableVertexAttribArray(0);

	// TexCoord (location = 1) - matches shader's vTexCoord at location 1
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex3D), (void*)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);

	// Normal (location = 2) - matches shader's vNormal at location 2
	glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex3D), (void*)(5 * sizeof(float)));
	glEnableVertexAttribArray(2);

	// Generate a second buffer, to store the indices of each triangle in the mesh.
	uint32_t ebo;
	glGenBuffers(1, &ebo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, faces.size() * sizeof(uint32_t), &faces[0], GL_STATIC_DRAW);

	// Unbind the vertex array, so no one else can accidentally mess with it.
	glBindVertexArray(0);
}

void Mesh::drawMesh(ShaderProgram& program) const {
	for (uint32_t i{ 0 }; i < textures.size(); ++i) {
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, textures[i].textureId);
		program.setUniform(textures[i].samplerName, 0);
	}
	glBindVertexArray(vao);
	// Draw the vertex array, using is "element buffer" to identify the faces, and whatever ShaderProgram
	// has been activated prior to this.
	glDrawElements(GL_TRIANGLES, faceCount, GL_UNSIGNED_INT, nullptr);
	// Deactivate the mesh's vertex array.
	glBindVertexArray(0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

