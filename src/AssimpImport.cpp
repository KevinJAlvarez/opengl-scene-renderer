#include "AssimpImport.h"
#include <iostream>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <filesystem>
#include <unordered_map>

std::vector<Texture> loadMaterialTextures(
	aiMaterial* mat,
	aiTextureType type,
	const std::string& typeName,
	const std::filesystem::path& modelPath,
	std::unordered_map<std::string, Texture>& loadedTextures
) {
	std::vector<Texture> textures{};
	for (uint32_t i{ 0 }; i < mat->GetTextureCount(type); ++i) {
		aiString name{};
		mat->GetTexture(type, i, &name);
		std::filesystem::path texPath{ modelPath.parent_path() / name.C_Str() };
		std::cout << "loading " << texPath << " as " << typeName << std::endl;

		auto existing{ loadedTextures.find(texPath.string()) };
		if (existing != loadedTextures.end()) {
			textures.push_back(existing->second);
		}
		else {
			StbImage image{};
			image.loadFromFile(texPath.string());
			Texture tex{ Texture::loadImage(image, typeName) };
			textures.push_back(tex);
			loadedTextures.insert(std::make_pair(texPath.string(), tex));
		}
	}
	return textures;
}

Mesh fromAssimpMesh(const aiMesh* mesh, const aiScene* scene, const std::filesystem::path& modelPath,
	std::unordered_map<std::string, Texture>& loadedTextures) {
	std::vector<Vertex3D> vertices;

	for (size_t i{ 0 }; i < mesh->mNumVertices; i++) {
		auto& meshVertex{ mesh->mVertices[i] };
		auto& texCoord{ mesh->mTextureCoords[0][i] };
		auto& normal{ mesh->mNormals[i] };

		float u = 0.0f;
		float v = 0.0f;

		if (mesh->mTextureCoords[0]) {
			u = mesh->mTextureCoords[0][i].x;
			v = mesh->mTextureCoords[0][i].y;
		}

		Vertex3D vertex{
			meshVertex.x, meshVertex.y, meshVertex.z,
			u, v,
			normal.x, normal.y, normal.z
		};

		vertices.push_back(vertex);

	}

	std::vector<uint32_t> faces;
	for (size_t i{ 0 }; i < mesh->mNumFaces; ++i) {
		auto& meshFace{ mesh->mFaces[i] };
		faces.push_back(meshFace.mIndices[0]);
		faces.push_back(meshFace.mIndices[1]);
		faces.push_back(meshFace.mIndices[2]);
	}

	// Load any base textures, specular maps, normal maps, AND EMISSIVE MAPS associated with the mesh.
	std::vector<Texture> textures{};
	if (mesh->mMaterialIndex >= 0) {
		aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
		std::vector<Texture> diffuseMaps{
			loadMaterialTextures(material, aiTextureType_DIFFUSE, "baseTexture", modelPath, loadedTextures)
		};
		textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

		std::vector<Texture> specularMaps{
			loadMaterialTextures(material, aiTextureType_SPECULAR, "specMap", modelPath, loadedTextures)
		};
		textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());

		std::vector<Texture> normalMaps{
			loadMaterialTextures(material, aiTextureType_HEIGHT, "normalMap", modelPath, loadedTextures)
		};
		textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());

		std::vector<Texture> emissiveMaps{
			loadMaterialTextures(material, aiTextureType_EMISSIVE, "emissiveTexture", modelPath, loadedTextures)
		};
		textures.insert(textures.end(), emissiveMaps.begin(), emissiveMaps.end());

		normalMaps = loadMaterialTextures(material, aiTextureType_NORMALS, "normalMap", modelPath, loadedTextures);
		textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());
	}

	return Mesh{ vertices, faces, std::move(textures) };
}

SceneObject assimpLoad(const std::string& path, bool flipTextureCoords) {
	Assimp::Importer importer{};

	auto options{ aiProcessPreset_TargetRealtime_MaxQuality };
	if (flipTextureCoords) {
		options |= aiProcess_FlipUVs;
	}
	const aiScene* scene{ importer.ReadFile(path, options) };

	// If the import failed, report it
	if (nullptr == scene) {
		std::string error{ importer.GetErrorString() };
		std::cerr << "Error loading assimp file: " + error << std::endl;
		throw std::runtime_error("Error loading assimp file: " + error);
	}
	std::vector<Mesh> meshes{};
	std::unordered_map<std::string, Texture> loadedTextures{};
	return processAssimpNode(scene->mRootNode, scene, std::filesystem::path{ path }, loadedTextures);
}

// A "Node" in assimp is an Object3D in our framework. It has one or more meshes,
// plus zero or more children.
SceneObject processAssimpNode(
	const aiNode* node, 
	const aiScene* scene,
	const std::filesystem::path& modelPath,
	std::unordered_map<std::string, Texture>& loadedTextures
) {
	// Load the aiNode's meshes.
	std::vector<Mesh> meshes{};
	for (size_t i{ 0 }; i < node->mNumMeshes; ++i) {
		aiMesh* mesh{ scene->mMeshes[node->mMeshes[i]] };
		meshes.emplace_back(fromAssimpMesh(mesh, scene, modelPath, loadedTextures));
	}

	// Load the node's textures.
	std::vector<Texture> textures{};
	for (auto& p : loadedTextures) {
		textures.push_back(p.second);
	}

	// Initialize the base transform of the object. (Needs to be transposed from assimp.)
	glm::mat4 baseTransform{};
	for (uint32_t i{ 0 }; i < 4; ++i) {
		for (uint32_t j{ 0 }; j < 4; ++j) {
			baseTransform[i][j] = node->mTransformation[j][i];
		}
	}

	// Initialize the object.
	SceneObject parent{};
	parent.meshes = std::move(meshes);
	parent.baseTransform = baseTransform;

	// Recursively process the children of the node and add them as child objects.
	for (size_t i{ 0 }; i < node->mNumChildren; ++i) {
		SceneObject child{ processAssimpNode(node->mChildren[i], scene, modelPath, loadedTextures) };
		parent.children.push_back(std::move(child));
	}

	return parent;
}
