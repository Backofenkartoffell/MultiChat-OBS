// MultiChat OBS Tools: Docks und Dockmanager fuer OBS Studio 32 und neuer (Windows).
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Das Dock zeigt die Oberflaeche von MultiChat. Laeuft MultiChat nicht, startet das Plugin es
// unsichtbar im Hintergrund (MultiChat.exe --obs). Beide benutzen dadurch dieselben Daten.
//
// Alle Funktionen von OBS werden erst zur Laufzeit gesucht. So braucht das Plugin weder die
// OBS- noch die Qt-Pakete zum Bauen und haengt nicht an einer bestimmten Qt-Version.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winhttp.h>
#include <windowsx.h>
#include <commctrl.h>
#include <tlhelp32.h>

#include <string>

#define EXPORT extern "C" __declspec(dllexport)

static const char *VERSION = MULTICHAT_OBS_VERSION;
static const wchar_t *HOST = L"localhost";
#ifndef MULTICHAT_PORT // nur Testbauten benutzen einen anderen
#define MULTICHAT_PORT 8765
#endif
static const INTERNET_PORT PORT = MULTICHAT_PORT;
static const int FINISHED_LOADING = 26; // obs_frontend_event
// Das erste Dock ist der Chat, die anderen stehen im Menue "Docks" bereit. Schmaler als width wird es
// unleserlich, OBS quetschte die Docks sonst zusammen.
struct Dock {
	const char *id, *title, *german, *page;
	int width;
};
static const Dock DOCKS[] = {
	{"multichat-dock", "MultiChat", "MultiChat", "", 390},
	{"multichat-modlog", "MultiChat Mod Log", "MultiChat Mod-Protokoll", "?dock=mod", 240},
	{"multichat-events", "MultiChat Events", "MultiChat Events", "?dock=events", 240},
};

// Schnittstelle von obs-browser (panel/browser-panel.hpp), nur der gebrauchte Anfang.
struct QCef {
	virtual ~QCef() {}
	virtual bool init_browser() = 0;
	virtual bool initialized() = 0;
	virtual bool wait_for_browser_init() = 0;
	virtual void *create_widget(void *parent, const std::string &url, void *cookies) = 0;
};

static HMODULE self;
static void *module_ptr, *widget;
static HANDLE stop, worker;

template<typename T> static T find(const wchar_t *dll, const char *name)
{
	HMODULE m = GetModuleHandleW(dll);
	return m ? reinterpret_cast<T>(GetProcAddress(m, name)) : nullptr;
}

static void log(const char *text)
{
	auto blog = find<void (*)(int, const char *, ...)>(L"obs.dll", "blog");
	if (blog)
		blog(300, "[MultiChat] %s", text);
}

static bool is_german()
{
	auto locale = find<const char *(*)()>(L"obs.dll", "obs_get_locale");
	const char *language = locale ? locale() : nullptr;
	return language && !strncmp(language, "de", 2);
}

#include "dockmanager.hpp"

static std::wstring folder(int up)
{
	wchar_t path[MAX_PATH * 4];
	GetModuleFileNameW(self, path, ARRAYSIZE(path));
	std::wstring s = path;
	while (up-- > 0)
		s.resize(s.find_last_of(L"\\/"));
	return s;
}

static std::string start_url()
{
	// Beide ueblichen Ablagen: ...\multichat-obs\bin\64bit\x.dll und ...\obs-plugins\64bit\x.dll
	std::wstring page = folder(3) + L"\\data\\start.html";
	if (GetFileAttributesW(page.c_str()) == INVALID_FILE_ATTRIBUTES)
		page = folder(3) + L"\\data\\obs-plugins\\multichat-obs\\start.html";
	char utf8[MAX_PATH * 8];
	WideCharToMultiByte(CP_UTF8, 0, page.c_str(), -1, utf8, sizeof(utf8), nullptr, nullptr);
	std::string out = "file:///";
	for (const char *c = utf8; *c; c++) {
		if (*c == '\\')
			out += '/';
		else if (isalnum((unsigned char)*c) || strchr("/:._-", *c))
			out += *c;
		else {
			char hex[4];
			sprintf_s(hex, "%%%02X", (unsigned char)*c);
			out += hex;
		}
	}
	return out;
}

#include "quelle.hpp"

/* ---------- MultiChat im Hintergrund ---------- */

