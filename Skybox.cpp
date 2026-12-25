#include "Skybox.h"

Skybox::Skybox(ID3D11Device* device, ID3D11DeviceContext* context, LPCWSTR path)
    : shader(device, context, L"skybox.hlsl", "VS", "PS"),
      texture(device, path, 0), mesh(device, context, L"skybox.obj") {
    D3D11_INPUT_ELEMENT_DESC layout[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0}
    };
    shader.SetInputLayout(device, context, layout, std::size(layout));
}

void Skybox::Draw(ID3D11DeviceContext* context) {
    shader.ActivateShader(context);
    shader.BindTexture(context, &texture);
    mesh.Draw(context);
}
