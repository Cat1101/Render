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
    PassStats opaque, transparent, sky;
    PassStats Total() const {
        auto result = opaque;
        result += transparent;
        result += sky;
        return result;
    }
};

struct RenderStats {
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
