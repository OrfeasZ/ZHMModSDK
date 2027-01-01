#include "EditorServer.h"

#include <Logging.h>
#include <simdjson.h>
#include <queue>
#include <numbers>
#include <ranges>
#include <functional>

#include "Editor.h"
#include "JsonHelpers.h"

#include <Glacier/ZEntity.h>
#include <Glacier/EntityFactory.h>
#include <Glacier/ZSpatialEntity.h>
#include <Glacier/ZCameraEntity.h>
#include <Glacier/TArray.h>

#include <ResourceLib_HM3.h>

// 46735 is a phoneword for HMSDK
constinit const char* c_EditorHost = "127.0.0.1";
constinit const uint16_t c_EditorPort = 46735;

EditorServer::EditorServer() {
    m_ServerThread = std::jthread(
        [this]() {
            auto* s_App = new uWS::App();
            auto* s_Loop = uWS::Loop::get();

            m_App = s_App;
            m_Loop = s_Loop;

            s_App->ws<SocketUserData>(
                "/*", {
                    .compression = uWS::DISABLED,
                    .maxPayloadLength = 100 * 1024 * 1024,
                    .open = [this](WebSocket* p_Socket) {
                        Logger::Debug("[Editor] New editor connection established.");

                        const auto s_ClientId = m_LastClientId++;
                        const auto s_ClientIdStr = std::to_string(s_ClientId);

                        p_Socket->getUserData()->ClientId = s_ClientIdStr;
                        m_Sockets[s_ClientIdStr] = p_Socket;
                    },
                    .message = [&](WebSocket* p_Socket, std::string_view p_Message, uWS::OpCode p_OpCode) {
                        Logger::Trace("[Editor] Socket message received: {}", p_Message);

                        try {
                            if (m_Enabled) {
                                OnMessage(p_Socket, p_Message);
                            }
                            else {
                                Logger::Info("[Editor] EditorServer disabled, ignoring message.");
                            }
                        }
                        catch (const std::exception& e) {
                            Logger::Error(
                                "[Editor] Failed to handle editor message with error: {}\nMessage was: {}", e.what(), p_Message
                            );
                            SendError(p_Socket->getUserData()->ClientId, e.what(), std::nullopt);
                        }
                    },
                    .close = [this](WebSocket* p_Socket, int p_Code, std::string_view p_Message) {
                        Logger::Debug("[Editor] Editor connection closed with code '{}' and message: {}", p_Code, p_Message);

                        m_Sockets.erase(p_Socket->getUserData()->ClientId);
                    }
                }
            );

            s_App->listen(
                c_EditorHost, c_EditorPort, [](auto* p_Socket) {
                    if (p_Socket) {
                        Logger::Info("[Editor] Editor server listening on {}:{}", c_EditorHost, c_EditorPort);
                    }
                    else {
                        Logger::Error(
                            "[Editor] Editor server failed to listen on {}:{}. Is another program using this port?",
                            c_EditorHost,
                            c_EditorPort
                        );
                    }
                }
            );

            s_App->run();

            // Run returns after the server has stopped.
            m_App = nullptr;
            m_Loop = nullptr;

            delete s_App;
            s_Loop->free();
        }
    );

    // This is here so the IDE doesn't think the thread function is unused.
    (void)m_ServerThread;
}

EditorServer::~EditorServer() {
    if (m_App && m_Loop) {
        m_Loop->defer(
            [this]() {
                m_App->close();
            }
        );
    }
}

std::atomic<bool> EditorServer::m_Enabled = true;

