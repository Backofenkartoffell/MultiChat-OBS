// Multichat Dockmanager: merkt sich mehrere Anordnungen der Docks von OBS (Lage, Groesse, sichtbar oder nicht,
// abgekoppelte Fenster) und schaltet zwischen ihnen um. Eigenes Menue oben in OBS.
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Wird von plugin.cpp eingebunden. Auch hier werden alle Funktionen von Qt und OBS erst zur Laufzeit gesucht.
#pragma once
#include <string>
#include <vector>

namespace dockmanager {

#define QTW L"Qt6Widgets.dll"
#define QTG L"Qt6Gui.dll"
#define QTC L"Qt6Core.dll"

// QString und QByteArray von Qt 6: { d, ptr, size }
struct Raw {
	void *d;
	void *ptr;
	ptrdiff_t size;
};

struct View { // QAnyStringView auf UTF-8
	const void *ptr;
	size_t size;
};

// QtPrivate::QSlotObjectBase
struct Slot {
	int ref;
	void (*impl)(int which, Slot *self, void *receiver, void **args, bool *ret);
};

struct Functions {
	bool ok = true;
	template<typename T> void get(T &to, const wchar_t *dll, const char *name)
	{
		to = find<T>(dll, name);
		if (!to && ok) {
			ok = false;
			log((std::string("Dockmanager nicht moeglich, es fehlt ") + name).c_str());
		}
	}

	void *(*window)();
	char *(*config_path)(void *, const char *);
	int (*mkdirs)(const char *);
	void (*bfree)(void *);
	void *(*data_create)();
	void *(*data_load)(const char *, const char *);
	bool (*data_save)(void *, const char *, const char *, const char *);
	void (*data_release)(void *);
	void (*set_string)(void *, const char *, const char *);
	const char *(*get_string)(void *, const char *);
	void (*set_bool)(void *, const char *, bool);
	bool (*get_bool)(void *, const char *);
	void (*set_array)(void *, const char *, void *);
	void *(*get_array)(void *, const char *);
	void *(*array_create)();
	void (*array_push)(void *, void *);
	size_t (*array_count)(void *);
	void *(*array_item)(void *, size_t);
	void (*array_release)(void *);

	Raw *(*from_utf8)(Raw *, const char *, ptrdiff_t);
	void (*free_string)(Raw *);
	void (*free_bytes)(Raw *);
	void **(*connect)(void **, const void *, void **, const void *, void **, Slot *, int, const int *, const void *);
	void (*free_connection)(void **);
	void (*delete_later)(void *);
	void *(*find_child)(const void *, const View *, const void *, int);

	void *(*menu_bar)(void *);
	void *(*bar_menu)(void *, const Raw *);
	void *(*sub_menu)(void *, const Raw *);
	void *(*add_action)(void *, const Raw *);
	void *(*separator)(void *);
	void (*clear)(void *);
	void (*checkable)(void *, bool);
	void (*set_checked)(void *, bool);
	bool (*is_checked)(void *);
	void (*enable)(void *, bool);
	void *triggered, *about_to_show;
	const void *menu_meta, *action_meta;

	void (*save_state)(void *, Raw *, int);
	bool (*restore_state)(void *, const Raw *, int);
	void (*save_geometry)(void *, Raw *);
	bool (*restore_geometry)(void *, const Raw *);
	Raw *(*ask_text)(Raw *, void *, const Raw *, const Raw *, int, const Raw *, bool *, int, int);
	int (*question)(void *, const Raw *, const Raw *, int, int);
	int (*warning)(void *, const Raw *, const Raw *, int, int);

