#pragma once

#include "CoreMinimal.h"

struct FKn5TextureRecord
{
    FString Name;
    bool bActive = false;
    TArray<uint8> Data;
};

struct FKn5MaterialRecord
{
    FString Name;
    FString Shader;
    uint8 BlendMode = 0;
    bool bAlphaTested = false;
    int32 DepthMode = 0;
    TMap<FString, TArray<float>> ShaderProperties;
    TMap<FString, FString> TextureMappings;
};

struct FKn5NodeRecord
{
    int32 NodeClass = 0;
    FString Name;
    bool bActive = false;
    FMatrix LocalTransform = FMatrix::Identity;
    bool bCastShadows = true;
    bool bVisible = true;
    bool bTransparent = false;
    bool bRenderable = true;
    uint32 MaterialId = 0;
    uint32 Layer = 0;
    float LodIn = 0.0f;
    float LodOut = 0.0f;
    int32 VertexCount = 0;
    int32 IndexCount = 0;
    int32 BoneCount = 0;
    int32 VertexStrideBytes = 0;
    TArray<FVector> Positions;
    TArray<FVector> Normals;
    TArray<FVector2D> UVs;
    TArray<FVector> Tangents;
    TArray<FVector4> SkinWeights;
    TArray<FVector4> BoneIndices;
    TArray<uint16> Indices;
    TArray<FString> BoneNames;
    TArray<FMatrix> InverseBindMatrices;
    TArray<FKn5NodeRecord> Children;
};

struct FKn5ReadReport
{
    bool bSuccess = false;
    bool bProtected = false;
    bool bHeaderRecognized = false;
    int32 Version = 0;
    int32 TextureCount = 0;
    int32 MaterialCount = 0;
    int32 MeshCount = 0;
    int32 SkinnedMeshCount = 0;
    TArray<FString> Warnings;
    TArray<FString> Errors;
};

struct VEHICLEENGINESIMULATORRUNTIME_API FKn5Document
{
    int32 Version = 0;
    TArray<FKn5TextureRecord> Textures;
    TArray<FKn5MaterialRecord> Materials;
    FKn5NodeRecord Root;
};

class VEHICLEENGINESIMULATORRUNTIME_API FKn5Reader
{
public:
    static bool ReadFile(const FString& Filename, FKn5Document& OutDocument, FKn5ReadReport& OutReport, bool bLoadTextures = true);
    static bool ReadBytes(const TArray<uint8>& Bytes, const FString& SourceName, FKn5Document& OutDocument, FKn5ReadReport& OutReport, bool bLoadTextures = true);
};
