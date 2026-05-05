#pragma once

#include <Canis/Entity.hpp>
#include <SuperPupUtilities/StateMachine.hpp>
#include <SuperPupUtilities/SimpleObjectPool.hpp>
#include <SuperPupUtilities/Vac.hpp>
#include <unordered_set>
#include <string>


namespace AICombat
{
    class MedicStateMachine;
    
        class MedIdleState : public SuperPupUtilities::State{
            public:
            static constexpr const char* Name = "MedIdleState";

            explicit MedIdleState(SuperPupUtilities::StateMachine& _stateMachine);
            void Enter() override;
            void Update(float _dt) override;

        };

        class MedRunState : public SuperPupUtilities::State
        {
            public:
            static constexpr const char* Name = "MedRunState";
            float moveSpeed = 3.0f;
            float preferredDistance = 6.0f;

            explicit MedRunState(SuperPupUtilities::StateMachine& _stateMachine);
            void Enter() override;
            void Update(float _dt) override;
        };
        class HealState : public SuperPupUtilities::State
        {
        public:
            static constexpr const char* Name = "HealState";
            float hammerRestDegrees = 140.0f;
            float hammerSwingDegrees = -120.0f;
            float castDuration = 1.2f;
            float HealTime = 0.8f;
            float attackRange = 8.0f;
            float spellHeal = 10.0f;

            explicit HealState(SuperPupUtilities::StateMachine& _stateMachine);
            void Enter() override;
            void Update(float _dt) override;
            void Exit() override;
        };
        class MedicStateMachine : public SuperPupUtilities::StateMachine
        {
            public:
                static constexpr const char* ScriptName = "AICombat::MedicStateMachine";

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
                std::string projectileCode = "assets/prefabs/laser_tag_vac.scene";
                float projectileSpeed = 10.0f;
                float projectileLifetime = 5.0f;
                float projectileHeal = 10.0f;
                float projectileHitImpulse = 0.0f;
                std::string allyTag = "";


               explicit MedicStateMachine(Canis::Entity& _entity);

               MedIdleState medidleState;
               MedRunState medchaseState;
               HealState healState;

               void Create() override;
               void Ready() override;
               void Destroy() override;
               void Update(float _dt) override; 
               

                Canis::Entity* FindLowestAlly() const;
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
                void TakeHeal(int _Heal);
                bool IsAlive() const;
                void FireProjectile();
                Canis::Entity* m_currentHealTarget = nullptr;
                static std::unordered_set<Canis::Entity*> s_targetsBeingHealed;

                float m_healAccumulator = 0.0f;

            private:
                void PlayHitSfx();
                void SpawnDeathEffect();

                int m_currentHealth = 0;
                float m_stateTime = 0.0f;
                Canis::Vector4 m_baseColor = Canis::Vector4(1.0f);
                bool m_hasBaseColor = false;
                bool m_useFirstHitSfx = true;
            };
    
    void RegisterMedicStateMachineScript(Canis::App& _app);
    void UnRegisterMedicStateMachineScript(Canis::App& _app);
}