	void load()
	{
		const wchar_t *obs = L"obs.dll";
		get(window, L"obs-frontend-api.dll", "obs_frontend_get_main_window");
		get(config_path, obs, "obs_module_get_config_path");
		get(mkdirs, obs, "os_mkdirs");
		get(bfree, obs, "bfree");
		get(data_create, obs, "obs_data_create");
		get(data_load, obs, "obs_data_create_from_json_file_safe");
		get(data_save, obs, "obs_data_save_json_safe");
		get(data_release, obs, "obs_data_release");
		get(set_string, obs, "obs_data_set_string");
		get(get_string, obs, "obs_data_get_string");
		get(set_bool, obs, "obs_data_set_bool");
		get(get_bool, obs, "obs_data_get_bool");
		get(set_array, obs, "obs_data_set_array");
		get(get_array, obs, "obs_data_get_array");
		get(array_create, obs, "obs_data_array_create");
		get(array_push, obs, "obs_data_array_push_back");
		get(array_count, obs, "obs_data_array_count");
		get(array_item, obs, "obs_data_array_item");
		get(array_release, obs, "obs_data_array_release");

		get(from_utf8, QTC, "?fromUtf8@QString@@SA?AV1@PEBD_J@Z");
		get(free_string, QTC, "??1QString@@QEAA@XZ");
		get(free_bytes, QTC, "??1QByteArray@@QEAA@XZ");
		get(connect, QTC,
		    "?connectImpl@QObject@@CA?AVConnection@QMetaObject@@PEBV1@PEAPEAX01PEAVQSlotObjectBase@QtPrivate@@W4ConnectionType@Qt@@PEBHPEBU3@@Z");
		get(free_connection, QTC, "??1Connection@QMetaObject@@QEAA@XZ");
		get(delete_later, QTC, "?deleteLater@QObject@@QEAAXXZ");
		get(find_child, QTC,
		    "?qt_qFindChild_helper@@YAPEAVQObject@@PEBV1@VQAnyStringView@@AEBUQMetaObject@@V?$QFlags@W4FindChildOption@Qt@@@@@Z");

		get(menu_bar, QTW, "?menuBar@QMainWindow@@QEBAPEAVQMenuBar@@XZ");
		get(bar_menu, QTW, "?addMenu@QMenuBar@@QEAAPEAVQMenu@@AEBVQString@@@Z");
		get(sub_menu, QTW, "?addMenu@QMenu@@QEAAPEAV1@AEBVQString@@@Z");
		get(add_action, QTW, "?addAction@QWidget@@QEAAPEAVQAction@@AEBVQString@@@Z");
		get(separator, QTW, "?addSeparator@QMenu@@QEAAPEAVQAction@@XZ");
		get(clear, QTW, "?clear@QMenu@@QEAAXXZ");
		get(checkable, QTG, "?setCheckable@QAction@@QEAAX_N@Z");
		get(set_checked, QTG, "?setChecked@QAction@@QEAAX_N@Z");
		get(is_checked, QTG, "?isChecked@QAction@@QEBA_NXZ");
		get(enable, QTG, "?setEnabled@QAction@@QEAAX_N@Z");
		get(triggered, QTW, "?triggered@QMenu@@QEAAXPEAVQAction@@@Z");
		get(about_to_show, QTW, "?aboutToShow@QMenu@@QEAAXXZ");
		get(menu_meta, QTW, "?staticMetaObject@QMenu@@2UQMetaObject@@B");
		get(action_meta, QTG, "?staticMetaObject@QAction@@2UQMetaObject@@B");

		get(save_state, QTW, "?saveState@QMainWindow@@QEBA?AVQByteArray@@H@Z");
		get(restore_state, QTW, "?restoreState@QMainWindow@@QEAA_NAEBVQByteArray@@H@Z");
		get(save_geometry, QTW, "?saveGeometry@QWidget@@QEBA?AVQByteArray@@XZ");
		get(restore_geometry, QTW, "?restoreGeometry@QWidget@@QEAA_NAEBVQByteArray@@@Z");
		get(ask_text, QTW,
		    "?getText@QInputDialog@@SA?AVQString@@PEAVQWidget@@AEBV2@1W4EchoMode@QLineEdit@@1PEA_NV?$QFlags@W4WindowType@Qt@@@@V?$QFlags@W4InputMethodHint@Qt@@@@@Z");
		get(question, QTW,
		    "?question@QMessageBox@@SA?AW4StandardButton@1@PEAVQWidget@@AEBVQString@@1V?$QFlags@W4StandardButton@QMessageBox@@@@W421@@Z");
		get(warning, QTW,
		    "?warning@QMessageBox@@SA?AW4StandardButton@1@PEAVQWidget@@AEBVQString@@1V?$QFlags@W4StandardButton@QMessageBox@@@@W421@@Z");
	}
};
static Functions q;

class Text { // QString aus UTF-8
public:
	Raw raw;
	Text(const std::string &s) { q.from_utf8(&raw, s.data(), (ptrdiff_t)s.size()); }
	~Text() { q.free_string(&raw); }
	Text(const Text &) = delete;
	operator const Raw *() const { return &raw; }
};

struct Layout {
	std::string name, state, window; // state: Docks, window: Groesse und Lage des OBS-Fensters
	bool tall = false;               // Docks > "Docks in voller Hoehe"
};

enum Job { LOAD, SAVE_AS, UPDATE, RENAME, REMOVE, BACK };
struct Entry {
	void *action;
	Job job;
	std::string name;
};

static const char *TITLE = "Multichat Dockmanager";
static std::vector<Layout> layouts;
static std::vector<Entry> entries;
static std::vector<void *> submenus;
static std::string active, file;
static Layout before; // Anordnung vor dem letzten Wechsel
static std::string before_active;
static void *menu;
static bool german;

static std::string say(const char *de, const char *en, const std::string &name = "")
{
	std::string s = german ? de : en;
	size_t at = s.find("%1");
	return at == std::string::npos ? s : s.replace(at, 2, name);
}

static std::string hex(const std::string &s)
{
	static const char *digits = "0123456789abcdef";
	std::string out;
	for (unsigned char c : s) {
		out += digits[c >> 4];
		out += digits[c & 15];
	}
	return out;
}

static std::string unhex(const char *s)
{
	std::string out;
	unsigned value;
	for (; s[0] && s[1] && sscanf_s(s, "%2x", &value) == 1; s += 2)
		out += (char)value;
	return out;
}

static Layout *by_name(const std::string &name)
{
	for (Layout &l : layouts)
		if (l.name == name)
			return &l;
	return nullptr;
}

/* ---------- Datei ---------- */

static void read_file()
{
	char *path = q.config_path(module_ptr, "dock-layouts.json");
	if (!path)
		return;
	file = path;
	q.bfree(path);
	void *data = q.data_load(file.c_str(), "bak");
	if (!data)
		return;
	active = q.get_string(data, "active");
	void *list = q.get_array(data, "layouts");
	for (size_t i = 0, n = list ? q.array_count(list) : 0; i < n; i++) {
		void *item = q.array_item(list, i);
		Layout l;
		l.name = q.get_string(item, "name");
		l.state = unhex(q.get_string(item, "docks"));
		l.window = unhex(q.get_string(item, "window"));
		l.tall = q.get_bool(item, "tall");
		q.data_release(item);
		if (!l.name.empty() && !l.state.empty() && !by_name(l.name))
			layouts.push_back(l);
	}
	if (list)
		q.array_release(list);
	q.data_release(data);
	if (!by_name(active))
		active.clear();
}

static void write_file()
{
	void *data = q.data_create(), *list = q.array_create();
	for (const Layout &l : layouts) {
		void *item = q.data_create();
		q.set_string(item, "name", l.name.c_str());
		q.set_string(item, "docks", hex(l.state).c_str());
		q.set_string(item, "window", hex(l.window).c_str());
		q.set_bool(item, "tall", l.tall);
		q.array_push(list, item);
		q.data_release(item);
	}
	q.set_array(data, "layouts", list);
	q.set_string(data, "active", active.c_str());
	q.mkdirs(file.substr(0, file.find_last_of("/\\")).c_str());
	bool ok = !file.empty() && q.data_save(data, file.c_str(), "tmp", "bak");
	q.array_release(list);
	q.data_release(data);
	if (!ok) {
		log("Dockmanager: Speichern fehlgeschlagen");
		q.warning(q.window(), Text(TITLE),
			  Text(say("Das Layout konnte nicht gespeichert werden.", "The layout could not be saved.")), 0x400, 0);
	}
}

/* ---------- Anordnung lesen und setzen ---------- */

static std::string take(Raw &bytes)
{
	std::string s(static_cast<const char *>(bytes.ptr), bytes.size);
	q.free_bytes(&bytes);
	return s;
}

static void *tall_action()
{
	View name = {"sideDocks", 9};
	return q.find_child(q.window(), &name, q.action_meta, 1);
}

static std::string window_now()
{
	Raw bytes;
	q.save_geometry(q.window(), &bytes);
	return take(bytes);
}

static Layout now()
{
	Layout l;
	Raw bytes;
	q.save_state(q.window(), &bytes, 0);
	l.state = take(bytes);
	l.window = window_now();
	void *tall = tall_action();
	l.tall = tall && q.is_checked(tall);
	return l;
}

static std::string again;

static void CALLBACK set_again(HWND, UINT, UINT_PTR timer, DWORD)
{
	KillTimer(nullptr, timer);
	Raw s = {nullptr, (void *)again.data(), (ptrdiff_t)again.size()};
	q.restore_state(q.window(), &s, 0);
}

static bool apply(const Layout &l)
{
	void *main = q.window(), *tall = tall_action();
	if (tall && q.is_checked(tall) != l.tall)
		q.set_checked(tall, l.tall); // OBS stellt die Ecken um und merkt es sich
	// Die Groessen der Docks stimmen nur, wenn auch das Fenster so gross ist wie beim Speichern.
	if (!l.window.empty() && l.window != window_now()) {
		Raw w = {nullptr, (void *)l.window.data(), (ptrdiff_t)l.window.size()};
		q.restore_geometry(main, &w);
		// Qt aendert die Groesse des Fensters erst gleich, bis dahin rechnet es die Docks noch mit der alten aus.
		again = l.state;
		SetTimer(nullptr, 0, 150, set_again);
	}
	Raw s = {nullptr, (void *)l.state.data(), (ptrdiff_t)l.state.size()};
	return q.restore_state(main, &s, 0);
}

/* ---------- Menue ---------- */

static bool confirm(const std::string &text)
{
	return q.question(q.window(), Text(TITLE), Text(text), 0x4000 | 0x10000, 0x10000) == 0x4000; // Ja, Nein
}

// Fragt nach einem Namen. false bei Abbruch.
static bool ask_name(const std::string &label, std::string &name)
{
	bool ok = false;
	Raw answer;
	q.ask_text(&answer, q.window(), Text(TITLE), Text(label), 0, Text(name), &ok, 0, 0);
	std::wstring w(static_cast<const wchar_t *>(answer.ptr), answer.size);
	q.free_string(&answer);
	size_t from = w.find_first_not_of(L" \t"), to = w.find_last_not_of(L" \t");
	if (!ok || from == std::wstring::npos)
		return false;
	w = w.substr(from, to - from + 1);
	int size = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
	name.resize(size);
	WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &name[0], size, nullptr, nullptr);
	return true;
}

