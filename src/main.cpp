/**
* Starter framework originally provided for CECS 449 final project.
 * Extended and significantly modified by Kevin Alvarez.
 *
 * Major modules:
 *  Mesh:
 *      OpenGL VAO abstraction with texture support; transfers vertex data from RAM to VRAM.
 *
 *  Object3D:
 *      Scene object abstraction pairing a Mesh with world-space transforms
 *      (position, orientation, scale). Supports hierarchical parent-child
 *      relationships and recursive rendering.
 *
 *  AssimpImport:
 *      Loads Assimp model files into hierarchical Object3D structures.
 *
 *  Animator:
 *      Applies time-based animation sequences to scene objects.
 *
 *  Main:
 *      Initializes the scene, updates animations, and renders objects each frame.
 *
 * Additional systems implemented:
 *  - Shadow mapping pipeline using framebuffer objects (FBO)
 *  - Phong lighting shaders (vertex + fragment)
 *  - Texture sampling and material handling
 *  - Scene graph extensions and rendering optimizations
 */


#include <glad/glad.h>
#include <iostream>
#include <filesystem>
#include <numbers>

#include <SFML/Window/Event.hpp>
#include <SFML/Window/Window.hpp>
#include <SFML/Graphics.hpp>

#include "AssimpImport.h"
#include "Mesh.h"
#include "SceneObject.h"
#include "ShaderProgram.h"


// We use a structure to track all the elements of a scene, including a list of objects,
// a list of animators, and a shader program to use to render those objects.
struct Scene {
	ShaderProgram program{};
	std::vector<SceneObject> objects{};
};

/**
 * @brief Constructs a shader program that applies the Phong reflection model.
 */
ShaderProgram phongLightingShader() {
	ShaderProgram shader{};
	try {
		// These shaders are COMPLETE ;)
		shader.load("shaders/light_perspective.vert", "shaders/lighting.frag");
	}
	catch (std::runtime_error& e) {
		std::cout << "ERROR: " << e.what() << std::endl;
		exit(1);
	}
	return shader;
}

/**
 * @brief Constructs a shader program that performs texture mapping with no lighting.
 */
ShaderProgram texturingShader() {
	ShaderProgram shader{};
	try {
		shader.load("shaders/texture_perspective.vert", "shaders/texturing.frag");
	}
	catch (std::runtime_error& e) {
		std::cout << "ERROR: " << e.what() << std::endl;
		exit(1);
	}
	return shader;
}

/**
 * @brief Loads an image from the given path into an OpenGL texture.
 */
Texture loadTexture(const std::filesystem::path& path, const std::string& samplerName = "baseTexture") {
	StbImage i{};
	i.loadFromFile(path.string());
	return Texture::loadImage(i, samplerName);
}

// Scene of an explorer walking through a spooky forest and getting scared by a monster
Scene forestScene() {
	Scene scene{phongLightingShader() };

	// loads forest scene
	auto forest { assimpLoad("models/forest/scene.gltf", true) };
	forest.scale = glm::vec3{ 0.3f };
	forest.position = glm::vec3(0, -10, -10);
	forest.dirty = true; // caches the forest
	scene.objects.push_back(forest);

	// loads jack-o-lanterns
	auto pumpkin { assimpLoad("models/pumpkin_trio/scene.gltf", true) };
	pumpkin.scale = glm::vec3{ 0.5f };
	pumpkin.position = glm::vec3(0.9, -2.9f, -5);
	pumpkin.orientation = glm::vec3(0, glm::radians(-45.0f), 0);
	pumpkin.dirty = true; // caches the pumpkins
	scene.objects.push_back(pumpkin);

	// loads monster
	auto monster { assimpLoad("models/monster/scene.gltf", true) };
	monster.scale = glm::vec3(2.0f);
	monster.position = glm::vec3(0.5f, -2.6f, -13);
	monster.orientation = glm::vec3(0, glm::radians(-15.0f), 0);
	monster.dirty = true; // caches the monster
	scene.objects.push_back(monster);

	// loads the moon / bats
	auto moon { assimpLoad("models/lowpoly_moon/scene.gltf", true) };
	moon.scale = glm::vec3(0.0006f);
	moon.position = glm::vec3(1, 3, -10);
	moon.orientation = glm::vec3(glm::radians(-25.0f), 0, glm::radians(180.0f));
	moon.dirty = true; // caches the moon / bats
	scene.objects.push_back(moon);

	// loads explorer
	auto explorer { assimpLoad("models/explorer/scene.gltf", true) };
	explorer.scale = glm::vec3(2.5f);
	explorer.position = glm::vec3(-1, -2.73f, -8);
	explorer.orientation = glm::vec3(0, glm::radians(180.0), 0);
	explorer.dirty = true; // caches the explorer
	scene.objects.push_back(explorer);

	// Shadow map monitor
	SceneObject monitor;
	monitor.meshes.push_back(Mesh::square({}));
	monitor.scale = glm::vec3(5.0f);
	monitor.position = glm::vec3(0, -1, 2);
	monitor.orientation = glm::vec3(0, 0, 0);
	scene.objects.push_back(monitor);

	return scene;
}

