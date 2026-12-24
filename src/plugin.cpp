// MultiChat-Dock fuer OBS Studio 32 und neuer (Windows).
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

#include <string>

#define EXPORT extern "C" __declspec(dllexport)

static const char *VERSION = MULTICHAT_OBS_VERSION;
static const wchar_t *HOST = L"localhost";
#ifndef MULTICHAT_PORT // nur Testbauten benutzen einen anderen
#define MULTICHAT_PORT 8765
#endif
static const INTERNET_PORT PORT = MULTICHAT_PORT;
static const int FINISHED_LOADING = 26; // obs_frontend_event
static const char *DOCK = "multichat-dock";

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

static void show_parent(void (*show)(void *), void (*resize)(void *, const Size &))
{
	__try {
		// QObject: { vtable, d_ptr }, QObjectData: { vtable, q_ptr, parent, ... } (gleich in ganz Qt 6)
		void **data = static_cast<void ***>(widget)[1];
		if (data && data[1] == widget && data[2]) {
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
	show_parent(show, find<void (*)(void *, const Size &)>(L"Qt6Widgets.dll", "?resize@QWidget@@QEAAXAEBVQSize@@@Z"));
}

static void on_event(int event, void *)
{
	if (event == FINISHED_LOADING)
		show_first_time();
}

EXPORT void obs_module_post_load(void)
{
	auto get_module = find<void *(*)(const char *)>(L"obs.dll", "obs_get_module");
	auto get_lib = find<void *(*)(void *)>(L"obs.dll", "obs_get_module_lib");
	auto add_dock = find<bool (*)(const char *, const char *, void *)>(L"obs-frontend-api.dll",
									    "obs_frontend_add_dock_by_id");
	auto add_event = find<void (*)(void (*)(int, void *), void *)>(L"obs-frontend-api.dll",
									"obs_frontend_add_event_callback");
	void *browser = get_module && get_lib ? get_module("obs-browser") : nullptr;
	HMODULE lib = browser ? static_cast<HMODULE>(get_lib(browser)) : nullptr;
	auto create = lib ? reinterpret_cast<QCef *(*)()>(GetProcAddress(lib, "obs_browser_create_qcef")) : nullptr;
	QCef *cef = create ? create() : nullptr;
	if (!cef || !add_dock) {
		log("Das Browser-Modul von OBS fehlt, das Dock ist nicht moeglich");
		return;
	}
	cef->init_browser();
	widget = cef->create_widget(nullptr, start_url(), nullptr);
	if (!widget || !add_dock(DOCK, "MultiChat", widget)) {
		log("OBS hat das Dock nicht angenommen");
		return;
	}
	if (add_event)
		add_event(on_event, nullptr);
	stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
	worker = CreateThread(nullptr, 0, watch, nullptr, 0, nullptr);
	log("Dock bereit");
}

/* ---------- Anmeldung bei OBS ---------- */

EXPORT bool obs_module_load(void)
{
	log(VERSION);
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
	return "MultiChat";
}

EXPORT const char *obs_module_description(void)
{
	return "Twitch, Kick, YouTube and TikTok chat as a dock";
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
