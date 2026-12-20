#ifndef _INCLUDE_CS2ADMIN_FORWARDS_H_
#define _INCLUDE_CS2ADMIN_FORWARDS_H_

#include <ISmmPlugin.h>

#include <functional>
#include <string>
#include <cstdint>

// Other Metamod plugins can acquire this interface via:
//   ICS2AdminForwards *fwd = (ICS2AdminForwards *)g_SMAPI->MetaFactory(
//       CS2ADMIN_FORWARDS_INTERFACE, nullptr, nullptr);
#define CS2ADMIN_FORWARDS_INTERFACE "ICS2AdminForwards005"

// Opaque handle returned by Register* calls. Pass to the matching Unregister* method to remove a callback.
// 0 is the invalid/sentinel value.
using ForwardHandle = uint32_t;
static constexpr ForwardHandle kInvalidForwardHandle = 0;

// Forward callback types.
// Returning true from blockable callbacks prevents the action.

// Ban/Unban
using OnBanPlayerFn = std::function<bool(int targetSlot, int adminSlot, int timeMinutes, const char *reason)>;
using OnUnbanPlayerFn = std::function<void(const char *authid, int adminSlot)>;
// A SteamID ban that skips OnBanPlayer, the player being offline (!addban). authid is STEAM_0:Y:Z.
using OnAddBanFn = std::function<bool(const char *authid, int adminSlot, int timeMinutes, const char *reason)>;
using OnBanIPFn = std::function<bool(const char *ip, int adminSlot, int timeMinutes, const char *reason)>;
using OnUnbanIPFn = std::function<void(const char *ip, int adminSlot)>;

// Mute/Gag/Silence. timeMinutes is 0 for permanent, -1 for a session-only block.
using OnMutePlayerFn = std::function<bool(int targetSlot, int adminSlot, int timeMinutes, const char *reason)>;
using OnGagPlayerFn = std::function<bool(int targetSlot, int adminSlot, int timeMinutes, const char *reason)>;
using OnSilencePlayerFn = std::function<bool(int targetSlot, int adminSlot, int timeMinutes, const char *reason)>;
using OnUnmutePlayerFn = std::function<void(int targetSlot, int adminSlot)>;
using OnUngagPlayerFn = std::function<void(int targetSlot, int adminSlot)>;
using OnUnsilencePlayerFn = std::function<void(int targetSlot, int adminSlot)>;

// Kick/Slay (blockable)
using OnKickPlayerFn = std::function<bool(int targetSlot, int adminSlot, const char *reason)>;
using OnSlayPlayerFn = std::function<bool(int targetSlot, int adminSlot)>;

// Map change (blockable)
using OnMapChangeFn = std::function<bool(const char *mapName, int adminSlot)>;

// Player lifecycle
using OnClientConnectedFn = std::function<void(int slot, const char *name, uint64_t steamid64, const char *ip)>;
using OnClientDisconnectFn = std::function<void(int slot)>;
using OnClientAuthorizedFn = std::function<void(int slot, const char *authid, uint64_t steamid64)>;

// Report
using OnReportPlayerFn = std::function<void(int reporterSlot, int targetSlot, const char *reason)>;

// Admin check
using OnClientPreAdminCheckFn = std::function<void(int slot)>;
// Rights assigned, or changed by !adminpass.
using OnClientPostAdminCheckFn = std::function<void(int slot)>;
// A reload applied new admin data to everyone online.
using OnAdminsReloadedFn = std::function<void()>;

