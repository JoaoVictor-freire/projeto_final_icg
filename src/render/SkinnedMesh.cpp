#include "render/SkinnedMesh.h"

#include <glm/mat3x3.hpp>

#include <cstddef>

#include "render/GL.h"

SkinnedMesh::SkinnedMesh(const std::vector<SkinnedVertex>& vertices,
                         const std::vector<unsigned int>& indices)
    : vertices_(vertices),
      indices_(indices),
      skinnedPositions_(vertices.size()),
      skinnedNormals_(vertices.size()) {}

void SkinnedMesh::computeSkinning(const std::vector<glm::mat4>& boneMatrices,
                                  bool computeNormals) const {
    const int maxBones = static_cast<int>(boneMatrices.size());
    for (std::size_t v = 0; v < vertices_.size(); v++) {
        const SkinnedVertex& src = vertices_[v];
        glm::mat4 skin(0.0f);
        float totalWeight = 0.0f;
        for (int i = 0; i < 4; i++) {
            int id = src.boneIds[i];
            if (id >= 0 && id < maxBones) {
                skin += boneMatrices[static_cast<std::size_t>(id)] * src.boneWeights[i];
                totalWeight += src.boneWeights[i];
            }
        }
        if (totalWeight <= 0.0f) {
            skin = glm::mat4(1.0f);
        }
        skinnedPositions_[v] = glm::vec3(skin * glm::vec4(src.position, 1.0f));
        if (computeNormals) {
            skinnedNormals_[v] = glm::mat3(skin) * src.normal;
        }
    }
}

void SkinnedMesh::draw(const std::vector<glm::mat4>& boneMatrices) const {
    if (vertices_.empty() || indices_.empty()) {
        return;
    }

    computeSkinning(boneMatrices, true);

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);

    glVertexPointer(3, GL_FLOAT, 0, skinnedPositions_.data());
    glNormalPointer(GL_FLOAT, 0, skinnedNormals_.data());
    glTexCoordPointer(2, GL_FLOAT, sizeof(SkinnedVertex), &vertices_[0].texCoord);
    glColorPointer(3, GL_FLOAT, sizeof(SkinnedVertex), &vertices_[0].color);

    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT,
                   indices_.data());

    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
}

void SkinnedMesh::drawGeometry(const std::vector<glm::mat4>& boneMatrices) const {
    if (vertices_.empty() || indices_.empty()) {
        return;
    }

    computeSkinning(boneMatrices, false);

    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, skinnedPositions_.data());
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT,
                   indices_.data());
    glDisableClientState(GL_VERTEX_ARRAY);
}
