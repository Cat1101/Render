//
// Created by kotk4 on 04.10.2024.
//

#ifndef RENDER_SKYBOX_H
#define RENDER_SKYBOX_H

#include <memory>
#include "Render/Inc/DxUtils.h"
#include "Render/Inc/UnlitDefaultMaterial.h"
#include "Render/Inc/DDSTexture.h"
#include "ObjLoader.h"

class Skybox{
private:
    ShaderProgram m_shader;
    DDSTexture m_texture;
    std::unique_ptr<UnlitDefaultMaterial> m_material;
    ComPtr<ID3D11RasterizerState> m_rasterizerState;
    ComPtr<ID3D11DepthStencilState> m_depthStencilState;
    ComPtr<ID3D11Buffer> m_pVBuffer;
    ComPtr<ID3D11Buffer> m_pIBuffer;
    UINT m_indexCount = 0;

public:
    Skybox(ID3D11Device* dev, ID3D11DeviceContext* devcon, LPCWSTR textureFileName);

    void Render(ID3D11DeviceContext* devcon, Camera* camera);
};

#endif //RENDER_SKYBOX_H
