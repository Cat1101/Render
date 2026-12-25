#pragma once
#include "Render/Inc/Mesh.h"
#include "Render/Inc/ShaderProgram.h"
#include "Render/Inc/EnvironmentLighting.h"

class Skybox {
public:
    Skybox(ID3D11Device* device, ID3D11DeviceContext* context, LPCWSTR path);
    EnvironmentLighting& Environment() { return environment; }
    UINT InputTriangles() const { return mesh.InputTriangles(); }
    void Draw(ID3D11DeviceContext* context);
private:
    ShaderProgram shader;
    EnvironmentLighting environment;
    Mesh mesh;
};