static void store(const std::string &name, Layout l)
{
	l.name = name;
	if (Layout *old = by_name(name))
		*old = l;
	else
		layouts.push_back(l);
	active = name;
	write_file();
}

static void run(Job job, std::string name)
{
	const char *replace_de = "„%1“ gibt es schon. Mit der jetzigen Anordnung überschreiben?";
	const char *replace_en = "“%1” already exists. Replace it with the current arrangement?";
	Layout *l = by_name(name);
	if (job == LOAD && l) {
		Layout old = now();
		std::string old_active = active;
		if (!apply(*l)) {
			q.warning(q.window(), Text(TITLE),
				  Text(say("„%1“ konnte nicht geladen werden.", "“%1” could not be loaded.", name)), 0x400, 0);
			return;
		}
		before = old;
		before_active = old_active;
		active = name;
		write_file();
		log("Dockmanager: Layout geladen");
	} else if (job == BACK && !before.state.empty()) {
		Layout old = now();
		std::string old_active = active;
		apply(before);
		active = by_name(before_active) ? before_active : "";
		before = old;
		before_active = old_active;
		write_file();
	} else if (job == SAVE_AS) {
		Layout current = now(); // vor dem Fragen, falls sich dabei etwas verschiebt
		name.clear();
		if (ask_name(say("Name für das neue Layout, zum Beispiel Stream oder Aufnahme:",
				 "Name for the new layout, for example Stream or Recording:"),
			     name) &&
		    (!by_name(name) || confirm(say(replace_de, replace_en, name))))
			store(name, current);
	} else if (job == UPDATE && l) {
		Layout current = now();
		if (confirm(say("„%1“ mit der jetzigen Anordnung überschreiben?",
				"Replace “%1” with the current arrangement?", name)))
			store(name, current);
	} else if (job == RENAME && l) {
		std::string fresh = name;
		if (!ask_name(say("Neuer Name für „%1“:", "New name for “%1”:", name), fresh) || fresh == name)
			return;
		if (by_name(fresh)) {
			q.warning(q.window(), Text(TITLE), Text(say("„%1“ gibt es schon.", "“%1” already exists.", fresh)),
				  0x400, 0);
			return;
		}
		l = by_name(name);
		if (!l)
			return;
		l->name = fresh;
		if (active == name)
			active = fresh;
		if (before_active == name)
			before_active = fresh;
		write_file();
	} else if (job == REMOVE && l) {
		if (!confirm(say("„%1“ löschen?", "Delete “%1”?", name)))
			return;
		for (size_t i = 0; i < layouts.size(); i++)
			if (layouts[i].name == name) {
				layouts.erase(layouts.begin() + i);
				break;
			}
		if (active == name)
			active.clear();
		write_file();
	}
}

