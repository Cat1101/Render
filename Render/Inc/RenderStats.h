#pragma once
#include <array>
#include <cstdint>

struct PassStats {
    unsigned objects = 0, visible = 0, culled = 0;
    unsigned drawCalls = 0;
    uint64_t triangles = 0; // Input triangles, including one per three-control-point patch.
    uint64_t patches = 0;

    void RecordDraw(unsigned inputs, bool tessellated = false) {
        ++drawCalls;
        triangles += inputs;
        if (tessellated) patches += inputs;
    }

    PassStats& operator+=(const PassStats& other) {
        objects += other.objects;
        visible += other.visible;
        culled += other.culled;
        drawCalls += other.drawCalls;
        triangles += other.triangles;
        patches += other.patches;
        return *this;
    }
};

struct ViewStats {
    unsigned tilesX = 0, tilesY = 0;
    PassStats depth, opaque, transparent, sky;
    PassStats Total() const {
        auto result = opaque;
        result += transparent;
        result += sky;
        // Count camera visibility once, even though opaque meshes are submitted twice.
        result.drawCalls += depth.drawCalls;
        result.triangles += depth.triangles;
        result.patches += depth.patches;
        return result;
    }
};

struct RenderStats {
    unsigned localLights = 0;
    ViewStats main, secondary;
    PassStats sun, toneMap, ui;
    std::array<PassStats, 6> cube;

    PassStats Total() const {
        auto result = main.Total();
        result += secondary.Total();
        result += sun;
        for (const auto& face : cube) result += face;
        result += toneMap;
        result += ui;
        return result;
    }
};
