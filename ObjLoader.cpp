#include <filesystem>
#include <algorithm>
#include <climits>
#include <cstring>
#include <sstream>
#include "Render/Inc/DxUtils.h"
#include "ObjLoader.h"
//
// Created by kotk4 on 04.09.2024.
//

UINT ObjLoader::Load(ID3D11Device* dev, ID3D11DeviceContext* devcon, LPCWSTR fileName,
                     ID3D11Buffer** ppVerticesBuf, ID3D11Buffer** ppIndicesBuf)
{
    std::vector<XMFLOAT3> rawVerticesPosition;
    std::vector<XMFLOAT2> rawVerticesTexCoord;
    std::vector<XMFLOAT3> rawVerticesNormal;
    std::vector<std::array<UINT, 3>> rawVertices;

    std::vector<VERTEX> vertices;
    std::vector<UINT> indices;

    std::wifstream fileIn(fileName);
    if (!fileIn) {
        throw std::runtime_error("Cannot open OBJ: " + std::filesystem::path(fileName).string());
    }

    std::wstring line;
    while (std::getline(fileIn, line)) {
        std::wistringstream stream(line);
        std::wstring type;
        stream >> type;

        if (type == L"v" || type == L"vn") {
            XMFLOAT3 value{};
            if (!(stream >> value.x >> value.y >> value.z)) {
                throw std::runtime_error("Invalid OBJ position or normal");
            }
            value.z *= -1.0f;
            auto& target = type == L"v" ? rawVerticesPosition : rawVerticesNormal;
            target.push_back(value);
        } else if (type == L"vt") {
            XMFLOAT2 uv{};
            if (!(stream >> uv.x >> uv.y)) {
                throw std::runtime_error("Invalid OBJ texture coordinates");
            }
            uv.y = 1.0f - uv.y;
            rawVerticesTexCoord.push_back(uv);
        } else if (type == L"f") {
            for (int i = 0; i < 3; ++i) {
                UINT v, vt, vn;
                wchar_t firstSlash, secondSlash;
                if (!(stream >> v >> firstSlash >> vt >> secondSlash >> vn)
                    || firstSlash != L'/' || secondSlash != L'/'
                    || v == 0 || v > rawVerticesPosition.size()
                    || vt == 0 || vt > rawVerticesTexCoord.size()
                    || vn == 0 || vn > rawVerticesNormal.size()) {
                    throw std::runtime_error("Invalid OBJ face in " + std::filesystem::path(fileName).string());
                }

                const std::array<UINT, 3> rawVertex{v, vt, vn};
                const auto existing = std::find(rawVertices.begin(), rawVertices.end(), rawVertex);
                if (existing != rawVertices.end()) {
                    indices.push_back(static_cast<UINT>(existing - rawVertices.begin()));
                    continue;
                }

                rawVertices.push_back(rawVertex);
                VERTEX vertex{};
                vertex.position = rawVerticesPosition[v - 1];
                vertex.texCoord = rawVerticesTexCoord[vt - 1];
                vertex.normal = rawVerticesNormal[vn - 1];
                vertices.push_back(vertex);
                indices.push_back(static_cast<UINT>(vertices.size() - 1));
            }
            CalculateTBN(vertices, indices);
        }
    }

    if (indices.empty() || indices.size() > UINT_MAX / sizeof(UINT)
        || vertices.size() > UINT_MAX / sizeof(VERTEX)) {
        throw std::runtime_error("Invalid OBJ buffer size: " + std::filesystem::path(fileName).string());
    }

    D3D11_BUFFER_DESC vertexDesc{};
    vertexDesc.Usage = D3D11_USAGE_DYNAMIC;
    vertexDesc.ByteWidth = static_cast<UINT>(vertices.size() * sizeof(VERTEX));
    vertexDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vertexDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    ThrowIfFailed(dev->CreateBuffer(&vertexDesc, nullptr, ppVerticesBuf), "CreateBuffer (vertices)");

    D3D11_MAPPED_SUBRESOURCE mapped{};
    ThrowIfFailed(devcon->Map(*ppVerticesBuf, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped), "Map (vertices)");
    std::memcpy(mapped.pData, vertices.data(), vertexDesc.ByteWidth);
    devcon->Unmap(*ppVerticesBuf, 0);

    D3D11_BUFFER_DESC indexDesc{};
    indexDesc.Usage = D3D11_USAGE_DEFAULT;
    indexDesc.ByteWidth = static_cast<UINT>(indices.size() * sizeof(UINT));
    indexDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA indexData{};
    indexData.pSysMem = indices.data();
    ThrowIfFailed(dev->CreateBuffer(&indexDesc, &indexData, ppIndicesBuf), "CreateBuffer (indices)");

    return static_cast<UINT>(indices.size());
}

void ObjLoader::CalculateTBN(std::vector<VERTEX> &vertices, std::vector<UINT> &indices){
    UINT firstIndex, secondIndex, thirdIndex = 0;
    firstIndex = indices[indices.size() - 3];
    secondIndex = indices[indices.size() - 2];
    thirdIndex = indices[indices.size() - 1];

    XMVECTOR deltaPos1, deltaPos2;
    XMVECTOR deltaUv1, deltaUv2;

    deltaPos1 = XMVectorSubtract(XMLoadFloat3(&vertices[secondIndex].position),
                                 XMLoadFloat3(&vertices[firstIndex].position));
    deltaPos2 = XMVectorSubtract(XMLoadFloat3(&vertices[thirdIndex].position),
                                 XMLoadFloat3(&vertices[firstIndex].position));

    deltaUv1 = XMVectorSubtract(XMLoadFloat2(&vertices[secondIndex].texCoord),
                                XMLoadFloat2(&vertices[firstIndex].texCoord));
    deltaUv2 = XMVectorSubtract(XMLoadFloat2(&vertices[thirdIndex].texCoord),
                                XMLoadFloat2(&vertices[firstIndex].texCoord));
    deltaUv1 = XMVectorMultiply(deltaUv1, XMVectorSet(1.0f, -1.0f, 1.0f, 1.0f));
    deltaUv2 = XMVectorMultiply(deltaUv2, XMVectorSet(1.0f, -1.0f, 1.0f, 1.0f));

    XMMATRIX posMat = XMMATRIX(deltaPos1, deltaPos2,
                               XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f),
                               XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f));
    XMMATRIX uvsMat = XMMATRIX(deltaUv1, deltaUv2,
                               XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f),
                               XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f));
    XMMATRIX uvsInvMat = XMMatrixInverse(NULL, uvsMat);
    XMMATRIX btMat = XMMatrixMultiply(uvsInvMat, posMat);

    XMStoreFloat3(&vertices[firstIndex].tangent, XMVector3Normalize(btMat.r[0]));
    XMStoreFloat3(&vertices[firstIndex].bitangent, XMVector3Normalize(btMat.r[1]));

    XMStoreFloat3(&vertices[secondIndex].tangent, XMVector3Normalize(btMat.r[0]));
    XMStoreFloat3(&vertices[secondIndex].bitangent, XMVector3Normalize(btMat.r[1]));

    XMStoreFloat3(&vertices[thirdIndex].tangent, XMVector3Normalize(btMat.r[0]));
    XMStoreFloat3(&vertices[thirdIndex].bitangent, XMVector3Normalize(btMat.r[1]));
}