void EditorServer::OnMessage(WebSocket* p_Socket, std::string_view p_Message) noexcept(false) {
    simdjson::ondemand::parser s_Parser;
    const auto s_Json = simdjson::padded_string(p_Message);
    simdjson::ondemand::document s_JsonMsg = s_Parser.iterate(s_Json);

    const std::string_view s_Type = s_JsonMsg["type"];
    Logger::Trace("[Editor] Editor message type: {}", s_Type);

    std::optional<int64_t> s_MessageId;

    // Not find_field, which only searches forward and so misses a msgId that comes before the type.
    if (s_JsonMsg["msgId"].error() == simdjson::SUCCESS) {
        if (s_JsonMsg["msgId"].type() == simdjson::ondemand::json_type::number) {
            s_MessageId = s_JsonMsg["msgId"];
        }
    }

    const std::string s_ClientId = p_Socket->getUserData()->ClientId;

    if (s_Type == "hello") {
        p_Socket->getUserData()->Identifier = std::string_view(s_JsonMsg["identifier"]);
        SendWelcome(p_Socket);
    }
    else if (s_Type == "selectEntity") {
        QueueRequest(s_ClientId, s_MessageId, [s_ClientId, s_Selector = ReadEntitySelector(s_JsonMsg["entity"])] {
            Plugin()->SelectEntity(s_Selector, s_ClientId);
        });
    }
    else if (s_Type == "setEntityTransform") {
        const auto s_Selector = ReadEntitySelector(s_JsonMsg["entity"]);
        const auto s_Transform = ReadTransform(s_JsonMsg["transform"]);
        const bool s_Relative = s_JsonMsg["relative"];

        QueueRequest(s_ClientId, s_MessageId, [s_ClientId, s_Selector, s_Transform, s_Relative] {
            Plugin()->SetEntityTransform(s_Selector, s_Transform, s_Relative, s_ClientId);
        });
    }
    else if (s_Type == "spawnQnEntity") {
        auto s_QnJson = std::string(std::string_view(s_JsonMsg["qnJson"]));
        const auto s_EntityId = ReadEntityId(s_JsonMsg["entityId"]);
        auto s_Name = std::string(std::string_view(s_JsonMsg["name"]));

        QueueRequest(
            s_ClientId,
            s_MessageId,
            [s_ClientId, s_QnJson = std::move(s_QnJson), s_EntityId, s_Name = std::move(s_Name)] {
                Plugin()->SpawnQnEntity(s_QnJson, s_EntityId, s_Name, s_ClientId);
            }
        );
    }
    else if (s_Type == "createSubEntities") {
        auto s_Entities = ReadSubEntitiesToCreate(s_JsonMsg["entities"].get_array());

        QueueRequest(s_ClientId, s_MessageId, [s_ClientId, s_Entities = std::move(s_Entities)] {
            Plugin()->CreateSubEntities(s_Entities, s_ClientId);
        });
    }
    else if (s_Type == "createEntityResources") {
        QueueRequest(
            s_ClientId,
            s_MessageId,
            [s_ClientId, s_QnJson = std::string(std::string_view(s_JsonMsg["qnJson"]))] {
                Plugin()->CreateEntityResources(s_QnJson, s_ClientId);
            }
        );
    }
    else if (s_Type == "destroyEntity") {
        QueueRequest(s_ClientId, s_MessageId, [s_ClientId, s_Selector = ReadEntitySelector(s_JsonMsg["entity"])] {
            Plugin()->DestroyEntity(s_Selector, s_ClientId);
        });
    }
    else if (s_Type == "setEntityName") {
        const auto s_Selector = ReadEntitySelector(s_JsonMsg["entity"]);
        auto s_Name = std::string(std::string_view(s_JsonMsg["name"]));

        QueueRequest(s_ClientId, s_MessageId, [s_ClientId, s_Selector, s_Name = std::move(s_Name)] {
            Plugin()->SetEntityName(s_Selector, s_Name, s_ClientId);
        });
    }
    else if (s_Type == "setEntityProperty") {
        const uint32_t s_PropertyId = ReadPropertyId(s_JsonMsg["property"].value());
        const auto s_Selector = ReadEntitySelector(s_JsonMsg["entity"]);
        std::string s_Value(simdjson::to_json_string(s_JsonMsg["value"]).value());

        QueueRequest(s_ClientId, s_MessageId, [s_ClientId, s_Selector, s_PropertyId, s_Value = std::move(s_Value)] {
            Plugin()->SetEntityProperty(s_Selector, s_PropertyId, s_Value, s_ClientId);
        });
    }
    else if (s_Type == "signalEntityPin") {
        const uint32_t s_PinId = ReadPropertyId(s_JsonMsg["pin"].value());
        const auto s_Selector = ReadEntitySelector(s_JsonMsg["entity"]);
        const bool s_Output = s_JsonMsg["output"];

        QueueRequest(s_ClientId, s_MessageId, [s_Selector, s_PinId, s_Output] {
            Plugin()->SignalEntityPin(s_Selector, s_PinId, s_Output);
        });
    }
    else if (s_Type == "listEntities") {
        QueueRequest(s_ClientId, s_MessageId, [this, s_ClientId, s_MessageId] {
            SendEntityList(s_ClientId, Plugin()->GetEntityTree(), s_MessageId);
        });
    }
    else if (s_Type == "getEntityDetails") {
        QueueRequest(
            s_ClientId,
            s_MessageId,
            [this, s_ClientId, s_MessageId, s_Selector = ReadEntitySelector(s_JsonMsg["entity"])] {
                SendEntityDetails(s_ClientId, Plugin()->FindEntity(s_Selector), s_MessageId);
            }
        );
    }
    else if (s_Type == "getHitmanEntity") {
        QueueRequest(s_ClientId, s_MessageId, [this, s_ClientId, s_MessageId] {
            SendHitmanEntity(s_ClientId, s_MessageId);
        });
    }
    else if (s_Type == "getCameraEntity") {
        QueueRequest(s_ClientId, s_MessageId, [this, s_ClientId, s_MessageId] {
            SendCameraEntity(s_ClientId, s_MessageId);
        });
    }
    else if (s_Type == "rebuildEntityTree") {
        QueueRequest(s_ClientId, s_MessageId, [] {
            Plugin()->RebuildEntityTree();
        });
    }
    else {
        throw std::runtime_error(std::format("Unknown editor message type: {}", s_Type));
    }
}

// Requests change and read game state, so they run on the game's update thread.
void EditorServer::QueueRequest(
    const std::string& p_ClientId, std::optional<int64_t> p_MessageId, std::function<void()> p_Request
) {
    Plugin()->QueueTask([this, p_ClientId, p_MessageId, p_Request = std::move(p_Request)] {
        try {
            p_Request();
        }
        catch (const std::exception& e) {
            Logger::Error("[Editor] Failed to handle editor message with error: {}", e.what());
            SendError(p_ClientId, e.what(), p_MessageId);
        }
    });
}

// The socket can close before the loop runs this, so we find it again by client ID.
void EditorServer::DeferToClient(const std::string& p_ClientId, std::function<void(WebSocket*)> p_Send) {
    if (!m_Loop) {
        return;
    }

    m_Loop->defer([this, p_ClientId, p_Send = std::move(p_Send)] {
        if (const auto s_It = m_Sockets.find(p_ClientId); s_It != m_Sockets.end()) {
            p_Send(s_It->second);
        }
    });
}

void EditorServer::SendToClient(const std::string& p_ClientId, std::string p_Message) {
    DeferToClient(p_ClientId, [p_Message = std::move(p_Message)](WebSocket* p_Socket) {
        p_Socket->send(p_Message, uWS::OpCode::TEXT);
    });
}

void EditorServer::SendWelcome(EditorServer::WebSocket* p_Socket) {
    Logger::Info(
        "[Editor] Client with identifier '{}' connected to the editor server. Sending welcome message.",
        p_Socket->getUserData()->Identifier
    );

    // Subscribe the client to messages.
    p_Socket->subscribe("all");
    p_Socket->subscribe(p_Socket->getUserData()->ClientId);

    // TODO: Ideally these json events would be streamed directly
    // into the socket, but don't care at the moment.
    std::ostringstream s_Event;

    s_Event << "{";
    s_Event << write_json("type") << ":" << write_json("welcome");
    s_Event << "}";

    p_Socket->send(s_Event.str(), uWS::OpCode::TEXT);
}

void EditorServer::SendHitmanEntity(const std::string& p_ClientId, std::optional<int64_t> p_MessageId) {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping SendHitmanEntity.");
        return;
    }

    auto s_LocalHitman = SDK()->GetLocalPlayer();

    if (!s_LocalHitman || !s_LocalHitman.m_entityRef) {
        SendError(p_ClientId, "Failed to get local hitman entity.", p_MessageId);
        return;
    }

    std::ostringstream s_Event;

    s_Event << "{";

    if (p_MessageId) {
        s_Event << write_json("msgId") << ":" << write_json(*p_MessageId) << ",";
    }

    s_Event << write_json("type") << ":" << write_json("hitmanEntity") << ",";
    s_Event << write_json("entity") << ":";
    WriteEntityDetails(s_Event, s_LocalHitman.m_entityRef);
    s_Event << "}";

    SendToClient(p_ClientId, s_Event.str());
}

