// A menu is a description, MenuSpec, shown with Show and brought up to date with Update. cs2menus keeps it from then on:
// its handle is valid while the display that shows it (or holds it in its history) lasts, and it is freed when that ends.

#ifndef _INCLUDE_ICS2MENUS_H_
#define _INCLUDE_ICS2MENUS_H_

#include <ISmmPlugin.h>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#define CS2MENUS_INTERFACE "ICS2Menus010"

extern PluginId g_PLID;

using MenuHandle = uint32_t;
static constexpr MenuHandle kInvalidMenuHandle = 0;

// ================================ Look ================================

enum class MenuLayout : int
{
	List,     // a row per item; with columns, cells under headings
	Grid,     // image tiles, sections as tabs
	Showcase, // buttons in three columns, the menu's image and info card beside them
	Studio,   // Showcase docked at the screen's edge, the rest of the screen the 3D preview the plugin puts there
	Columns,  // a column of tiles per section, each scrolling on its own, no pages; the first 4 sections, 16 tiles each
};

enum class MenuTileSize : int
{
	Small,  // 6 x 4
	Medium, // 4 x 3
	Large,  // 3 x 2
	Cards,  // 3 x 1
};

// Text color by meaning. Text carries no color codes: they are stripped.
enum class MenuTone : uint8_t
{
	Default,
	Muted,
	Accent,
	Ok,
	Warn,
	Bad,
	// A difficulty scale, easiest first. Distinct only in cells: elsewhere Tier2, 5, 6, 9 look like Ok, Warn, Bad, Accent.
	Tier1,
	Tier2,
	Tier3,
	Tier4,
	Tier5,
	Tier6,
	Tier7,
	Tier8,
	Tier9,
	Tier10,
};

constexpr int kMenuTeamT = 1;
constexpr int kMenuTeamCT = 2;

// ================================ Items ===============================

enum class MenuItemKind : int
{
	Button,  // picked: onSelect
	Readout, // never picked, `sub` labels `text`
	Heading, // a label over the items after it, never picked; the list and the grid draw it as a greyed row
	Input,   // the input field: `text` what was typed, `sub` the placeholder, after typing a note at its end;
			 // see BeginInput. Its click never closes the menu.
	Toggle,  // `value` 0 or 1, flipped in place: onChange
	Stepper, // `value` in [min, max] by `step`: onChange
	Choice,  // `value` an index into `options`: onChange. An option's text after "\n" is a second line.
};

// A tile's corner button, see MenuSpec::onCorner.
enum class MenuCorner : int
{
	None,
	Star,     // hollow, on hover
	StarOn,   // filled, always
	StarUndo, // hollow, always: just unstarred
	Copy,     // on hover
};

struct MenuCell
{
	std::string text; // two characters fit
	MenuTone tone = MenuTone::Default;
};

struct MenuItem
{
	// Handed back to the callbacks: the plugin's own key for the item.
	std::string id;
	std::string text;
	// Beside a list row's text, under a tile's name, a readout's label, an input's placeholder. Not shown for a value item.
	std::string sub;
	MenuTone tone = MenuTone::Default; // not in the columns
	// Consecutive items with the same section share it: a tab, a column, a heading. Empty for none.
	std::string section;
	MenuItemKind kind = MenuItemKind::Button;

	int value = 0;
	int min = 0, max = 0, step = 1;   // Stepper
	std::vector<std::string> options; // Choice

	bool disabled = false;
	bool highlight = false; // the accent, not in the list or the columns
	// The menu opens on the page of the first selected item.
	bool selected = false;
	// Studio: in the control panel beside the preview, on every page. At most 18 buttons, and 4 sections as tabs.
	// `sub` shows on a readout only.
	bool control = false;
	// Showcase and studio: of the three columns of a row. Columns: 1 half a line, 2 or more the whole line.
	int span = 1;

	// Grid, columns, showcase and studio.
	// An addon image class without "img-", e.g. "ak47". Worn skins ("_medium", "_heavy") only draw in the showcase.
	std::string image;
	std::string tint; // the image washed in one of the addon's tints
	std::string rarity;
	std::string tag; // a short badge
	std::string tagStyle;
	int teams = 0; // kMenuTeam* dots
	bool locked = false;
	MenuCorner corner = MenuCorner::None;

	// List with columns: under the headings after the first, at most 12.
	std::vector<MenuCell> cells;
	// List with columns: more than the row has room for, behind a button at its end.
	std::vector<std::string> details;
};

// ============================ Around the items ========================

struct MenuTab
{
	std::string label;
	bool selected = false;
	bool marked = false; // a dot
	bool pinned = false; // stays in the row when the tabs don't fit it
};

struct MenuChip
{
	enum class Kind : int
	{
		Filter, // with options a click lists them, `selected` the one picked or -1. Without, a toggle: 1 or 0.
		Action, // a button, or with options a list of them. Keeps nothing, `selected` 1 draws it lit.
		Note,   // takes no click: `label`, then `value`
	};

