#ifndef _INCLUDE_MMU_ENTITY_CBASEENTITY_H_
#define _INCLUDE_MMU_ENTITY_CBASEENTITY_H_

#include "sdk/schema.h"
#include <entity2/entityinstance.h>

// CBaseEntity : CEntityInstance
// Only fields consumers actually need. Unused fields never resolve (lazy per-field lookup).
class CBaseEntity : public CEntityInstance
{
public:
	DECLARE_SCHEMA_CLASS(CBaseEntity)

	SCHEMA_FIELD(int, m_iTeamNum)
	SCHEMA_FIELD(int, m_iHealth)
	SCHEMA_FIELD(uint8_t, m_lifeState)
	SCHEMA_FIELD(uint32_t, m_fFlags)
};

#endif // _INCLUDE_MMU_ENTITY_CBASEENTITY_H_
