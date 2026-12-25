#include "Render/Inc/RenderContext.h"

RenderContext::RenderContext(GraphicsDevice& graphics, UINT samples)
    : gpu(graphics.GetContext()), states(graphics.GetDevice()), resources(graphics, samples),
      frame(graphics.GetDevice()), view(graphics.GetDevice()), object(graphics.GetDevice()),
      material(graphics.GetDevice()), pass(graphics.GetDevice()) {}

void RenderContext::BindBuffers() {
    ID3D11Buffer* buffers[] = {frame.Get(), view.Get(), object.Get(), material.Get(), pass.Get()};
    gpu->VSSetConstantBuffers(0, std::size(buffers), buffers);
    gpu->DSSetConstantBuffers(0, std::size(buffers), buffers);
    gpu->PSSetConstantBuffers(0, std::size(buffers), buffers);
}

void RenderContext::Draw(const DrawList& list, bool shadow) {
    const Material* previous = nullptr;
    for (const auto* item : list) {
        if (previous != item->material) {
            previous = item->material;
            previous->Bind(gpu, shadow);
            if (!shadow) material.SetData(gpu, {previous->tint});
        }
        object.SetData(gpu, {item->world, item->receivesShadow});
        item->mesh->Draw(gpu);
    }
}

void RenderContext::UnbindInputs() {
    ID3D11ShaderResourceView* empty[9]{};
    gpu->PSSetShaderResources(0, std::size(empty), empty);
    gpu->DSSetShaderResources(0, 2, empty);
}
