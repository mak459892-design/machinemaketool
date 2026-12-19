#include "Kn5Reader.h"
#include "Containers/StringConv.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"

namespace
{
    constexpr int64 MaxKn5FileBytes = 512ll * 1024 * 1024;
    constexpr int64 MaxTextureBytes = 128ll * 1024 * 1024;
    constexpr int64 MaxTotalTextureBytes = 256ll * 1024 * 1024;
    constexpr int64 MaxTotalVertices = 2000000;
    constexpr int64 MaxTotalIndices = 6000000;
    constexpr int32 MaxNodes = 100000;
    constexpr int32 MaxHierarchyDepth = 128;
    constexpr int32 MaxVertexCount = 1000000;
    constexpr int32 MaxIndexCount = 3000000;

    class FKn5BinaryReader
    {
    public:
        FKn5BinaryReader(const TArray<uint8>& InBytes, const FString& InSource, FKn5ReadReport& InReport)
            : Bytes(InBytes), Source(InSource), Report(InReport) {}

        bool CanRead(int64 Count) const
        {
            return Count >= 0 && Position >= 0 && Position <= Bytes.Num() && Count <= Bytes.Num() - Position;
        }

        bool ReadRaw(void* Destination, int64 Count)
        {
            if (!CanRead(Count))
            {
                Error(FString::Printf(TEXT("Unexpected end of %s at byte %lld."), *Source, Position));
                return false;
            }
            FMemory::Memcpy(Destination, Bytes.GetData() + Position, Count);
            Position += Count;
            return true;
        }

        bool Skip(int64 Count)
        {
            if (!CanRead(Count))
            {
                Error(FString::Printf(TEXT("Invalid block length in %s at byte %lld."), *Source, Position));
                return false;
            }
            Position += Count;
            return true;
        }

        bool Int32(int32& Out)
        {
            return ReadRaw(&Out, sizeof(Out));
        }

        bool UInt32(uint32& Out)
        {
            return ReadRaw(&Out, sizeof(Out));
        }

        bool UInt8(uint8& Out)
        {
            return ReadRaw(&Out, sizeof(Out));
        }

        bool Float32(float& Out)
        {
            return ReadRaw(&Out, sizeof(Out));
        }

        bool String(FString& Out)
        {
            int32 Length = 0;
            if (!Int32(Length) || Length < 0 || Length > 4096)
            {
                Error(FString::Printf(TEXT("Invalid KN5 string length in %s."), *Source));
                return false;
            }
            if (!CanRead(Length))
            {
                Error(FString::Printf(TEXT("KN5 string exceeds file bounds in %s."), *Source));
                return false;
            }
            if (Length == 0)
            {
                Out.Empty();
                return true;
            }
            FUTF8ToTCHAR Converter(reinterpret_cast<const ANSICHAR*>(Bytes.GetData() + Position), Length);
            Out = FString(Converter.Length(), Converter.Get());
            Position += Length;
            return true;
        }

        bool Count(const TCHAR* Label, int32& Out, int32 Maximum)
        {
            if (!Int32(Out) || Out < 0 || Out > Maximum)
            {
                Error(FString::Printf(TEXT("Invalid %s count in %s."), Label, *Source));
                return false;
            }
            return true;
        }

        bool ConsumeTextureBytes(uint32 Size)
        {
            if (Size > MaxTextureBytes || TotalTextureBytes > MaxTotalTextureBytes - Size)
            {
                Error(FString::Printf(TEXT("KN5 texture data exceeds the safe size limit in %s."), *Source));
                return false;
            }
            TotalTextureBytes += Size;
            return true;
        }

        bool ConsumeGeometry(int32 VertexCount, int32 IndexCount)
        {
            if (TotalVertices > MaxTotalVertices - VertexCount || TotalIndices > MaxTotalIndices - IndexCount)
            {
                Error(FString::Printf(TEXT("KN5 geometry exceeds the safe size limit in %s."), *Source));
                return false;
            }
            TotalVertices += VertexCount;
            TotalIndices += IndexCount;
            return true;
        }

        bool ConsumeBoneCount(int32 Count)
        {
            if (TotalBones > 262144 - Count)
            {
                Error(FString::Printf(TEXT("KN5 bone data exceeds the safe size limit in %s."), *Source));
                return false;
            }
            TotalBones += Count;
            return true;
        }

        bool ConsumeMaterialEntryCount(int32 Count, bool bTextureMapping)
        {
            int64& Total = bTextureMapping ? TotalTextureMappings : TotalShaderProperties;
            if (Total > 65536 - Count)
            {
                Error(FString::Printf(TEXT("KN5 material metadata exceeds the safe size limit in %s."), *Source));
                return false;
            }
            Total += Count;
            return true;
        }

