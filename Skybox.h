#pragma once
#include "Render/Inc/Mesh.h"
#include "Render/Inc/ShaderProgram.h"
#include "Render/Inc/DDSTexture.h"

class Skybox {
public:
    Skybox(ID3D11Device* device, ID3D11DeviceContext* context, LPCWSTR path);
    void Draw(ID3D11DeviceContext* context);
private:
    ShaderProgram shader;
    DDSTexture texture;
    Mesh mesh;
};