void EditorServer::SendCameraEntity(const std::string& p_ClientId, std::optional<int64_t> p_MessageId) {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping SendCameraEntity.");
        return;
    }
    const auto s_CurrentCamera = Functions::GetCurrentCamera->Call();

    if (!s_CurrentCamera) {
        SendError(p_ClientId, "Failed to get active camera entity.", p_MessageId);
        return;
    }

    ZEntityRef s_Ref;
    s_CurrentCamera->GetID(s_Ref);

    std::ostringstream s_Event;

    s_Event << "{";

    if (p_MessageId) {
        s_Event << write_json("msgId") << ":" << write_json(*p_MessageId) << ",";
    }

    s_Event << write_json("type") << ":" << write_json("cameraEntity") << ",";
    s_Event << write_json("entity") << ":";
    WriteEntityDetails(s_Event, s_Ref);
    s_Event << "}";

    SendToClient(p_ClientId, s_Event.str());
}

void EditorServer::SendError(
    const std::string& p_ClientId, std::string p_Message, std::optional<int64_t> p_MessageId
) {
    std::ostringstream s_Event;

    s_Event << "{";

    if (p_MessageId) {
        s_Event << write_json("msgId") << ":" << write_json(*p_MessageId) << ",";
    }

    s_Event << write_json("type") << ":" << write_json("error") << ",";
    s_Event << write_json("message") << ":" << write_json(p_Message);
    s_Event << "}";

    SendToClient(p_ClientId, s_Event.str());
}

void EditorServer::OnEntitySelected(ZEntityRef p_Entity, std::optional<std::string> p_ByClient) {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping OnEntitySelected.");
        return;
    }

    std::ostringstream s_Event;

    s_Event << "{";

    if (!p_Entity) {
        s_Event << write_json("type") << ":" << write_json("entityDeselected");
    }
    else {
        s_Event << write_json("type") << ":" << write_json("entitySelected") << ",";
        s_Event << write_json("entity") << ":";
        WriteEntityDetails(s_Event, p_Entity);
    }

    s_Event << "}";

    PublishEvent(s_Event.str(), p_ByClient);
}

void EditorServer::OnEntityTransformChanged(ZEntityRef p_Entity, std::optional<std::string> p_ByClient) {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping OnEntityTransformChanged.");
        return;
    }

    std::ostringstream s_Event;

    s_Event << "{";

    s_Event << write_json("type") << ":" << write_json("entityTransformUpdated") << ",";
    s_Event << write_json("entity") << ":";
    WriteEntityDetails(s_Event, p_Entity);

    s_Event << "}";

    PublishEvent(s_Event.str(), p_ByClient);
}

void EditorServer::OnEntityNameChanged(ZEntityRef p_Entity, std::optional<std::string> p_ByClient) {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping OnEntityNameChanged.");
        return;
    }

    std::ostringstream s_Event;

    s_Event << "{";

    s_Event << write_json("type") << ":" << write_json("entityNameUpdated") << ",";
    s_Event << write_json("entity") << ":";
    WriteEntityDetails(s_Event, p_Entity);

    s_Event << "}";

    PublishEvent(s_Event.str(), p_ByClient);
}

void EditorServer::OnEntityPropertySet(
    ZEntityRef p_Entity, uint32_t p_PropertyId, std::optional<std::string> p_ByClient
) {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping OnEntityPropertySet.");
        return;
    }
    const auto s_EntityType = p_Entity->GetType();

    if (!s_EntityType) {
        return;
    }

    const auto s_Property = s_EntityType->FindProperty(p_PropertyId);

    if (!s_Property || !s_Property->m_pPropertyInfo->m_Type) {
        return;
    }

    const auto s_PropertyInfo = s_Property->GetPropertyInfo();

    if (!s_PropertyInfo) {
        return;
    }

    std::ostringstream s_Event;

    s_Event << "{";

    s_Event << write_json("type") << ":" << write_json("entityPropertyChanged") << ",";
    s_Event << write_json("entity") << ":";
    WriteEntityDetails(s_Event, p_Entity);
    s_Event << ",";
    s_Event << write_json("property") << ":";

    if (s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->IsResource() ||
        s_PropertyInfo->m_nPropertyID != s_Property->m_nPropertyID) {
        // Some properties don't have a name for some reason. Try to find using RL.
        const auto s_PropertyName = HM3_GetPropertyName(s_Property->m_nPropertyID);

        if (s_PropertyName.Size > 0) {
            s_Event << write_json(std::string_view(s_PropertyName.Data, s_PropertyName.Size)) << ",";
        }
        else {
            s_Event << write_json(s_Property->m_nPropertyID) << ",";
        }
    }
    else {
        s_Event << write_json(s_PropertyInfo->m_pszPropertyName) << ",";
    }

    s_Event << write_json("value") << ":";
    WriteProperty(s_Event, p_Entity, s_Property);

    s_Event << "}";

    PublishEvent(s_Event.str(), p_ByClient);
}

void EditorServer::OnEntitySpawned(ZEntityRef p_Entity, std::optional<std::string> p_ByClient) {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping OnEntitySpawned.");
        return;
    }

    std::ostringstream s_Event;

    s_Event << "{";

    s_Event << write_json("type") << ":" << write_json("entitySpawned") << ",";
    s_Event << write_json("entity") << ":";
    WriteEntityDetails(s_Event, p_Entity);

    s_Event << "}";

    PublishEvent(s_Event.str(), std::nullopt);
}

void EditorServer::OnEntityDestroying(
    uint64_t p_EntityId, std::optional<ZRuntimeResourceID> p_OwnerTblu, std::optional<std::string> p_ByClient
) {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping OnEntityDestroying.");
        return;
    }

    std::ostringstream s_Event;

    s_Event << "{";

    s_Event << write_json("type") << ":" << write_json("entityDestroying") << ",";
    s_Event << write_json("entityId") << ":" << write_json(std::format("{:016x}", p_EntityId));

    if (p_OwnerTblu) {
        s_Event << "," << write_json("tblu") << ":" << write_json(std::format("{:016X}", p_OwnerTblu->GetID()));
    }

    s_Event << "}";

    PublishEvent(s_Event.str(), std::nullopt);
}

void EditorServer::OnSceneLoading(const std::string& p_Scene, const std::vector<std::string>& p_Bricks) {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping OnSceneLoading.");
        return;
    }

    std::ostringstream s_Event;

    s_Event << "{";

    s_Event << write_json("type") << ":" << write_json("sceneLoading") << ",";
    s_Event << write_json("scene") << ":" << write_json(p_Scene) << ",";
    s_Event << write_json("bricks") << ":" << "[";

    bool s_First = true;

    for (const auto& s_Brick : p_Bricks) {
        if (!s_First) {
            s_Event << ",";
        }

        s_Event << write_json(s_Brick);

        s_First = false;
    }

    s_Event << "]";

    s_Event << "}";

    PublishEvent(s_Event.str(), std::nullopt);
}

