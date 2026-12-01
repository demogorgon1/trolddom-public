#pragma once

namespace tpublic
{
	
	namespace CombatEvent
	{

		enum Id : uint8_t
		{
			// Order is prioritized: if multiple combat events are associated with same ability, highest value takes precedence
			ID_MISS,
			ID_DODGE,
			ID_PARRY,
			ID_BLOCK,
			ID_HIT,
			ID_CRITICAL,

			NUM_IDS,

			INVALID_ID
		};

		constexpr bool 
		IsHit(
			Id			aId)
		{
			switch(aId)
			{
			case ID_HIT:
			case ID_CRITICAL:
			case ID_BLOCK:
				return true;

			default:
				return false;
			}
		}

		constexpr Id
		StringToId(
			const char*	aString)
		{
			std::string_view t(aString);
			if (t == "hit")
				return ID_HIT;
			if (t == "miss")
				return ID_MISS;
			if (t == "dodge")
				return ID_DODGE;
			if (t == "parry")
				return ID_PARRY;
			if (t == "block")
				return ID_BLOCK;
			if (t == "critical")
				return ID_CRITICAL;
			return INVALID_ID;
		}

		constexpr const char*
		IdToString(
			Id			aId)
		{
			switch(aId)
			{
			case ID_MISS:		return "miss";
			case ID_DODGE:		return "dodge";
			case ID_PARRY:		return "parry";
			case ID_BLOCK:		return "block";
			case ID_HIT:		return "hit";
			case ID_CRITICAL:	return "critical";
			default:			break;
			}
			return "";
		}

	}

	namespace CombatEventEffect
	{

		// The kinds of direct effects that caused a combat event (one event can be caused by several)
		enum Flag : uint8_t
		{
			FLAG_DIRECT_DAMAGE		= 0x01,
			FLAG_DAMAGE_OVER_TIME	= 0x02,		// Damage effects with "direct: false"
			FLAG_DIRECT_HEAL		= 0x04,
			FLAG_HEAL_OVER_TIME		= 0x08		// Heal effects with "direct: false"
		};

		constexpr uint8_t
		StringToFlag(
			const char*	aString)
		{
			std::string_view t(aString);
			if (t == "direct_damage")
				return FLAG_DIRECT_DAMAGE;
			if (t == "damage_over_time")
				return FLAG_DAMAGE_OVER_TIME;
			if (t == "direct_heal")
				return FLAG_DIRECT_HEAL;
			if (t == "heal_over_time")
				return FLAG_HEAL_OVER_TIME;
			return 0;
		}

	}

}