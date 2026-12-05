#include "sdk/schema.h"
#include "utils/log.h"

#include <interfaces/interfaces.h>

#include <map>
#include <set>
#include <utility>

namespace
{
	struct FieldInfo
	{
		int32_t offset;
		const CSchemaType_Atomic_CollectionOfT *collection;
	};
} // namespace

// Per class cache: fieldNameHash -> field
static std::map<uint32_t, std::map<uint32_t, FieldInfo>> g_schemaCache;

static CSchemaSystemTypeScope *ServerScope()
{
	// Null until the plugin acquires SCHEMASYSTEM_INTERFACE_VERSION in Load().
	// Nothing is cached here, so a later call still resolves once it is set.
	if (!g_pSchemaSystem)
	{
		MMU_LOG_WARN("Schema: schema system unavailable, is g_pSchemaSystem acquired in Load()?\n");
		return nullptr;
	}

	CSchemaSystemTypeScope *pScope = g_pSchemaSystem->FindTypeScopeForModule(
#ifdef _WIN32
		"server.dll"
#else
		"libserver.so"
#endif
	);

	if (!pScope)
	{
		MMU_LOG_WARN("Schema: Could not find server type scope\n");
	}
	return pScope;
}

static void InitSchemaFieldsForClass(const char *className, uint32_t classKey)
{
	CSchemaSystemTypeScope *pScope = ServerScope();
	if (!pScope)
	{
		return;
	}

	SchemaClassInfoData_t *pClassInfo = pScope->FindDeclaredClass(className).Get();
	if (!pClassInfo)
	{
		// Mark as probed with an empty entry so a missing class doesn't re-scan every call.
		g_schemaCache[classKey];
		MMU_LOG_WARN("Schema: Could not find class '%s'\n", className);
		return;
	}

	// Creating the entry (even with zero fields) marks this class as probed,
	// so a fully-resolved-but-field-absent lookup won't re-scan every call.
	auto &classMap = g_schemaCache[classKey];

	for (int i = 0; i < pClassInfo->m_nNumFields; i++)
	{
		auto &field = pClassInfo->m_pFields[i];
		const CSchemaType_Atomic_CollectionOfT *collection = nullptr;
		CSchemaType *type = field.m_pType;
		if (type && type->m_eTypeCategory == SCHEMA_TYPE_ATOMIC && type->m_eAtomicCategory == SCHEMA_ATOMIC_COLLECTION_OF_T)
		{
			collection = static_cast<CSchemaType_Atomic_CollectionOfT *>(type);
		}
		classMap[FNV1a(field.m_pName)] = {field.m_nSingleInheritanceOffset, collection};
	}
}

static const FieldInfo *FindField(const char *className, uint32_t classKey, const char *fieldName, uint32_t fieldKey)
{
	auto classIt = g_schemaCache.find(classKey);
	if (classIt == g_schemaCache.end())
	{
		InitSchemaFieldsForClass(className, classKey);
		classIt = g_schemaCache.find(classKey);
	}

	if (classIt != g_schemaCache.end())
	{
		auto fieldIt = classIt->second.find(fieldKey);
		if (fieldIt != classIt->second.end())
		{
			return &fieldIt->second;
		}
	}

	// Once per field, the accessors ask again on every call while it is unresolved.
	static std::set<std::pair<uint32_t, uint32_t>> warned;
	if (warned.insert({classKey, fieldKey}).second)
	{
		MMU_LOG_WARN("Schema: Could not find offset for %s::%s\n", className, fieldName);
	}
	return nullptr;
}

int32_t schema::ClassSize(const char *className)
{
	CSchemaSystemTypeScope *pScope = ServerScope();
	SchemaClassInfoData_t *pClassInfo = pScope ? pScope->FindDeclaredClass(className).Get() : nullptr;
	return pClassInfo ? pClassInfo->m_nSizeOf : -1;
}

int16_t schema::GetOffset(const char *className, uint32_t classKey, const char *fieldName, uint32_t fieldKey)
{
	const FieldInfo *field = FindField(className, classKey, fieldName, fieldKey);
	return field ? static_cast<int16_t>(field->offset) : 0;
}

int32_t schema::FindOffset(const char *className, uint32_t classKey, const char *fieldName, uint32_t fieldKey)
{
	const FieldInfo *field = FindField(className, classKey, fieldName, fieldKey);
	return field ? field->offset : -1;
}

const CSchemaType_Atomic_CollectionOfT *schema::GetCollectionType(const char *className, uint32_t classKey, const char *fieldName, uint32_t fieldKey)
{
	const FieldInfo *field = FindField(className, classKey, fieldName, fieldKey);
	return field ? field->collection : nullptr;
}