void EditorServer::OnSceneClearing(bool p_FullyUnloadScene) {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping OnSceneClearing.");
        return;
    }

    std::ostringstream s_Event;

    s_Event << "{";

    s_Event << write_json("type") << ":" << write_json("sceneClearing") << ",";
    s_Event << write_json("forReload") << ":" << write_json(p_FullyUnloadScene);

    s_Event << "}";

    PublishEvent(s_Event.str(), std::nullopt);
}

void EditorServer::OnEntityTreeRebuilt() {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping OnEntityTreeRebuilt.");
        return;
    }

    std::ostringstream s_Event;

    s_Event << "{";
    s_Event << write_json("type") << ":" << write_json("entityTreeRebuilt");
    s_Event << "}";

    PublishEvent(s_Event.str(), std::nullopt);
}

void EditorServer::SetEnabled(bool p_Enabled) {
    m_Enabled = p_Enabled;
    if (p_Enabled) {
        Logger::Info("[Editor] Enabling EditorServer");
    }
    else {
        Logger::Info("[Editor] Disabling EditorServer");
    }
}

bool EditorServer::GetEnabled() {
    return m_Enabled;
}

namespace {
    struct TemplateSubEntity {
        ZTemplateEntityBlueprintFactory* Factory;
        uint32_t Index;

        const ZString& Name() const { return Factory->m_pTemplateEntityBlueprint->subEntities[Index].entityName; }
    };

    IEntityBlueprintFactory* GetDefiningBlueprintFactory(ZEntityRef p_Entity) {
        if (const auto s_Owner = p_Entity.GetOwningEntity()) {
            return s_Owner.GetBlueprintFactory();
        }

        return p_Entity.GetBlueprintFactory();
    }

    std::optional<TemplateSubEntity> FindTemplateSubEntity(IEntityBlueprintFactory* p_Factory, uint64_t p_EntityId) {
        if (!p_Factory) {
            return std::nullopt;
        }

        const auto s_Index = p_Factory->GetSubEntityIndex(p_EntityId);

        if (s_Index < 0) {
            return std::nullopt;
        }

        ZTemplateEntityBlueprintFactory* s_TemplateFactory = nullptr;
        uint32_t s_TemplateIndex = s_Index;

        if (p_Factory->IsTemplateEntityBlueprintFactory()) {
            s_TemplateFactory = reinterpret_cast<ZTemplateEntityBlueprintFactory*>(p_Factory);
        }
        else if (p_Factory->IsAspectEntityBlueprintFactory()) {
            const auto s_AspectFactory = reinterpret_cast<ZAspectEntityBlueprintFactory*>(p_Factory);

            if (static_cast<size_t>(s_Index) >= s_AspectFactory->m_aSubEntitiesLookUp.size()) {
                return std::nullopt;
            }

            const auto& s_Lookup = s_AspectFactory->m_aSubEntitiesLookUp[s_Index];

            if (s_Lookup.m_nAspectIdx >= s_AspectFactory->m_aBlueprintFactories.size()) {
                return std::nullopt;
            }

            const auto s_AspectBlueprint = s_AspectFactory->m_aBlueprintFactories[s_Lookup.m_nAspectIdx];

            if (!s_AspectBlueprint || !s_AspectBlueprint->IsTemplateEntityBlueprintFactory()) {
                return std::nullopt;
            }

            s_TemplateFactory = reinterpret_cast<ZTemplateEntityBlueprintFactory*>(s_AspectBlueprint);
            s_TemplateIndex = s_Lookup.m_nSubentityIdx;
        }

        if (!s_TemplateFactory || !s_TemplateFactory->m_pTemplateEntityBlueprint ||
            s_TemplateIndex >= s_TemplateFactory->m_pTemplateEntityBlueprint->subEntities.size()) {
            return std::nullopt;
        }

        return TemplateSubEntity { s_TemplateFactory, s_TemplateIndex };
    }

    std::optional<ZRuntimeResourceID> GetReportedTblu(ZEntityRef p_Entity, IEntityBlueprintFactory* p_Factory) {
        if (const auto s_OwnerTblu = Plugin()->GetSpawnedEntityOwnerTblu(p_Entity)) {
            return s_OwnerTblu;
        }

        if (p_Factory) {
            return static_cast<ZEntityBlueprintFactoryBase*>(p_Factory)->m_ridResource;
        }

        return std::nullopt;
    }
}

void EditorServer::SendEntityList(
    const std::string& p_ClientId, std::shared_ptr<EntityTreeNode> p_Tree, std::optional<int64_t> p_MessageId
) {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping SendEntityList.");
        return;
    }
    std::ostringstream s_EventStream;

    s_EventStream << "{";

    if (p_MessageId) {
        s_EventStream << write_json("msgId") << ":" << write_json(*p_MessageId) << ",";
    }

    s_EventStream << write_json("type") << ":" << write_json("entityList") << ",";
    s_EventStream << write_json("entities") << ":" << "[";

    std::queue<std::shared_ptr<EntityTreeNode>> s_NodeQueue;

    if (p_Tree) {
        s_NodeQueue.push(p_Tree);
    }

    bool s_First = true;

    while (!s_NodeQueue.empty()) {
        auto s_Node = s_NodeQueue.front();
        s_NodeQueue.pop();

        for (auto& childPair : s_Node->Children) {
            s_NodeQueue.push(childPair.second);
        }

        // The special nodes only group their children and have no real entity.
        if (!s_Node->Entity || s_Node->IsMirror || Plugin()->IsSpecialEntityTreeNode(s_Node->Entity)) {
            continue;
        }

        if (!s_First) {
            s_EventStream << ",";
        }

        s_First = false;

        s_EventStream << "{";
        s_EventStream << write_json("id") << ":" << write_json(std::format("{:016x}", s_Node->EntityId)) << ",";
        s_EventStream << write_json("source") << ":" << write_json("game") << ",";
        s_EventStream << write_json("tblu") << ":" << write_json(
            std::format(
                "{:016X}",
                Plugin()->GetSpawnedEntityOwnerTblu(s_Node->Entity).value_or(s_Node->BlueprintFactory).GetID()
            )
        ) << ",";
        s_EventStream << write_json("type") << ":" << write_json(
            (*s_Node->Entity->GetType()->m_pInterfaceData)[0].m_Type->GetTypeInfo()->pszTypeName
        );

        if (const auto s_SubEntity = FindTemplateSubEntity(
            GetDefiningBlueprintFactory(s_Node->Entity), s_Node->Entity->GetType()->m_nEntityID
        )) {
            s_EventStream << "," << write_json("name") << ":" << write_json(s_SubEntity->Name());
        }

        s_EventStream << "}";
    }

    s_EventStream << "]";

    s_EventStream << "}";

    SendToClient(p_ClientId, s_EventStream.str());
}

