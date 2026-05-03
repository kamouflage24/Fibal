#include <AICombat/WizardStateMachine.hpp>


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
        ScriptConf wizardStateMachineConf = {};
    }

    MageIdleState::MageIdleState(SuperPupUtilities::StateMachine& _stateMachine) : State(Name, _stateMachine) {}

    void MageIdleState::Enter() {
        if (WizardStateMachine* wizardStatMachine = dynamic_cast<WizardStateMachine*>(m_stateMachine))
            wizardStatMachine->ResetHammerPose();
    }

    void MageIdleState::Update(float)
     {
        if (WizardStateMachine* wizardStatMachine = dynamic_cast<WizardStateMachine*>(m_stateMachine))
        {
            if(wizardStatMachine->FindClosestTarget() != nullptr)
                wizardStatMachine->ChangeState(MageChaseState::Name);
        }
            
    }
    MageChaseState::MageChaseState(SuperPupUtilities::StateMachine& _stateMachine) : State(Name, _stateMachine){}

    void MageChaseState::Enter()
    {
        if(WizardStateMachine* wizardStatMachine = dynamic_cast<WizardStateMachine*>(m_stateMachine))  
            wizardStatMachine->ResetHammerPose();
    }

    void MageChaseState::Update(float _dt)
    {
        WizardStateMachine* wizardStatMachine = dynamic_cast<WizardStateMachine*>(m_stateMachine);
        if (wizardStatMachine == nullptr)
            return;
        Canis::Entity* target = wizardStatMachine->FindClosestTarget();

        if(target == nullptr)
        {
            wizardStatMachine->ChangeState(MageIdleState::Name);
            return;
        }
        wizardStatMachine->FaceTarget(*target);

        if(wizardStatMachine->DistanceTo(*target) <= wizardStatMachine->GetAttackRange())
        {
            wizardStatMachine->ChangeState(CastSpellState::Name);
            return;
        }
        wizardStatMachine->MoveTowards(*target, moveSpeed, _dt);
    }
    CastSpellState::CastSpellState(SuperPupUtilities::StateMachine& _stateMachine) : State(Name, _stateMachine){}

    void CastSpellState::Enter()
    {
        if (WizardStateMachine* wizardStatMachine = dynamic_cast<WizardStateMachine*>(m_stateMachine))
            wizardStatMachine->SetHammerSwing(0.0f);
    }

    void CastSpellState::Update(float _dt)
    {
        WizardStateMachine* wizardStatMachine = dynamic_cast<WizardStateMachine*>(m_stateMachine);
        if(wizardStatMachine == nullptr)
            return;
        
        if (Canis::Entity* target = wizardStatMachine->FindClosestTarget())
            wizardStatMachine->FaceTarget(*target);
        
        const float duration = std::max(castDuration, 0.001f);
        wizardStatMachine->SetHammerSwing(wizardStatMachine->GetStateTime() / duration);

        if(wizardStatMachine->GetStateTime() >= damageTime && wizardStatMachine->GetStateTime() < damageTime + _dt)
        {
            wizardStatMachine->FireProjectile();
        }

        if(wizardStatMachine->GetStateTime() < duration)
            return;
        
        if(wizardStatMachine->FindClosestTarget() != nullptr)
            wizardStatMachine->ChangeState(MageChaseState::Name);
        else
            wizardStatMachine->ChangeState(MageIdleState::Name);
        
        
    }

    void CastSpellState::Exit()
    {
        if(WizardStateMachine* wizardStatMachine = dynamic_cast<WizardStateMachine*>(m_stateMachine))  
            wizardStatMachine->ResetHammerPose();
    }
        
