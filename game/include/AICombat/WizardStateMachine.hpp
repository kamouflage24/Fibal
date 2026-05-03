#pragma once

#include <Canis/Entity.hpp>
#include <SuperPupUtilities/StateMachine.hpp>
#include <SuperPupUtilities/SimpleObjectPool.hpp>
#include <SuperPupUtilities/Bullet.hpp>

#include <string>


namespace AICombat
{
    class WizardStateMachine;
    
        class MageIdleState : public SuperPupUtilities::State{
            public:
            static constexpr const char* Name = "MageIdleState";

            explicit MageIdleState(SuperPupUtilities::StateMachine& _stateMachine);
            void Enter() override;
            void Update(float _dt) override;

        };

        class MageChaseState : public SuperPupUtilities::State
        {
            public:
            static constexpr const char* Name = "MageChaseState";
            float moveSpeed = 3.0f;
            float preferredDistance = 6.0f;

            explicit MageChaseState(SuperPupUtilities::StateMachine& _stateMachine);
            void Enter() override;
            void Update(float _dt) override;
        };
        class CastSpellState : public SuperPupUtilities::State
        {
        public:
            static constexpr const char* Name = "CastSpellState";
            float hammerRestDegrees = 140.0f;
            float hammerSwingDegrees = -120.0f;
            float castDuration = 1.2f;
            float damageTime = 0.8f;
            float attackRange = 8.0f;
            float spellDamage = 10.0f;

            explicit CastSpellState(SuperPupUtilities::StateMachine& _stateMachine);
            void Enter() override;
            void Update(float _dt) override;
            void Exit() override;
        };
        class WizardStateMachine : public SuperPupUtilities::StateMachine
        {
            public:
                static constexpr const char* ScriptName = "AICombat::WizardStateMachine";

                std::string targetTag = "";
                float detectionRange = 25.0f;
                Canis::Vector3 bodyColliderSize = Canis::Vector3(1.0f);
                int maxHealth = 25;
                bool logStateChanges = true;
                Canis::Entity* hammerVisual = nullptr;
                Canis::AudioAssetHandle hitSfxPath1 = { .path = "assets/audio/sfx/hit_1.ogg" };
                Canis::AudioAssetHandle hitSfxPath2 = { .path = "assets/audio/sfx/hit_2.ogg" };
                float hitSfxVolume = 1.0f;
                Canis::SceneAssetHandle deathEffectPrefab = { .path = "assets/prefabs/brawler_death_particles.scene" };
                std::string projectileCode = "assets/prefabs/laser_tag_bullet.scene";
                float projectileSpeed = 10.0f;
                float projectileLifetime = 5.0f;
                float projectileDamage = 10.0f;
                float projectileHitImpulse = 0.0f;


               explicit WizardStateMachine(Canis::Entity& _entity);

               MageIdleState mageidleState;
               MageChaseState magechaseState;
               CastSpellState castSpellState;

               void Create() override;
               void Ready() override;
               void Destroy() override;
               void Update(float _dt) override; 

                Canis::Entity* FindClosestTarget() const;
                float DistanceTo(const Canis::Entity& _other) const;
                void FaceTarget(const Canis::Entity& _target);
                void MoveTowards(const Canis::Entity& _target, float _speed, float _dt);
                void ChangeState(const std::string& _stateName);
                const std::string& GetCurrentStateName() const;
                float GetStateTime() const;
                float GetAttackRange() const;
                int GetCurrentHealth() const;

                void ResetHammerPose();
                void SetHammerSwing(float _normalized);
                void TakeDamage(int _damage);
                void TakeHeal(int _heal);
                bool IsAlive() const;
                void FireProjectile();

            private:
                void PlayHitSfx();
                void SpawnDeathEffect();

                int m_currentHealth = 0;
                float m_stateTime = 0.0f;
                Canis::Vector4 m_baseColor = Canis::Vector4(1.0f);
                bool m_hasBaseColor = false;
                bool m_useFirstHitSfx = true;
            };
    
    void RegisterWizardStateMachineScript(Canis::App& _app);
    void UnRegisterWizardStateMachineScript(Canis::App& _app);
}