        bool ConsumeNode()
        {
            if (++NodeCount > MaxNodes)
            {
                Error(FString::Printf(TEXT("KN5 node count exceeds the safe limit in %s."), *Source));
                return false;
            }
            return true;
        }

        void Warning(const FString& Message) { Report.Warnings.Add(Message); }
        void Error(const FString& Message) { Report.Errors.Add(Message); }
        int64 Tell() const { return Position; }

    private:
        const TArray<uint8>& Bytes;
        FString Source;
        FKn5ReadReport& Report;
        int64 Position = 0;
        int64 TotalTextureBytes = 0;
        int64 TotalVertices = 0;
        int64 TotalIndices = 0;
        int64 TotalBones = 0;
        int64 TotalTextureMappings = 0;
        int64 TotalShaderProperties = 0;
        int32 NodeCount = 0;
    };

    bool ContainsBytes(const TArray<uint8>& Bytes, const ANSICHAR* Marker)
    {
        const int32 MarkerLength = FCStringAnsi::Strlen(Marker);
        for (int32 Start = 0; Start <= Bytes.Num() - MarkerLength; ++Start)
        {
            if (FMemory::Memcmp(Bytes.GetData() + Start, Marker, MarkerLength) == 0)
            {
                return true;
            }
        }
        return false;
    }

    bool ReadMatrix(FKn5BinaryReader& Reader, FMatrix& OutMatrix)
    {
        float Values[16];
        if (!Reader.ReadRaw(Values, sizeof(Values)))
        {
            return false;
        }
        OutMatrix = FMatrix::Identity;
        for (int32 Row = 0; Row < 4; ++Row)
        {
            for (int32 Column = 0; Column < 4; ++Column)
            {
                if (!FMath::IsFinite(Values[Row * 4 + Column]))
                {
                    Reader.Error(TEXT("KN5 node transform contains a non-finite value."));
                    return false;
                }
                OutMatrix.M[Row][Column] = Values[Row * 4 + Column];
            }
        }
        return true;
    }

    bool ReadVertexData(FKn5BinaryReader& Reader, FKn5NodeRecord& OutNode, bool bSkinned)
    {
        OutNode.VertexStrideBytes = bSkinned ? 76 : 44;
        const int64 RequiredBytes = static_cast<int64>(OutNode.VertexCount) * OutNode.VertexStrideBytes +
            static_cast<int64>(OutNode.IndexCount) * sizeof(uint16);
        if (!Reader.CanRead(RequiredBytes))
        {
            Reader.Error(TEXT("KN5 vertex or index data exceeds file bounds."));
            return false;
        }
        if (!Reader.ConsumeGeometry(OutNode.VertexCount, OutNode.IndexCount))
        {
            return false;
        }

        OutNode.Positions.SetNumUninitialized(OutNode.VertexCount);
        OutNode.Normals.SetNumUninitialized(OutNode.VertexCount);
        OutNode.UVs.SetNumUninitialized(OutNode.VertexCount);
        OutNode.Tangents.SetNumUninitialized(OutNode.VertexCount);
        if (bSkinned)
        {
            OutNode.SkinWeights.SetNumUninitialized(OutNode.VertexCount);
            OutNode.BoneIndices.SetNumUninitialized(OutNode.VertexCount);
        }
        for (int32 VertexIndex = 0; VertexIndex < OutNode.VertexCount; ++VertexIndex)
        {
            float Position[3], Normal[3], UV[2], Tangent[3];
            if (!Reader.ReadRaw(Position, sizeof(Position)) || !Reader.ReadRaw(Normal, sizeof(Normal)) ||
                !Reader.ReadRaw(UV, sizeof(UV)) || !Reader.ReadRaw(Tangent, sizeof(Tangent)))
            {
                return false;
            }
            for (float Value : Position)
            {
                if (!FMath::IsFinite(Value))
                {
                    Reader.Error(TEXT("KN5 vertex position contains a non-finite value."));
                    return false;
                }
            }
            for (float Value : Normal)
            {
                if (!FMath::IsFinite(Value))
                {
                    Reader.Error(TEXT("KN5 vertex normal contains a non-finite value."));
                    return false;
                }
            }
            for (float Value : UV)
            {
                if (!FMath::IsFinite(Value))
                {
                    Reader.Error(TEXT("KN5 vertex UV contains a non-finite value."));
                    return false;
                }
            }
            for (float Value : Tangent)
            {
                if (!FMath::IsFinite(Value))
                {
                    Reader.Error(TEXT("KN5 vertex tangent contains a non-finite value."));
                    return false;
                }
            }
            OutNode.Positions[VertexIndex] = FVector(Position[0], Position[1], Position[2]);
            OutNode.Normals[VertexIndex] = FVector(Normal[0], Normal[1], Normal[2]);
            OutNode.UVs[VertexIndex] = FVector2D(UV[0], UV[1]);
            OutNode.Tangents[VertexIndex] = FVector(Tangent[0], Tangent[1], Tangent[2]);
            if (bSkinned)
            {
                float Weights[4], BoneIndices[4];
                if (!Reader.ReadRaw(Weights, sizeof(Weights)) || !Reader.ReadRaw(BoneIndices, sizeof(BoneIndices)))
                {
                    return false;
                }
                for (int32 Influence = 0; Influence < 4; ++Influence)
                {
                    if (!FMath::IsFinite(Weights[Influence]) || Weights[Influence] < 0.0f ||
                        !FMath::IsFinite(BoneIndices[Influence]) || BoneIndices[Influence] < 0.0f ||
                        BoneIndices[Influence] >= OutNode.BoneCount ||
                        FMath::FloorToFloat(BoneIndices[Influence]) != BoneIndices[Influence])
                    {
                        Reader.Error(TEXT("KN5 skin weight or bone index is invalid."));
                        return false;
                    }
                }
                OutNode.SkinWeights[VertexIndex] = FVector4(Weights[0], Weights[1], Weights[2], Weights[3]);
                OutNode.BoneIndices[VertexIndex] = FVector4(BoneIndices[0], BoneIndices[1], BoneIndices[2], BoneIndices[3]);
            }
        }
        OutNode.Indices.SetNumUninitialized(OutNode.IndexCount);
        for (int32 Index = 0; Index < OutNode.IndexCount; ++Index)
        {
            if (!Reader.ReadRaw(&OutNode.Indices[Index], sizeof(uint16)))
            {
                return false;
            }
            if (OutNode.Indices[Index] >= OutNode.VertexCount)
            {
                Reader.Error(TEXT("KN5 mesh index references a vertex outside the mesh."));
                return false;
            }
        }
        return true;
    }