WizardStateMachine::WizardStateMachine(Canis::Entity& _entity) :
        SuperPupUtilities::StateMachine(_entity),
        mageidleState(*this),
        magechaseState(*this),
        castSpellState(*this) {}

    void RegisterWizardStateMachineScript(Canis::App& _app)
    {
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, targetTag);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, detectionRange);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, bodyColliderSize);
        RegisterAccessorProperty(wizardStateMachineConf, AICombat::WizardStateMachine, magechaseState, moveSpeed);
        RegisterAccessorProperty(wizardStateMachineConf, AICombat::WizardStateMachine, castSpellState, hammerRestDegrees);
        RegisterAccessorProperty(wizardStateMachineConf, AICombat::WizardStateMachine, castSpellState, hammerSwingDegrees);
        RegisterAccessorProperty(wizardStateMachineConf, AICombat::WizardStateMachine, castSpellState, attackRange);
        RegisterAccessorProperty(wizardStateMachineConf, AICombat::WizardStateMachine, castSpellState, castDuration);
        RegisterAccessorProperty(wizardStateMachineConf, AICombat::WizardStateMachine, castSpellState, damageTime);
        RegisterAccessorProperty(wizardStateMachineConf, AICombat::WizardStateMachine, castSpellState, spellDamage);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, maxHealth);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, logStateChanges);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, hammerVisual);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, hitSfxPath1);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, hitSfxPath2);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, hitSfxVolume);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, deathEffectPrefab);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, projectileCode);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, projectileSpeed);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, projectileLifetime);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, projectileDamage);
        REGISTER_PROPERTY(wizardStateMachineConf, AICombat::WizardStateMachine, projectileHitImpulse);
        

        DEFAULT_CONFIG_AND_REQUIRED(
            wizardStateMachineConf,
            AICombat::WizardStateMachine,
            Canis::Transform,
            Canis::Material,
            Canis::Model,
            Canis::Rigidbody,
            Canis::BoxCollider);

        wizardStateMachineConf.DEFAULT_DRAW_INSPECTOR(AICombat::WizardStateMachine);

        _app.RegisterScript(wizardStateMachineConf);
    }

    DEFAULT_UNREGISTER_SCRIPT(wizardStateMachineConf, WizardStateMachine)

    void WizardStateMachine::Create()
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

    void WizardStateMachine::Ready()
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
        AddState(mageidleState);
        AddState(magechaseState);
        AddState(castSpellState);

        ResetHammerPose();
        ChangeState(MageIdleState::Name);
    }

    void WizardStateMachine::Destroy()
    {
        hammerVisual = nullptr;
        SuperPupUtilities::StateMachine::Destroy();
    }

    void WizardStateMachine::Update(float _dt)
    {
        if (!IsAlive())
            return;

        m_stateTime += _dt;
        SuperPupUtilities::StateMachine::Update(_dt);
    }

    Canis::Entity* WizardStateMachine::FindClosestTarget() const
    {
        if (targetTag.empty() || !entity.HasComponent<Canis::Transform>())
            return nullptr;

        const Canis::Transform& transform = entity.GetComponent<Canis::Transform>();
        const Canis::Vector3 origin = transform.GetGlobalPosition();
        Canis::Entity* closestTarget = nullptr;
        float closestDistance = detectionRange;

        for (Canis::Entity* candidate : entity.scene.GetEntitiesWithTag(targetTag))
        {
            if (candidate == nullptr || candidate == &entity || !candidate->active)
                continue;

            if (!candidate->HasComponent<Canis::Transform>())
                continue;

            if (const WizardStateMachine* other = candidate->GetScript<WizardStateMachine>())
            {
                if (!other->IsAlive())
                    continue;
            }

            const Canis::Vector3 candidatePosition = candidate->GetComponent<Canis::Transform>().GetGlobalPosition();
            const float distance = glm::distance(origin, candidatePosition);

            if (distance > detectionRange || distance >= closestDistance)
                continue;

            closestDistance = distance;
            closestTarget = candidate;
        }

        return closestTarget;
    }

    float WizardStateMachine::DistanceTo(const Canis::Entity& _other) const
    {
        if (!entity.HasComponent<Canis::Transform>() || !_other.HasComponent<Canis::Transform>())
            return std::numeric_limits<float>::max();

        const Canis::Vector3 selfPosition = entity.GetComponent<Canis::Transform>().GetGlobalPosition();
        const Canis::Vector3 targetPosition = _other.GetComponent<Canis::Transform>().GetGlobalPosition();
        return glm::distance(selfPosition, targetPosition);
    }

    void WizardStateMachine::FaceTarget(const Canis::Entity& _target)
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

    void WizardStateMachine::MoveTowards(const Canis::Entity& _target, float _speed, float _dt)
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

    void WizardStateMachine::ChangeState(const std::string& _stateName)
    {
        if (SuperPupUtilities::StateMachine::GetCurrentStateName() == _stateName)
            return;

        if (!SuperPupUtilities::StateMachine::ChangeState(_stateName))
            return;

        m_stateTime = 0.0f;

        if (logStateChanges)
            Canis::Debug::Log("%s -> %s", entity.name.c_str(), _stateName.c_str());
    }

    const std::string& WizardStateMachine::GetCurrentStateName() const
    {
        return SuperPupUtilities::StateMachine::GetCurrentStateName();
    }

    float WizardStateMachine::GetStateTime() const
    {
        return m_stateTime;
    }

    float WizardStateMachine::GetAttackRange() const
    {
        return castSpellState.attackRange;
    }

    int WizardStateMachine::GetCurrentHealth() const
    {
        return m_currentHealth;
    }

    void WizardStateMachine::ResetHammerPose()
    {
        SetHammerSwing(0.0f);
    }

    void WizardStateMachine::SetHammerSwing(float _normalized)
    {
        if (hammerVisual == nullptr || !hammerVisual->HasComponent<Canis::Transform>())
            return;

        Canis::Transform& hammerTransform = hammerVisual->GetComponent<Canis::Transform>();
        const float normalized = Clamp01(_normalized);
        const float swingBlend = (normalized <= 0.5f)
            ? normalized * 2.0f
            : (1.0f - normalized) * 2.0f;

        hammerTransform.rotation.x = DEG2RAD *
            (castSpellState.hammerRestDegrees + (castSpellState.hammerSwingDegrees * swingBlend));
    }

    void WizardStateMachine::TakeDamage(int _damage)
    {
        if (!IsAlive())
            return;

        const int damageToApply = std::max(_damage, 0);
        if (damageToApply <= 0)
            return;

        m_currentHealth = std::max(0, m_currentHealth - damageToApply);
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
     void WizardStateMachine::TakeHeal(int _heal)
    {
        if (!IsAlive())
            return;
        const int healToApply = std::max(_heal, 0);
        if (healToApply <= 0)
            return;
        m_currentHealth = std::min(maxHealth, m_currentHealth + healToApply);

        if (m_hasBaseColor && entity.HasComponent<Canis::Material>());
        {
            Canis::Material& material = entity.GetComponent<Canis::Material>();
            const float healthRatio = (maxHealth > 0) ? (static_cast<float>(m_currentHealth) / static_cast<float>(maxHealth)) : 0.0f;

            material.color = Canis::Vector4(
                m_baseColor.x * (0.5f + (0.5f * healthRatio)),
                m_baseColor.y * (0.5f + (0.5f * healthRatio)),
                m_baseColor.z * (0.5f + (0.5f * healthRatio)),
                m_baseColor.w);
        }
        
    }
    void WizardStateMachine::FireProjectile()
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
        
        
        if (SuperPupUtilities::Bullet* bullet = projectile->GetScript<SuperPupUtilities::Bullet>())
        {
            bullet->damage = static_cast<int>(projectileDamage);
            bullet->speed = projectileSpeed;
            bullet->lifeTime = projectileLifetime;
            bullet->hitImpulse = projectileHitImpulse;
            bullet->collisionMask = static_cast<Canis::Mask>(-1);
            bullet->Launch();
        }
      if(projectile != nullptr){
            return;
        }

    }

    void WizardStateMachine::PlayHitSfx()
    {
        const Canis::AudioAssetHandle& selectedSfx = m_useFirstHitSfx ? hitSfxPath1 : hitSfxPath2;
        m_useFirstHitSfx = !m_useFirstHitSfx;

        if (selectedSfx.Empty())
            return;

        Canis::AudioManager::PlaySFX(selectedSfx, std::clamp(hitSfxVolume, 0.0f, 1.0f));
    }

    void WizardStateMachine::SpawnDeathEffect()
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

    bool WizardStateMachine::IsAlive() const
    {
        return m_currentHealth > 0;
    }
}