void EditorServer::SendEntityDetails(
    const std::string& p_ClientId, ZEntityRef p_Entity, std::optional<int64_t> p_MessageId
) {
    if (!m_Enabled) {
        Logger::Info("[Editor] EditorServer disabled. Skipping SendEntityDetails.");
        return;
    }
    if (!p_Entity) {
        throw std::runtime_error("Could not find entity for the given selector.");
    }

    std::ostringstream s_Event;

    s_Event << "{";

    if (p_MessageId) {
        s_Event << write_json("msgId") << ":" << write_json(*p_MessageId) << ",";
    }

    s_Event << write_json("type") << ":" << write_json("entityDetails") << ",";
    s_Event << write_json("entity") << ":";
    WriteEntityDetails(s_Event, p_Entity);

    s_Event << "}";

    SendToClient(p_ClientId, s_Event.str());
}

void EditorServer::WriteEntityDetails(std::ostream& p_Stream, ZEntityRef p_Entity) {
    if (!p_Entity) {
        p_Stream << "null";
        return;
    }
    Logger::Debug("[Editor] Sending entity details for entity id: '{}'", p_Entity->GetType()->m_nEntityID);

    p_Stream << "{";

    p_Stream << write_json("id") << ":" << write_json(std::format("{:016x}", p_Entity->GetType()->m_nEntityID)) << ",";

    const auto s_Factory = GetDefiningBlueprintFactory(p_Entity);

    if (s_Factory) {
        if (const auto s_SubEntity = FindTemplateSubEntity(s_Factory, p_Entity->GetType()->m_nEntityID)) {
            p_Stream << write_json("name") << ":" << write_json(s_SubEntity->Name()) << ",";
        }
    }

    if (const auto s_Tblu = GetReportedTblu(p_Entity, s_Factory)) {
        p_Stream << write_json("source") << ":" << write_json("game") << ",";

        p_Stream << write_json("tblu") << ":" << write_json(std::format("{:016X}", s_Tblu->GetID())) << ",";
    }
    else {
        // TODO: Name.
        p_Stream << write_json("source") << ":" << write_json("editor") << ",";
    }

    // Write type and interfaces.
    auto s_Interfaces = (*p_Entity->GetType()->m_pInterfaceData);

    p_Stream << write_json("type") << ":" << write_json(s_Interfaces[0].m_Type->GetTypeInfo()->pszTypeName) << ",";

    p_Stream << write_json("interfaces") << ":" << "[";
    bool s_FirstInterface = true;

    for (auto& s_Interface : s_Interfaces) {
        if (!s_Interface.m_Type) {
            continue;
        }

        const auto* s_TypeInfo = s_Interface.m_Type->GetTypeInfo();

        if (!s_TypeInfo || !s_TypeInfo->pszTypeName) {
            continue;
        }

        if (!s_FirstInterface) {
            p_Stream << ",";
        }

        s_FirstInterface = false;

        p_Stream << write_json(s_TypeInfo->pszTypeName);
    }

    p_Stream << "],";

    // Write transform.
    if (const auto s_Spatial = p_Entity.QueryInterface<ZSpatialEntity>()) {
        const auto s_Trans = s_Spatial->GetObjectToWorldMatrix();

        p_Stream << write_json("transform") << ":";
        WriteTransform(p_Stream, s_Spatial->GetObjectToWorldMatrix());
        p_Stream << ",";

        SMatrix s_ParentTrans;

        bool s_DoesntHaveParent = false;

        // Get parent entity.
        if (s_Spatial->m_eidParent.m_pInterfaceRef) {
            s_ParentTrans = s_Spatial->m_eidParent.m_pInterfaceRef->GetObjectToWorldMatrix();
        }
        else if (p_Entity.GetLogicalParent() && p_Entity.GetLogicalParent().QueryInterface<ZSpatialEntity>()) {
            s_ParentTrans = p_Entity.GetLogicalParent().QueryInterface<ZSpatialEntity>()->GetObjectToWorldMatrix();
        }
        else if (p_Entity.GetOwningEntity() && p_Entity.GetOwningEntity().QueryInterface<ZSpatialEntity>()) {
            s_ParentTrans = p_Entity.GetOwningEntity().QueryInterface<ZSpatialEntity>()->GetObjectToWorldMatrix();
        }
        else {
            s_DoesntHaveParent = true;
        }

        if (!s_DoesntHaveParent) {
            const auto s_ParentTransInv = s_ParentTrans.Inverse();

            auto s_LocalTrans = s_ParentTransInv * s_Trans;
            s_LocalTrans.Trans = s_Trans.Trans - s_ParentTrans.Trans;
            s_LocalTrans.Trans.w = 1.f;

            p_Stream << write_json("relativeTransform") << ":";
            WriteTransform(p_Stream, s_LocalTrans);
            p_Stream << ",";
        }
    }

    // Write properties.
    p_Stream << write_json("properties") << ":" << "{";

    const auto s_EntityType = p_Entity->GetType();
    bool s_FirstProperty = true;

    if (s_EntityType && s_EntityType->m_pPropertyData) {
        for (uint32_t i = 0; i < s_EntityType->m_pPropertyData->size(); ++i) {
            SPropertyData* s_Property = &(*s_EntityType->m_pPropertyData)[i];
            const auto* s_PropertyInfo = s_Property->GetPropertyInfo();

            if (!s_PropertyInfo ||
                !s_PropertyInfo->m_propertyInfo.m_Type ||
                !s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()) {
                continue;
            }

            if (!s_FirstProperty) {
                p_Stream << ",";
            }

            s_FirstProperty = false;

            WritePropertyName(p_Stream, s_Property);
            p_Stream << ":";
            WriteProperty(p_Stream, p_Entity, s_Property);
        }
    }

    p_Stream << "}";

    p_Stream << "}";
}

void EditorServer::WriteVector3(std::ostream& p_Stream, double p_X, double p_Y, double p_Z) {
    p_Stream << "{";
    p_Stream << write_json("x") << ":" << write_json(p_X) << ",";
    p_Stream << write_json("y") << ":" << write_json(p_Y) << ",";
    p_Stream << write_json("z") << ":" << write_json(p_Z);
    p_Stream << "}";
}

