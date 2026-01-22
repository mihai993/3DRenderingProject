

#include "Model3D.hpp"
#include <iostream>
#include <unordered_map>

namespace gps {

    void Model3D::LoadModel(std::string fileName)
    {
        std::string basePath = fileName.substr(0, fileName.find_last_of("/\\")) + "/";
        ReadOBJ(fileName, basePath);
    }

    void Model3D::LoadModel(std::string fileName, std::string basePath)
    {
        ReadOBJ(fileName, basePath);
    }

    void Model3D::Draw(gps::Shader shaderProgram)
    {
        for (auto& mesh : meshes)
            mesh.Draw(shaderProgram);
    }

    void Model3D::ReadOBJ(std::string fileName, std::string basePath)
    {
        tinyobj::attrib_t attrib;
        std::vector<tinyobj::shape_t> shapes;
        std::vector<tinyobj::material_t> materials;
        std::string err;


        bool ret = tinyobj::LoadObj(
            &attrib,
            &shapes,
            &materials,
            &err,
            fileName.c_str(),
            basePath.c_str(),
            true
        );

        if (!err.empty())
            std::cerr << err << std::endl;

        if (!ret) {
            std::cerr << "Failed to load OBJ: " << fileName << "\n";
            return;
        }

        /////Preload textures for each material
        std::vector<std::vector<Texture>> materialTextures(materials.size());

        for (size_t i = 0; i < materials.size(); i++)
        {
            const auto& mat = materials[i];

            // /Diffuse map (map_Kd)
            if (!mat.diffuse_texname.empty())
            {
                std::string fullPath = basePath + mat.diffuse_texname;

                Texture t;
                t.id = ReadTextureFromFile(fullPath.c_str());
                t.type = "diffuseTexture";
                t.path = fullPath;

                if (t.id != 0)
                    materialTextures[i].push_back(t);
            }

            ///Specular map (map_Ks)
            if (!mat.specular_texname.empty())
            {
                std::string fullPath = basePath + mat.specular_texname;

                Texture t;
                t.id = ReadTextureFromFile(fullPath.c_str());
                t.type = "specularTexture";
                t.path = fullPath;

                if (t.id != 0)
                    materialTextures[i].push_back(t);
            }
        }

        meshes.clear();


        for (size_t s = 0; s < shapes.size(); s++)
        {
            struct TempMesh {
                std::vector<Vertex> vertices;
                std::vector<GLuint> indices;
                std::vector<Texture> textures;
            };

            std::unordered_map<int, TempMesh> byMat;

            size_t index_offset = 0;

            for (size_t f = 0; f < shapes[s].mesh.num_face_vertices.size(); f++)
            {
                int fv = shapes[s].mesh.num_face_vertices[f];

                int matID = -1;
                if (f < shapes[s].mesh.material_ids.size())
                    matID = shapes[s].mesh.material_ids[f];

                auto& bucket = byMat[matID];


                if (bucket.textures.empty() && matID >= 0 && matID < (int)materials.size())
                    bucket.textures = materialTextures[matID];

                for (int v = 0; v < fv; v++)
                {
                    tinyobj::index_t idx = shapes[s].mesh.indices[index_offset + v];

                    Vertex vert{};
                    vert.Position = glm::vec3(
                        attrib.vertices[3 * idx.vertex_index + 0],
                        attrib.vertices[3 * idx.vertex_index + 1],
                        attrib.vertices[3 * idx.vertex_index + 2]
                    );

                    if (idx.normal_index >= 0 && !attrib.normals.empty())
                    {
                        vert.Normal = glm::vec3(
                            attrib.normals[3 * idx.normal_index + 0],
                            attrib.normals[3 * idx.normal_index + 1],
                            attrib.normals[3 * idx.normal_index + 2]
                        );
                    }
                    else
                    {
                        vert.Normal = glm::vec3(0.0f, 1.0f, 0.0f);
                    }

                    if (idx.texcoord_index >= 0 && !attrib.texcoords.empty())
                    {
                        vert.TexCoords = glm::vec2(
                            attrib.texcoords[2 * idx.texcoord_index + 0],
                            attrib.texcoords[2 * idx.texcoord_index + 1]
                        );
                    }
                    else
                    {
                        vert.TexCoords = glm::vec2(0.0f);
                    }

                    bucket.vertices.push_back(vert);
                    bucket.indices.push_back((GLuint)bucket.indices.size());
                }

                index_offset += fv;
            }


            for (auto& it : byMat)
            {
                auto& tm = it.second;
                if (!tm.vertices.empty() && !tm.indices.empty())
                    meshes.emplace_back(tm.vertices, tm.indices, tm.textures);
            }
        }
    }

    GLuint Model3D::ReadTextureFromFile(const char* file_name)
    {

        for (const auto& t : loadedTextures)
            if (t.path == file_name)
                return t.id;

        int width, height, channels;
        stbi_set_flip_vertically_on_load(true);

        unsigned char* data = stbi_load(file_name, &width, &height, &channels, 0);
        if (!data)
        {
            std::cerr << "FAILED TO LOAD TEXTURE: " << file_name << "\n";
            return 0;
        }

        GLenum externalFormat = GL_RGB;
        GLint internalFormat = GL_SRGB8;

        if (channels == 1) {
            externalFormat = GL_RED;
            internalFormat = GL_R8;
        }
        else if (channels == 3) {
            externalFormat = GL_RGB;
            internalFormat = GL_SRGB8;
        }
        else if (channels == 4) {
            externalFormat = GL_RGBA;
            internalFormat = GL_SRGB8_ALPHA8;
        }
        else {
            std::cerr << "Unsupported channel count (" << channels << "): " << file_name << "\n";
            stbi_image_free(data);
            return 0;
        }

        GLuint textureID = 0;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);


        GLint prevAlignment = 4;
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &prevAlignment);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, externalFormat, GL_UNSIGNED_BYTE, data);

        glPixelStorei(GL_UNPACK_ALIGNMENT, prevAlignment);

        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

#if !defined(__APPLE__)

        if (glewIsSupported("GL_EXT_texture_filter_anisotropic")) {
            GLfloat maxAniso = 0.0f;
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAniso);
        }
#endif

        stbi_image_free(data);


        Texture cache;
        cache.id = textureID;
        cache.type = "";
        cache.path = file_name;
        loadedTextures.push_back(cache);

        return textureID;
    }

    Model3D::~Model3D()
    {
        for (auto& tex : loadedTextures)
            if (tex.id) glDeleteTextures(1, &tex.id);

        for (auto& mesh : meshes)
        {
            auto b = mesh.getBuffers();
            if (b.VAO) glDeleteVertexArrays(1, &b.VAO);
            if (b.VBO) glDeleteBuffers(1, &b.VBO);
            if (b.EBO) glDeleteBuffers(1, &b.EBO);
        }
    }

} 
