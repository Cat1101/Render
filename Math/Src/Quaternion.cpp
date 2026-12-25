#include "Math/Inc/Quaternion.h"
//
// Created by kotk4 on 11.09.2025.
//

Quaternion::Quaternion(float x, float y, float z, float w) {
    m_x = x;
    m_y = y;
    m_z = z;
    m_w = w;
}

Quaternion Quaternion::AngleAxis(XMVECTOR axis, float angle) {
    return Quaternion(0, 0, 0, 0);
}
