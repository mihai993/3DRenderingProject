

#include "Mesh.hpp"

namespace gps {

    Mesh::Mesh(std::vector<Vertex> vertices,
        std::vector<GLuint> indices,
        std::vector<Texture> textures)
    {
        this->vertices = std::move(vertices);
        this->indices = std::move(indices);
        this->textures = std::move(textures);
        setupMesh();
    }

    Buffers Mesh::getBuffers() {
        return buffers;
    }

    void Mesh::Draw(gps::Shader shader)
    {
        shader.useShaderProgram();


        glUniform3f(glGetUniformLocation(shader.shaderProgram, "materialAmbient"), 1.0f, 1.0f, 1.0f);
        glUniform3f(glGetUniformLocation(shader.shaderProgram, "materialDiffuse"), 1.0f, 1.0f, 1.0f);
        glUniform3f(glGetUniformLocation(shader.shaderProgram, "materialSpecular"), 1.0f, 1.0f, 1.0f);

        bool hasDiffuse = false;
        bool hasSpecular = false;

        for (auto& tex : textures)
        {
            if (!hasDiffuse && tex.type == "diffuseTexture")
            {
                hasDiffuse = true;
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, tex.id);
                glUniform1i(glGetUniformLocation(shader.shaderProgram, "diffuseTexture"), 0);
            }

            if (!hasSpecular && tex.type == "specularTexture")
            {
                hasSpecular = true;
                glActiveTexture(GL_TEXTURE1);
                glBindTexture(GL_TEXTURE_2D, tex.id);
                glUniform1i(glGetUniformLocation(shader.shaderProgram, "specularTexture"), 1);
            }
        }

        glUniform1i(glGetUniformLocation(shader.shaderProgram, "hasDiffuseTexture"), hasDiffuse ? 1 : 0);
        glUniform1i(glGetUniformLocation(shader.shaderProgram, "hasSpecularTexture"), hasSpecular ? 1 : 0);

        glBindVertexArray(buffers.VAO);
        glDrawElements(GL_TRIANGLES, (GLsizei)indices.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);


        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);
    }

    void Mesh::setupMesh()
    {
        glGenVertexArrays(1, &buffers.VAO);
        glGenBuffers(1, &buffers.VBO);
        glGenBuffers(1, &buffers.EBO);

        glBindVertexArray(buffers.VAO);

        glBindBuffer(GL_ARRAY_BUFFER, buffers.VBO);
        glBufferData(GL_ARRAY_BUFFER,
            vertices.size() * sizeof(Vertex),
            vertices.data(),
            GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, buffers.EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
            indices.size() * sizeof(GLuint),
            indices.data(),
            GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)0);

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, Normal));

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, TexCoords));

        glBindVertexArray(0);
    }

}
