#include "Pcheader.h"

#include <tpublic/Components/CombatPrivate.h>
#include <tpublic/Components/CombatPublic.h>
#include <tpublic/Components/MinionPrivate.h>
#include <tpublic/Components/NPC.h>
#include <tpublic/Components/Sprite.h>

#include <tpublic/Data/Entity.h>
#include <tpublic/Data/Sprite.h>

#include <tpublic/ApplyNPCMetrics.h>
#include <tpublic/Manifest.h>
#include <tpublic/NPCMetrics.h>
#include <tpublic/SystemFactory.h>

namespace tpublic
{

	namespace
	{

		void
		_VerifySystemComponents(
			const Data::Entity*													aEntity,
			const std::vector<std::unique_ptr<SystemBase>>&						aSystems)
		{
			// The server can't register an entity with a system unless it has every component the system requires
			for(uint32_t systemId : aEntity->m_systems)
			{
				const SystemBase* system = aSystems[systemId].get();
				TP_VERIFY(system != NULL, aEntity->m_debugInfo, "'%s' has unknown system (%s).", aEntity->m_name.c_str(), System::IdToString(systemId));

				for(uint32_t requiredComponentId : system->GetRequiredComponents())
				{
					bool hasComponent = false;
					for(const std::unique_ptr<Data::Entity::ComponentEntry>& componentEntry : aEntity->m_components)
					{
						if(componentEntry->m_componentId == requiredComponentId)
						{
							hasComponent = true;
							break;
						}
					}

					TP_VERIFY(hasComponent, aEntity->m_debugInfo, "'%s' doesn't have component (%s) required by system (%s).",
						aEntity->m_name.c_str(), Component::IdToString(requiredComponentId), System::IdToString(systemId));
				}
			}
		}

		void
		_PostProcessEntity(
			const Manifest*			aManifest,
			Data::Entity*			aEntity)
		{
			const NPCMetrics& npcMetrics = *aManifest->m_npcMetrics;

			Components::CombatPublic* combatPublic = aEntity->TryGetComponent<Components::CombatPublic>();
			Components::NPC* npc = aEntity->TryGetComponent<Components::NPC>();
			Components::CombatPrivate* combatPrivate = aEntity->TryGetComponent<Components::CombatPrivate>();

			// Default NPC stats
			ApplyNPCMetrics::Process(
				&npcMetrics, 
				aEntity->m_modifiers, 
				combatPublic,
				combatPrivate,
				aEntity->TryGetComponent<Components::MinionPrivate>(),
				npc,
				false,
				false);

			// Default melee push priorities
			if(npc != NULL && npc->m_meleePushPriority == 0)
			{				
				// Use weapon damage per second to calculate melee push priorty
				npc->m_meleePushPriority = ((combatPrivate->m_weaponDamageRangeMax - combatPrivate->m_weaponDamageRangeMin) * 5) / 20;
			}

			// Glowing animations are drawn after the light map, one tile at a time (see WorldRenderer2 in the client), so they
			// must fit in a tile
			{
				const Components::Sprite* sprite = aEntity->TryGetComponent<Components::Sprite>();
				if(sprite != NULL)
				{
					for(const std::unique_ptr<Components::Sprite::Animation>& animation : sprite->m_animations)
					{
						if(!animation->m_glow)
							continue;

						for(uint32_t frameSpriteId : animation->m_frameSpriteIds)
						{
							const Data::Sprite* spriteData = aManifest->GetById<Data::Sprite>(frameSpriteId);
							TP_VERIFY(spriteData->m_width <= 16 && spriteData->m_height <= 16, aEntity->m_debugInfo, "'%s' is larger than one tile, glow is only for 1x1 sprites.", spriteData->m_name.c_str());
						}
					}
				}
			}

			// Identify NPCs with head anchor
			if(npc != NULL)
			{
				const Components::Sprite* sprite = aEntity->TryGetComponent<Components::Sprite>();
				if(sprite != NULL)
				{
					for(const std::unique_ptr<Components::Sprite::Animation>& animation : sprite->m_animations)
					{
						for(uint32_t frameSpriteId : animation->m_frameSpriteIds)
						{
							const Data::Sprite* spriteData = aManifest->GetById<Data::Sprite>(frameSpriteId);
							if(spriteData->m_info.m_headAnchor.has_value())
							{
								npc->m_hasHeadAnchor = true;
								break;
							}
						}

						if(npc->m_hasHeadAnchor)
							break;
					}
				}
			}
		}

	}

	namespace PostProcessEntities
	{

		void		
		Run(
			Manifest* aManifest)
		{
			// Systems are only created here to get their required components
			SystemBase::SystemData systemData;
			systemData.m_manifest = aManifest;
			SystemFactory systemFactory(&systemData);
			std::vector<std::unique_ptr<SystemBase>> systems;
			for(uint32_t systemId = 0; systemId < (uint32_t)System::NUM_IDS; systemId++)
				systems.push_back(std::unique_ptr<SystemBase>(systemFactory.Create(systemId)));

			aManifest->GetContainer<Data::Entity>()->ForEach([aManifest, &systems](
				Data::Entity* aEntity)
			{
				_VerifySystemComponents(aEntity, systems);
				_PostProcessEntity(aManifest, aEntity);
				return true;
			});
		}

	}

}