void EditorServer::WriteRotation(std::ostream& p_Stream, double p_Yaw, double p_Pitch, double p_Roll) {
    p_Stream << "{";
    p_Stream << write_json("yaw") << ":" << write_json(p_Yaw) << ",";
    p_Stream << write_json("pitch") << ":" << write_json(p_Pitch) << ",";
    p_Stream << write_json("roll") << ":" << write_json(p_Roll);
    p_Stream << "}";
}

void EditorServer::WriteQuat(std::ostream& p_Stream, double p_x, double p_y, double p_z, double p_w) {
    p_Stream << "{";
    p_Stream << write_json("x") << ":" << write_json(p_x) << ",";
    p_Stream << write_json("y") << ":" << write_json(p_y) << ",";
    p_Stream << write_json("z") << ":" << write_json(p_z) << ",";
    p_Stream << write_json("w") << ":" << write_json(p_w);
    p_Stream << "}";
}

void EditorServer::WriteTransform(std::ostream& p_Stream, SMatrix p_Transform) {
    const auto s_Decomposed = p_Transform.Decompose();
    const auto s_Euler = s_Decomposed.Quaternion.ToEuler();

    p_Stream << "{";

    p_Stream << write_json("position") << ":";
    WriteVector3(p_Stream, s_Decomposed.Position.x, s_Decomposed.Position.y, s_Decomposed.Position.z);
    p_Stream << ",";

    p_Stream << write_json("rotation") << ":";
    WriteRotation(p_Stream, s_Euler.yaw, s_Euler.pitch, s_Euler.roll);
    p_Stream << ",";

    p_Stream << write_json("scale") << ":";
    WriteVector3(p_Stream, s_Decomposed.Scale.x, s_Decomposed.Scale.y, s_Decomposed.Scale.z);

    p_Stream << "}";
}

void EditorServer::WritePropertyName(std::ostream& p_Stream, SPropertyData* p_Property) {
    const auto* s_PropertyInfo = p_Property->GetPropertyInfo();

    if (s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->IsResource() ||
        s_PropertyInfo->m_nPropertyID != p_Property->m_nPropertyID) {
        // Some properties don't have a name for some reason. Try to find using RL.
        const auto s_PropertyName = HM3_GetPropertyName(p_Property->m_nPropertyID);

        if (s_PropertyName.Size > 0) {
            p_Stream << write_json(std::string_view(s_PropertyName.Data, s_PropertyName.Size));
        }
        else {
            p_Stream << write_json(std::format("~{:08x}", p_Property->m_nPropertyID));
        }
    }
    else if (s_PropertyInfo->m_pszPropertyName) {
        p_Stream << write_json(s_PropertyInfo->m_pszPropertyName);
    }
    else {
        p_Stream << write_json(std::format("~{:08x}", p_Property->m_nPropertyID));
    }
}

void EditorServer::WriteProperty(std::ostream& p_Stream, ZEntityRef p_Entity, SPropertyData* p_Property) {
    p_Stream << "{" << write_json("type") << ":";

    const auto* s_PropertyInfo = p_Property->GetPropertyInfo();

    if (!s_PropertyInfo || !s_PropertyInfo->m_propertyInfo.m_Type) {
        p_Stream << write_json("unknown") << ",";
        p_Stream << write_json("data") << ":" << "null" << "}";
        return;
    }

    const auto s_PropertyAddress = reinterpret_cast<uintptr_t>(p_Entity.m_pObj) + p_Property->m_nPropertyOffset;
    const uint16_t s_TypeSize = s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_nTypeSize;
    const uint16_t s_TypeAlignment = s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_nTypeAlignment;
    const std::string s_TypeName = s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->pszTypeName;

    p_Stream << write_json(s_TypeName) << ",";
    p_Stream << write_json("data") << ":";

    // Get the value of the property.
    auto* s_Data = (*Globals::MemoryManager)->m_pNormalAllocator->AllocateAligned(s_TypeSize, s_TypeAlignment);

    if (s_PropertyInfo->m_propertyInfo.m_Flags & EPropertyInfoFlags::E_HAS_GETTER_SETTER)
        s_PropertyInfo->m_propertyInfo.m_PropertyGetter(
            reinterpret_cast<void*>(s_PropertyAddress),
            s_Data,
            s_PropertyInfo->m_propertyInfo.m_nExtraData
        );
    else
        s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_pTypeFunctions->placementCopyConstruct(
            s_Data, reinterpret_cast<void*>(s_PropertyAddress)
        );

    if (s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo() &&
        s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->IsEntity()) {
        auto* s_EntityData = reinterpret_cast<TEntityRef<ZEntityImpl>*>(s_Data);

        if (!s_EntityData || !*s_EntityData) {
            s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_pTypeFunctions->destruct(s_Data);
            (*Globals::MemoryManager)->m_pNormalAllocator->Free(s_Data);
            p_Stream << "null" << "}";
            return;
        }

        WriteEntityRefSelector(p_Stream, s_EntityData->m_entityRef);
        p_Stream << "}";

        s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_pTypeFunctions->destruct(s_Data);
        (*Globals::MemoryManager)->m_pNormalAllocator->Free(s_Data);
    }
    else if (s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->IsArray()) {
        const auto* s_ArrayType = reinterpret_cast<const IArrayType*>(
            s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()
        );
        const auto* s_ElementTypeID = s_ArrayType->containerType.elementType;
        const auto* s_ElementTypeInfo = s_ElementTypeID->GetTypeInfo();

        if (s_ElementTypeInfo->IsEntity()) {
            p_Stream << "[";

            void* s_Iterator = s_ArrayType->containerType.pVTab->begin(s_Data);
            void* s_End = s_ArrayType->containerType.pVTab->end(s_Data);

            bool s_IsFirst = true;

            for (; s_Iterator != s_End; s_Iterator = s_ArrayType->containerType.pVTab->next(s_Data, s_Iterator)) {
                if (!s_IsFirst) {
                    p_Stream << ",";
                }

                s_IsFirst = false;

                const auto* s_EntityRef = reinterpret_cast<const ZEntityRef*>(s_Iterator);

                if (*s_EntityRef) {
                    WriteEntityRefSelector(p_Stream, *s_EntityRef);
                }
                else {
                    p_Stream << "null";
                }
            }

            p_Stream << "]}";

            s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_pTypeFunctions->destruct(s_Data);
            (*Globals::MemoryManager)->m_pNormalAllocator->Free(s_Data);
        }
        else {
            auto s_JsonProperty = HM3_GameStructToJson(s_TypeName.c_str(), s_Data, s_TypeSize);

            s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_pTypeFunctions->destruct(s_Data);
            (*Globals::MemoryManager)->m_pNormalAllocator->Free(s_Data);

            if (!s_JsonProperty) {
                p_Stream << "null" << "}";
                return;
            }

            p_Stream << std::string_view(s_JsonProperty->JsonData, s_JsonProperty->StrSize) << "}";
            HM3_FreeJsonString(s_JsonProperty);
        }
    }
    else {
        auto s_JsonProperty = HM3_GameStructToJson(s_TypeName.c_str(), s_Data, s_TypeSize);

        s_PropertyInfo->m_propertyInfo.m_Type->GetTypeInfo()->m_pTypeFunctions->destruct(s_Data);
        (*Globals::MemoryManager)->m_pNormalAllocator->Free(s_Data);

        if (!s_JsonProperty) {
            p_Stream << "null" << "}";
            return;
        }

        p_Stream << std::string_view(s_JsonProperty->JsonData, s_JsonProperty->StrSize) << "}";
        HM3_FreeJsonString(s_JsonProperty);
    }
}

