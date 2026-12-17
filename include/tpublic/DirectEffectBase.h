#pragma once

#include "CombatEvent.h"
#include "DirectEffect.h"
#include "IReader.h"
#include "IWriter.h"
#include "Requirement.h"
#include "SourceNode.h"

namespace tpublic
{

	namespace Components
	{
		struct CombatPublic;
		struct CombatPrivate;
	}

	namespace Data
	{
		struct Ability;
		struct Item;
	}

	class AbilityModifierList;
	class EntityInstance;
	class IAuraEventQueue;
	class IEventQueue;
	class IResourceChangeQueue;
	class IWorldView;
	class Manifest;
	class SourceEntityInstance;
	class UIntRange;

	struct ItemInstanceReference;
	struct Vec2;

	class DirectEffectBase
	{
	public:
		DirectEffectBase()
		{

		}

		virtual 
		~DirectEffectBase()
		{

		}

		struct Result
		{
			CombatEvent::Id		m_updatedEventId = CombatEvent::INVALID_ID;
			bool				m_generateImmediateCombatLogEvent = false;
			bool				m_despawnSource = false;
			uint8_t				m_combatEventEffectFlags = 0;	// CombatEventEffect::Flag
		};

		bool
		FromSourceBase(
			const SourceNode*											aSource)
		{
			if(aSource->m_name == "flags")
			{
				aSource->GetArray()->ForEachChild([&](
					const SourceNode* aArrayItem)
				{
					uint32_t flag = DirectEffect::StringToFlag(aArrayItem->GetIdentifier());
					TP_VERIFY(flag != 0, aArrayItem->m_debugInfo, "'%s' is not a valid effect flag.", aArrayItem->m_name.c_str());
					m_flags |= flag;
				});
				return true;
			}
			else if(aSource->m_name == "probability")
			{
				m_probability = aSource->GetUInt32();
				return true;
			}
			else if(aSource->m_tag == "requirement")
			{
				m_requirements.push_back(Requirement(aSource));
				return true;
			}
			else if (aSource->m_name == "must_have_ability_modifier")
			{
				m_mustHaveAbilityModifierIds.push_back(aSource->GetId(DataType::ID_ABILITY_MODIFIER));
				return true;
			}
			else if (aSource->m_name == "must_have_ability_modifiers")
			{
				aSource->GetIdArray(DataType::ID_ABILITY_MODIFIER, m_mustHaveAbilityModifierIds);
				return true;
			}
			else if (aSource->m_name == "must_not_have_ability_modifiers")
			{
				aSource->GetIdArray(DataType::ID_ABILITY_MODIFIER, m_mustNotHaveAbilityModifierIds);
				return true;
			}

			return false;
		}

		void	
		ToStreamBase(	
			IWriter*													aStream) const 
		{
			aStream->WriteUInt(m_flags);
			aStream->WriteUInt(m_probability);
			aStream->WriteUInts(m_mustNotHaveAbilityModifierIds);
			aStream->WriteObjects(m_requirements);
			aStream->WriteUInts(m_mustHaveAbilityModifierIds);
		}
		
		bool	
		FromStreamBase(
			IReader*													aStream) 
		{
			if (!aStream->ReadUInt(m_flags))
				return false;
			if (!aStream->ReadUInt(m_probability))
				return false;
			if (!aStream->ReadUInts(m_mustNotHaveAbilityModifierIds))
				return false;
			if(!aStream->ReadObjects(m_requirements))
				return false;
			if (!aStream->ReadUInts(m_mustHaveAbilityModifierIds))
				return false;

			return true;
		}

		// Virtual methods
		virtual void			FromSource(
									const SourceNode*					/*aSource*/) { assert(false); }
		virtual void			ToStream(
									IWriter*							/*aStream*/) const { assert(false); }
		virtual bool			FromStream(
									IReader*							/*aStream*/) { assert(false); return true; }
		virtual void			Validate(
									const DataErrorHandling::DebugInfo&	/*aDebugInfo*/,
									const Manifest*						/*aManifest*/,
									const Data::Ability*				/*aAbility*/) const { }
		virtual Result			Resolve(
									int32_t								/*aTick*/,
									std::mt19937&						/*aRandom*/,
									const Manifest*						/*aManifest*/,
									CombatEvent::Id						/*aId*/,
									uint32_t							/*aAbilityId*/,
									const SourceEntityInstance&			/*aSourceEntityInstance*/,
									EntityInstance*						/*aSource*/,
									EntityInstance*						/*aTarget*/,
									const Vec2&							/*aAOETarget*/,
									const ItemInstanceReference&		/*aItem*/,
									IResourceChangeQueue*				/*aCombatResultQueue*/,
									IAuraEventQueue*					/*aAuraEventQueue*/,
									IEventQueue*						/*aEventQueue*/,
									const IWorldView*					/*aWorldView*/,
									bool								/*aOffHand*/) { return Result(); }
		virtual bool			CalculateToolTipDamage(
									const Manifest*						/*aManifest*/,
									const EntityInstance*				/*aEntityInstance*/,
									const AbilityModifierList*			/*aAbilityModifierList*/,
									uint32_t							/*aAbilityId*/,
									const IWorldView*					/*aWorldView*/,
									UIntRange&							/*aOutDamage*/,
									DirectEffect::DamageType&			/*aOutDamageType*/) const { return false; }
		virtual bool			CalculateToolTipHeal(
									const Manifest*						/*aManifest*/,
									const EntityInstance*				/*aEntityInstance*/,
									const AbilityModifierList*			/*aAbilityModifierList*/,
									uint32_t							/*aAbilityId*/,
									const IWorldView*					/*aWorldView*/,
									UIntRange&							/*aOutHeal*/) const { return false; }
		virtual uint32_t		GetToolTipItemId(
									const Manifest*						/*aManifest*/) const { return 0; }
		virtual void			PostProcessOnUseItem(
									Data::Item*							/*aItem*/) const { }

		// Public data
		uint32_t					m_flags = 0;		
		std::vector<Requirement>	m_requirements;
		std::vector<uint32_t>		m_mustHaveAbilityModifierIds;
		std::vector<uint32_t>		m_mustNotHaveAbilityModifierIds;
		uint32_t					m_probability = 0;
	};

}