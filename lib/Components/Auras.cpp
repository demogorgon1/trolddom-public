#include "../Pcheader.h"

#include <tpublic/Components/Auras.h>

#include <tpublic/Data/Aura.h>

#include <tpublic/Helpers.h>
#include <tpublic/IWorldView.h>
#include <tpublic/Manifest.h>
#include <tpublic/ToolTipMultiplier.h>

namespace tpublic::Components
{

	uint32_t			
	Auras::GetLootTableId(
		std::mt19937&								aRandom,
		const Manifest*								aManifest) const
	{
		std::vector<uint32_t> lootTableIds;
		
		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			const Data::Aura* aura = aManifest->GetById<Data::Aura>(entry->m_auraId);
			if(aura->m_lootTableId != 0)
				lootTableIds.push_back(aura->m_lootTableId);
		}

		if(lootTableIds.empty())
			return 0;

		return Helpers::RandomItem(aRandom, lootTableIds);
	}

	bool
	Auras::HasEffect(
		AuraEffect::Id								aId,
		SourceEntityInstance*						aOutSourceEntityInstance) const
	{
		int32_t latestTick = INT32_MIN;

		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			if (entry->HasEffect(aId))
			{
				if(aOutSourceEntityInstance == NULL)
					return true;

				if(entry->m_start > latestTick)
				{
					*aOutSourceEntityInstance = entry->m_sourceEntityInstance;

					latestTick = entry->m_start;
				}
			}
		}

		if(latestTick != INT32_MIN)
			return true;

		return false;
	}

	bool			
	Auras::HasAura(
		uint32_t									aAuraId) const
	{
		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			if(entry->m_auraId == aAuraId)
				return true;
		}

		return false;
	}

	bool			
	Auras::HasAuraFlags(
		const Manifest*								aManifest,
		uint32_t									aFlags) const
	{
		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			const Data::Aura* aura = aManifest->GetById<Data::Aura>(entry->m_auraId);
			if((aura->m_flags & aFlags) == aFlags)
				return true;
		}

		return false;
	}

	bool			
	Auras::HasAuraWithSource(
		uint32_t									aAuraId,
		uint32_t									aEntityInstanceId) const
	{
		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			if (entry->m_auraId == aAuraId && entry->m_sourceEntityInstance.m_entityInstanceId == aEntityInstanceId)
				return true;
		}

		return false;
	}

	Auras::Entry* 
	Auras::GetAura(
		uint32_t									aAuraId)
	{
		for (std::unique_ptr<Entry>& entry : m_entries)
		{
			if (entry->m_auraId == aAuraId)
				return entry.get();
		}

		return NULL;
	}

	const Auras::Entry* 
	Auras::GetAura(
		uint32_t									aAuraId) const
	{
		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			if (entry->m_auraId == aAuraId)
				return entry.get();
		}

		return NULL;
	}

	const Auras::Entry* 
	Auras::GetAuraWithSource(
		uint32_t									aAuraId,
		uint32_t									aEntityInstanceId) const
	{
		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			if (entry->m_auraId == aAuraId && entry->m_sourceEntityInstance.m_entityInstanceId == aEntityInstanceId)
				return entry.get();
		}

		return NULL;
	}

	MoveSpeed::Id	
	Auras::GetMoveSpeed() const
	{
		MoveSpeed::Id moveSpeed = MoveSpeed::INVALID_ID;

		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			for (const std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
			{
				MoveSpeed::Id t = effect->GetMoveSpeedModifier();
				if(t != MoveSpeed::INVALID_ID)
				{
					if(moveSpeed == MoveSpeed::INVALID_ID || t < moveSpeed)
						moveSpeed = t;
				}
			}
		}

		if(moveSpeed != MoveSpeed::INVALID_ID)
			return moveSpeed;

		return MoveSpeed::ID_NORMAL;
	}

	float			
	Auras::GetAttackHaste(
		const Manifest*								aManifest) const
	{
		float haste = 0.0f;
		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			const Data::Aura* aura = aManifest->GetById<Data::Aura>(entry->m_auraId);

			if(aura->m_statModifiers)
			{
				const std::optional<Modifier>& modifier = aura->m_statModifiers->m_modifiers[Stat::ID_ATTACK_HASTE];
				if(modifier.has_value())
					haste += modifier->m_add;
			}
		}
		return haste;
	}
	
	float			
	Auras::GetSpellHaste(
		const Manifest*								aManifest) const
	{
		float haste = 0.0f;
		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			const Data::Aura* aura = aManifest->GetById<Data::Aura>(entry->m_auraId);

			if (aura->m_statModifiers)
			{
				const std::optional<Modifier>& modifier = aura->m_statModifiers->m_modifiers[Stat::ID_SPELL_HASTE];
				if (modifier.has_value())
					haste += modifier->m_add;
			}
		}
		return haste;
	}

	int32_t
	Auras::FilterDamageInput(
		const Manifest*								aManifest,
		const IWorldView*							aWorldView,
		const EntityInstance*						aSource,
		const EntityInstance*						aTarget,
		DirectEffect::DamageType					aDamageType,
		int32_t										aDamage,
		uint32_t									aAbilityId) const
	{
		int32_t damage = aDamage;

		uint32_t sourceEntityId = aSource != NULL ? aSource->GetEntityId() : UINT32_MAX; // FIXME: a bit weird to not use 0 in this case, but it's a special case for players...

		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			for (const std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
			{
				if (effect->CheckRequirements(aManifest, aWorldView, aSource, aTarget))
					damage = effect->FilterDamageInput(aDamageType, damage, aAbilityId, sourceEntityId);
			}
		}
						
		return damage;
	}

	int32_t
	Auras::FilterDamageOutput(
		const Manifest*								aManifest,
		const IWorldView*							aWorldView,
		const EntityInstance*						aSource,
		const EntityInstance*						aTarget,
		DirectEffect::DamageType					aDamageType,
		int32_t										aDamage,
		uint32_t									aAbilityId) const
	{
		int32_t damage = aDamage;

		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			for (const std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
			{
				if (effect->CheckRequirements(aManifest, aWorldView, aSource, aTarget))
					damage = effect->FilterDamageOutput(aManifest, aSource, aTarget, aDamageType, damage, aAbilityId);
			}
		}
						
		return damage;
	}

	int32_t		
	Auras::FilterHealInput(
		const Manifest*								aManifest,
		const IWorldView*							aWorldView,
		const EntityInstance*						aSource,
		const EntityInstance*						aTarget,
		int32_t										aHeal,
		uint32_t									aAbilityId) const
	{
		int32_t heal = aHeal;

		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			for (const std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
			{
				if (effect->CheckRequirements(aManifest, aWorldView, aSource, aTarget))
					heal = effect->FilterHealInput(heal, aAbilityId);
			}
		}

		return heal;
	}


	int32_t		
	Auras::FilterHealOutput(
		const Manifest*								aManifest,
		const IWorldView*							aWorldView,
		const EntityInstance*						aSource,
		const EntityInstance*						aTarget,
		int32_t										aHeal,
		uint32_t									aAbilityId) const
	{
		int32_t heal = aHeal;

		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			for (const std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
			{
				if (effect->CheckRequirements(aManifest, aWorldView, aSource, aTarget))
					heal = effect->FilterHealOutput(heal, aAbilityId);
			}
		}

		return heal;
	}

	int32_t		
	Auras::FilterThreat(
		const Manifest*								aManifest,
		const IWorldView*							aWorldView,
		const EntityInstance*						aSource,
		const EntityInstance*						aTarget,
		int32_t										aThreat,
		uint32_t									aAbilityId) const
	{
		int32_t threat = aThreat;

		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			for (const std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
			{
				if (effect->CheckRequirements(aManifest, aWorldView, aSource, aTarget))
					threat = effect->FilterThreat(threat, aAbilityId);
			}
		}

		return threat;
	}

	bool			
	Auras::IsFilter() const
	{
		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			for (const std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
			{
				if(effect->IsFilter())
					return true;
			}
		}
		return false;
	}

	float			
	Auras::GetResourceCostMultiplier() const
	{
		float t = 1.0f;

		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			for (const std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
				t *= effect->GetResourceCostMultiplier();
		}

		return t;
	}

	void		
	Auras::OnCombatEvent(
		const Manifest*								aManifest,
		const EntityInstance*						aSource,
		const EntityInstance*						aTarget,
		tpublic::AuraEffectBase::CombatEventType	aType,
		CombatEvent::Id								aCombatEventId,
		uint8_t										aCombatEventEffectFlags,
		uint32_t									aAbilityId,
		std::mt19937*								aRandom,
		IEventQueue*								aEventQueue,
		const IWorldView*							aWorldView) const
	{
		// This is quite horrible. We pass on aEventQueue, which can potentially trigger changes in this component. Entries could be removed. 

		// This is a horrible workaround
		struct EntryEffectPair
		{
			const Entry*			m_entry = NULL;
			const AuraEffectBase*	m_effect = NULL;
		};

		static const size_t MAX_ENTRY_EFFECT_PAIRS = 256;
		size_t numEntryEffectPairs = 0;
		EntryEffectPair entryEffectPairs[MAX_ENTRY_EFFECT_PAIRS];		

		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			for (const std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
			{
				if (effect->CheckRequirements(aManifest, aWorldView, aSource, aTarget) && numEntryEffectPairs < MAX_ENTRY_EFFECT_PAIRS)
					entryEffectPairs[numEntryEffectPairs++] = { entry.get(), effect.get() };
			}
		}

		for(size_t i = 0; i < numEntryEffectPairs; i++)
		{
			const EntryEffectPair& t = entryEffectPairs[i];

			bool stillExists = false;

			for (const std::unique_ptr<Entry>& entry : m_entries)
			{
				if(entry.get() == t.m_entry)
				{
					for (const std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
					{
						if(effect.get() == t.m_effect)
						{
							stillExists = true;
							break;
						}
					}

					if (stillExists)
						break;
				}
			}

			if(stillExists)
			{
				// FIXME: might need an option to also need seq to match
				const EntityInstance* auraSourceEntityInstance = aWorldView->WorldViewSingleEntityInstance(t.m_entry->m_sourceEntityInstance.m_entityInstanceId);

				t.m_effect->OnCombatEvent(aManifest, t.m_entry->m_auraId, aType, aCombatEventId, aCombatEventEffectFlags, aAbilityId, auraSourceEntityInstance, aSource, aTarget, aRandom, aEventQueue);
			}
		}
	}
	 
	void			
	Auras::OnDamageInput(
		const Manifest*								aManifest,
		const EntityInstance*						aSource,
		const EntityInstance*						aTarget,
		DirectEffect::DamageType					aDamageType,
		int32_t										aDamage,
		CombatEvent::Id								aCombatEventId,
		IEventQueue*								aEventQueue,
		const IWorldView*							aWorldView,
		IResourceChangeQueue*						aResourceChangeQueue) const
	{
		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			for (const std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
			{
				if(effect->CheckRequirements(aManifest, aWorldView, aSource, aTarget))
					effect->OnDamageInput(aManifest, aSource, aTarget, entry->m_sourceEntityInstance, aDamageType, aDamage, aCombatEventId, aEventQueue, aWorldView, aResourceChangeQueue);
			}
		}
	}

	int32_t			
	Auras::FilterDamageInputOnUpdate(
		DirectEffect::DamageType					aDamageType,
		int32_t										aDamage,
		int32_t&									aOutAbsorbed)
	{
		int32_t damage = aDamage;
		for (std::unique_ptr<Entry>& entry : m_entries)
		{
			for (std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
				damage = effect->FilterDamageInputOnUpdate(aDamageType, damage, entry->m_charges, aOutAbsorbed);
		}

		if(damage != aDamage)
			m_seq++;

		return damage;
	}

	void			
	Auras::GetToolTipMultipliers(
		std::vector<ToolTipMultiplier>&				aOut) const
	{
		for (const std::unique_ptr<Entry>& entry : m_entries)
		{
			for (const std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
			{
				effect->ForEachToolTipMultiplier([&](
					ToolTipMultiplier& aToolTipMultiplier)
				{
					aOut.push_back(std::move(aToolTipMultiplier));
				});
			}
		}
	}

	bool			
	Auras::UpdateCastTime(
		const Manifest*								aManifest,
		uint32_t									aAbilityId,
		int32_t&									aCastTime)
	{
		bool modified = false;

		for (std::unique_ptr<Entry>& entry : m_entries)
		{
			for (std::unique_ptr<AuraEffectBase>& effect : entry->m_effects)
			{
				if (effect->UpdateCastTime(aManifest, aAbilityId, entry->m_charges, aCastTime))
					modified = true;
			}
		}

		if(modified)
			m_seq++;

		return modified;
	}

	bool		
	Auras::RemoveAura(
		uint32_t									aAuraId,
		uint32_t									aMaxRemove,
		uint32_t									aSourceEntityInstanceId)
	{
		uint32_t removed = 0;

		for(size_t i = 0; i < m_entries.size() && removed < aMaxRemove; i++)
		{
			const std::unique_ptr<Entry>& entry = m_entries[i];

			if(entry->m_auraId == aAuraId && (aSourceEntityInstanceId == 0 || entry->m_sourceEntityInstance.m_entityInstanceId == aSourceEntityInstanceId))
			{
				Helpers::RemoveCyclicFromVector(m_entries, i);
				i--;

				removed++;
			}
		}

		return removed > 0;
	}

	bool			
	Auras::ConsumeAura(
		const Manifest*								aManifest,
		uint32_t									aAuraId,
		uint32_t									aSourceEntityInstanceId)
	{
		for(size_t i = 0; i < m_entries.size(); i++)
		{
			std::unique_ptr<Entry>& entry = m_entries[i];
			if(entry->m_auraId == aAuraId && (entry->m_sourceEntityInstance.m_entityInstanceId == aSourceEntityInstanceId || aSourceEntityInstanceId == 0))
			{
				const Data::Aura* aura = aManifest->GetById<tpublic::Data::Aura>(aAuraId);
				bool shouldRemove = false;

				m_seq++;

				if(aura->m_flags & Data::Aura::FLAG_CHARGED && entry->m_charges > 0)
				{
					entry->m_charges--;

					if(entry->m_charges == 0)
						shouldRemove = true;
				}
				else
				{
					shouldRemove = true;
				}

				if(shouldRemove)
					Helpers::RemoveCyclicFromVector(m_entries, i);

				return true;
			}
		}

		return false;
	}

	bool			
	Auras::RemoveAuraByGroup(
		const Manifest*								aManifest,
		uint32_t									aAuraGroupId,
		uint32_t									aMaxRemove,
		uint32_t									aSourceEntityInstanceId)
	{
		uint32_t removed = 0;

		for (size_t i = 0; i < m_entries.size() && removed < aMaxRemove; i++)
		{
			const std::unique_ptr<Entry>& entry = m_entries[i];
			const Data::Aura* auraData = aManifest->GetById<tpublic::Data::Aura>(entry->m_auraId);

			if (auraData->m_auraGroupId == aAuraGroupId && (aSourceEntityInstanceId == 0 || entry->m_sourceEntityInstance.m_entityInstanceId == aSourceEntityInstanceId))
			{
				Helpers::RemoveCyclicFromVector(m_entries, i);
				i--;

				removed++;
			}
		}

		return removed > 0;
	}

	bool
	Auras::RemoveAurasByFlags(
		const Manifest*								aManifest,
		uint32_t									aFlags,
		uint32_t									aMaxRemove,
		uint32_t									aSourceEntityInstanceId)
	{
		uint32_t removed = 0;

		for(size_t i = 0; i < m_entries.size() && removed < aMaxRemove; i++)
		{
			const std::unique_ptr<Entry>& entry = m_entries[i];
			const Data::Aura* auraData = aManifest->GetById<tpublic::Data::Aura>(entry->m_auraId);

			if((auraData->m_flags & aFlags) == aFlags && (aSourceEntityInstanceId == 0 || entry->m_sourceEntityInstance.m_entityInstanceId == aSourceEntityInstanceId))
			{
				Helpers::RemoveCyclicFromVector(m_entries, i);
				i--;

				removed++;
			}
		}

		return removed > 0;
	}

	void			
	Auras::Reset()
	{
		m_entries.clear();
		m_seq = 0;
	}

	//------------------------------------------------------------------------

	void				
	Auras::OnLoadedFromPersistence(
		const Manifest*								aManifest) 
	{
		for(size_t i = 0; i < m_entries.size(); i++)
		{
			std::unique_ptr<Entry>& entry = m_entries[i];
			const Data::Aura* auraData = aManifest->TryGetById<tpublic::Data::Aura>(entry->m_auraId);

			if(auraData == NULL)
			{
				m_entries.erase(m_entries.begin() + i);
				i--;
			}
			else
			{
				if (auraData->m_auraEffects.size() == 0)
				{
					entry->m_noEffects = true;
				}
				else
				{
					for (const std::unique_ptr<Data::Aura::AuraEffectEntry>& effect : auraData->m_auraEffects)
						entry->m_effects.push_back(std::unique_ptr<AuraEffectBase>(effect->m_auraEffectBase->Copy()));
				}
			}			
		}

		m_seq++;
	}

}