#include "render/SkinnedMesh.h"

#include <glad/gl.h>

#include <cstddef>

namespace {

void setFloatAttribute(unsigned int location, int count, std::size_t offset) {
    glEnableVertexAttribArray(location);
    glVertexAttribPointer(location, count, GL_FLOAT, GL_FALSE, sizeof(SkinnedVertex),
                          reinterpret_cast<void*>(offset));
}

}  // namespace

SkinnedMesh::SkinnedMesh(const std::vector<SkinnedVertex>& vertices,
                         const std::vector<unsigned int>& indices)
    : indexCount_(static_cast<int>(indices.size())) {
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(SkinnedVertex), vertices.data(),
                 GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(),
                 GL_STATIC_DRAW);

    setFloatAttribute(0, 3, offsetof(SkinnedVertex, position));
    setFloatAttribute(1, 3, offsetof(SkinnedVertex, normal));
    setFloatAttribute(2, 2, offsetof(SkinnedVertex, texCoord));
    setFloatAttribute(3, 3, offsetof(SkinnedVertex, color));

    // Os ids dos ossos são inteiros: glVertexAttribIPointer os entrega ao
    // shader como ivec4. Com glVertexAttribPointer eles virariam float.
    glEnableVertexAttribArray(4);
    glVertexAttribIPointer(4, 4, GL_INT, sizeof(SkinnedVertex),
                           reinterpret_cast<void*>(offsetof(SkinnedVertex, boneIds)));
    setFloatAttribute(5, 4, offsetof(SkinnedVertex, boneWeights));

    glBindVertexArray(0);
}

SkinnedMesh::SkinnedMesh(SkinnedMesh&& other) noexcept
    : vao_(other.vao_), vbo_(other.vbo_), ebo_(other.ebo_), indexCount_(other.indexCount_) {
    other.vao_ = 0;
    other.vbo_ = 0;
    other.ebo_ = 0;
    other.indexCount_ = 0;
}

SkinnedMesh::~SkinnedMesh() {
    glDeleteBuffers(1, &ebo_);
    glDeleteBuffers(1, &vbo_);
    glDeleteVertexArrays(1, &vao_);
}

void SkinnedMesh::draw() const {
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
