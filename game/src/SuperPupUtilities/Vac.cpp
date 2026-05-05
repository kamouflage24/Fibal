#include <SuperPupUtilities/Vac.hpp>
#include <AICombat/BrawlerStateMachine.hpp>
#include <AICombat/WizardStateMachine.hpp>
#include <AICombat/MedicStateMachine.hpp>

#include <Canis/App.hpp>
#include <Canis/ConfigHelper.hpp>

#include <algorithm>
#include <string>

namespace SuperPupUtilities
{
    namespace
    {
        YAML::Node EncodeTargetTags(const std::vector<std::string>& _tags)
        {
            YAML::Node node(YAML::NodeType::Sequence);
            for (const std::string& tag : _tags)
                node.push_back(tag);
            return node;
        }

        std::vector<std::string> DecodeTargetTags(const YAML::Node& _node)
        {
            std::vector<std::string> tags = {};
            if (!_node || !_node.IsSequence())
                return tags;

            for (const YAML::Node& tagNode : _node)
                tags.push_back(tagNode.as<std::string>(""));

            return tags;
        }
    }

    Canis::ScriptConf vacConf = {};

    void RegisterVacScript(Canis::App& _app)
    {
        DEFAULT_CONFIG_AND_REQUIRED(vacConf, SuperPupUtilities::Vac, Canis::Transform);

        vacConf.Encode = [](YAML::Node& _node, Canis::Entity& _entity) -> void
        {
            Vac* component = _entity.GetScript<Vac>();
            if (component == nullptr)
                return;

            YAML::Node vacNode;
            vacNode["heal"] = component->heal;
            vacNode["speed"] = component->speed;
            vacNode["lifeTime"] = component->lifeTime;
            vacNode["gravity"] = component->gravity;
            vacNode["destroyOnImpact"] = component->destroyOnImpact;
            vacNode["destroyEntityWhenDone"] = component->destroyEntityWhenDone;
            vacNode["autoLaunch"] = component->autoLaunch;
            vacNode["collisionMask"] = component->collisionMask;
            vacNode["hitImpulse"] = component->hitImpulse;
            vacNode["targetTags"] = EncodeTargetTags(component->targetTags);
            _node[Vac::ScriptName] = vacNode;
        };

        vacConf.Decode = [](YAML::Node& _node, Canis::Entity& _entity, bool _callCreate) -> void
        {
            YAML::Node vacNode = _node[Vac::ScriptName];
            if (!vacNode)
                return;

            Vac* component = _entity.GetScript<Vac>();
            if (component == nullptr)
                component = _entity.AddScript<Vac>(_callCreate);

            if (component == nullptr)
                return;

            component->heal = vacNode["heal"].as<int>(component->heal);
            component->speed = vacNode["speed"].as<float>(component->speed);
            component->lifeTime = vacNode["lifeTime"].as<float>(component->lifeTime);
            component->gravity = vacNode["gravity"].as<float>(component->gravity);
            component->destroyOnImpact = vacNode["destroyOnImpact"].as<bool>(component->destroyOnImpact);
            component->destroyEntityWhenDone = vacNode["destroyEntityWhenDone"].as<bool>(component->destroyEntityWhenDone);
            component->autoLaunch = vacNode["autoLaunch"].as<bool>(component->autoLaunch);
            component->collisionMask = vacNode["collisionMask"].as<Canis::Mask>(component->collisionMask);
            component->hitImpulse = vacNode["hitImpulse"].as<float>(component->hitImpulse);
            component->targetTags = DecodeTargetTags(vacNode["targetTags"]);
        };

        vacConf.DrawInspector = [](Canis::Editor& _editor, Canis::Entity& _entity, const Canis::ScriptConf& _conf) -> void
        {
            Vac* component = _entity.GetScript<Vac>();
            if (component == nullptr)
                return;

            DrawInspectorField(_editor, "heal", _conf.name.c_str(), component->heal);
            DrawInspectorField(_editor, "speed", _conf.name.c_str(), component->speed);
            DrawInspectorField(_editor, "lifeTime", _conf.name.c_str(), component->lifeTime);
            DrawInspectorField(_editor, "gravity", _conf.name.c_str(), component->gravity);
            DrawInspectorField(_editor, "destroyOnImpact", _conf.name.c_str(), component->destroyOnImpact);
            DrawInspectorField(_editor, "destroyEntityWhenDone", _conf.name.c_str(), component->destroyEntityWhenDone);
            DrawInspectorField(_editor, "autoLaunch", _conf.name.c_str(), component->autoLaunch);
            DrawInspectorField(_editor, "collisionMask", _conf.name.c_str(), component->collisionMask);
            DrawInspectorField(_editor, "hitImpulse", _conf.name.c_str(), component->hitImpulse);

            if (ImGui::Button(("Add Target Tag##" + _conf.name).c_str()))
                component->targetTags.emplace_back();

            for (size_t i = 0; i < component->targetTags.size(); ++i)
            {
                std::string& tag = component->targetTags[i];
                const std::string indexId = _conf.name + std::to_string(i);
                DrawInspectorField(_editor, "targetTag", indexId.c_str(), tag);

                if (ImGui::Button(("Remove##tag" + indexId).c_str()))
                {
                    component->targetTags.erase(component->targetTags.begin() + i);
                    --i;
                }
            }

            ImGui::Text("Launched: %s", component->IsLaunched() ? "Yes" : "No");
        };

        _app.RegisterScript(vacConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(vacConf, Vac)

    void Vac::Create()
    {
        entity.GetComponent<Canis::Transform>();
    }

    void Vac::Ready()
    {
        ResetLifetime();

        if (autoLaunch && entity.active)
            Launch();
    }

    void Vac::Destroy() {}

    void Vac::Update(float _dt)
    {
        if (!m_launched || !entity.active || !entity.HasComponent<Canis::Transform>())
            return;

        Canis::Transform& transform = entity.GetComponent<Canis::Transform>();
        const Canis::Vector3 start = m_lastPosition;

        Move(_dt);

        const Canis::Vector3 end = transform.GetGlobalPosition();
        CollisionCheck(start, end);

        if (!entity.active)
            return;

        m_lastPosition = end;
        m_timeRemaining -= _dt;

        if (m_timeRemaining <= 0.0f)
            DestroyVac();
    }

    void Vac::Launch()
    {
        if (!entity.HasComponent<Canis::Transform>())
            return;

        ResetLifetime();
        m_launched = true;
        m_lastPosition = entity.GetComponent<Canis::Transform>().GetGlobalPosition();
        entity.active = true;
    }

    void Vac::Launch(const Canis::Vector3& _position, const Canis::Vector3& _rotation)
    {
        if (!entity.HasComponent<Canis::Transform>())
            return;

        Canis::Transform& transform = entity.GetComponent<Canis::Transform>();
        transform.position = _position;
        transform.rotation = _rotation;
        Launch();
    }

    void Vac::DestroyVac()
    {
        m_launched = false;
        ResetLifetime();

        if (destroyEntityWhenDone)
        {
            entity.Destroy();
            return;
        }

        entity.active = false;
    }

    bool Vac::IsLaunched() const
    {
        return m_launched;
    }

    void Vac::ResetLifetime()
    {
        m_timeRemaining = lifeTime;
    }

    void Vac::Move(float _dt)
    {
        Canis::Transform& transform = entity.GetComponent<Canis::Transform>();
        transform.position += transform.GetForward() * speed * _dt;
        transform.position += Canis::Vector3(0.0f, gravity * _dt, 0.0f);
    }

    void Vac::CollisionCheck(const Canis::Vector3& _start, const Canis::Vector3& _end)
    {
        const Canis::Vector3 travel = _end - _start;
        const float distance = glm::length(travel);
        if (distance <= 0.0001f)
            return;

        const Canis::Vector3 direction = travel / distance;
        Canis::RaycastHit hit = {};

        if (!entity.scene.Raycast(_start, direction, hit, distance, collisionMask))
            return;

        if (hit.entity == nullptr || hit.entity == &entity)
            return;

        if (IsValidTarget(*hit.entity) && hitImpulse > 0.0f && hit.entity->HasComponent<Canis::Rigidbody>())
        {
            hit.entity->GetComponent<Canis::Rigidbody>().AddForce(
                direction * hitImpulse,
                Canis::Rigidbody3DForceMode::IMPULSE);
        }
         if (IsValidTarget(*hit.entity) && heal > 0)
        {
            if (AICombat::BrawlerStateMachine* brawlerStateMachine = hit.entity->GetScript<AICombat::BrawlerStateMachine>())
                brawlerStateMachine->TakeHeal(heal);
            if (AICombat::WizardStateMachine* wizardStateMachine = hit.entity->GetScript<AICombat::WizardStateMachine>())
                wizardStateMachine->TakeHeal(heal);
        }

        

        if (destroyOnImpact)
            DestroyVac();
    }

    bool Vac::IsValidTarget(const Canis::Entity& _entity) const
    {
        if (targetTags.empty())
            return true;

        return std::find(targetTags.begin(), targetTags.end(), _entity.tag) != targetTags.end();
    }
}
