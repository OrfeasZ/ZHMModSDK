#pragma once

#include <cstddef>
#include <cstdint>

#include "ZEntity.h"
#include "ZResource.h"
#include "ZDelegate.h"
#include "ZMath.h"
#include "ZPhysics.h"

template <typename TEnum, typename TStorage>
struct Enumeration {
    TStorage e_;
};

class ZNetworkResource;
class IVariationResourceEntity;
class ZMorphemeNetworkInstance;
class ZAnimationBoneData;
class IVariationInstance;

struct SBoneAnimatorInfo {
    ZAnimationBoneData* m_pBoneData; // 0x0
    ZDelegate<void()> m_NotifyBonesChanged; // 0x8
    ZDelegate<void()> m_ResendInfo; // 0x28
};

namespace NMP {
    template <typename TStorage>
    struct Flags {
        TStorage m_flags;
    };

    struct StringTable {
        uint32_t m_NumEntrys;
        uint32_t m_DataLength;
        uint32_t* m_IDs;
        uint32_t* m_Offsets;
        const char* m_Data;
    };

    namespace Memory {
        struct Format {
            size_t size;
            uint32_t alignment;
        };
    }


    struct DataBuffer {
        struct ElementDescriptor;

        NMP::Memory::Format m_memoryReqs;
        uint32_t m_length;
        uint32_t m_numElements;
        ElementDescriptor* m_elements;
        void** m_data;
        uint32_t m_numPoses;
        float* m_PoseWeights;
        float* m_AlphaValues;
    };

    static_assert(offsetof(DataBuffer, m_length) == 0x10);
    static_assert(offsetof(DataBuffer, m_numElements) == 0x14);
    static_assert(offsetof(DataBuffer, m_elements) == 0x18);
    static_assert(offsetof(DataBuffer, m_data) == 0x20);
    static_assert(offsetof(DataBuffer, m_numPoses) == 0x28);
    static_assert(offsetof(DataBuffer, m_PoseWeights) == 0x30);
    static_assert(offsetof(DataBuffer, m_AlphaValues) == 0x38);
    static_assert(sizeof(DataBuffer) == 0x40);
}

namespace MR {
    enum class ETaskIdentifier {
        Network = 0,
        Anim = 1,
        AnimIOI = 2,
        ApplyBindPose = 3,
        Blend2 = 4,
        Blend2AndReTarget = 5,
        ChildNetwork = 6,
        DeltaAnim = 7,
        DeltaAnimMatchEvents = 8,
        Select = 9,
        HeadController = 10,
        LookAt = 11,
        SelectiveFeatherBlend = 12,
        SelectiveFeatherBlendForwardEvents = 13,
        ComputeWorldTransforms = 14,
        Mirror = 15,
        MirrorMatchEvents = 16,
        CutSequence = 17,
        Variation = 18,
        PartialMirrorAim = 19,
        PelvisOffset = 20,
        Filter = 21,
        FeatherBlend2 = 22,
        LockFoot = 23,
        HeadLook = 24,
        SingleFrame = 25,
        TwoBoneIK = 26,
        ScaleAnim = 27,
        SneakModifier = 28,
        FeatherTransit = 29,
        SelectMatrix = 30
    };

    class IAnimSource;
    struct Rig;
    class ZDeadReckoning;
    class ZSnapBlending;
    struct EventsSequenceDef;
    struct TriggeredEvent;
    struct DurationEventsPool;
    struct EventDuration;

    struct TimeFraction {
        float m_value;
    };

    struct AttribDataTime {
        bool m_setTimeCalled;
        float m_time;
        TimeFraction m_timeFraction;
        float m_deltaTimeFraction;
        float m_prevTimeFraction;
    };

    struct AttribDataFloat {
        float m_value;
    };

    struct TriggeredEventsBuffer {
        uint32_t m_numAllocatedEntries;
        uint32_t m_numUsedEntries;
        TriggeredEvent* m_pEventsTriggered;
    };

    struct EventsSequenceDuration {
        DurationEventsPool* m_eventsPool;
        uint32_t m_numEvents;
        const char* m_pszSourceSequenceName;
        uint64_t m_userData;
        uint32_t m_numTimeStretchEvents;
        EventDuration* m_eventsListHead;
        EventDuration* m_eventsListTail;
    };

    struct EventsSequenceDurationSet {
        uint32_t m_numEventSequences;
        EventsSequenceDuration m_sequences[2];
    };

