#include "Render/Inc/RenderContext.h"

RenderContext::RenderContext(GraphicsDevice& graphics, UINT samples)
    : gpu(graphics.GetContext()), states(graphics.GetDevice()), resources(graphics, samples),
      frame(graphics.GetDevice()), view(graphics.GetDevice()), object(graphics.GetDevice()),
      material(graphics.GetDevice()), pass(graphics.GetDevice()) {}

void RenderContext::BindBuffers() {
    ID3D11Buffer* buffers[] = {frame.Get(), view.Get(), object.Get(), material.Get(), pass.Get()};
    gpu->CSSetConstantBuffers(0, 1, buffers);
    gpu->VSSetConstantBuffers(0, std::size(buffers), buffers);
    gpu->DSSetConstantBuffers(0, std::size(buffers), buffers);
    gpu->PSSetConstantBuffers(0, std::size(buffers), buffers);
}

void RenderContext::Draw(const DrawList& list, PassStats& counters, RenderPassType passType) {
    const Material* previous = nullptr;
    for (const auto* item : list) {
        if (previous != item->material) {
            previous = item->material;
            const auto data = previous->Bind(gpu, passType);
            if (passType == RenderPassType::Forward) material.SetData(gpu, data);
        }
        object.SetData(gpu, {item->World(), item->receivesShadow});
        const auto& mesh = item->Geometry();
        mesh.Draw(gpu);
        counters.RecordDraw(mesh.InputTriangles(), mesh.Tessellated());
    }
}

void RenderContext::UnbindCompute() {
    ID3D11UnorderedAccessView* outputs[2]{};
    ID3D11ShaderResourceView* depth[2]{};
    gpu->CSSetUnorderedAccessViews(0, 2, outputs, nullptr);
    gpu->CSSetShaderResources(13, 2, depth);
}

void RenderContext::UnbindInputs() {
    UnbindCompute();
    ID3D11ShaderResourceView* empty[18]{};
    gpu->CSSetShaderResources(9, 2, empty);
    gpu->PSSetShaderResources(0, std::size(empty), empty);
    gpu->DSSetShaderResources(0, 2, empty);
}