static std::string label(const std::string &name) // & waere sonst ein Tastenkuerzel
{
	std::string out;
	for (char c : name)
		out += c == '&' ? std::string("&&") : std::string(1, c);
	return out;
}

static void *item(void *to, const std::string &text, Job job, const std::string &name = "")
{
	void *action = q.add_action(to, Text(text));
	entries.push_back({action, job, name});
	return action;
}

static void fill()
{
	q.clear(menu);
	for (void *m : submenus)
		q.delete_later(m);
	submenus.clear();
	entries.clear();
	for (const Layout &l : layouts) {
		void *a = item(menu, label(l.name), LOAD, l.name);
		q.checkable(a, true);
		q.set_checked(a, l.name == active);
	}
	if (layouts.empty())
		q.enable(q.add_action(menu, Text(say("Noch kein Layout gespeichert", "No layout saved yet"))), false);
	q.separator(menu);
	item(menu, say("Jetziges Layout speichern als …", "Save current layout as …"), SAVE_AS);
	if (!active.empty())
		item(menu, say("„%1“ überschreiben …", "Replace “%1” …", label(active)), UPDATE, active);
	if (!layouts.empty()) {
		void *rename = q.sub_menu(menu, Text(say("Umbenennen", "Rename")));
		void *remove = q.sub_menu(menu, Text(say("Löschen", "Delete")));
		submenus = {rename, remove};
		for (const Layout &l : layouts) {
			item(rename, label(l.name) + " …", RENAME, l.name);
			item(remove, label(l.name) + " …", REMOVE, l.name);
		}
	}
	if (!before.state.empty()) {
		q.separator(menu);
		item(menu, say("Letzten Wechsel rückgängig machen", "Undo last switch"), BACK);
	}
}