class ICS2AdminForwards
{
public:
	// `owner` is your plugin's g_PLID. Returns a handle for the matching Unregister*, 0 for an empty callback.
	// Call Unregister* from your plugin's Unload(): `meta clear` unloads without telling cs2admin.
	virtual ForwardHandle RegisterOnBanPlayer(PluginId owner, OnBanPlayerFn callback) = 0;
	virtual ForwardHandle RegisterOnUnbanPlayer(PluginId owner, OnUnbanPlayerFn callback) = 0;
	virtual ForwardHandle RegisterOnMutePlayer(PluginId owner, OnMutePlayerFn callback) = 0;
	virtual ForwardHandle RegisterOnGagPlayer(PluginId owner, OnGagPlayerFn callback) = 0;
	virtual ForwardHandle RegisterOnUnmutePlayer(PluginId owner, OnUnmutePlayerFn callback) = 0;
	virtual ForwardHandle RegisterOnUngagPlayer(PluginId owner, OnUngagPlayerFn callback) = 0;
	virtual ForwardHandle RegisterOnReportPlayer(PluginId owner, OnReportPlayerFn callback) = 0;
	virtual ForwardHandle RegisterOnClientPreAdminCheck(PluginId owner, OnClientPreAdminCheckFn callback) = 0;
	virtual ForwardHandle RegisterOnKickPlayer(PluginId owner, OnKickPlayerFn callback) = 0;
	virtual ForwardHandle RegisterOnSlayPlayer(PluginId owner, OnSlayPlayerFn callback) = 0;
	virtual ForwardHandle RegisterOnSilencePlayer(PluginId owner, OnSilencePlayerFn callback) = 0;
	virtual ForwardHandle RegisterOnUnsilencePlayer(PluginId owner, OnUnsilencePlayerFn callback) = 0;
	virtual ForwardHandle RegisterOnMapChange(PluginId owner, OnMapChangeFn callback) = 0;
	virtual ForwardHandle RegisterOnClientConnected(PluginId owner, OnClientConnectedFn callback) = 0;
	virtual ForwardHandle RegisterOnClientDisconnect(PluginId owner, OnClientDisconnectFn callback) = 0;
	virtual ForwardHandle RegisterOnClientAuthorized(PluginId owner, OnClientAuthorizedFn callback) = 0;

	virtual void UnregisterOnBanPlayer(ForwardHandle handle) = 0;
	virtual void UnregisterOnUnbanPlayer(ForwardHandle handle) = 0;
	virtual void UnregisterOnMutePlayer(ForwardHandle handle) = 0;
	virtual void UnregisterOnGagPlayer(ForwardHandle handle) = 0;
	virtual void UnregisterOnUnmutePlayer(ForwardHandle handle) = 0;
	virtual void UnregisterOnUngagPlayer(ForwardHandle handle) = 0;
	virtual void UnregisterOnReportPlayer(ForwardHandle handle) = 0;
	virtual void UnregisterOnClientPreAdminCheck(ForwardHandle handle) = 0;

	virtual void UnregisterOnKickPlayer(ForwardHandle handle) = 0;
	virtual void UnregisterOnSlayPlayer(ForwardHandle handle) = 0;
	virtual void UnregisterOnSilencePlayer(ForwardHandle handle) = 0;
	virtual void UnregisterOnUnsilencePlayer(ForwardHandle handle) = 0;
	virtual void UnregisterOnMapChange(ForwardHandle handle) = 0;
	virtual void UnregisterOnClientConnected(ForwardHandle handle) = 0;
	virtual void UnregisterOnClientDisconnect(ForwardHandle handle) = 0;
	virtual void UnregisterOnClientAuthorized(ForwardHandle handle) = 0;

	virtual ForwardHandle RegisterOnAddBan(PluginId owner, OnAddBanFn callback) = 0;
	virtual ForwardHandle RegisterOnBanIP(PluginId owner, OnBanIPFn callback) = 0;
	virtual ForwardHandle RegisterOnUnbanIP(PluginId owner, OnUnbanIPFn callback) = 0;
	virtual ForwardHandle RegisterOnClientPostAdminCheck(PluginId owner, OnClientPostAdminCheckFn callback) = 0;
	virtual ForwardHandle RegisterOnAdminsReloaded(PluginId owner, OnAdminsReloadedFn callback) = 0;

	virtual void UnregisterOnAddBan(ForwardHandle handle) = 0;
	virtual void UnregisterOnBanIP(ForwardHandle handle) = 0;
	virtual void UnregisterOnUnbanIP(ForwardHandle handle) = 0;
	virtual void UnregisterOnClientPostAdminCheck(ForwardHandle handle) = 0;
	virtual void UnregisterOnAdminsReloaded(ForwardHandle handle) = 0;
};

#endif // _INCLUDE_CS2ADMIN_FORWARDS_H_
