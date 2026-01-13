# 3D Graphics Engine / Scene Renderer (OpenGL + C++)

A real-time 3D renderer built in C++ using modern OpenGL and GLSL.  
Includes a hierarchical scene graph, model loading via Assimp, Phong lighting, shadow mapping, and texture sampling.

## Demo
- **Screenshots:**  
  ![Screenshot1.jpeg](screenshots/Screenshot1.jpeg)
  ![Screenshot2.png](screenshots/Screenshot2.png)

## Features
-  Modern OpenGL rendering pipeline (VBO/VAO/EBO)
-  Hierarchical scene graph (parent-child transforms)
-  Assimp model loading (meshes + textures)
-  Phong lighting (ambient/diffuse/specular)
-  Shadow mapping using a depth framebuffer (FBO)
-  Texture sampling + UV mapping
-  Camera controls 

## Academic Context

This project was developed as part of a university computer graphics course.
A starter framework was provided for basic OpenGL setup and application scaffolding.

All rendering features, shadow mapping pipeline, shaders, scene graph extensions,
and engine functionality were implemented by me.

## Tech Stack
- **Language:** C++
- **Graphics:** OpenGL, GLSL
- **Asset loading:** Assimp
- **Build:** CMake


## How It Works
1. Load meshes/textures (Assimp) and upload buffers (VBO/VAO/EBO).
2. Update scene graph transforms (local → world matrices).
3. Render shadow pass to a depth texture (shadow map FBO).
4. Render main pass:
    - Sample textures
    - Apply Phong lighting
    - Sample shadow map to apply shadows

## Controls
- `W/A/S/D`: Move camera
- `Arrow Keys`: Adjusts yaw and pitch
- `Space Bar`: Moves camera up
- `C`: Moves camera down
- `M`: Toggle shadow map debug view 