	Kind kind = Kind::Filter;
	std::string label;
	std::vector<std::string> options; // after "\n" a second line
	std::vector<MenuTone> tones;      // by option, Default past the end; only Ok, Warn and Bad show
	std::vector<std::string> images;  // by option, an icon before its text; no stickers or tints in the list
	int selected = -1;
	std::string value; // Note
};

// List: a heading over the item text, then one over `cells` of each item's cells.
struct MenuColumn
{
	std::string label;
	int cells = 0;
	int sort = 0; // an arrow: 1 up, -1 down
};

// Showcase and studio: the card for what is being edited.
struct MenuInfo
{
	std::string title; // empty hides the card
	std::string subtitle;
	std::string subtitleRarity; // a rarity token for its color, or empty
	// A 0 to 1 bar with a marker at `meter`. Below 0 hides it. Dimmed outside [rangeMin, rangeMax].
	float meter = -1.0f, rangeMin = 0.0f, rangeMax = 1.0f;
	std::vector<float> bands; // each band's upper end, ascending, at most 5, empty for one plain bar
	std::string meterLabel, meterValue;
	std::vector<std::pair<std::string, std::string>> rows; // label, value; at most 10
};

enum class MenuEndReason : int
{
	Selected,
	Exit,
	Timeout,
	Disconnect,
	Cancelled, // CancelMenu, or replaced by another display
};

struct MenuSpec
{
	std::string title;
	MenuLayout layout = MenuLayout::List;
	MenuTileSize tiles = MenuTileSize::Small; // Grid: the smallest; grows while every section fits a page

	std::vector<MenuItem> items;
	std::vector<MenuTab> tabs;       // the plugin's own, in place of the sections' tabs
	std::vector<MenuChip> chips;     // at most 6
	std::vector<MenuColumn> columns; // List, at most 6

	// The list and the grid beside the box, a showcase inside it, not the studio or the columns.
	// Worn skins not in the grid, stickers and tints not in the list.
	std::string image;
	MenuInfo info;
	// Showcase and studio: the wide button under the buttons, and the small one before it. Item ids, "" for none.
	std::string pinned;
	std::string secondary;

	// What a page without items says, nothing without a title. `emptyLoading` pulses it.
	std::string emptyTitle, emptyText;
	bool emptyLoading = false;
	// The header's chip saying which side picks go to. Empty for none. A button when onScope is set.
	std::string scope;
	int scopeTeams = 0;
	// The header's unsaved-changes mark. Close and Back ask before leaving.
	bool edited = false;

	bool keepOpen = false;   // stays up after a pick; without it the window is gone in onSelect: Push from there, a Replace is a Display
	bool closeButton = true; // the header's close
	// A sorted list or grid longer than a page gets a "Jump to" chip with its items' first letters,
	// after a prefix ending in this, e.g. '_'. A letter opens the page it starts on. Not with sections, tabs or 6 chips.
	char indexDelimiter = 0;
	float duration = 0.0f; // seconds, 0 for none; a Push or Replace onto an open display keeps its timeout

	// Every callback runs on the game thread. `item` is the index in `items`, `id` its id.
	std::function<void(MenuHandle menu, int slot, int item, const std::string &id)> onSelect;
	std::function<void(MenuHandle menu, int slot, int item, const std::string &id, int value)> onChange;
	std::function<void(MenuHandle menu, int slot, int item, const std::string &id)> onCorner;
	std::function<void(MenuHandle menu, int slot, int chip, int selected)> onChip;
	std::function<void(MenuHandle menu, int slot, int tab)> onTab;
	std::function<void(MenuHandle menu, int slot, int column)> onColumn;
	std::function<void(MenuHandle menu, int slot)> onScope;
	std::function<void(MenuHandle menu, int slot)> onRefresh; // the refresh button; usually Show(..., Replace)
	std::function<void(MenuHandle menu, int slot)> onInputClear;
	// Once per menu, when it leaves the display or the display ends. Not for history moves.
	std::function<void(MenuHandle menu, int slot, MenuEndReason reason)> onEnd;
};

enum class MenuShow : int
{
	Display, // in place of whatever the slot shows, its history ended
	Push,    // on top of the slot's current menu, Back returns to it
	Replace, // in place of the current menu, its history kept, on the player's page where it still has it,
			 // else its selected item, else the same page number
};

// False on cancel, a click off the box and a newer dialog. Not called when the display ends first.
using MenuConfirmFn = std::function<void(int slot, bool confirmed)>;
using MenuNoticeFn = std::function<void(int slot)>;
using MenuInputCancelFn = std::function<void(MenuHandle menu, int slot)>;

// ================================ API =================================
// Off the game thread Show and GetActiveMenu run, Update (true while the menu lasts) and the void calls are queued to the next frame,
// and the other bool calls are refused (false).
// Don't wait on a thread that calls this API from inside a callback: the lock is held there.