// Meldet MultiChat, dass OBS laeuft. false, wenn dort nichts antwortet.
static bool hello()
{
	bool ok = false;
	HINTERNET s = WinHttpOpen(L"MultiChat-OBS", WINHTTP_ACCESS_TYPE_NO_PROXY, nullptr, nullptr, 0);
	if (!s)
		return false;
	WinHttpSetTimeouts(s, 2000, 2000, 3000, 3000);
	HINTERNET c = WinHttpConnect(s, HOST, PORT, 0);
	HINTERNET r = c ? WinHttpOpenRequest(c, L"POST", L"/api/obs/hello", nullptr, nullptr, nullptr, 0) : nullptr;
	if (r) {
		std::string body = "{\"pid\":" + std::to_string(GetCurrentProcessId()) + ",\"version\":\"" + VERSION + "\"}";
		ok = WinHttpSendRequest(r, L"X-MultiChat: 1\r\nContent-Type: application/json", (DWORD)-1,
					(void *)body.data(), (DWORD)body.size(), (DWORD)body.size(), 0) &&
		     WinHttpReceiveResponse(r, nullptr);
		WinHttpCloseHandle(r);
	}
	if (c)
		WinHttpCloseHandle(c);
	WinHttpCloseHandle(s);
	return ok;
}

static std::wstring app_path()
{
#ifdef MULTICHAT_TEST_EXE
	return MULTICHAT_TEST_EXE;
#endif
	wchar_t dir[MAX_PATH * 2];
	DWORD size = sizeof(dir);
	std::wstring exe;
	if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\MultiChat",
			 L"InstallLocation", RRF_RT_REG_SZ, nullptr, dir, &size) == ERROR_SUCCESS)
		exe = std::wstring(dir) + L"\\MultiChat.exe";
	if (exe.empty() || GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES) {
		if (!GetEnvironmentVariableW(L"LOCALAPPDATA", dir, ARRAYSIZE(dir)))
			return L"";
		exe = std::wstring(dir) + L"\\Programs\\MultiChat\\MultiChat.exe";
	}
	return GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES ? L"" : exe;
}

static void launch()
{
	std::wstring exe = app_path();
	if (exe.empty())
		return;
	std::wstring cmd = L"\"" + exe + L"\" --obs " + std::to_wstring(GetCurrentProcessId());
	STARTUPINFOW si = {sizeof(si)};
	PROCESS_INFORMATION pi = {};
	if (CreateProcessW(exe.c_str(), &cmd[0], nullptr, nullptr, FALSE, CREATE_BREAKAWAY_FROM_JOB, nullptr,
			   exe.substr(0, exe.find_last_of(L'\\')).c_str(), &si, &pi) ||
	    CreateProcessW(exe.c_str(), &cmd[0], nullptr, nullptr, FALSE, 0, nullptr,
			   exe.substr(0, exe.find_last_of(L'\\')).c_str(), &si, &pi)) {
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
		log("MultiChat im Hintergrund gestartet");
	}
}

static DWORD WINAPI watch(void *)
{
	int missing = 1; // beim Start von OBS sofort starten, spaeter erst nach einer Pause
	ULONGLONG next = 0;
	do {
		if (hello()) {
			missing = 0;
		} else if (++missing >= 2 && GetTickCount64() >= next) {
			// Pause: ein Update tauscht die EXE aus und startet MultiChat danach selbst wieder.
			launch();
			next = GetTickCount64() + 20000;
		}
	} while (WaitForSingleObject(stop, 4000) == WAIT_TIMEOUT);
	return 0;
}

/* ---------- Dock ---------- */

struct Size {
	int width, height;
};

static void show_parent(void *w, void (*show)(void *), void (*resize)(void *, const Size &))
{
	__try {
		// QObject: { vtable, d_ptr }, QObjectData: { vtable, q_ptr, parent, ... } (gleich in ganz Qt 6)
		void **data = static_cast<void ***>(w)[1];
		if (data && data[1] == w && data[2]) {
			if (resize)
				resize(data[2], Size{400, 640});
			show(data[2]);
		}
	} __except (EXCEPTION_EXECUTE_HANDLER) {
	}
}

