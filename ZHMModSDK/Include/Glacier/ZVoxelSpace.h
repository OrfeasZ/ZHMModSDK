#pragma once

#include "ZEntity.h"
#include "ZSpatialEntity.h"
#include "SColorRGB.h"
#include "ISavable.h"

struct SVoxelSpaceDataHeader {
    uint32 nVersionType; // 0x0
    uint8 aReserved[8]; // 0x4
};

struct SVoxelSVONavLeaf {
    uint16 nCoordX; // 0x0
    uint16 nCoordY; // 0x2
    uint16 nCoordZ; // 0x4
    uint8 nCellSizePow2; // 0x6
    uint8 nClearanceVoxels; // 0x7
    uint16 nNeighbourCount; // 0x8
    uint16 nClearanceDir; // 0xA
    uint32 nFirstNeighbour; // 0xC
    uint16 nExtraDir; // 0x10
};

struct SVoxelSVONode {
    uint32 nData; // 0x0
};

struct SVoxelSpaceData {
    SVoxelSpaceDataHeader m_hdr; // 0x0
    TArray<SVoxelSVONode> m_aSVONodes; // 0x10
    TArray<SVoxelSVONavLeaf> m_aLeaves; // 0x28
    TArray<uint64> m_aNeighbourBits; // 0x40
    uint32 m_nNeighbourBits; // 0x58
    uint32 m_nNeighbourCount; // 0x5C
    TArray<uint16> m_aNeighbourClearance; // 0x60
};

struct SVoxelSpaceBakeOptions {
    float32 fVoxelSize; // 0x0
    SVector2 vSVOCellSize; // 0x4
};

class IBoxVolumeEntity {
public:
    virtual ~IBoxVolumeEntity() = 0;
};

class ZBoxVolumeEntity : public ZBoundedEntity, public IBoxVolumeEntity {
public:
    SVector3 m_vGlobalSize; // 0xC0
    bool m_bPositiveX; // 0xCC
    bool m_bNegativeX; // 0xCD
    bool m_bPositiveY; // 0xCE
    bool m_bNegativeY; // 0xCF
    bool m_bPositiveZ; // 0xD0
    bool m_bNegativeZ; // 0xD1
    PAD(0x16); // 0xD2
    ZResourcePtr m_pHelper; // 0xE8
};

class ZVoxelSpaceEntity : public ZBoxVolumeEntity {
public:
    PAD(0x8); // 0xF0
    TResourcePtr<SVoxelSpaceData> m_pVoxelDataResource; // 0xF8
    SVoxelSpaceBakeOptions m_sBakeOptions; // 0x100
};

class ZVoxelSpaceEntitySpawner : public ZEntityImpl {};

class ZVoxelSpaceDebugGizmo : public ZSpatialEntity {
public:
    bool m_bSelectVisibleOnly; // 0xA0
    SColorRGB m_Color; // 0xA4
    bool m_bAlignOrientation; // 0xB0
    bool m_bExactPosition; // 0xB1
};

class ZVoxelSpaceAgentSpawner :public ZVoxelSpaceEntitySpawner {
public:
    TEntityRef<ZVoxelSpaceEntity> m_rSpace; // 0x18
    TArray<TEntityRef<ZVoxelSpaceDebugGizmo>> m_aSpawnPoints; // 0x28
    TResourcePtr<IEntityFactory> m_pAgentResource; // 0x40
    TResourcePtr<IEntityFactory> m_pGeomResource; // 0x48
    uint32 m_nPoolSize; // 0x50
};

class ZVoxelSpaceManager : public IComponentInterface, public ISavable {
public:
    THashMap<TEntityRef<ZVoxelSpaceAgentSpawner>, TArray<ZEntityRef>> m_SpawnerToSpawnedEntities; // 0x10
};