static void on_show(int which, Slot *, void *, void **, bool *)
{
	if (which == 1)
		fill();
}

static void on_click(int which, Slot *, void *, void **args, bool *)
{
	if (which != 1)
		return;
	void *action = *static_cast<void **>(args[1]);
	for (const Entry &e : entries)
		if (e.action == action) {
			run(e.job, e.name);
			return;
		}
}

static void listen(void *signal, Slot *slot)
{
	// QMenu hat zwei Basisklassen, ein Zeiger auf eine seiner Funktionen besteht darum aus Adresse und Versatz.
	void *member[2] = {signal, nullptr}, *connection = nullptr;
	q.connect(&connection, menu, member, menu, nullptr, slot, 1, nullptr, q.menu_meta); // direkt
	q.free_connection(&connection);
}

static void start(bool is_german)
{
	german = is_german;
	q.load();
	if (menu || !q.ok || !q.window())
		return;
	void *bar = q.menu_bar(q.window());
	menu = bar ? q.bar_menu(bar, Text(TITLE)) : nullptr;
	if (!menu)
		return;
	// Qt ruft die beiden Slots beim Beenden noch einmal auf, das Plugin muss so lange geladen bleiben.
	HMODULE pin;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
			   reinterpret_cast<LPCWSTR>(&start), &pin);
	static Slot show = {1, on_show}, click = {1, on_click};
	read_file();
	fill();
	listen(q.about_to_show, &show);
	listen(q.triggered, &click);
	log("Dockmanager bereit");
}

} // namespace dockmanager