// OBS legt neue Docks versteckt an. Beim allerersten Start soll es zu sehen sein.
static void show_first_time()
{
	auto show = find<void (*)(void *)>(L"Qt6Widgets.dll", "?show@QWidget@@QEAAXXZ");
	std::wstring mark = folder(1) + L"\\gezeigt";
	if (!show || !widget || GetFileAttributesW(mark.c_str()) != INVALID_FILE_ATTRIBUTES)
		return;
	HANDLE f = CreateFileW(mark.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
	if (f == INVALID_HANDLE_VALUE)
		return; // sonst kaeme es bei jedem Start wieder
	CloseHandle(f);
	show_parent(widget, show, find<void (*)(void *, const Size &)>(L"Qt6Widgets.dll", "?resize@QWidget@@QEAAXAEBVQSize@@@Z"));
}

// Zieht man an der Linie neben dem Chat, verteilt Qt den Platz nur unter den Docks dieser Seite. Steht das
// Nachbar-Dock schon auf seinem Mindestmass, bewegt sich nichts. Hier gibt stattdessen die Vorschau in der Mitte
// Platz ab oder bekommt welchen, die Docks dazwischen ruecken mit.
template<typename T> struct List { // QList von Qt 6 mit fremden Daten
	void *header;
	T *data;
	ptrdiff_t size;
};

static int grip; // Abstand der Maus von der Kante beim Anfassen
static bool pulling, pull_left;

static HWND chat_window(HWND main)
{
	auto id = find<WPARAM (*)(void *)>(L"Qt6Widgets.dll", "?winId@QWidget@@QEBA_KXZ");
	HWND h = id && widget ? reinterpret_cast<HWND>(id(widget)) : nullptr;
	return h && IsWindowVisible(h) && GetAncestor(h, GA_ROOT) == main ? h : nullptr;
}

static void set_width(int pixels, HWND main)
{
	auto window = find<void *(*)()>(L"obs-frontend-api.dll", "obs_frontend_get_main_window");
	auto resize = find<void (*)(void *, const List<void *> &, const List<int> &, int)>(
		L"Qt6Widgets.dll",
		"?resizeDocks@QMainWindow@@QEAAXAEBV?$QList@PEAVQDockWidget@@@@AEBV?$QList@H@@W4Orientation@Qt@@@Z");
	if (!window || !resize)
		return;
	__try {
		void *dock = static_cast<void ***>(widget)[1][2];
		int width = MulDiv(pixels, 96, GetDpiForWindow(main));
		if (width < DOCKS[0].width)
			width = DOCKS[0].width;
		resize(window(), List<void *>{nullptr, &dock, 1}, List<int>{nullptr, &width, 1}, 1);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
	}
}

// 1: Chat liegt links von der Vorschau, 2: rechts, sonst 0
static int side()
{
	auto window = find<void *(*)()>(L"obs-frontend-api.dll", "obs_frontend_get_main_window");
	auto area = find<int (*)(void *, void *)>(
		L"Qt6Widgets.dll", "?dockWidgetArea@QMainWindow@@QEBA?AW4DockWidgetArea@Qt@@PEAVQDockWidget@@@Z");
	if (!window || !area)
		return 0;
	__try {
		return area(window(), static_cast<void ***>(widget)[1][2]);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return 0;
	}
}

static LRESULT CALLBACK main_proc(HWND main, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR)
{
	if (msg == WM_LBUTTONDOWN) {
		HWND chat = chat_window(main);
		POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
		RECT r;
		int where = chat ? side() : 0;
		if ((where == 1 || where == 2) && GetWindowRect(chat, &r)) {
			ClientToScreen(main, &p);
			int near_edge = where == 2 ? r.left - p.x : p.x - r.right;
			if (near_edge >= 0 && near_edge <= 8 && p.y >= r.top && p.y <= r.bottom) {
				grip = near_edge;
				pull_left = where == 2;
				pulling = true;
				SetCapture(main);
				return 0;
			}
		}
	} else if (pulling && msg == WM_MOUSEMOVE) {
		HWND chat = chat_window(main);
		POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
		RECT r;
		if (chat && GetWindowRect(chat, &r)) {
			ClientToScreen(main, &p);
			set_width(pull_left ? r.right - p.x - grip : p.x - r.left - grip, main);
		}
		return 0;
	} else if (pulling && (msg == WM_LBUTTONUP || msg == WM_CAPTURECHANGED)) {
		pulling = false;
		if (msg == WM_LBUTTONUP) {
			ReleaseCapture();
			return 0;
		}
	} else if (msg == WM_NCDESTROY) {
		RemoveWindowSubclass(main, main_proc, 1);
	}
	return DefSubclassProc(main, msg, w, l);
}

static void on_event(int event, void *)
{
	if (event != FINISHED_LOADING)
		return;
	dockmanager::start(is_german());
	show_first_time();
	auto handle = find<HWND (*)()>(L"obs-frontend-api.dll", "obs_frontend_get_main_window_handle");
	if (handle && handle())
		SetWindowSubclass(handle(), main_proc, 1, 0);
}

EXPORT void obs_module_post_load(void)
{
	auto get_module = find<void *(*)(const char *)>(L"obs.dll", "obs_get_module");
	auto get_lib = find<void *(*)(void *)>(L"obs.dll", "obs_get_module_lib");
	auto add_dock = find<bool (*)(const char *, const char *, void *)>(L"obs-frontend-api.dll",
									    "obs_frontend_add_dock_by_id");
	auto add_event = find<void (*)(void (*)(int, void *), void *)>(L"obs-frontend-api.dll",
									"obs_frontend_add_event_callback");
	if (add_event)
		add_event(on_event, nullptr);
	void *browser = get_module && get_lib ? get_module("obs-browser") : nullptr;
	HMODULE lib = browser ? static_cast<HMODULE>(get_lib(browser)) : nullptr;
	auto create = lib ? reinterpret_cast<QCef *(*)()>(GetProcAddress(lib, "obs_browser_create_qcef")) : nullptr;
	QCef *cef = create ? create() : nullptr;
	if (!cef || !add_dock) {
		log("Das Browser-Modul von OBS fehlt, das Dock ist nicht moeglich");
		return;
	}
	cef->init_browser();
	auto min_width = find<void (*)(void *, int)>(L"Qt6Widgets.dll", "?setMinimumWidth@QWidget@@QEAAXH@Z");
	bool german = is_german();
	for (const Dock &d : DOCKS) {
		void *w = cef->create_widget(nullptr, start_url() + d.page, nullptr);
		if (w && min_width)
			min_width(w, d.width);
		if (!w || !add_dock(d.id, german ? d.german : d.title, w)) {
			log("OBS hat ein Dock nicht angenommen");
			if (!widget)
				return;
			continue;
		}
		if (!widget)
			widget = w;
	}
	stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	worker = CreateThread(nullptr, 0, watch, nullptr, 0, nullptr);
	log("Dock bereit");
}

/* ---------- Anmeldung bei OBS ---------- */

// Schliesst man OBS und oeffnet es gleich wieder, raeumt das alte im Hintergrund noch auf. Der Browser von OBS darf aber
// nur einmal laufen: Der neue startet dann nicht, und alle Browser-Docks bleiben leer. Darum hier warten, bis das alte
// weg ist. Dieses Plugin wird geladen, bevor OBS den Browser startet.
struct Look {
	DWORD pid;
	bool visible;
};

static BOOL CALLBACK look_window(HWND w, LPARAM p)
{
	Look *look = reinterpret_cast<Look *>(p);
	DWORD pid = 0;
	GetWindowThreadProcessId(w, &pid);
	if (pid == look->pid && IsWindowVisible(w)) {
		look->visible = true;
		return FALSE;
	}
	return TRUE;
}

static bool has_window(DWORD pid)
{
	Look look = {pid, false};
	EnumWindows(look_window, reinterpret_cast<LPARAM>(&look));
	return look.visible;
}

static void wait_for_old_obs()
{
	wchar_t mine[MAX_PATH * 4], other[MAX_PATH * 4];
	if (!GetModuleFileNameW(nullptr, mine, ARRAYSIZE(mine)))
		return;
	const wchar_t *name = wcsrchr(mine, L'\\');
	HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	if (!name || all == INVALID_HANDLE_VALUE)
		return;
	const ULONGLONG start = GetTickCount64(), end = start + 10000; // haengt das alte ganz, geht es trotzdem weiter
	bool waited = false;
	PROCESSENTRY32W e = {sizeof(e)};
	for (BOOL more = Process32FirstW(all, &e); more; more = Process32NextW(all, &e)) {
		if (e.th32ProcessID == GetCurrentProcessId() || _wcsicmp(e.szExeFile, name + 1))
			continue;
		HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | SYNCHRONIZE, FALSE, e.th32ProcessID);
		if (!p)
			continue;
		DWORD size = ARRAYSIZE(other);
		// Hat es noch ein Fenster, laufen absichtlich zwei OBS nebeneinander
		if (QueryFullProcessImageNameW(p, 0, other, &size) && !_wcsicmp(other, mine)) {
			while (GetTickCount64() < end && !has_window(e.th32ProcessID)) {
				DWORD state = WaitForSingleObject(p, 100);
				if (state != WAIT_TIMEOUT) {
					waited = waited || GetTickCount64() - start > 50;
					break;
				}
				waited = true;
			}
		}
		CloseHandle(p);
	}
	CloseHandle(all);
	if (waited) {
		char text[96];
		sprintf_s(text, "%llu ms auf das vorige OBS gewartet", GetTickCount64() - start);
		log(text);
	}
}

EXPORT bool obs_module_load(void)
{
	log(VERSION);
	wait_for_old_obs();
	quelle::add();
	return true;
}

EXPORT void obs_module_unload(void)
{
	if (!worker)
		return;
	SetEvent(stop);
	WaitForSingleObject(worker, 8000);
	CloseHandle(worker);
	CloseHandle(stop);
	worker = stop = nullptr;
}

EXPORT void obs_module_set_pointer(void *module)
{
	module_ptr = module;
}

EXPORT uint32_t obs_module_ver(void)
{
	return 32u << 24; // gebaut fuer OBS 32.0, aeltere Versionen laden das Plugin nicht
}

EXPORT const char *obs_module_name(void)
{
	return "MultiChat OBS Tools";
}

EXPORT const char *obs_module_description(void)
{
	return "Twitch, Kick, YouTube and TikTok chat as docks, and a manager for dock layouts";
}

EXPORT const char *obs_module_author(void)
{
	return "Backofenkartoffell";
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
	if (reason == DLL_PROCESS_ATTACH)
		self = instance;
	return TRUE;
}
