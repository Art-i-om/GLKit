#pragma once

#include <stb_image.h>
#include <vector>
#include <string>
#include "shader.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include "mesh.h"
#include <glad/glad.h>
#include <glm/gtc/constants.hpp>

#include "color.h"

enum Basic_Model {
    NONE,
    CUBE,
    SPHERE
};

class Model {
public:
    Model(Basic_Model basic_model, const Color color) {
        if (basic_model == NONE) {
            std::cout << "Basic model is not loaded (BASIC MODEL = NONE)" << std::endl;
            return;
        }

        if (basic_model == CUBE) {
            loadCubeModel(color);
        }
        else if (basic_model == SPHERE) {
            loadSphereModel(color);
        }
    }

    Model(std::string const &path) {
        loadModel(path);
    }

    void Draw(Shader &shader) {
        for (auto& mesh : meshes) {
            mesh.Draw(shader);
        }
    }

private:
    std::vector<Texture> textures_loaded;
    std::vector<Mesh> meshes;
    std::string directory;

    void loadModel(std::string const &path) {
        Assimp::Importer importer;
        const aiScene *scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE ||
            !scene->mRootNode) {
            std::cout << "ERROR::ASSIMP::" << importer.GetErrorString() << std::endl;
            return;
        }

        directory = path.substr(0, path.find_last_of('/'));