void EditorServer::WriteEntityRefSelector(std::ostream& p_Stream, ZEntityRef p_Entity) {
    const auto s_EntityId = p_Entity->GetType()->m_nEntityID;

    p_Stream << "{" << write_json("id") << ":" << write_json(std::format("{:016x}", s_EntityId)) << ",";

    const auto s_Factory = GetDefiningBlueprintFactory(p_Entity);

    if (s_Factory) {
        if (const auto s_SubEntity = FindTemplateSubEntity(s_Factory, s_EntityId)) {
            p_Stream << write_json("name") << ":" << write_json(s_SubEntity->Name()) << ",";
        }
    }

    if (const auto s_Tblu = GetReportedTblu(p_Entity, s_Factory)) {
        p_Stream << write_json("source") << ":" << write_json("game") << ",";
        p_Stream << write_json("tblu") << ":" << write_json(std::format("{:016X}", s_Tblu->GetID())) << ",";
    }
    else {
        // TODO: Name.
        p_Stream << write_json("source") << ":" << write_json("editor") << ",";
    }

    const auto& s_Interfaces = *p_Entity->GetType()->m_pInterfaceData;
    p_Stream << write_json("type") << ":" << write_json(s_Interfaces[0].m_Type->GetTypeInfo()->pszTypeName) << "}";
}

EntitySelector EditorServer::ReadEntitySelector(simdjson::ondemand::value p_Selector) {
    const std::string_view s_IdString = p_Selector["id"];

    EntitySelector s_Selector {
        .EntityId = std::stoull(std::string(s_IdString), nullptr, 16),
    };

    if (auto s_TbluField = p_Selector.find_field_unordered("tblu"); s_TbluField.error() == simdjson::SUCCESS) {
        const std::string_view s_TbluString = s_TbluField;
        s_Selector.TbluHash = std::stoull(std::string(s_TbluString), nullptr, 16);
    }

    if (auto s_ExposedField = p_Selector.find_field_unordered("exposedEntity");
        s_ExposedField.error() == simdjson::SUCCESS) {
        s_Selector.ExposedEntity = std::string(std::string_view(s_ExposedField));
    }

    return s_Selector;
}

std::vector<EntitySelector> EditorServer::ReadPrimEntitySelectors(simdjson::ondemand::array p_Selector) {
    std::vector<EntitySelector> s_EntitySelectors;
    for (const std::string_view s_PrimStringView : p_Selector) {
        const auto s_PrimString = std::string { s_PrimStringView };
        Logger::Info("[Editor] Reading PrimEntitySelector for hash: '{}'", s_PrimString);

        s_EntitySelectors.push_back(
            {
                .EntityId = 0,
                .TbluHash = std::nullopt,
                .PrimHash = std::make_optional(s_PrimString),
            }
            );
    }

    return s_EntitySelectors;
}

SVector3 EditorServer::ReadVector3(simdjson::ondemand::value p_Vector) {
    return {
        float(double(p_Vector["x"])),
        float(double(p_Vector["y"])),
        float(double(p_Vector["z"]))
    };
}


EulerAngles EditorServer::ReadRotation(simdjson::ondemand::value p_Rotation) {
    return {
        float(double(p_Rotation["yaw"])),
        float(double(p_Rotation["pitch"])),
        float(double(p_Rotation["roll"]))
    };
}

SMatrix EditorServer::ReadTransform(simdjson::ondemand::value p_Transform) {
    const auto s_Position = ReadVector3(p_Transform["position"]);
    const auto s_Rotation = ReadRotation(p_Transform["rotation"]);
    const auto s_Scale = ReadVector3(p_Transform["scale"]);

    const auto s_Quat = DirectX::XMQuaternionRotationRollPitchYaw(s_Rotation.yaw, s_Rotation.pitch, s_Rotation.roll);

    const auto s_Matrix = DirectX::XMMatrixAffineTransformation(
        DirectX::XMVectorSet(s_Scale.x, s_Scale.y, s_Scale.z, 0.0f),
        DirectX::XMVectorZero(),
        s_Quat,
        DirectX::XMVectorSet(s_Position.x, s_Position.y, s_Position.z, 1.0f)
    );

    return { s_Matrix };
}

ZRuntimeResourceID EditorServer::ReadResourceId(simdjson::ondemand::value p_ResourceId) {
    const std::string_view s_IdString = p_ResourceId;
    return { std::stoull(std::string(s_IdString), nullptr, 16) };
}

uint64_t EditorServer::ReadEntityId(simdjson::ondemand::value p_EntityId) {
    const std::string_view s_IdString = p_EntityId;
    return std::stoull(std::string(s_IdString), nullptr, 16);
}

uint32_t EditorServer::ReadPropertyId(std::string_view p_Name) {
    if (p_Name.size() == 9 && p_Name.starts_with('~')) {
        return static_cast<uint32_t>(std::stoul(std::string(p_Name.substr(1)), nullptr, 16));
    }

    return Hash::Crc32(p_Name.data(), p_Name.size());
}

uint32_t EditorServer::ReadPropertyId(simdjson::ondemand::value p_Id) {
    if (p_Id.type() == simdjson::ondemand::json_type::number) {
        return static_cast<uint32_t>(p_Id.get_uint64().value());
    }

    return ReadPropertyId(std::string_view(p_Id));
}