class ICS2Menus
{
public:
	// kInvalidMenuHandle when refused: bad slot, no addon on the server, the slot yielded by SetExternalBusy,
	// or the shown menu's onEnd opening a menu of its own, which stays.
	// Callable from any thread: off the game thread the handle is real but the menu shows on the next frame, or ends Cancelled.
	MenuHandle Show(int slot, const MenuSpec &spec, MenuShow how = MenuShow::Display)
	{
		return ShowFor(g_PLID, slot, spec, how);
	}

	// The whole spec in place, callbacks and onEnd included, its viewer keeping their page. `duration` is ignored.
	// False once the menu is gone. Only on your own menus: callbacks are dropped with the plugin that showed the menu.
	virtual bool Update(MenuHandle menu, const MenuSpec &spec) = 0;

	// Ends whatever display the slot has, any plugin's, history included: Cancelled.
	virtual void CancelMenu(int slot) = 0;
	// Back through the history, as the back arrow but without asking about unsaved edits. False with nowhere to go.
	virtual bool StepBack(int slot, int steps) = 0;
	// Hidden and deaf, e.g. while the player types in chat. Another menu resumes it too.
	virtual void SuspendMenu(int slot) = 0;
	virtual void ResumeMenu(int slot) = 0;
	virtual MenuHandle GetActiveMenu(int slot) = 0;

	// Another plugin's own menus own the slot's screen:
	// its menu is cancelled and Show refused until every plugin that set it cleared it or unloaded, or the player leaves.
	void SetExternalBusy(int slot, bool busy)
	{
		SetExternalBusyFor(g_PLID, slot, busy);
	}

	// Keeps 009's place for clients built with it.
	virtual void SetExternalBusy009(int slot, bool busy) = 0;

	// ---- On the slot's window, whatever menu is in it. False without one. ----

	// A short line at the screen's bottom for `seconds` (at least 0.5), in `tone` when that is Ok, Warn or Bad.
	virtual bool ShowMessage(int slot, const char *text, MenuTone tone, float seconds) = 0;

	bool ShowConfirm(int slot, const char *title, const char *body, const char *cancel, const char *confirm, bool danger, MenuConfirmFn onDone)
	{
		return ShowConfirmFor(g_PLID, slot, title, body, cancel, confirm, danger, std::move(onDone));
	}

	// The menu's input field shows `prompt` and `hint` while the plugin reads chat.
	// Ends with EndInput, else onCancel: a click in the window, the close key, another menu or BeginInput, the display's end.
	bool BeginInput(int slot, const char *prompt, const char *hint, MenuInputCancelFn onCancel)
	{
		return BeginInputFor(g_PLID, slot, prompt, hint, std::move(onCancel));
	}

	virtual void EndInput(int slot) = 0;

	// Studio: the hint pill (parts of up to 4 keys and a text), the key list behind "?", and the box swapped to the other side.
	// Without parts the pill says how to turn the view, HideHint takes it away until a part is added or it is cleared.
	// They belong to the display: kept over Push and Back until it ends. At most 5 parts and 9 rows, false past them.
	virtual bool AddHint(int slot, const char *keys, const char *text) = 0;
	virtual void ClearHint(int slot) = 0;
	virtual void HideHint(int slot) = 0;
	// A row of up to 3 keys and a text.
	virtual bool AddHelp(int slot, const char *keys, const char *text) = 0;
	virtual void ClearHelp(int slot) = 0;
	virtual void SetMirrored(int slot, bool mirrored) = 0;

	// ---- A box at the top of the screen, apart from menus. ----

	// `seconds` 0 keeps it until HideNotice. False without the notice layout. onMouse1 on a click on it, or Mouse1 with the scoreboard key held.
	bool ShowNotice(int slot, const char *title, const char *text, const char *hint, float seconds, MenuNoticeFn onMouse1)
	{
		return ShowNoticeFor(g_PLID, slot, title, text, hint, seconds, std::move(onMouse1));
	}

	// Only this plugin's.
	void HideNotice(int slot)
	{
		HideNoticeFor(g_PLID, slot);
	}

	// ---- What the inline calls above call. `owner`'s callbacks are dropped, never called, when Metamod unloads it. ----

	virtual MenuHandle ShowFor(PluginId owner, int slot, const MenuSpec &spec, MenuShow how) = 0;
	virtual bool ShowConfirmFor(PluginId owner, int slot, const char *title, const char *body, const char *cancel, const char *confirm, bool danger,
								MenuConfirmFn onDone) = 0;
	virtual bool BeginInputFor(PluginId owner, int slot, const char *prompt, const char *hint, MenuInputCancelFn onCancel) = 0;
	virtual bool ShowNoticeFor(PluginId owner, int slot, const char *title, const char *text, const char *hint, float seconds,
							   MenuNoticeFn onMouse1) = 0;
	virtual void HideNoticeFor(PluginId owner, int slot) = 0;
	virtual void SetExternalBusyFor(PluginId owner, int slot, bool busy) = 0;
};

#endif // _INCLUDE_ICS2MENUS_H_