    bool ReadNode(FKn5BinaryReader& Reader, FKn5NodeRecord& OutNode, FKn5ReadReport& Report, int32 Depth)
    {
        if (Depth >= MaxHierarchyDepth)
        {
            Report.Errors.Add(TEXT("KN5 node hierarchy exceeds the safe depth limit."));
            return false;
        }
        if (!Reader.ConsumeNode())
        {
            return false;
        }

        int32 ChildCount = 0;
        uint8 Active = 0;
        if (!Reader.Int32(OutNode.NodeClass))
        {
            return false;
        }
        if (OutNode.NodeClass < 1 || OutNode.NodeClass > 3)
        {
            Reader.Error(TEXT("KN5 contains an unknown node class."));
            return false;
        }
        if (!Reader.String(OutNode.Name) || !Reader.Count(TEXT("child node"), ChildCount, MaxNodes) || !Reader.UInt8(Active))
        {
            return false;
        }
        if (Active > 1)
        {
            Reader.Error(TEXT("KN5 node has an invalid active flag."));
            return false;
        }
        OutNode.bActive = Active != 0;

        if (OutNode.NodeClass == 1)
        {
            if (!ReadMatrix(Reader, OutNode.LocalTransform)) return false;
        }
        else
        {
            uint8 CastShadows = 0, Visible = 0, Transparent = 0;
            if (!Reader.UInt8(CastShadows) || !Reader.UInt8(Visible) || !Reader.UInt8(Transparent)) return false;
            if (CastShadows > 1 || Visible > 1 || Transparent > 1)
            {
                Reader.Error(TEXT("KN5 mesh node contains an invalid flag value."));
                return false;
            }
            OutNode.bCastShadows = CastShadows != 0;
            OutNode.bVisible = Visible != 0;
            OutNode.bTransparent = Transparent != 0;

            if (OutNode.NodeClass == 3)
            {
                if (!Reader.Count(TEXT("bone"), OutNode.BoneCount, 1024)) return false;
                if (OutNode.BoneCount == 0)
                {
                    Reader.Error(TEXT("KN5 skinned mesh has no bones."));
                    return false;
                }
                if (!Reader.ConsumeBoneCount(OutNode.BoneCount)) return false;
                OutNode.BoneNames.SetNum(OutNode.BoneCount);
                OutNode.InverseBindMatrices.SetNum(OutNode.BoneCount);
                for (int32 BoneIndex = 0; BoneIndex < OutNode.BoneCount; ++BoneIndex)
                {
                    if (!Reader.String(OutNode.BoneNames[BoneIndex]) || !ReadMatrix(Reader, OutNode.InverseBindMatrices[BoneIndex])) return false;
                }
            }

            if (!Reader.Count(TEXT("vertex"), OutNode.VertexCount, MaxVertexCount) ||
                !Reader.Count(TEXT("index"), OutNode.IndexCount, MaxIndexCount) ||
                !ReadVertexData(Reader, OutNode, OutNode.NodeClass == 3) ||
                !Reader.UInt32(OutNode.MaterialId) || !Reader.UInt32(OutNode.Layer))
            {
                return false;
            }
            if (!Reader.Float32(OutNode.LodIn) || !Reader.Float32(OutNode.LodOut)) return false;
            if (OutNode.NodeClass == 2)
            {
                float BoundingSphere[4];
                if (!Reader.ReadRaw(BoundingSphere, sizeof(BoundingSphere))) return false;
            }
            uint8 Renderable = 1;
            if (!Reader.UInt8(Renderable)) return false;
            if (Renderable > 1)
            {
                Reader.Error(TEXT("KN5 mesh node has an invalid renderable flag."));
                return false;
            }
            OutNode.bRenderable = Renderable != 0;
            if (OutNode.NodeClass == 2) ++Report.MeshCount;
            else ++Report.SkinnedMeshCount;
        }

        for (int32 ChildIndex = 0; ChildIndex < ChildCount; ++ChildIndex)
        {
            FKn5NodeRecord Child;
            if (!ReadNode(Reader, Child, Report, Depth + 1)) return false;
            OutNode.Children.Add(MoveTemp(Child));
        }
        return true;
    }
}

