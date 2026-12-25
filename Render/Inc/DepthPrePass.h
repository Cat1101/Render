#pragma once
#include "RenderContext.h"

struct DepthPrePass {
    void Execute(RenderContext& context, const DepthBuffer& depth, ViewStats& stats) const;
};
