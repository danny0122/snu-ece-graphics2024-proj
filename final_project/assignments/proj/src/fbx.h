#ifndef FBX_LOADER_H
#define FBX_LOADER_H

#include <fbxsdk.h>
#include <vector>
#include <string>
#include <unordered_map>
#include <iostream>
#include <fstream>

// Define STB_IMAGE_IMPLEMENTATION in one source file
#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif
std::string ToLower(const std::string& str) {
    std::string lowerStr = str;
    std::transform(str.begin(), str.end(), lowerStr.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    return lowerStr;
}

FbxProperty FindPropertyIgnoreCase(FbxSurfaceMaterial* material, const std::string& propName) {
    FbxProperty prop = material->GetFirstProperty();
    std::string targetNameLower = ToLower(propName);

    while (prop.IsValid()) {
        if (ToLower(prop.GetNameAsCStr()) == targetNameLower) {
            return prop;
        }
        prop = material->GetNextProperty(prop);
    }
    // Return an invalid property if not found
    return FbxProperty();
}

struct Vtx
{
    FbxVector4 position;
    FbxVector4 normal;
    FbxVector2 uv;
};


struct TxtData 
{
    unsigned int id;
    std::string type;
    std::string path;
    std::vector<unsigned char> data;
    int width;
    int height;
    int channels;
};

struct MatData
{
    std::string name;
    std::vector<TxtData> textures;
};


struct MeshData
{
    std::string name;
    std::vector<Vtx> vertices;
    std::vector<unsigned int> indices;
    MatData material;
};


class FbxLoader
{
public:
    FbxLoader();
    ~FbxLoader();

    bool LoadFile(const char* filename);
    const std::vector<MeshData>& GetMeshData();

private:

    FbxManager* mSdkManager;
    FbxScene* mScene;

    std::vector<MeshData> mMeshData;

    std::unordered_map<std::string, TxtData> mTextureCache;

    bool InitializeSdkObjects();
    void DestroySdkObjects();

    void ProcessScene();
    void ProcessNode(FbxNode* node);
    void ProcessMesh(FbxNode* node, FbxMesh* meshData);
    void ProcessMaterials(FbxNode* node, MeshData& meshData);

    TxtData LoadTexture(FbxFileTexture* texture);
    TxtData LoadEmbeddedTexture(FbxTexture* texture);
    TxtData LoadTextureFromMemory(const std::string& path);

    std::string GetTextureType(const FbxSurfaceMaterial* material, const FbxTexture* texture);
};

FbxLoader::FbxLoader()
{
    
    mSdkManager = nullptr;
    mScene = nullptr;
    if(!InitializeSdkObjects())
    {
        std::cerr << "Failed to initialize FBX SDK objects" << std::endl;
    }
}

FbxLoader::~FbxLoader()
{
    DestroySdkObjects();
}

bool FbxLoader::InitializeSdkObjects()
{
    mSdkManager = FbxManager::Create();
    if (!mSdkManager)
    {
        return false;
    }

    FbxIOSettings* ios = FbxIOSettings::Create(mSdkManager, IOSROOT);
    mSdkManager->SetIOSettings(ios);

    mScene = FbxScene::Create(mSdkManager, "Scene");

    if(!mScene)
    {
        return false;
    }

    return true;
}

void FbxLoader::DestroySdkObjects()
{
    if (mSdkManager)
    {
        mSdkManager->Destroy();
        mSdkManager = nullptr;
        mScene = nullptr;
    }
}

bool FbxLoader::LoadFile(const char* filename)
{
    
    if(!mSdkManager)
    {
        return false;
    }

    FbxImporter* importer = FbxImporter::Create(mSdkManager, "");
    
    std::cout << "Loading file: " << filename << std::endl;
    if (!importer->Initialize(filename, -1, mSdkManager->GetIOSettings()))
    {
        importer->Destroy();
        return false;
    }

    if(!importer->Import(mScene))
    {
        importer->Destroy();
        return false;
    }

    importer->Destroy();
    ProcessScene();
    return true;
}

void FbxLoader::ProcessScene()
{
    FbxNode* root = mScene->GetRootNode();
    if (root)
    {
        ProcessNode(root);
    }
}

void FbxLoader::ProcessNode(FbxNode* node)
{

    for (int i = 0; i < node->GetNodeAttributeCount(); i++)
    {
        FbxNodeAttribute* attr = node->GetNodeAttributeByIndex(i);
        if (attr)
        {
            if (attr->GetAttributeType() == FbxNodeAttribute::eMesh)
            {
                FbxMesh* mesh = node->GetMesh();
                if (mesh)
                {
                    ProcessMesh(node, mesh);
                }
            }
        }
    }

    for (int i = 0; i < node->GetChildCount(); i++)
    {
        ProcessNode(node->GetChild(i));
    }
}


void FbxLoader::ProcessMesh(FbxNode* node, FbxMesh* meshData) {

    MeshData mesh;
    mesh.name = node->GetName();

    int controlPointsCount = meshData->GetControlPointsCount();
    FbxVector4* controlPoints = meshData->GetControlPoints();

    FbxGeometryElementNormal* normalElement = meshData->GetElementNormal();
    FbxGeometryElementUV* uvElement = meshData->GetElementUV();

    
    int polygonCount = meshData->GetPolygonCount();
    for (int i = 0; i < polygonCount; ++i) {
        int polygonSize = meshData->GetPolygonSize(i);
        if (polygonSize != 3 && polygonSize != 4) {
            std::cerr << "Only triangles are supported" << polygonSize <<  std::endl;
            continue;
        }

        std::vector<Vtx> faceVertices;
        faceVertices.reserve(polygonSize);

        for (int j = 0; j < polygonSize; ++j) {
            Vtx vertex;
            int controlPointIndex = meshData->GetPolygonVertex(i, j);
            vertex.position = controlPoints[controlPointIndex];

            if(normalElement) {
                int normalIndex = 0;
                if(normalElement->GetMappingMode() == FbxGeometryElement::eByControlPoint) {
                    normalIndex = controlPointIndex;
                } else if (normalElement->GetMappingMode() == FbxGeometryElement::eByPolygonVertex) {
                    normalIndex = meshData->GetTextureUVIndex(i, j);    
                }

                if(normalElement->GetReferenceMode() == FbxGeometryElement::eDirect) {
                    vertex.normal = normalElement->GetDirectArray().GetAt(normalIndex);
                } else if (normalElement->GetReferenceMode() == FbxGeometryElement::eIndexToDirect) {
                    int index = normalElement->GetIndexArray().GetAt(normalIndex);
                    vertex.normal = normalElement->GetDirectArray().GetAt(index);
                } else {
                    vertex.normal = FbxVector4(0, 0, 0, 0);
                }
            }

            if(uvElement) {
                int uvIndex = 0;
                FbxVector2 uv(0, 0);

                if(uvElement->GetMappingMode() == FbxGeometryElement::eByControlPoint) {
                    uvIndex = controlPointIndex;
                } else if (uvElement->GetMappingMode() == FbxGeometryElement::eByPolygonVertex) {
                    uvIndex = meshData->GetTextureUVIndex(i, j);    
                }

                if(uvElement->GetReferenceMode() == FbxGeometryElement::eDirect || uvElement->GetReferenceMode() == FbxGeometryElement::eIndexToDirect) {
                    uv = uvElement->GetDirectArray().GetAt(uvIndex);
                }

                vertex.uv = uv;

            } else {
                vertex.uv = FbxVector2(0, 0);
            }

            faceVertices.push_back(vertex);

        }

        if(polygonSize == 3) {
            for(const auto& vertex : faceVertices) {
                mesh.vertices.push_back(vertex);
                int vertexIndex = static_cast<int>(mesh.vertices.size() - 1);
                mesh.indices.push_back(vertexIndex);
            }
        } else if (polygonSize == 4) {
            
            for(int k = 0; k < 3; ++k) {
                mesh.vertices.push_back(faceVertices[k]);
                int vertexIndex = static_cast<int>(mesh.vertices.size() - 1);
                mesh.indices.push_back(vertexIndex);
            }

            mesh.vertices.push_back(faceVertices[0]);
            int vertexIndex = static_cast<int>(mesh.vertices.size() - 1);
            mesh.indices.push_back(vertexIndex);

            mesh.vertices.push_back(faceVertices[2]);
            vertexIndex = static_cast<int>(mesh.vertices.size() - 1);
            mesh.indices.push_back(vertexIndex);

            mesh.vertices.push_back(faceVertices[3]);
            vertexIndex = static_cast<int>(mesh.vertices.size() - 1);
            mesh.indices.push_back(vertexIndex);

        }
    }
    
    ProcessMaterials(node, mesh);
    mMeshData.push_back(mesh);

}

void FbxLoader::ProcessMaterials(FbxNode* node, MeshData& meshData) {
    std::cout << "ProcessMaterials!!" << std::endl;
    int materialCount = node->GetMaterialCount();
    for (int i = 0; i < materialCount; ++i) {
        FbxSurfaceMaterial* material = node->GetMaterial(i);
        if (material) {
            MatData mat;
            mat.name = material->GetName();

            const char* propertyNames[] = {
                "diffuseColor",
                "specularColor",
                "normalMap",
                "baseColor",
                "metalness",
                "roughness",
                "specularRoughness",
                "diffuseRoughness",
                "emissionColor",
                "opacity",
                "coatColor",
                "transmissionColor",
                "subsurfaceColor",
                "sheenColor",
                "normalCamera",
                "coatNormal"
            };


            for(const char* propertyName : propertyNames) {
                FbxProperty prop = FindPropertyIgnoreCase(material, propertyName);
                
                if (prop.IsValid()) {
                    int textureCount = prop.GetSrcObjectCount<FbxFileTexture>();
                    for (int j = 0; j < textureCount; ++j) {
                        FbxFileTexture* texture = prop.GetSrcObject<FbxFileTexture>(j);
                        if (texture) {
                            TxtData textureData;
                            std::string textureType = GetTextureType(material, texture);
                            
                            if (texture->GetClassId().Is(FbxFileTexture::ClassId)) {
                                FbxFileTexture* fileTexture = FbxCast<FbxFileTexture>(texture);
                                textureData = LoadTexture(fileTexture);
                            } else if (texture->GetClassId().Is(FbxProceduralTexture::ClassId)) {
                                continue;
                            } else {
                                textureData = LoadEmbeddedTexture(texture);
                            }
                            textureData.type = textureType;
                            mat.textures.push_back(textureData);
                        }
                    }
                }
            }
            meshData.material = mat;
        }
    }
}


TxtData FbxLoader::LoadTexture(FbxFileTexture* texture) {
    TxtData textureData;

    std::string path = texture->GetFileName();
    textureData.path = path;

    auto it = mTextureCache.find(path);
    if (it != mTextureCache.end()) {
        return it->second;
    }

    textureData = LoadTextureFromMemory(path);
    mTextureCache[path] = textureData;

    return textureData;
}


TxtData FbxLoader::LoadEmbeddedTexture(FbxTexture* texture) {
    TxtData textureData;

    std::string path = texture->GetName();
    textureData.path = path;

    auto it = mTextureCache.find(path);
    if (it != mTextureCache.end()) {
        return it->second;
    }


    const void* embeddedData = texture->GetUserDataPtr();
    FbxProperty content = texture->FindProperty("Content");
    if(!content.IsValid()) {
        return textureData;
    }
    FbxBlob blob = content.Get<FbxBlob>();
    size_t embeddedSize = blob.Size();

    int width, height, channels;
    

    unsigned char* image = stbi_load_from_memory(
            reinterpret_cast<const unsigned char*>(embeddedData),
            static_cast<int>(embeddedSize),
            &width, &height, &channels, 0);

    if(!image) {
        return textureData;
    }

    textureData.data.assign(image, image + width * height * channels);
    textureData.width = width;
    textureData.height = height;
    textureData.channels = channels;

    stbi_image_free(image);

    mTextureCache[path] = textureData;

    return textureData;
}


TxtData FbxLoader::LoadTextureFromMemory(const std::string& path) {
    TxtData textureData;
    textureData.path = path;

    int width, height, channels;
    unsigned char* image = stbi_load(path.c_str(), &width, &height, &channels, 0);

    if(!image) {
        return textureData;
    }

    textureData.data.assign(image, image + width * height * channels);
    textureData.width = width;
    textureData.height = height;
    textureData.channels = channels;

    stbi_image_free(image);

    return textureData;
}

std::string FbxLoader::GetTextureType(const FbxSurfaceMaterial* material, const FbxTexture* texture) {

    if (!material || !texture) {
        std::cout << "Material or texture is null" << std::endl;
        return "unknown";
    }

    // Iterate over all possible material properties
    std::vector<std::pair<const char*, std::string>> propertyTypes = {
        {"diffuseColor", "diffuse"},
        {"specularColor", "specular"},
        {"normalMap", "normal"},
        {"baseColor", "base"},
        {"metalness", "metalness"},
        {"roughness", "roughness"},
        {"specularRoughness", "specularRoughness"},
        {"diffuseRoughness", "diffuseRoughness"},
        {"emissionColor", "emission"},
        {"opacity", "opacity"},
        {"coatColor", "coat"},
        {"transmissionColor", "transmission"},
        {"subsurfaceColor", "subsurface"},
        {"sheenColor", "sheen"},
        {"normalCamera", "normal"},
        {"coatNormal", "normal"}
    };

    for (const auto& propType : propertyTypes) {
        FbxProperty prop = FindPropertyIgnoreCase(const_cast<FbxSurfaceMaterial*>(material), propType.first);
        if (prop.IsValid()) {
            int textureCount = prop.GetSrcObjectCount<FbxTexture>();
            for (int i = 0; i < textureCount; ++i) {
                if (prop.GetSrcObject<FbxTexture>(i) == texture) {
                    return propType.second;
                }
            }
        }
    }

    return "unknown";
}


const std::vector<MeshData>& FbxLoader::GetMeshData()
{
    return mMeshData;
}

#endif // FBX_H
