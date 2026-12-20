#ifndef _INCLUDE_CS2MENUS_MENUS_CLIENT_H_
#define _INCLUDE_CS2MENUS_MENUS_CLIENT_H_

#include "interfaces/cs2menus/ics2menus.h"

#include "interfaces/interface_bridge.h"

#include <algorithm>
#include <vector>

// A consumer plugin's link to mm-cs2menus.
// Tracks the menus it shows per slot, so they are cancelled when this plugin unloads. Game thread only.
class CS2MenusClient
{
public:
	CS2MenusClient() : m_menus(CS2MENUS_INTERFACE) {}

	// Call from AllPluginsLoaded, OnPluginLoad and OnPluginUnload.
	mmu::BridgeChange Refresh()
	{
		mmu::BridgeChange change = m_menus.Refresh();
		if (change == mmu::BridgeChange::Unloaded)
		{
			// Handles belonged to the unloaded instance.
			ClearHandles();
		}
		return change;
	}

	// Call from Unload(). Ends displays with our menu on screen; ones only in another plugin's history mm-cs2menus drops.
	void Shutdown()
	{
		// meta clear unloads plugins without firing OnPluginUnload, so the cached pointer can already be a freed library.
		if (m_menus.Revalidate())
		{
			for (int i = 0; i < MAXPLAYERS; i++)
			{
				HideNotice(i);
				// Ends the display and its whole history, whose end callbacks forget each menu.
				if (Owns(i, m_menus->GetActiveMenu(i)))
				{
					m_menus->CancelMenu(i);
				}
			}
		}
		m_menus.Shutdown();
		ClearHandles();
	}

	bool Available() const
	{
		return m_menus.Available();
	}

	// Asks Metamod again. In Unload before using the pointer: meta clear can have unloaded mm-cs2menus first, unannounced.
	bool Revalidate()
	{
		return m_menus.Revalidate();
	}

	// Null when unloaded, check Available() first.
	ICS2Menus *operator->() const
	{
		return m_menus.Get();
	}

	ICS2Menus *Get() const
	{
		return m_menus.Get();
	}

	explicit operator bool() const
	{
		return m_menus.Available();
	}

	// ICS2Menus::Show, remembering the menu until its end. `slot` must be in 0..MAXPLAYERS-1.
	MenuHandle Show(int slot, MenuSpec spec, MenuShow how = MenuShow::Display)
	{
		if (!m_menus)
		{
			return kInvalidMenuHandle;
		}
		Track(spec);
		// Not in a Show from an end callback inside another Show, whose record it would lose.
		if (m_showing++ == 0)
		{
			m_endedUntracked.clear();
		}
		const MenuHandle menu = m_menus->Show(slot, spec, how);
		m_showing--;
		// Another menu's end callback can end this one before Show returns.
		const bool ended = std::find(m_endedUntracked.begin(), m_endedUntracked.end(), menu) != m_endedUntracked.end();
		if (menu != kInvalidMenuHandle && !ended)
		{
			m_live[slot].push_back(menu);
		}
		return menu;
	}

	// ICS2Menus::Update, only on a menu of ours. The spec's onEnd replaces the one Show wrapped, so it is wrapped again.
	bool Update(MenuHandle menu, MenuSpec spec)
	{
		const bool ours = std::any_of(std::begin(m_live), std::end(m_live), [menu](const std::vector<MenuHandle> &live)
									  { return std::find(live.begin(), live.end(), menu) != live.end(); });
		if (!m_menus || !ours)
		{
			return false;
		}
		Track(spec);
		return m_menus->Update(menu, spec);
	}

	// One of ours on screen or in the slot's history.
	bool Owns(int slot, MenuHandle menu) const
	{
		return mmu::ValidSlot(slot) && std::find(m_live[slot].begin(), m_live[slot].end(), menu) != m_live[slot].end();
	}

	// Shutdown hides it.
	bool ShowNotice(int slot, const char *title, const char *text, const char *hint, float seconds, MenuNoticeFn onMouse1)
	{
		return m_menus && m_menus->ShowNotice(slot, title, text, hint, seconds, std::move(onMouse1));
	}

	// Only ours, plugins share a slot's one notice.
	void HideNotice(int slot)
	{
		if (m_menus)
		{
			m_menus->HideNotice(slot);
		}
	}

private:
	// The menu is forgotten at its end, before the plugin's onEnd runs.
	void Track(MenuSpec &spec)
	{
		spec.onEnd = [this, onEnd = std::move(spec.onEnd)](MenuHandle ended, int s, MenuEndReason reason)
		{
			Forget(s, ended);
			if (onEnd)
			{
				onEnd(ended, s, reason);
			}
		};
	}

	void Forget(int slot, MenuHandle menu)
	{
		if (!mmu::ValidSlot(slot))
		{
			return;
		}
		std::vector<MenuHandle> &live = m_live[slot];
		const auto at = std::find(live.begin(), live.end(), menu);
		if (at == live.end())
		{
			if (m_showing > 0)
			{
				m_endedUntracked.push_back(menu);
			}
			return;
		}
		live.erase(at);
	}

	void ClearHandles()
	{
		for (std::vector<MenuHandle> &live : m_live)
		{
			live.clear();
		}
	}

	mmu::InterfaceBridge<ICS2Menus> m_menus;
	// Menus of ours that are on screen or in a slot's history.
	std::vector<MenuHandle> m_live[MAXPLAYERS];
	// Ended before Show put them in m_live, see Show.
	std::vector<MenuHandle> m_endedUntracked;
	int m_showing = 0;
};

#endif // _INCLUDE_CS2MENUS_MENUS_CLIENT_H_
