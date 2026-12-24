#include "Pcheader.h"

#include <cmath>

namespace tpublic
{


	namespace Haste
	{

		int32_t	
		CalculateCastTime(
			int32_t						aBaseCastTime,
			float						aHaste)
		{
			float x = aHaste / 100.0f;
			float y;

			if(x < 0.0f)
			{
				// Slowed: 20% slower takes 20% longer (same as NPC melee attacks, see Cooldowns::AddAbility). The polynomial below
				// is only fitted for positive haste.
				y = x;
			}
			else
			{
				// The polynomial peaks at about 100%, more haste than that would make it slower again
				if(x > 1.0f)
					x = 1.0f;

				y = 0.5892858f * x + 1.2857139f * x * x - 1.053f * x * x * x; // Fitted 3rd degree polynomial for smooth diminishing return after ~50%
			}

			// Round to nearest tick. Truncating would make even the smallest amount of haste worth a whole tick.
			return (int32_t)std::lround((float)aBaseCastTime * (1.0f - y));
		}

	}

}