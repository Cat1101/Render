#pragma once
#include "GraphicsDevice.h"
#include "RenderStates.h"
#include "RenderTarget.h"
#include "RenderQueue.h"
#include "ConstantBuffer.h"
#include "Camera.h"
#include "LightGrid.h"

struct ViewTarget {
    RenderTarget color;
    DepthBuffer depth;
    LightGrid grid;
    ViewTarget(ID3D11Device* device, UINT width, UINT height, UINT samples)
        : color(device, width, height, samples),
          depth(device, width, height, DepthBuffer::Type::Scene, samples), grid(device, width, height, samples) {}
};

struct FrameResources {
    DepthBuffer sun, cube;
    ViewTarget main, secondary;
    explicit FrameResources(GraphicsDevice& graphics, UINT samples)
        : sun(graphics.GetDevice(), 2048, 2048, DepthBuffer::Type::Shadow),
          cube(graphics.GetDevice(), 512, 512, DepthBuffer::Type::Cube),
          main(graphics.GetDevice(), graphics.GetWidth(), graphics.GetHeight(), samples),
          secondary(graphics.GetDevice(), 512, 288, 1) {}
};

struct RenderContext {
    ID3D11DeviceContext* gpu;
    RenderStates states;
    FrameResources resources;
    RenderQueue queue;
    RenderStats stats;
    ConstantBuffer<FrameCB> frame;
    ConstantBuffer<ViewCB> view;
    ConstantBuffer<ObjectCB> object;
    ConstantBuffer<MaterialCB> material;
    ConstantBuffer<PassCB> pass;

    RenderContext(GraphicsDevice& graphics, UINT samples);
    void BindBuffers();
    void Draw(const DrawList& list, PassStats& stats, RenderPassType passType = RenderPassType::Forward);
    void UnbindCompute();
    void UnbindInputs();
};