    struct AttribDataSampleEvents {
        uint32_t m_numEventSequences;
        EventsSequenceDef** m_eventSequences;
        TriggeredEventsBuffer m_triggeredEvBuffer;
        EventsSequenceDurationSet m_eventsSequenceDurationSet;
    };

    struct TransformBuffersCount {
        uint32_t m_numTranformBufferTypesUsed;
        uint32_t m_transformBufferTypes[8];
        uint32_t m_transformBufferCounts[8];
    };

    struct NodeDef {
        virtual  ~NodeDef() = 0;

        uint32_t m_typeID;
        uint32_t m_nodeID;
        const char* m_pName;
        const NodeDef* m_pParent;
    };

    struct NetworkDef {
        struct _NetworkHash {
            uint8_t b[16];
        };

        uint32_t m_numAnimations;
        IAnimSource** m_animLibrary;
        Rig* m_rig;
        uint32_t m_numNodeNames;
        const char* m_nodeNames;
        uint32_t m_numNodeDefs;
        uint32_t m_numDummyBlendTreeDefs;
        NodeDef** m_nodeDefs;
        uint32_t m_maxDurationEventsPoolSize;
        uint32_t m_rootNodeID;
        uint32_t m_numNodeStateMachines;
        uint32_t* m_nodeStateMachineNodeIDs;
        uint32_t m_numInterfaceControlParameters;
        uint32_t* m_interfaceControlParameterNodeIDs;
        uint32_t m_numPersistentNodes;
        uint32_t* m_persistentNodeIDs;
        _NetworkHash m_networkHash;
        NMP::StringTable* m_requestIDStringTable;
        TransformBuffersCount m_maxTransformBufferReqs;
    };

    struct INode {
        virtual ~INode() = 0;
    };

    class Node : public INode {
    public:
        intptr_t m_nodeDef;
    };

    struct ConstructedNode {
        Node* node;
        uint32_t typeID : 31;
        int8_t bActive : 1;
    };

    struct NodeRef {
        uint16_t m_nodeId;
    };

    class NodePassThrough : public Node {
        NodeRef m_nSourceNodeId;
    };

    class NodeStateMachine : public NodePassThrough {
    public:
        struct STransitionArg {
            uint32_t m_nTargetNodeID;
            float m_fDuration;
            uint32_t m_nEventOffset;
            bool m_bEventOffsetRelativeToSource;
            bool m_bMatchEvents;
        };

        NodeRef m_activeStateID;
        uint32_t m_targetStateID;
        uint32_t m_defaultStateID;
        STransitionArg m_wildCardTransitionArg;
        uint32_t m_nWildCardTransitNodeID;
        uint16_t m_nSatisfiedFlagsOffset;
        bool m_bAuthoredWildCardTransition;
        bool m_bNoTransitionStates;
        int m_nNumTransitions;
        uint32_t m_nodeIDActiveState;
        ZDeadReckoning* m_pDeadReckoning;
        ZSnapBlending* m_pSnapBlending;
    };

    class Network : public Node {
    public:
        bool IsNodeActive(uint32_t p_NodeID) const {
            return (m_activeNodeBits[p_NodeID / 64] & (1ULL << (p_NodeID % 64))) != 0;
        }

        const Node* m_pActiveGroundRotationNode; // 0x10
        uint32_t m_updateFrame; // 0x18
        uint32_t m_numNodeStateMachines; // 0x1C
        NodeStateMachine** m_nodeStateMachines; // 0x20
        uint32_t m_numNodes; // 0x28
        bool* m_bufferNodeData; // 0x30
        uint32_t* m_activeNodes; // 0x38
        uint32_t m_numActiveNodes; // 0x40
        NetworkDef* m_networkDefinition; // 0x48
        PAD(0x80); // 0x50
        void* m_pOwner; // 0xD0
        Network* m_pParentNetwork; // 0xD8
        Node** m_constructedNodes;  // 0xE0
        uint64_t* m_activeNodeBits;   // 0xE8
        PAD(0x8); // 0xF0
        IVariationInstance* m_pVariationInstance; // 0xF8
        PAD(0x60); // 0x100
        NMP::DataBuffer* m_transformStack[32]; // 0x160
        uint32_t m_transformStackOffset; // 0x260
    };

    static_assert(offsetof(Network, m_transformStack) == 0x160);
    static_assert(offsetof(Network, m_transformStackOffset) == 0x260);

    struct TransformTaskBase {
        virtual ~TransformTaskBase() = 0;

        uint32_t m_nodeID;
        Enumeration<ETaskIdentifier, uint16_t> m_taskId;
        uint16_t m_size;
    };

