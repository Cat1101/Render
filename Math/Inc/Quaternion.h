//
// Created by kotk4 on 11.09.2025.
//

#ifndef RENDER_QUATERNION_H
#define RENDER_QUATERNION_H

#include "DirectXMath.h"

using namespace DirectX;

class Quaternion {
private:
    float m_x;
    float m_y;
    float m_z;
    float m_w;

public:
    Quaternion(float x, float y, float z, float w);

    static Quaternion AngleAxis(XMVECTOR axis, float angle);
};

#endif //RENDER_QUATERNION_H
