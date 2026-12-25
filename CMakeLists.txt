cmake_minimum_required(VERSION 3.25)
project(Render LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(RenderCore STATIC
    Input.cpp Timer.cpp ObjLoader.cpp Skybox.cpp
    WIC/WICTextureLoader11.cpp DDSTextureLoader11.cpp
    Game/Src/FirstPlayerController.cpp Math/Src/Quaternion.cpp
    Lights/DirectionLight.cpp Lights/PointLight.cpp
    Render/Src/Camera.cpp
    Render/Src/EnvironmentLighting.cpp
    Render/Src/Texture.cpp
    Render/Src/GraphicsDevice.cpp
    Render/Src/ShaderProgram.cpp
    Render/Src/TesselationShaderProgram.cpp
    Render/Src/Mesh.cpp
    Render/Src/Material.cpp
    Render/Src/DepthBuffer.cpp
    Render/Src/DepthPrePass.cpp
    Render/Src/LightCullingPass.cpp
    Render/Src/GpuTimer.cpp
    Render/Src/RenderTarget.cpp
    Render/Src/RenderStates.cpp
    Render/Src/RenderQueue.cpp
    Render/Src/RenderContext.cpp
    Render/Src/ShadowPass.cpp
    Render/Src/ForwardRenderer.cpp
)
target_include_directories(RenderCore PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(RenderCore PUBLIC d3dcompiler d3d11 dinput8 dxguid)
add_executable(Render WIN32 main.cpp D3D.cpp)
target_link_libraries(Render PRIVATE RenderCore)

include(CTest)
if(BUILD_TESTING)
    add_executable(RenderTests RenderTests.cpp)
    target_link_libraries(RenderTests PRIVATE RenderCore)
    add_test(NAME multipass COMMAND RenderTests WORKING_DIRECTORY "$<TARGET_FILE_DIR:Render>")
endif()

set(shaders
    shaders1.hlsl hs.hlsl ShadowTesselation.hlsl shadow_render.hlsl skybox.hlsl
    LightCulling.hlsl Environment.hlsl PBR.hlsli CommonBuffers.hlsli Lighting.hlsli Terrain.hlsli PostProcess.hlsl
)
set(scene_files
    plane.obj unt.obj skybox.obj skybox.dds
    bricks_diff.jpg bricks_n.jpg moss_a.jpg moss_n.jpg heightmap.png normalmap.PNG
)
list(TRANSFORM shaders PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Shaders/")
list(TRANSFORM scene_files PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Scene/")
add_custom_target(RenderAssets
    COMMENT "Deploying shaders and scene assets"
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:Render>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${shaders} ${scene_files} "$<TARGET_FILE_DIR:Render>"
    VERBATIM
)
add_dependencies(RenderCore RenderAssets)