        processNode(scene->mRootNode, scene);
    }

    void processNode(aiNode *node, const aiScene *scene) {
        for (unsigned int i = 0; i < node->mNumMeshes; i++) {
            aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
            meshes.push_back(processMesh(mesh, scene));
        }

        for (unsigned int i = 0; i < node->mNumChildren; i++) {
            processNode(node->mChildren[i], scene);
        }
    }

    Mesh processMesh(aiMesh *mesh, const aiScene *scene) {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;

        for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
            Vertex vertex;
            glm::vec3 vector;
            vector.x = mesh->mVertices[i].x;
            vector.y = mesh->mVertices[i].y;
            vector.z = mesh->mVertices[i].z;
            vertex.Position = vector;

            if (mesh->HasNormals()) {
                vector.x = mesh->mNormals[i].x;
                vector.y = mesh->mNormals[i].y;
                vector.z = mesh->mNormals[i].z;
                vertex.Normal = vector;
            }

            if (mesh->mTextureCoords[0]) {
                glm::vec2 vec;
                vec.x = mesh->mTextureCoords[0][i].x;
                vec.y = mesh->mTextureCoords[0][i].y;
                vertex.TexCoords = vec;
            }
            else {
                vertex.TexCoords = glm::vec2(0.0f, 0.0f);
            }

            vertices.push_back(vertex);
        }

        for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++) {
                indices.push_back(face.mIndices[j]);
            }
        }

        aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];

        std::vector<Texture> diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
        textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());

        std::vector<Texture> specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
        textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());

        return {vertices, indices, textures};
    }

    std::vector<Texture> loadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName) {
        std::vector<Texture> textures;

        for (unsigned int i = 0; i < mat->GetTextureCount(type); i++) {
            aiString str;
            mat->GetTexture(type, i, &str);
            bool skip = false;
            for (unsigned int j = 0; j < textures_loaded.size(); j++) {
                if (std::strcmp(textures_loaded[j].path.data(), str.C_Str()) == 0) {
                    textures.push_back(textures_loaded[j]);
                    skip = true;
                    break;
                }
            }
            if (!skip) {
                Texture texture;
                texture.id = TextureFromFile(str.C_Str(), directory);
                texture.type = typeName;
                texture.path = str.C_Str();
                textures.push_back(texture);
                textures_loaded.push_back(texture);
            }
        }

        return textures;
    }

    unsigned int TextureFromFile(const char *path, const std::string& directory) {
        std::string filename = std::string(path);
        filename = directory + '/' + filename;

        unsigned int textureID;
        glGenTextures(1, &textureID);

        int width, height, nrComponents;
        unsigned char *data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);
        if (data) {
            GLenum format;
            if (nrComponents == 1)
                format = GL_RED;
            else if (nrComponents == 3)
                format = GL_RGB;
            else if (nrComponents == 4)
                format = GL_RGBA;
            else {
                format = GL_RED;
            }

            glBindTexture(GL_TEXTURE_2D, textureID);
            glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D);

            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,   GL_LINEAR);

            stbi_image_free(data);
        }
        else {
            std::cout << "Texture failed to load at path: " << path << std::endl;
            stbi_image_free(data);
        }

        return textureID;
    }

    void loadCubeModel(const Color& color) {
        struct Face { glm::vec3 n, u, v; };
        const Face faces[6] = {
            {{ 0,  0,  1}, { 1, 0,  0}, {0, 1,  0}}, // front
            {{ 0,  0, -1}, {-1, 0,  0}, {0, 1,  0}}, // back
            {{ 1,  0,  0}, { 0, 0, -1}, {0, 1,  0}}, // right
            {{-1,  0,  0}, { 0, 0,  1}, {0, 1,  0}}, // left
            {{ 0,  1,  0}, { 1, 0,  0}, {0, 0, -1}}, // top
            {{ 0, -1,  0}, { 1, 0,  0}, {0, 0,  1}}  // bottom
        };

        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        for (const Face &f : faces) {
            unsigned int base = static_cast<unsigned int>(vertices.size());
            glm::vec3 c = f.n * 0.5f;
            glm::vec3 u = f.u * 0.5f;
            glm::vec3 v = f.v * 0.5f;

            vertices.push_back({c - u - v, f.n, {0.0f, 1.0f}});
            vertices.push_back({c + u - v, f.n, {1.0f, 1.0f}});
            vertices.push_back({c + u + v, f.n, {1.0f, 0.0f}});
            vertices.push_back({c - u + v, f.n, {0.0f, 0.0f}});

            for (unsigned int i : {0u, 1u, 2u, 2u, 3u, 0u}) {
                indices.push_back(base + i);
            }
        }

        std::vector<Texture> textures = {
            {createSolidTexture(color), "texture_diffuse", ""},
            {createSolidTexture(color), "texture_specular", ""}
        };

        meshes.emplace_back(vertices, indices, textures);
    }

    void loadSphereModel(const Color& color, unsigned int stacks = 32, unsigned int sectors = 64) {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;

        const float radius = 0.5f;
        const float pi = glm::pi<float>();

        for (unsigned int i = 0; i <= stacks; i++) {
            float t = static_cast<float>(i) / stacks;
            float phi = t * pi;

            for (unsigned int j = 0; j <= sectors; j++) {
                float s = static_cast<float>(j) / sectors;
                float theta = s * 2.0f * pi;

                glm::vec3 n(std::sin(phi) * std::sin(theta),
                    std::cos(phi),
                    std::sin(phi) * std::cos(theta));

                vertices.push_back({n * radius, n, {s, t}});
            }
        }

        for (unsigned int i = 0; i < stacks; i++) {
            for (unsigned int j = 0; j < sectors; j++) {
                unsigned int a = i * (sectors + 1) + j;
                unsigned int b = a + sectors + 1;

                if (i != 0) {
                    indices.insert(indices.end(), {a, b, a + 1});
                }
                if (i != stacks - 1) {
                    indices.insert(indices.end(), {a + 1, b, b + 1});
                }
            }
        }

        std::vector<Texture> textures = {
            {createSolidTexture(color), "texture_diffuse", ""},
            {createSolidTexture(color), "texture_specular", ""}
        };

        meshes.emplace_back(vertices, indices, textures);
    }

    unsigned int createSolidTexture(Color color) {
        unsigned char pixel[4] = {color.r8(), color.g8(), color.b8(), color.a8()};
        unsigned int id;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        return id;
    }
};