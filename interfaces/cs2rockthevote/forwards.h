#ifndef _INCLUDE_CS2RTV_FORWARDS_H_
#define _INCLUDE_CS2RTV_FORWARDS_H_

#include <ISmmPlugin.h>

#include <functional>
#include <cstdint>

// Other Metamod plugins can acquire this interface via:
//   ICS2RTVForwards *fwd = (ICS2RTVForwards *)g_SMAPI->MetaFactory(
//       CS2RTV_FORWARDS_INTERFACE, nullptr, nullptr);
#define CS2RTV_FORWARDS_INTERFACE "ICS2RTVForwards002"

// Opaque handle returned by Register* calls.
// Pass to the matching Unregister* method to remove a callback.
// 0 is the invalid/sentinel value.
using RTVForwardHandle = uint32_t;
static constexpr RTVForwardHandle kInvalidRTVForwardHandle = 0;

// Forward callback types.

// Fired when a map vote is about to start, and before the match-end change that skips one.
// isRTV is true for !rtv-triggered votes,
// false for end-of-map / nextmap votes.
// Blockable: return true to prevent the vote from starting.
using OnMapVoteStartFn = std::function<bool(bool isRTV)>;

// Fired when a map vote finishes with a winning map.
// winnerMap is ICS2RTV::GetMapName's: the clean changelevel name, but maybe the Steam title of an off-list workshop map.
// Not fired when a vote ends with no result (tie/no-change).
using OnMapVoteEndFn = std::function<void(const char *winnerMap, bool isRTV)>;

// Fired when a winning map has been chosen and the changelevel is scheduled.
// delaySecs is how long until the change executes.
using OnMapChangeScheduledFn = std::function<void(const char *mapName, int delaySecs)>;

class ICS2RTVForwards
{
public:
	// `owner` is your plugin's g_PLID. Returns a handle for the matching Unregister*, 0 for an empty callback.
	// Call Unregister* from your plugin's Unload(): `meta clear` unloads without telling cs2rockthevote.
	virtual RTVForwardHandle RegisterOnMapVoteStart(PluginId owner, OnMapVoteStartFn callback) = 0;
	virtual RTVForwardHandle RegisterOnMapVoteEnd(PluginId owner, OnMapVoteEndFn callback) = 0;
	virtual RTVForwardHandle RegisterOnMapChangeScheduled(PluginId owner, OnMapChangeScheduledFn callback) = 0;

	virtual void UnregisterOnMapVoteStart(RTVForwardHandle handle) = 0;
	virtual void UnregisterOnMapVoteEnd(RTVForwardHandle handle) = 0;
	virtual void UnregisterOnMapChangeScheduled(RTVForwardHandle handle) = 0;
};

#endif // _INCLUDE_CS2RTV_FORWARDS_H_
