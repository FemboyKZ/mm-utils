#ifndef _INCLUDE_MMU_NET_H_
#define _INCLUDE_MMU_NET_H_

#include "sdk/plugin_globals.h"

#include <engine2/igameeventsystem.h>
#include <networksystem/inetworkmessages.h>
#include <networksystem/inetworkserializer.h>
#include <recipientfilter.h>

// Messages to one player alone, sent the game's own way.
namespace mmu::net
{
	// `fill` gets the `Message` to fill in. False when nothing went out: no such message, or no net channel for the slot.
	template<typename Message, typename Fill>
	bool SendToSlot(int slot, NetMessageInfo_t *type, Fill fill)
	{
		if (!mmu::ValidSlot(slot) || !type || !g_pGameEventSystem || !g_pEngine || !g_pEngine->GetPlayerNetInfo(CPlayerSlot(slot)))
		{
			return false;
		}
		CNetMessage *data = type->AllocateMessage();
		if (!data)
		{
			return false;
		}
		fill(*data->ToPB<Message>());
		CReliableSingleUserRecipientFilter filter(slot);
		g_pGameEventSystem->PostEventAbstract(-1, false, &filter, type, data, 0);
		delete data;
		return true;
	}

	template<typename Message, typename Fill>
	bool SendToSlot(int slot, int id, Fill fill)
	{
		return SendToSlot<Message>(slot, g_pNetworkMessages ? g_pNetworkMessages->FindNetworkMessageById(id) : nullptr, fill);
	}

	// A sound event from an entity, heard by this player where the entity is.
	// Returns its guid, what stops it, 0 when nothing was started.
	int StartSound(int slot, int entityIndex, const char *event);
	void StopSound(int slot, int guid);
	// Text in the middle of one player's screen, the way the game prints its notices. A #token is worded by the client.
	void CenterText(int slot, const char *text);
	// A replicated convar's value as this one client is to believe it.
	// Nothing for a listen server's host, who shares the server's.
	void SendConVar(int slot, const char *name, const char *value);
	// The entity a message starts a sound from, -1 for any other message.
	int SoundSource(NetMessageInfo_t *type, const CNetMessage *data);
} // namespace mmu::net

#endif // _INCLUDE_MMU_NET_H_
