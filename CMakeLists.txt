cmake_minimum_required(VERSION 3.25)
project(Render)

set(CMAKE_CXX_STANDARD 20)
add_executable(Render WIN32 main.cpp
        WIC/WICTextureLoader11.cpp
        WIC/stb_image.h
        D3D.cpp
        D3D.h
        Render/Inc/DxUtils.h
        Render/Inc/ShaderProgram.h
        Render/Src/ShaderProgram.cpp
        Render/Inc/Texture.h
        Render/Src/Texture.cpp
        Timer.h
        Timer.cpp
        Render/Inc/Camera.h
        Render/Src/Camera.cpp
        Render/Inc/DefaultRenderObject.h
        Render/Src/DefaultRenderObject.cpp
        Render/Inc/ConstantBuffer.h
        Render/Src/ConstantBuffer.cpp
        Render/Inc/DefaultMaterial.h
        Render/Src/DefaulMaterial.cpp
        Render/Inc/ConstantBufferTypes.h
        Game/Inc/FirstPlayerController.h
        Game/Src/FirstPlayerController.cpp
        Input.h
        Input.cpp
        ObjLoader.h
        ObjLoader.cpp Lights/DirectionLight.h Lights/DirectionLight.cpp Lights/PointLight.h Lights/PointLight.cpp Render/Inc/TesselationShaderProgram.h Render/Src/TesselationShaderProgram.cpp Render/Inc/TesselationDefaultLitMaterial.h Render/Src/TesselationDefaultLitMaterial.cpp Skybox.cpp Skybox.h Render/Inc/UnlitDefaultMaterial.h Render/Src/UnlitDefaultMaterial.cpp DDSTextureLoader11.cpp DDSTextureLoader11.h Render/Inc/DDSTexture.h Render/Src/DDSTexture.cpp Render/Inc/ShadowRenderTarget.h Render/Src/ShadowRenderTarget.cpp
        Render/Inc/ShadowPass.h
        Render/Src/ShadowPass.cpp
        Render/Inc/ShadowDefaultMaterial.h
        Render/Src/ShadowDefaultMaterial.cpp
        Render/Inc/ShadowTesselationMaterial.h
        Render/Src/ShadowTesselationMaterial.cpp
        Render/Inc/Mesh.h
        Render/Src/Mesh.cpp
        Math/Inc/Quaternion.h
        Math/Src/Quaternion.cpp
        Render/Inc/GraphicsDevice.h
        Render/Src/GraphicsDevice.cpp)

target_include_directories(Render PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(Render PRIVATE d3dcompiler d3d11 dinput8 dxguid)

# The existing assets live in the original CLion build directory.
set(asset_dir "${CMAKE_CURRENT_SOURCE_DIR}/cmake-build-debug")
set(assets
    shaders1.hlsl hs.hlsl ShadowTesselation.hlsl shadow_render.hlsl skybox.hlsl
    Lighting.hlsli Terrain.hlsli
    plane.obj unt.obj skybox.obj skybox.dds
    bricks_diff.jpg bricks_n.jpg moss_a.jpg moss_n.jpg heightmap.png normalmap.PNG
)
if(CMAKE_CONFIGURATION_TYPES OR NOT CMAKE_CURRENT_BINARY_DIR STREQUAL asset_dir)
    list(TRANSFORM assets PREPEND "${asset_dir}/")
    add_custom_target(RenderAssets
        COMMENT "Deploying shaders and scene assets"
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:Render>"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${assets} "$<TARGET_FILE_DIR:Render>"
        VERBATIM
    )
    add_dependencies(Render RenderAssets)
endif()
