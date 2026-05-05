#include <AICombat/MedicStateMachine.hpp>
#include <AICombat/WizardStateMachine.hpp>
#include <AICombat/BrawlerStateMachine.hpp>
#include <SuperPupUtilities/SimpleObjectPool.hpp>
#include <Canis/App.hpp>
#include <Canis/AudioManager.hpp>
#include <Canis/ConfigHelper.hpp>
#include <Canis/Debug.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace AICombat
{
    namespace{
        ScriptConf medicStateMachineConf = {};
    }

    MedIdleState::MedIdleState(SuperPupUtilities::StateMachine& _stateMachine) : State(Name, _stateMachine) {}

    void MedIdleState::Enter() {
        if (MedicStateMachine* medicStatMachine = dynamic_cast<MedicStateMachine*>(m_stateMachine))
            medicStatMachine->ResetHammerPose();
    }

    void MedIdleState::Update(float)
     {
        if (MedicStateMachine* medicStatMachine = dynamic_cast<MedicStateMachine*>(m_stateMachine))
        {
            if(medicStatMachine->FindLowestAlly() != nullptr)
                medicStatMachine->ChangeState(MedRunState::Name);
        }
            
    }
    MedRunState::MedRunState(SuperPupUtilities::StateMachine& _stateMachine) : State(Name, _stateMachine){}

    void MedRunState::Enter()
    {
        if(MedicStateMachine* medicStatMachine = dynamic_cast<MedicStateMachine*>(m_stateMachine))  
            medicStatMachine->ResetHammerPose();
    }

    void MedRunState::Update(float _dt)
    {
        MedicStateMachine* medicStatMachine = dynamic_cast<MedicStateMachine*>(m_stateMachine);
        if (medicStatMachine == nullptr)
            return;
        Canis::Entity* target = medicStatMachine->FindLowestAlly();

        if(target == nullptr)
        {
            medicStatMachine->ChangeState(MedIdleState::Name);
            return;
        }
        medicStatMachine->FaceTarget(*target);

        medicStatMachine->MoveTowards(*target, moveSpeed, _dt);

        if(medicStatMachine->DistanceTo(*target) <= medicStatMachine->GetAttackRange())
        {
            medicStatMachine->ChangeState(HealState::Name);
            return;
        }
        
    }
    HealState::HealState(SuperPupUtilities::StateMachine& _stateMachine) : State(Name, _stateMachine){}

    void HealState::Enter()
    {
        if (MedicStateMachine* medicStatMachine = dynamic_cast<MedicStateMachine*>(m_stateMachine))
            medicStatMachine->SetHammerSwing(0.0f);
        
        
    }

    void HealState::Update(float _dt)
    {
        MedicStateMachine* medicStatMachine = dynamic_cast<MedicStateMachine*>(m_stateMachine);
        if(medicStatMachine == nullptr)
            return;
        
        if (Canis::Entity* target = medicStatMachine->FindLowestAlly())
            medicStatMachine->FaceTarget(*target);
        
        const float duration = std::max(castDuration, 0.001f);
        medicStatMachine->SetHammerSwing(medicStatMachine->GetStateTime() / duration);

        if(medicStatMachine->GetStateTime() >= HealTime && medicStatMachine->GetStateTime() < HealTime + _dt)
        {
            medicStatMachine->FireProjectile();
        }

        if(medicStatMachine->GetStateTime() < duration)
            return;
        
        if(medicStatMachine->FindLowestAlly() != nullptr)
            medicStatMachine->ChangeState(MedRunState::Name);
        else
            medicStatMachine->ChangeState(MedIdleState::Name);
        
        
    }

    void HealState::Exit()
    {
        if(MedicStateMachine* medicStatMachine = dynamic_cast<MedicStateMachine*>(m_stateMachine))  
            medicStatMachine->ResetHammerPose();
    }
        
MedicStateMachine::MedicStateMachine(Canis::Entity& _entity) :
        SuperPupUtilities::StateMachine(_entity),
        medidleState(*this),
        medchaseState(*this),
        healState(*this) {}

    void RegisterMedicStateMachineScript(Canis::App& _app)
    {
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, targetTag);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, detectionRange);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, bodyColliderSize);
        RegisterAccessorProperty(medicStateMachineConf, AICombat::MedicStateMachine, medchaseState, moveSpeed);
        RegisterAccessorProperty(medicStateMachineConf, AICombat::MedicStateMachine, healState, hammerRestDegrees);
        RegisterAccessorProperty(medicStateMachineConf, AICombat::MedicStateMachine, healState, hammerSwingDegrees);
        RegisterAccessorProperty(medicStateMachineConf, AICombat::MedicStateMachine, healState, attackRange);
        RegisterAccessorProperty(medicStateMachineConf, AICombat::MedicStateMachine, healState, castDuration);
        RegisterAccessorProperty(medicStateMachineConf, AICombat::MedicStateMachine, healState, HealTime);
        RegisterAccessorProperty(medicStateMachineConf, AICombat::MedicStateMachine, healState, spellHeal);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, maxHealth);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, logStateChanges);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, hammerVisual);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, hitSfxPath1);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, hitSfxPath2);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, hitSfxVolume);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, deathEffectPrefab);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, projectileCode);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, projectileSpeed);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, projectileLifetime);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, projectileHeal);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, projectileHitImpulse);
        REGISTER_PROPERTY(medicStateMachineConf, AICombat::MedicStateMachine, allyTag);
        

        DEFAULT_CONFIG_AND_REQUIRED(
            medicStateMachineConf,
            AICombat::MedicStateMachine,
            Canis::Transform,
            Canis::Material,
            Canis::Model,
            Canis::Rigidbody,
            Canis::BoxCollider);

        medicStateMachineConf.DEFAULT_DRAW_INSPECTOR(AICombat::MedicStateMachine);

        _app.RegisterScript(medicStateMachineConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(medicStateMachineConf, MedicStateMachine)

    void MedicStateMachine::Create()
    {
        entity.GetComponent<Canis::Transform>();

        Canis::Rigidbody& rigidbody = entity.GetComponent<Canis::Rigidbody>();
        rigidbody.motionType = Canis::RigidbodyMotionType::KINEMATIC;
        rigidbody.useGravity = false;
        rigidbody.allowSleeping = false;
        rigidbody.linearVelocity = Canis::Vector3(0.0f);
        rigidbody.angularVelocity = Canis::Vector3(0.0f);

        entity.GetComponent<Canis::BoxCollider>().size = bodyColliderSize;

        if (entity.HasComponent<Canis::Material>())
        {
            m_baseColor = entity.GetComponent<Canis::Material>().color;
            m_hasBaseColor = true;
        }
    }

    void MedicStateMachine::Ready()
    {
        if (entity.HasComponent<Canis::Material>())
        {
            m_baseColor = entity.GetComponent<Canis::Material>().color;
            m_hasBaseColor = true;
        }

        m_currentHealth = std::max(maxHealth, 1);
        m_stateTime = 0.0f;
        m_useFirstHitSfx = true;

        ClearStates();
        AddState(medidleState);
        AddState(medchaseState);
        AddState(healState);

        ResetHammerPose();
        ChangeState(MedIdleState::Name);
    }

    void MedicStateMachine::Destroy()
    {
        hammerVisual = nullptr;
        SuperPupUtilities::StateMachine::Destroy();
    }

    void MedicStateMachine::Update(float _dt)
    {
        if (!IsAlive())
            return;

        m_stateTime += _dt;
        SuperPupUtilities::StateMachine::Update(_dt);
    }

    Canis::Entity* MedicStateMachine::FindLowestAlly() const
    {
        if (targetTag.empty() || !entity.HasComponent<Canis::Transform>())
            return nullptr;
        const Canis::Vector3 origin = entity.GetComponent<Canis::Transform>().GetGlobalPosition();
        Canis::Entity* bestTarget = nullptr;
        float lowestHealthRatio = std::numeric_limits<float>::max();
        float closestDistance = std::numeric_limits<float>::max();

        for(Canis::Entity* candidate : entity.scene.GetEntitiesWithTag(targetTag)){
            if(candidate == nullptr || candidate == &entity || !candidate->active)
                continue;
            if(!candidate->HasComponent<Canis::Transform>())
                continue;
            const float distance = glm::distance(
                origin,
                candidate->GetComponent<Canis::Transform>().GetGlobalPosition());
            if(distance > detectionRange)
                continue;
            
            float healthRatio = 1.0f;
            bool canHeal = false;

            if(auto* brawler = candidate->GetScript<BrawlerStateMachine>()){
                canHeal = brawler->IsAlive() && brawler->GetCurrentHealth() < brawler->maxHealth;
                healthRatio = static_cast<float>(brawler->GetCurrentHealth()) / std::max(brawler->maxHealth, 1);
            }
            else if(auto* wizard = candidate->GetScript<WizardStateMachine>()){
                canHeal = wizard->IsAlive() && wizard->GetCurrentHealth() < wizard->maxHealth;
                healthRatio = static_cast<float>(wizard->GetCurrentHealth()) / std::max(wizard->maxHealth, 1);
            }
            else if(auto* medic = candidate->GetScript<MedicStateMachine>()){
                canHeal = medic->IsAlive() && medic->GetCurrentHealth() < medic->maxHealth;
                healthRatio = static_cast<float>(medic->GetCurrentHealth()) / std::max(medic->maxHealth, 1);
            }
            if(!canHeal)
                continue;

            if(healthRatio < lowestHealthRatio || (healthRatio == lowestHealthRatio && distance < closestDistance))
            {
                lowestHealthRatio = healthRatio;
                closestDistance = distance;
                bestTarget = candidate;
            }

        }

       return bestTarget;
    }

    float MedicStateMachine::DistanceTo(const Canis::Entity& _other) const
    {
        if (!entity.HasComponent<Canis::Transform>() || !_other.HasComponent<Canis::Transform>())
            return std::numeric_limits<float>::max();

        const Canis::Vector3 selfPosition = entity.GetComponent<Canis::Transform>().GetGlobalPosition();
        const Canis::Vector3 targetPosition = _other.GetComponent<Canis::Transform>().GetGlobalPosition();
        return glm::distance(selfPosition, targetPosition);
    }

    void MedicStateMachine::FaceTarget(const Canis::Entity& _target)
    {
        if (!entity.HasComponent<Canis::Transform>() || !_target.HasComponent<Canis::Transform>())
            return;

        Canis::Transform& transform = entity.GetComponent<Canis::Transform>();
        const Canis::Vector3 selfPosition = transform.GetGlobalPosition();
        Canis::Vector3 direction = _target.GetComponent<Canis::Transform>().GetGlobalPosition() - selfPosition;
        direction.y = 0.0f;

        if (glm::dot(direction, direction) <= 0.0001f)
            return;

        direction = glm::normalize(direction);
        transform.rotation.y = std::atan2(-direction.x, -direction.z);
    }

    void MedicStateMachine::MoveTowards(const Canis::Entity& _target, float _speed, float _dt)
    {
        if (!entity.HasComponent<Canis::Transform>() || !_target.HasComponent<Canis::Transform>())
            return;

        Canis::Transform& transform = entity.GetComponent<Canis::Transform>();
        const Canis::Vector3 selfPosition = transform.GetGlobalPosition();
        Canis::Vector3 direction = _target.GetComponent<Canis::Transform>().GetGlobalPosition() - selfPosition;
        direction.y = 0.0f;

        if (glm::dot(direction, direction) <= 0.0001f)
            return;

        direction = glm::normalize(direction);
        transform.position += direction * _speed * _dt;
    }

    void MedicStateMachine::ChangeState(const std::string& _stateName)
    {
        if (SuperPupUtilities::StateMachine::GetCurrentStateName() == _stateName)
            return;

        if (!SuperPupUtilities::StateMachine::ChangeState(_stateName))
            return;

        m_stateTime = 0.0f;

        if (logStateChanges)
            Canis::Debug::Log("%s -> %s", entity.name.c_str(), _stateName.c_str());
    }

    const std::string& MedicStateMachine::GetCurrentStateName() const
    {
        return SuperPupUtilities::StateMachine::GetCurrentStateName();
    }

    float MedicStateMachine::GetStateTime() const
    {
        return m_stateTime;
    }

    float MedicStateMachine::GetAttackRange() const
    {
        return healState.attackRange;
    }

    int MedicStateMachine::GetCurrentHealth() const
    {
        return m_currentHealth;
    }

    void MedicStateMachine::ResetHammerPose()
    {
        SetHammerSwing(0.0f);
    }

    void MedicStateMachine::SetHammerSwing(float _normalized)
    {
        if (hammerVisual == nullptr || !hammerVisual->HasComponent<Canis::Transform>())
            return;

        Canis::Transform& hammerTransform = hammerVisual->GetComponent<Canis::Transform>();
        const float normalized = Clamp01(_normalized);
        const float swingBlend = (normalized <= 0.5f)
            ? normalized * 2.0f
            : (1.0f - normalized) * 2.0f;

        hammerTransform.rotation.x = DEG2RAD *
            (healState.hammerRestDegrees + (healState.hammerSwingDegrees * swingBlend));
    }

    void MedicStateMachine::TakeHeal(int _heal)
    {
        if (!IsAlive())
            return;

        const int healToApply = std::max(_heal, 0);
        if (healToApply <= 0)
            return;

        m_currentHealth = std::min(maxHealth, m_currentHealth + healToApply);
        PlayHitSfx();

        if (m_hasBaseColor && entity.HasComponent<Canis::Material>())
        {
            Canis::Material& material = entity.GetComponent<Canis::Material>();
            const float healthRatio = (maxHealth > 0)
                ? (static_cast<float>(m_currentHealth) / static_cast<float>(maxHealth))
                : 0.0f;

            material.color = Canis::Vector4(
                m_baseColor.x * (0.5f + (0.5f * healthRatio)),
                m_baseColor.y * (0.5f + (0.5f * healthRatio)),
                m_baseColor.z * (0.5f + (0.5f * healthRatio)),
                m_baseColor.w);
        }

        if (m_currentHealth > 0)
            return;

        if (logStateChanges)
            Canis::Debug::Log("%s was defeated.", entity.name.c_str());

        SpawnDeathEffect();
        entity.Destroy();
    }

    void MedicStateMachine::FireProjectile()
    {
        auto* pool = SuperPupUtilities::SimpleObjectPool::Instance;
        if (!entity.HasComponent<Canis::Transform>() || pool == nullptr)
            return;
        
        Canis::Transform& transform = entity.GetComponent<Canis::Transform>();
        Canis::Vector3 position = transform.GetGlobalPosition();

        Canis::Vector3 forward = transform.GetForward();
        
        position += forward * 1.5f;

        Canis::Vector3 rotation = Canis::Vector3(0.0f, transform.rotation.y, 0.0f);
        
        Canis::Entity* projectile = pool->Spawn(projectileCode, position, rotation);
        
        
        
        if (SuperPupUtilities::Vac* vac = projectile->GetScript<SuperPupUtilities::Vac>())
        {
            vac->heal = static_cast<int>(projectileHeal);
            vac->speed = projectileSpeed;
            vac->lifeTime = projectileLifetime;
            vac->hitImpulse = projectileHitImpulse;
            vac->collisionMask = static_cast<Canis::Mask>(-1);
            vac->Launch();
        }
      if(projectile != nullptr){
            return;
        }

    }

    void MedicStateMachine::PlayHitSfx()
    {
        const Canis::AudioAssetHandle& selectedSfx = m_useFirstHitSfx ? hitSfxPath1 : hitSfxPath2;
        m_useFirstHitSfx = !m_useFirstHitSfx;

        if (selectedSfx.Empty())
            return;

        Canis::AudioManager::PlaySFX(selectedSfx, std::clamp(hitSfxVolume, 0.0f, 1.0f));
    }

    void MedicStateMachine::SpawnDeathEffect()
    {
        if (deathEffectPrefab.Empty() || !entity.HasComponent<Canis::Transform>())
            return;

        const Canis::Transform& sourceTransform = entity.GetComponent<Canis::Transform>();
        const Canis::Vector3 spawnPosition = sourceTransform.GetGlobalPosition();
        const Canis::Vector3 spawnRotation = sourceTransform.GetGlobalRotation();

        for (Canis::Entity* spawnedEntity : entity.scene.Instantiate(deathEffectPrefab))
        {
            if (spawnedEntity == nullptr || !spawnedEntity->HasComponent<Canis::Transform>())
                continue;

            Canis::Transform& spawnedTransform = spawnedEntity->GetComponent<Canis::Transform>();
            spawnedTransform.position = spawnPosition;
            spawnedTransform.rotation = spawnRotation;
        }
    }

    bool MedicStateMachine::IsAlive() const
    {
        return m_currentHealth > 0;
    }
}