bool FKn5Reader::ReadFile(const FString& Filename, FKn5Document& OutDocument, FKn5ReadReport& OutReport, bool bLoadTextures)
{
    const int64 FileSize = IFileManager::Get().FileSize(*Filename);
    if (FileSize > MaxKn5FileBytes)
    {
        OutDocument = FKn5Document();
        OutReport = FKn5ReadReport();
        OutReport.Errors.Add(FString::Printf(TEXT("%s exceeds the safe KN5 file size limit."), *Filename));
        return false;
    }

    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *Filename))
    {
        OutReport.Errors.Add(FString::Printf(TEXT("Unable to read KN5 file: %s"), *Filename));
        return false;
    }
    return ReadBytes(Bytes, Filename, OutDocument, OutReport, bLoadTextures);
}

bool FKn5Reader::ReadBytes(const TArray<uint8>& Bytes, const FString& SourceName, FKn5Document& OutDocument, FKn5ReadReport& OutReport, bool bLoadTextures)
{
    OutDocument = FKn5Document();
    OutReport = FKn5ReadReport();

    if (Bytes.Num() > MaxKn5FileBytes)
    {
        OutReport.Errors.Add(FString::Printf(TEXT("%s exceeds the safe KN5 file size limit."), *SourceName));
        return false;
    }

    static const uint8 Signature[] = {'s', 'c', '6', '9', '6', '9'};
    if (Bytes.Num() < UE_ARRAY_COUNT(Signature) || FMemory::Memcmp(Bytes.GetData(), Signature, UE_ARRAY_COUNT(Signature)) != 0)
    {
        OutReport.Errors.Add(FString::Printf(TEXT("%s is not a standard KN5 file: missing sc6969 signature."), *SourceName));
        return false;
    }
    OutReport.bHeaderRecognized = true;
    if (ContainsBytes(Bytes, "__AC_SHADERS_PATCH_KN5ENC"))
    {
        OutReport.bProtected = true;
        OutReport.Errors.Add(FString::Printf(TEXT("%s is protected by a known Custom Shaders Patch marker; protected data is not decoded."), *SourceName));
        return false;
    }

    FKn5BinaryReader Reader(Bytes, SourceName, OutReport);
    if (!Reader.Skip(6) || !Reader.Int32(OutDocument.Version) || OutDocument.Version < 1 || OutDocument.Version > 64)
    {
        OutReport.Errors.Add(TEXT("Unsupported or invalid KN5 version."));
        return false;
    }
    OutReport.Version = OutDocument.Version;
    if (OutDocument.Version > 5 && !Reader.Skip(sizeof(int32))) return false;

    if (!Reader.Count(TEXT("texture"), OutReport.TextureCount, 16384)) return false;
    OutDocument.Textures.Reserve(OutReport.TextureCount);
    for (int32 Index = 0; Index < OutReport.TextureCount; ++Index)
    {
        FKn5TextureRecord Texture;
        int32 Active = 0;
        uint32 Size = 0;
        if (!Reader.Int32(Active) || (Active != 0 && Active != 1) || !Reader.String(Texture.Name) ||
            !Reader.UInt32(Size) || !Reader.ConsumeTextureBytes(Size) || Size > MAX_int32)
        {
            Reader.Error(TEXT("Invalid KN5 texture record."));
            return false;
        }
        Texture.bActive = Active == 1;
        if (bLoadTextures)
        {
            if (!Reader.CanRead(Size)) return false;
            Texture.Data.SetNumUninitialized(static_cast<int32>(Size));
            if (Size > 0 && !Reader.ReadRaw(Texture.Data.GetData(), Size)) return false;
        }
        else if (!Reader.Skip(Size)) return false;
        OutDocument.Textures.Add(MoveTemp(Texture));
    }

    if (!Reader.Count(TEXT("material"), OutReport.MaterialCount, 16384)) return false;
    OutDocument.Materials.Reserve(OutReport.MaterialCount);
    for (int32 Index = 0; Index < OutReport.MaterialCount; ++Index)
    {
        FKn5MaterialRecord Material;
        int32 PropertyCount = 0, MappingCount = 0;
        uint8 AlphaTested = 0;
        if (!Reader.String(Material.Name) || !Reader.String(Material.Shader) || !Reader.UInt8(Material.BlendMode) ||
            !Reader.UInt8(AlphaTested) || !Reader.Int32(Material.DepthMode) ||
            !Reader.Count(TEXT("shader property"), PropertyCount, 1024)) return false;
        if (AlphaTested > 1)
        {
            Reader.Error(TEXT("KN5 material has an invalid alpha-tested flag."));
            return false;
        }
        if (!Reader.ConsumeMaterialEntryCount(PropertyCount, false)) return false;
        Material.bAlphaTested = AlphaTested != 0;
        for (int32 PropertyIndex = 0; PropertyIndex < PropertyCount; ++PropertyIndex)
        {
            FString Name;
            TArray<float> Values;
            Values.SetNumUninitialized(10);
            if (!Reader.String(Name) || !Reader.ReadRaw(Values.GetData(), sizeof(float) * 10)) return false;
            for (float Value : Values)
            {
                if (!FMath::IsFinite(Value))
                {
                    Reader.Error(TEXT("KN5 shader property contains a non-finite value."));
                    return false;
                }
            }
            Material.ShaderProperties.Add(Name, MoveTemp(Values));
        }
        if (!Reader.Count(TEXT("texture mapping"), MappingCount, 1024) ||
            !Reader.ConsumeMaterialEntryCount(MappingCount, true)) return false;
        for (int32 MappingIndex = 0; MappingIndex < MappingCount; ++MappingIndex)
        {
            FString SlotName, TextureName;
            int32 SlotIndex = 0;
            if (!Reader.String(SlotName) || !Reader.Int32(SlotIndex) || !Reader.String(TextureName)) return false;
            Material.TextureMappings.Add(SlotName, TextureName);
        }
        OutDocument.Materials.Add(MoveTemp(Material));
    }

    if (!ReadNode(Reader, OutDocument.Root, OutReport, 0)) return false;
    bool bInvalidMaterialReference = false;
    TArray<const FKn5NodeRecord*> NodesToCheck;
    NodesToCheck.Add(&OutDocument.Root);
    while (!NodesToCheck.IsEmpty())
    {
        const FKn5NodeRecord* Node = NodesToCheck.Pop(EAllowShrinking::No);
        if (Node->NodeClass != 1 && Node->MaterialId >= static_cast<uint32>(OutDocument.Materials.Num()))
        {
            OutReport.Errors.Add(FString::Printf(TEXT("KN5 mesh '%s' references an unknown material ID."), *Node->Name));
            bInvalidMaterialReference = true;
        }
        for (const FKn5NodeRecord& Child : Node->Children)
        {
            NodesToCheck.Add(&Child);
        }
    }
    if (bInvalidMaterialReference)
    {
        return false;
    }
    if (Reader.Tell() < Bytes.Num())
    {
        OutReport.Errors.Add(FString::Printf(TEXT("KN5 contains %lld unrecognized trailing bytes after the node hierarchy."), Bytes.Num() - Reader.Tell()));
        return false;
    }
    OutReport.bSuccess = OutReport.Errors.Num() == 0;
    return OutReport.bSuccess;
}