    static_assert(sizeof(Enumeration<ETaskIdentifier, uint16_t>) == sizeof(uint16_t));
    static_assert(offsetof(TransformTaskBase, m_nodeID) == 0x08);
    static_assert(offsetof(TransformTaskBase, m_taskId) == 0x0C);
    static_assert(offsetof(TransformTaskBase, m_size) == 0x0E);

    class NodeBlendBase : public Node {
    public:
        enum class BlendType : int32_t {
            Legacy = 0,
            Layered = 1,
            Normal = 2
        };

        AttribDataTime m_time;
        AttribDataFloat m_weighting;
        AttribDataSampleEvents m_sampledEvents;
        uint8_t m_blendMode;
        uint8_t m_trajectoryBlendMode;
        uint8_t m_additiveBlendSourceNum;
        NMP::Flags<uint16_t> m_flags;
        NodeRef m_blendSource0NodeID;
        NodeRef m_blendSource1NodeID;
        BlendType m_blendType;

        struct TransformTask : TransformTaskBase {
            float m_weighting;
            uint8_t m_blendMode;
            uint8_t m_additiveBlendSourceNum;
            NodeBlendBase* m_owner;
        };
    };

    static_assert(offsetof(NodeBlendBase, m_time) == 0x10);
    static_assert(offsetof(NodeBlendBase, m_weighting) == 0x24);
    static_assert(offsetof(NodeBlendBase, m_sampledEvents) == 0x28);
    static_assert(offsetof(NodeBlendBase, m_blendMode) == 0xC0);
    static_assert(offsetof(NodeBlendBase, m_flags) == 0xC4);
    static_assert(offsetof(NodeBlendBase, m_blendSource0NodeID) == 0xC6);
    static_assert(offsetof(NodeBlendBase, m_blendSource1NodeID) == 0xC8);
    static_assert(offsetof(NodeBlendBase, m_blendType) == 0xCC);
    static_assert(sizeof(NodeBlendBase) == 0xD0);

    static_assert(offsetof(NodeBlendBase::TransformTask, m_nodeID) == 0x08);
    static_assert(offsetof(NodeBlendBase::TransformTask, m_weighting) == 0x10);
    static_assert(offsetof(NodeBlendBase::TransformTask, m_blendMode) == 0x14);
    static_assert(offsetof(NodeBlendBase::TransformTask, m_additiveBlendSourceNum) == 0x15);
    static_assert(offsetof(NodeBlendBase::TransformTask, m_owner) == 0x18);
    static_assert(sizeof(NodeBlendBase::TransformTask) == 0x20);

    class NodeAnim : public MR::Node {
    public:
        PAD(0xC8); // 0x10
        MR::IAnimSource* m_animationSource;
    };

    class NodeAnimWithEvents : public NodeAnim {};
}

class ZMorphemeNetworkInstance : public IComponentInterface {
public:
    ZResourcePtr p; // 0x8
    MR::NetworkDef* m_pNetworkDef; // 0x10
    MR::Network* m_pNetwork; // 0x18
};

class IMorphemeEntity {
public:
    virtual ~IMorphemeEntity() = 0;
};

class ZMorphemeBaseEntity : public ZEntityImpl {
public:
    TResourcePtr<ZNetworkResource> m_pRuntimeNetworkResource; // 0x18
    ZEntityRef m_pVariationResourceEntity; // 0x20
    int32 m_networkInstanceID; // 0x28
    TEntityRef<IVariationResourceEntity> m_pVariationResourceInterface; // 0x30
    PAD(0x40); // 0x40
    bool m_bInitialized : 1; // 0x80
    bool m_bInstantiateNetwork : 1;
};

class ZMorphemeEntity : public ZMorphemeBaseEntity, public IMorphemeEntity, public IBoneAnimator {
public:
    bool m_bInstantiateNetworkPropertyVal; // 0x98
    float4 m_postProcessorGroundWorldOffset; // 0xA0
    float4 m_postProcessorGroundWorldPosition; // 0xB0
    PAD(0x20); // 0xC0
    SBoneAnimatorInfo m_BoneAnimatorInfo; // 0xE0
    bool m_bIsMeshToRigMapInitialized; // 0x128
    uint64 m_nRealignUserData; // 0x130
    TArray<int> m_aMeshIDToRigID; // 0x138
    ZMorphemeNetworkInstance* m_pMorphemeNetworkInstance; // 0x150
};

class ZNodeAnimIOI : MR::NodeAnimWithEvents {
public:
    struct TransformTask : MR::TransformTaskBase {};
};
