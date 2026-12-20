#ifndef _INCLUDE_ICS2RTV_H_
#define _INCLUDE_ICS2RTV_H_

#include <ISmmPlugin.h>

#include <cstdint>
#include <functional>

// Other Metamod plugins can acquire this interface via:
//   ICS2RTV *rtv = (ICS2RTV *)g_SMAPI->MetaFactory(
//       CS2RTV_INTERFACE, nullptr, nullptr);
#define CS2RTV_INTERFACE "ICS2RTV004"

// Workshop id, or a stock map's name.
using RTVMapPickFn = std::function<void(int slot, const char *map)>;

// Public interface for CS2RockTheVote.
// Provides vote/map-change status and access to the loaded map list.
// CancelVote, ShowMapMenu, CloseMapMenus and ReloadMaps change state, the rest only read it.
//
// const char* returns point at cs2rockthevote's internal storage and are valid
// until the map list next changes: a map load, a reload, a CS2KZ API pool refresh (which can land at any time)
// or a nomination that adds an off-list map. Copy the string to keep it past the current call.
// They are never null for valid indices, invalid indices return "".
class ICS2RTV
{
public:
	// Vote status

	// True while a map vote (RTV or end-of-map) is in progress.
	virtual bool IsVoteActive() = 0;

	// True if the current (or most recent) vote was triggered by !rtv, as opposed to an end-of-map / nextmap vote.
	// Only meaningful when a vote is active or a change is scheduled.
	virtual bool IsRTVVote() = 0;

	// True once a winning map has been chosen and a changelevel is pending.
	virtual bool IsMapChangeScheduled() = 0;

	// RTV tally (the !rtv count accumulated before a vote actually starts)

	// Number of players who have typed !rtv this map and still count, which spectators don't with IncludeSpectator 0.
	virtual int GetRTVVoteCount() = 0;

	// Number of !rtv votes required to trigger the vote, based on the current eligible player count and the configured ratio.
	virtual int GetRTVVotesNeeded() = 0;

	// True if the player in the given slot has already typed !rtv, whether or not GetRTVVoteCount counts it.
	virtual bool HasPlayerRockedVote(int slot) = 0;

	// Map list

	// Number of maps in the loaded map list.
	virtual int GetMapCount() = 0;

	// Clean map name for `index` (the changelevel name, e.g. "de_dust2").
	// An off-list workshop map may be its Steam title, with " (<id>)" on a clash: change to those by GetMapWorkshopId.
	virtual const char *GetMapName(int index) = 0;

	// Player-facing display label for `index` (e.g. "kz_grotto (T3, Linear)").
	virtual const char *GetMapDisplayName(int index) = 0;

	// Workshop ID for `index`, or "" if the map is not a workshop map.
	virtual const char *GetMapWorkshopId(int index) = 0;

	// Clean name of the map currently running.
	virtual const char *GetCurrentMap() = 0;

	// The label !nominate shows for `index`, plain text with the KZ tiers. Valid until the next call.
	// Was (int, bool): old callers still pass the bool, which is ignored.
	virtual const char *GetMapMenuLabel(int index) = 0;

	// Cancels a running vote or a scheduled map change, for a caller whose own map change outranks it.
	// The map keeps running and players are told. Does nothing when neither is under way.
	virtual void CancelVote() = 0;

	// !nominate's map list. False without mm-cs2menus or maps. Call CloseMapMenus from your Unload().
	virtual bool ShowMapMenu(PluginId owner, int slot, const char *title, bool push, RTVMapPickFn onPick) = 0;
	// A menu still open then picks nothing.
	virtual void CloseMapMenus(PluginId owner) = 0;

	// As mm_reloadmaps, which cancels a running vote unless the list is the CS2KZ API pool.
	virtual void ReloadMaps() = 0;
	// Seconds, 0 or less for no download.
	virtual int GetWorkshopDownloadTimeout() = 0;
};

#endif // _INCLUDE_ICS2RTV_H_
