#include "game/net.h"

#include <tier0/generichash.h>
#include <gameevents.pb.h>
#include <netmessages.pb.h>
#include <usermessages.pb.h>

#include <cstring>

namespace
{
	// What soundsystem hashes a sound event's name with, lower case.
	constexpr uint32_t kSoundEventSeed = 0x53524332;
	// Ours start far above the game's own, which count up from 1.
	int g_nextSoundGuid = 0x57530000;
} // namespace

namespace mmu::net
{
	int StartSound(int slot, int entityIndex, const char *event)
	{
		if (!mmu::ValidSlot(slot) || !event || !*event)
		{
			return 0;
		}
		const int guid = g_nextSoundGuid++;
		const bool sent = SendToSlot<CMsgSosStartSoundEvent>(slot, GE_SosStartSoundEvent,
															 [&](CMsgSosStartSoundEvent &msg)
															 {
																 msg.set_soundevent_guid(guid);
																 msg.set_soundevent_hash(
																	 MurmurHash2LowerCase(event, static_cast<int>(strlen(event)), kSoundEventSeed));
																 msg.set_source_entity_index(entityIndex);
																 msg.set_seed(guid);
															 });
		return sent ? guid : 0;
	}

	void StopSound(int slot, int guid)
	{
		SendToSlot<CMsgSosStopSoundEvent>(slot, GE_SosStopSoundEvent, [guid](CMsgSosStopSoundEvent &msg) { msg.set_soundevent_guid(guid); });
	}

	void CenterText(int slot, const char *text)
	{
		// HUD_PRINTCENTER
		constexpr int kCenter = 4;
		if (!text || !*text)
		{
			return;
		}
		SendToSlot<CUserMessageTextMsg>(slot, UM_TextMsg,
										[&](CUserMessageTextMsg &msg)
										{
											msg.set_dest(kCenter);
											msg.add_param(text);
										});
	}

	void SendConVar(int slot, const char *name, const char *value)
	{
		SendToSlot<CNETMsg_SetConVar>(slot, net_SetConVar,
									  [&](CNETMsg_SetConVar &msg)
									  {
										  CMsg_CVars_CVar *cvar = msg.mutable_convars()->add_cvars();
										  cvar->set_name(name);
										  cvar->set_value(value);
									  });
	}

	int SoundSource(NetMessageInfo_t *type, const CNetMessage *data)
	{
		if (!type || !data || type->m_MessageId != GE_SosStartSoundEvent)
		{
			return -1;
		}
		return const_cast<CNetMessage *>(data)->ToPB<CMsgSosStartSoundEvent>()->source_entity_index();
	}
} // namespace mmu::net