int main() {

	bool showShadowMonitor{ false };
	bool keyDown{ false };
	bool viewChanged{ true };
	bool projectionChanged{ true };

	std::cout << std::filesystem::current_path() << std::endl;

	// Initialize the window and OpenGL.
	sf::ContextSettings settings;
	settings.depthBits = 24; // Request a 24 bits depth buffer
	settings.stencilBits = 8;  // Request a 8 bits stencil buffer
	settings.majorVersion = 4; // You might have to change these on Mac.
	settings.minorVersion = 1;
	settings.attributeFlags = sf::ContextSettings::Core;

	sf::Window window{
		sf::VideoMode::getFullscreenModes().at(0), "Modern OpenGL",
		sf::Style::Resize | sf::Style::Close,
		sf::State::Windowed, settings
	};

	gladLoadGL();
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_DEPTH_TEST);

	// Initialize scene objects.
	auto myScene{ forestScene() };

	// point light for pumpkin
	auto torchLightColor{ glm::vec3{ 1.0f, 0.55f, 0.1f } };

	// Set Phong lighting uniforms
	myScene.program.setUniform("material", glm::vec4(0.2f, 0.7f, 0.5f, 32.0f)); // k_a, k_d, k_s, shininess

	// Ready, set, go!
	sf::Clock c;

	glm::mat4 cachedView;
	glm::mat4 cachedProjection;
	glm::vec3 cameraPos{ glm::vec3{ 0.0f, -2.7f, -1.3f } };
	glm::vec3 cameraFront{ glm::vec3{ 0.0f, 0.0f, -1.0f } };
	glm::vec3 cameraUp{ glm::vec3{ 0.0f, 1.0f, 0.0f } };
	float yaw{ -90.0f };
	float pitch{ 14.0f };

	auto last{ c.getElapsedTime() };

	// shadow maps aka secondary framebuffer
	const unsigned int SHADOW_WIDTH = 2048, SHADOW_HEIGHT = 2048;

	unsigned int depthFBO;
	glGenFramebuffers(1, &depthFBO);

	unsigned int depthMap;

	// creates and binds a texture
	glGenTextures(1, &depthMap);
	glBindTexture(GL_TEXTURE_2D, depthMap);

	// allocates storage for the texture
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0,
		GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);

	// handles shadow filtering and edges
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	// depth of 1.0 is fully lit
	float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

	// attaches texture to frame buffer
	glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
		GL_TEXTURE_2D, depthMap, 0);

	// disables any color
	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	// shadow shader
	ShaderProgram shadowShader;
	shadowShader.load("../shaders_source/shadow.vert",
		"../shaders_source/shadow.frag");

	// screen shader
	ShaderProgram screenShader;
	screenShader.load("../shaders_source/texture_perspective.vert",
		"../shaders_source/texturing.frag");

	while (window.isOpen()) {
		float turnSpeed{ 90.0f };
		float cameraSpeed{ 4.5f };

		// Check for events.
		while (const std::optional event{ window.pollEvent() }) {
			if (event->is<sf::Event::Closed>()) {
				window.close();
			}
			if (event->is<sf::Event::Resized>()) {
				projectionChanged = true;
			}
		}
		auto now{ c.getElapsedTime() };
		auto diff{ now - last };
		last = now;
		float deltaTime = diff.asSeconds();

		// FPS calculation.
		std::cout << 1 / diff.asSeconds() << " FPS " << std::endl;

		// Handles camera movement
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) {
			cameraPos += cameraSpeed * deltaTime * cameraFront;
			viewChanged = true;
		}
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) {
			cameraPos -= cameraSpeed * deltaTime * cameraFront;
			viewChanged = true;
		}
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) {
			cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * deltaTime * cameraSpeed;
			viewChanged = true;
		}
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) {
			cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * deltaTime * cameraSpeed;
			viewChanged = true;
		}

		// Rotates the camera Up, Down, Left, and Right
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
			pitch += turnSpeed * deltaTime;
			viewChanged = true;
		}
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
			pitch -= turnSpeed * deltaTime;
			viewChanged = true;
		}
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
			yaw -= turnSpeed * deltaTime;
			viewChanged = true;
		}
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
			yaw += turnSpeed * deltaTime;
			viewChanged = true;
		}

		// Moves the camera up and down
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space)) {
			cameraPos += deltaTime * cameraSpeed * cameraUp;
			viewChanged = true;
		}
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::C)) {
			cameraPos -= deltaTime * cameraSpeed * cameraUp;
			viewChanged = true;
		}

		// Toggles shadow monitor
		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::M)) {
			if (!keyDown) {
				showShadowMonitor = !showShadowMonitor;
				keyDown = true;
			}
		} else {
			keyDown = false;
		}

		if (pitch > 89.0f) pitch = 89.0f;
		if (pitch < -89.0f) pitch = -89.0f;

		glm::vec3 front;
		front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
		front.y = sin(glm::radians(pitch));
		front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
		cameraFront = glm::normalize(front);

		// computes view only when called instead of every frame
		if (viewChanged) {
			cachedView = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
			viewChanged = false;
		}
		glm::mat4& view = cachedView;

		if (projectionChanged) {
			cachedProjection = glm::perspective(glm::radians(45.0f),
				static_cast<float>(window.getSize().x) / window.getSize().y, 0.1f, 100.0f);
			projectionChanged = false;
		}
		glm::mat4& perspective = cachedProjection;

		// Moonlight
		glm::vec3 moonDir{ glm::normalize(glm::vec3(-0.3f, -1.0f, 0.3f)) };
		glm::mat4 lightProjection = glm::ortho(-20.0f,30.0f,-20.0f,10.0f,1.0f,20.0f);
		glm::mat4 lightView = glm::lookAt(-moonDir * 10.0f, glm::vec3(0.0f), glm::vec3(0.0,1.0,0.0));
		glm::mat4 lightSpaceMatrix = lightProjection * lightView;

		glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
		glBindFramebuffer(GL_FRAMEBUFFER, depthFBO);
		glClear(GL_DEPTH_BUFFER_BIT);

		shadowShader.activate();
		shadowShader.setUniform("lightSpaceMatrix", lightSpaceMatrix);
		for (size_t i = 0; i + 1 < myScene.objects.size(); ++i)
			myScene.objects[i].drawObject(shadowShader);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);

		glViewport(0, 0, window.getSize().x, window.getSize().y);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // Clear the OpenGL "context".

		// Activate the shader program.
		myScene.program.activate();
		myScene.program.setUniform("view", view);
		myScene.program.setUniform("projection", perspective);
		myScene.program.setUniform("cameraPos", cameraPos);
		myScene.program.setUniform("directionalLight", moonDir);
		myScene.program.setUniform("directionalColor", glm::vec3(0.13f, 0.13f, 0.53)); // slightly blue moonlight
		myScene.program.setUniform("ambientColor", glm::vec3(0.08f)); // Ambient Light
		myScene.program.setUniform("lightSpaceMatrix", lightSpaceMatrix);

		// Shadow map
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, depthMap);
		myScene.program.setUniform("shadowMap", 1);

		// Explorer Torchlight
		glm::vec3 torchLightPos = myScene.objects[4].position + glm::vec3(0.5f, 0.3f, 0.0f);
		float flicker = 0.8f * 0.2f * sin(c.getElapsedTime().asSeconds() * 4);
		myScene.program.setUniform("pointLightPos", torchLightPos);
		myScene.program.setUniform("pointLightColor", torchLightColor * flicker * 2.0f);
		myScene.program.setUniform("pointLightRadius", 10.0f);

		// Render the scene objects.
		for (size_t i = 0; i < myScene.objects.size(); ++i) {
			// Default emissive  maps
			myScene.program.setUniform("emissiveStrength", 0.0f);
			// Pumpkin emissive strength
			if (i == 1) {
				myScene.program.setUniform("emissiveStrength", 0.9f);
				myScene.objects[i].position.y += 0.001;
				//myScene.objects[i].visible = true;
			}
			// Monster emissive strength
			if (i == 2) {
				myScene.program.setUniform("emissiveStrength", 1.0f);
			}
			// Moon emissive strength
			if (i == 3) {
				myScene.program.setUniform("emissiveStrength", 1.2f);
			}
			// Explorer emissive strength
			if (i == 4) {
				myScene.program.setUniform("emissiveStrength", 1.0f);
			}
			myScene.objects[i].drawObject(myScene.program);
		} if (showShadowMonitor) {
			glDisable(GL_DEPTH_TEST);
			glDisable(GL_BLEND);

			// activates shadow monitor
			// (essentially rendering scene in secondary framebuffer and pasting it on a square)
			screenShader.activate();

			// binds shadow map as a regular texture
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, depthMap);

			screenShader.setUniform("baseTexture", 0);
			screenShader.setUniform("view", view);
			screenShader.setUniform("projection", perspective);

			myScene.objects.back().drawObject(screenShader);
			glEnable(GL_BLEND);
			glEnable(GL_DEPTH_TEST);
		}
		window.display();
	}

	return 0;
}