namespace {
    std::optional<ZRuntimeResourceID> ReadRuntimeResourceIdParts(simdjson::dom::element p_Value) {
        static const std::string s_TypeName(ZHMTypeName<ZRuntimeResourceID>);
        const std::string s_Json = simdjson::minify(p_Value);
        ZRuntimeResourceID s_Id;

        if (!HM3_JsonToGameStruct(s_TypeName.c_str(), s_Json.data(), s_Json.size(), &s_Id, sizeof(s_Id))) {
            return std::nullopt;
        }

        return s_Id;
    }

    // Reads ids in { m_IDHigh, m_IDLow } form. ZResourceID values can also be in their RT { m_uri } form.
    std::optional<std::vector<ZRuntimeResourceID>> ReadResourceIds(const std::string& p_DataJson, const bool p_IsArray) {
        simdjson::dom::parser s_Parser;
        const simdjson::dom::element s_Data = s_Parser.parse(p_DataJson);
        std::vector<ZRuntimeResourceID> s_Ids;

        if (!p_IsArray) {
            const auto s_Id = ReadRuntimeResourceIdParts(s_Data);

            if (!s_Id) {
                return std::nullopt;
            }

            s_Ids.push_back(*s_Id);
            return s_Ids;
        }

        for (const simdjson::dom::element s_Element : s_Data.get_array()) {
            const auto s_Id = ReadRuntimeResourceIdParts(s_Element);

            if (!s_Id) {
                return std::nullopt;
            }

            s_Ids.push_back(*s_Id);
        }

        return s_Ids;
    }

    std::optional<EntitySelector> ReadOptionalEntitySelector(simdjson::ondemand::value p_Value) {
        const bool s_IsNull = p_Value.is_null();

        if (s_IsNull) {
            return std::nullopt;
        }

        return EditorServer::ReadEntitySelector(p_Value);
    }
}

std::vector<SubEntityToCreate> EditorServer::ReadSubEntitiesToCreate(simdjson::ondemand::array p_Entities) {
    std::vector<SubEntityToCreate> s_Entities;

    for (simdjson::ondemand::value s_EntityJson : p_Entities) {
        SubEntityToCreate s_Entity {
            .EntityId = ReadEntityId(s_EntityJson["id"]),
        };

        if (auto s_Tblu = s_EntityJson.find_field_unordered("tblu"); s_Tblu.error() == simdjson::SUCCESS) {
            simdjson::ondemand::value s_TbluValue = s_Tblu.value();
            const bool s_IsNull = s_TbluValue.is_null();

            if (!s_IsNull) {
                s_Entity.OwnerTblu = ReadResourceId(s_TbluValue);
            }
        }

        s_Entity.Parent = ReadEntitySelector(s_EntityJson["parent"]);
        s_Entity.Name = std::string(std::string_view(s_EntityJson["name"]));
        s_Entity.Factory = ReadResourceId(s_EntityJson["factory"]);
        s_Entity.Blueprint = ReadResourceId(s_EntityJson["blueprint"]);

        for (auto s_Field : s_EntityJson["properties"].get_object()) {
            const std::string_view s_Name = s_Field.unescaped_key();
            const uint32_t s_PropertyId = ReadPropertyId(s_Name);
            simdjson::ondemand::value s_PropertyJson = s_Field.value();

            const std::string s_PropertyType { std::string_view(s_PropertyJson["type"]) };

            bool s_PostInit = false;

            if (auto s_PostInitField = s_PropertyJson.find_field_unordered("postInit");
                s_PostInitField.error() == simdjson::SUCCESS) {
                s_PostInit = s_PostInitField.get_bool();
            }

            simdjson::ondemand::value s_Data = s_PropertyJson["data"];

            if (s_PropertyType == ZHMTypeName<SEntityTemplateReference>) {
                s_Entity.References.push_back({
                    .PropertyId = s_PropertyId,
                    .Targets = { ReadOptionalEntitySelector(s_Data) },
                });
            }
            else if (s_PropertyType == ZHMTypeName<TArray<SEntityTemplateReference>>) {
                SubEntityReference s_Reference { .PropertyId = s_PropertyId, .IsArray = true };

                for (simdjson::ondemand::value s_Target : s_Data.get_array()) {
                    s_Reference.Targets.push_back(ReadOptionalEntitySelector(s_Target));
                }

                s_Entity.References.push_back(std::move(s_Reference));
            }
            else {
                SubEntityProperty s_Property {
                    .PropertyId = s_PropertyId,
                    .Type = s_PropertyType,
                    .DataJson = std::string(simdjson::to_json_string(s_Data).value()),
                    .PostInit = s_PostInit,
                };

                const bool s_IsPathArray = s_PropertyType == ZHMTypeName<TArray<ZResourceID>>;
                const bool s_IsIdArray = s_PropertyType == ZHMTypeName<TArray<ZRuntimeResourceID>>;
                const bool s_IsPath = s_IsPathArray || s_PropertyType == ZHMTypeName<ZResourceID>;
                const bool s_IsId = s_IsIdArray || s_PropertyType == ZHMTypeName<ZRuntimeResourceID>;

                if (s_IsPath || s_IsId) {
                    s_Property.IsArray = s_IsPathArray || s_IsIdArray;
                    s_Property.Resources = ReadResourceIds(s_Property.DataJson, s_Property.IsArray);
                    s_Property.IsResourcePath = s_IsPath;

                    if (!s_Property.Resources && !s_Property.IsResourcePath) {
                        throw std::runtime_error(
                            std::format("Property {} must hold {{ m_IDHigh, m_IDLow }} resource ids.", s_Name)
                        );
                    }
                }

                s_Entity.Properties.push_back(std::move(s_Property));
            }
        }

        s_Entities.push_back(std::move(s_Entity));
    }

    return s_Entities;
}

// Events are built on the thread that changed the entity, and only published on the server thread.
void EditorServer::PublishEvent(std::string p_Event, std::optional<std::string> p_IgnoreClient) {
    if (!m_Loop) {
        return;
    }

    m_Loop->defer([this, p_Event = std::move(p_Event), p_IgnoreClient = std::move(p_IgnoreClient)] {
        if (!m_App) {
            return;
        }

        if (!p_IgnoreClient) {
            m_App->publish("all", p_Event, uWS::OpCode::TEXT);
        }
        else {
            // Send to all but the client that triggered the event.
            for (const auto& s_ClientId : m_Sockets | std::views::keys) {
                if (s_ClientId != *p_IgnoreClient) {
                    m_App->publish(s_ClientId, p_Event, uWS::OpCode::TEXT);
                }
            }
        }
    });
}
