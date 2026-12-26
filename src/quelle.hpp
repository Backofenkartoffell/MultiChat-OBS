// Quellen "MultiChat" (Chat) und "MultiChat Zuschauer": durchsichtig fuer den Stream. Alles wird im Eigenschaften-Fenster von OBS eingestellt.
// SPDX-License-Identifier: GPL-2.0-or-later
//
// Innen steckt eine gewoehnliche Browser-Quelle von OBS, die nur dieser Quelle gehoert. Wird von plugin.cpp eingebunden.
#pragma once
#include <string>
#include <vector>

namespace quelle {

// struct obs_source_info aus libobs/obs-source.h, bis zu dem Feld, das hier zuletzt gebraucht wird. OBS nimmt auch kuerzere an.
struct Info {
	const char *id;
	int type;
	uint32_t output_flags;
	const char *(*get_name)(void *);
	void *(*create)(void *settings, void *source);
	void (*destroy)(void *);
	uint32_t (*get_width)(void *);
	uint32_t (*get_height)(void *);
	void (*get_defaults)(void *settings);
	void *(*get_properties)(void *);
	void (*update)(void *, void *settings);
	void (*activate)(void *);
	void (*deactivate)(void *);
	void (*show)(void *);
	void (*hide)(void *);
	void (*video_tick)(void *, float);
	void (*video_render)(void *, void *effect);
	void *(*filter_video)(void *, void *);
	void *(*filter_audio)(void *, void *);
	void (*enum_active_sources)(void *, void (*)(void *parent, void *child, void *param), void *param);
	void *unused[17]; // save bis audio_mix
	int icon_type;
};
static_assert(offsetof(Info, enum_active_sources) == 18 * 8 && offsetof(Info, icon_type) == 36 * 8, "Aufbau wie in OBS");

struct CallData { // calldata_t
	uint8_t *stack;
	size_t size, capacity;
	bool fixed;
};

struct Functions {
	bool ok = true;
	template<typename T> void get(T &to, const char *name)
	{
		to = find<T>(L"obs.dll", name);
		if (!to && ok) {
			ok = false;
			log((std::string("Quelle nicht moeglich, es fehlt ") + name).c_str());
		}
	}
	void (*reg)(const Info *, size_t);
	void *(*create_private)(const char *, const char *, void *);
	void (*release)(void *);
	void (*update)(void *, void *);
	void (*render)(void *);
	bool (*add_child)(void *, void *);
	void (*remove_child)(void *, void *);
	void *(*proc_handler)(void *);
	bool (*call)(void *, const char *, CallData *);
	void (*set_data)(CallData *, const char *, const void *, size_t);
	void (*bfree)(void *);

	void *(*data_create)();
	void *(*data_from_json)(const char *);
	void (*data_release)(void *);
	const char *(*get_string)(void *, const char *);
	long long (*get_int)(void *, const char *);
	bool (*get_bool)(void *, const char *);
	bool (*has_value)(void *, const char *);
	void (*set_string)(void *, const char *, const char *);
	void (*set_int)(void *, const char *, long long);
	void (*default_int)(void *, const char *, long long);
	void (*default_bool)(void *, const char *, bool);
	void (*default_string)(void *, const char *, const char *);
	void *(*get_array)(void *, const char *);
	size_t (*array_count)(void *);
	void *(*array_item)(void *, size_t);
	void (*array_release)(void *);
	const char *(*get_json)(void *);

	void *(*props)();
	void *(*add_bool)(void *, const char *, const char *);
	void *(*add_int)(void *, const char *, const char *, int, int, int);
	void *(*add_slider)(void *, const char *, const char *, int, int, int);
	void *(*add_color)(void *, const char *, const char *);
	void *(*add_list)(void *, const char *, const char *, int, int);
	void *(*add_text)(void *, const char *, const char *, int);
	void *(*add_group)(void *, const char *, const char *, int, void *);
	size_t (*list_add)(void *, const char *, const char *);
	void (*suffix)(void *, const char *);
	void (*hint)(void *, const char *);

	void load()
	{
		get(reg, "obs_register_source_s");
		get(create_private, "obs_source_create_private");
		get(release, "obs_source_release");
		get(update, "obs_source_update");
		get(render, "obs_source_video_render");
		get(add_child, "obs_source_add_active_child");
		get(remove_child, "obs_source_remove_active_child");
		get(proc_handler, "obs_source_get_proc_handler");
		get(call, "proc_handler_call");
		get(set_data, "calldata_set_data");
		get(bfree, "bfree");
		get(data_create, "obs_data_create");
		get(data_from_json, "obs_data_create_from_json");
		get(data_release, "obs_data_release");
		get(get_string, "obs_data_get_string");
		get(get_int, "obs_data_get_int");
		get(get_bool, "obs_data_get_bool");
		get(has_value, "obs_data_has_user_value");
		get(set_string, "obs_data_set_string");
		get(set_int, "obs_data_set_int");
		get(default_int, "obs_data_set_default_int");
		get(default_bool, "obs_data_set_default_bool");
		get(default_string, "obs_data_set_default_string");
		get(get_array, "obs_data_get_array");
		get(array_count, "obs_data_array_count");
		get(array_item, "obs_data_array_item");
		get(array_release, "obs_data_array_release");
		get(get_json, "obs_data_get_json");
		get(props, "obs_properties_create");
		get(add_bool, "obs_properties_add_bool");
		get(add_int, "obs_properties_add_int");
		get(add_slider, "obs_properties_add_int_slider");
		get(add_color, "obs_properties_add_color");
		get(add_list, "obs_properties_add_list");
		get(add_text, "obs_properties_add_text");
		get(add_group, "obs_properties_add_group");
		get(list_add, "obs_property_list_add_string");
		get(suffix, "obs_property_int_set_suffix");
		get(hint, "obs_property_set_long_description");
	}
};
static Functions o;
static bool german;

struct Source {
	void *self;
	bool counter; // Zuschauerzahl statt Chat
	void *browser = nullptr;
	uint32_t width = 0, height = 0;
	std::string query;
};

static const char *t(const char *de, const char *en)
{
	return german ? de : en;
}

// Stand von MultiChat als Text, leer wenn es (noch) nicht laeuft
static std::string status()
{
	std::string out;
	HINTERNET s = WinHttpOpen(L"MultiChat-OBS", WINHTTP_ACCESS_TYPE_NO_PROXY, nullptr, nullptr, 0);
	if (!s)
		return out;
	WinHttpSetTimeouts(s, 1000, 1000, 2000, 2000);
	// Ueber die Adresse, denn "localhost" probiert erst ::1, und das kann laenger dauern, als hier gewartet wird.
	HINTERNET c = WinHttpConnect(s, L"127.0.0.1", PORT, 0);
	const std::wstring host = std::wstring(L"Host: ") + HOST + L":" + std::to_wstring(PORT);
	HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", L"/api/status", nullptr, nullptr, nullptr, 0) : nullptr;
	if (r && WinHttpSendRequest(r, host.c_str(), (DWORD)-1, nullptr, 0, 0, 0) && WinHttpReceiveResponse(r, nullptr)) {
		char part[4096];
		DWORD got = 0;
		while (out.size() < 4000000 && WinHttpReadData(r, part, sizeof(part), &got) && got)
			out.append(part, got);
	}
	if (r)
		WinHttpCloseHandle(r);
	if (c)
		WinHttpCloseHandle(c);
	WinHttpCloseHandle(s);
	return out;
}

static std::string color(long long abgr)
{
	char s[8];
	sprintf_s(s, "%02x%02x%02x", (int)(abgr & 255), (int)(abgr >> 8 & 255), (int)(abgr >> 16 & 255));
	return s;
}

// Was so heisst wie in der Adresse der Seite, siehe readStream() in web/app.js von MultiChat
struct Fields {
	const char *view;
	std::vector<const char *> switches, numbers, texts;
};
static const Fields FIELDS[] = {
	{"stream", {"icons", "time", "badges", "names", "events", "anim", "insults", "commands", "outline", "demo"}, {"size", "opacity", "fade"}, {"streamer", "users"}},
	{"viewers", {"icons", "short", "idle", "outline", "demo", "twitch", "kick", "youtube", "tiktok"}, {"size", "opacity"}, {"streamer", "mode", "word", "align"}},
};

static std::string encoded(const char *text)
{
	std::string out;
	for (; *text; text++) {
		char hex[4];
		sprintf_s(hex, "%%%02X", (unsigned char)*text);
		out += (unsigned char)*text < 128 && isalnum(*text) ? std::string(1, *text) : hex;
	}
	return out;
}

static std::string query_of(const Fields &f, void *settings)
{
	std::string q = f.view;
	for (const char *name : f.switches)
		q += std::string("&") + name + "=" + (o.get_bool(settings, name) ? "1" : "0");
	for (const char *name : f.numbers)
		q += std::string("&") + name + "=" + std::to_string(o.get_int(settings, name));
	q += "&color=" + color(o.get_int(settings, "color")) + "&back=" + color(o.get_int(settings, "back")) ;
	for (const char *name : f.texts)
		q += std::string("&") + name + "=" + encoded(o.get_string(settings, name));
	return q;
}

static void update(void *data, void *settings)
{
	Source *s = static_cast<Source *>(data);
	uint32_t w = (uint32_t)o.get_int(settings, "width"), h = (uint32_t)o.get_int(settings, "height");
	std::string query = query_of(FIELDS[s->counter], settings);
	if (!s->browser) {
		void *b = o.data_create();
		o.set_string(b, "url", (start_url() + "?dock=" + query).c_str());
		o.set_int(b, "width", w);
		o.set_int(b, "height", h);
		s->browser = o.create_private("browser_source", "MultiChat", b);
		o.data_release(b);
		if (s->browser)
			o.add_child(s->self, s->browser);
	} else {
		if (w != s->width || h != s->height) {
			void *b = o.data_create();
			o.set_int(b, "width", w);
			o.set_int(b, "height", h);
			o.update(s->browser, b);
			o.data_release(b);
		}
		if (query != s->query) { // die Seite stellt sich selbst um, so bleibt der Chat stehen
			void *json = o.data_create();
			o.set_string(json, "query", query.c_str());
			const char *text = o.get_json(json);
			CallData call = {};
			o.set_data(&call, "eventName", "multichat", sizeof("multichat"));
			o.set_data(&call, "jsonString", text, strlen(text) + 1);
			o.call(o.proc_handler(s->browser), "javascript_event", &call);
			o.bfree(call.stack);
			o.data_release(json);
		}
	}
	s->width = w;
	s->height = h;
	s->query = query;
}

static void *create(void *settings, void *source, bool counter)
{
	// Neu angelegt: den Streamer nehmen, der in MultiChat gerade offen ist. Danach bleibt es bei ihm, sonst zeigte
	// der Stream einen fremden Chat, sobald man in MultiChat umschaltet.
	if (!o.has_value(settings, "streamer")) {
		void *st = o.data_from_json(status().c_str());
		if (st) {
			const char *active = o.get_string(st, "active");
			if (*active)
				o.set_string(settings, "streamer", active);
			o.data_release(st);
		}
	}
	Source *s = new Source{source, counter};
	update(s, settings);
	return s;
}

static void destroy(void *data)
{
	Source *s = static_cast<Source *>(data);
	if (s->browser) {
		o.remove_child(s->self, s->browser);
		o.release(s->browser);
	}
	delete s;
}

static void chat_defaults(void *settings)
{
	for (const char *name : {"icons", "badges", "names", "events", "anim", "insults", "outline"})
		o.default_bool(settings, name, true);
	o.default_int(settings, "width", 450);
	o.default_int(settings, "height", 700);
	o.default_int(settings, "size", 24);
	o.default_int(settings, "color", 0xffffffff);
	o.default_int(settings, "back", 0xff000000);
}

static void counter_defaults(void *settings)
{
	for (const char *name : {"icons", "outline", "twitch", "kick", "youtube", "tiktok"})
		o.default_bool(settings, name, true);
	o.default_int(settings, "width", 600);
	o.default_int(settings, "height", 90);
	o.default_int(settings, "size", 48);
	o.default_int(settings, "color", 0xffffffff);
	o.default_int(settings, "back", 0xff000000);
	o.default_string(settings, "mode", "sum");
	o.default_string(settings, "align", "left");
	o.default_string(settings, "word", t("Zuschauer", "viewers"));
}

static void add_streamers(void *p)
{
	void *list = o.add_list(p, "streamer", "Streamer", 2, 3); // Auswahlliste, Text
	void *st = o.data_from_json(status().c_str()), *all = st ? o.get_array(st, "streamers") : nullptr;
	for (size_t i = 0, n = all ? o.array_count(all) : 0; i < n; i++) {
		void *item = o.array_item(all, i);
		o.list_add(list, o.get_string(item, "name"), o.get_string(item, "id"));
		o.data_release(item);
	}
	o.list_add(list, t("Immer der, der in MultiChat offen ist", "Whoever is open in MultiChat"), "");
	if (all)
		o.array_release(all);
	if (st)
		o.data_release(st);
}

static void add_look(void *look)
{
	o.suffix(o.add_slider(look, "size", t("Schriftgröße", "Font size"), 10, 200, 1), " px");
	o.add_color(look, "color", t("Textfarbe", "Text color"));
	o.add_bool(look, "outline", t("Schatten um den Text", "Shadow around the text"));
	o.add_color(look, "back", t("Hintergrund", "Background"));
	o.suffix(o.add_slider(look, "opacity", t("Hintergrund-Deckkraft", "Background opacity"), 0, 100, 5), " %");
}

static void add_size(void *p)
{
	o.suffix(o.add_int(p, "width", t("Breite", "Width"), 50, 4096, 10), " px");
	o.suffix(o.add_int(p, "height", t("Höhe", "Height"), 20, 4096, 10), " px");
}

static void *counter_properties(void *)
{
	void *p = o.props();
	add_streamers(p);
	void *show = o.props();
	void *mode = o.add_list(show, "mode", t("Zahl", "Number"), 2, 3);
	o.list_add(mode, t("Alle zusammen", "All together"), "sum");
	o.list_add(mode, t("Einzeln je Plattform", "Separately per platform"), "each");
	o.list_add(mode, t("Beides", "Both"), "both");
	o.hint(o.add_bool(show, "twitch", "Twitch"),
	       t("Twitch nennt Zuschauer nur, wenn du in MultiChat bei Twitch angemeldet bist.",
		 "Twitch only reveals viewers if you are signed in to Twitch in MultiChat."));
	o.add_bool(show, "kick", "Kick");
	o.add_bool(show, "youtube", "YouTube");
	o.add_bool(show, "tiktok", "TikTok");
	o.add_bool(show, "icons", t("Symbole (Auge, Plattformen)", "Icons (eye, platforms)"));
	o.add_text(show, "word", t("Text dahinter", "Text after it"), 0);
	o.add_bool(show, "short", t("Ab 10.000 kürzen (12.3k)", "Shorten from 10,000 (12.3k)"));
	o.add_bool(show, "idle", t("Auch zeigen, wenn niemand live ist", "Also show when nobody is live"));
	o.add_group(p, "g_show", t("Anzeigen", "Show"), 1, show);
	void *look = o.props();
	add_look(look);
	void *align = o.add_list(look, "align", t("Ausrichtung", "Alignment"), 2, 3);
	o.list_add(align, t("Links", "Left"), "left");
	o.list_add(align, t("Mitte", "Center"), "center");
	o.list_add(align, t("Rechts", "Right"), "right");
	o.add_group(p, "g_look", t("Aussehen", "Look"), 1, look);
	add_size(p);
	o.hint(o.add_bool(p, "demo", t("Beispiel-Zahlen zeigen", "Show sample numbers")),
	       t("Zum Einrichten. Vor dem Stream wieder ausschalten.", "For setting things up. Turn it off before you stream."));
	return p;
}

static void *chat_properties(void *)
{
	void *p = o.props();
	add_streamers(p);
	void *show = o.props();
	o.add_bool(show, "icons", t("Plattform-Zeichen", "Platform icons"));
	o.add_bool(show, "time", t("Uhrzeit", "Time"));
	o.add_bool(show, "badges", t("Abzeichen (Mod, Sub …)", "Badges (mod, sub …)"));
	o.add_bool(show, "names", t("Namen in Farbe", "Colored names"));
	o.add_bool(show, "events", t("Subs, Spenden und Raids", "Subs, donations and raids"));
	o.hint(o.add_bool(show, "insults", t("Beleidigungen zensieren (***)", "Censor insults (***)")),
	       t("Benutzt die Erkennung von MultiChat. Sie findet nicht jede Beleidigung.",
		 "Uses MultiChat's detection. It does not catch every insult."));
	o.add_group(p, "g_show", t("Anzeigen", "Show"), 1, show);

	void *hide = o.props();
	o.add_bool(hide, "commands", t("Befehle, die mit ! anfangen", "Commands starting with !"));
	o.hint(o.add_text(hide, "users", t("Namen, z. B. Bots", "Names, e.g. bots"), 0),
	       t("Mit Komma trennen, zum Beispiel: Nightbot, StreamElements. Gilt nur für den Stream, in MultiChat bleiben sie zu sehen.",
		 "Separate with commas, for example: Nightbot, StreamElements. Applies to the stream only, MultiChat still shows them."));
	void *fade = o.add_int(hide, "fade", t("Nachrichten nach (0 = nie)", "Messages after (0 = never)"), 0, 3600, 5);
	o.suffix(fade, " s");
	o.add_group(p, "g_hide", t("Ausblenden", "Hide"), 1, hide);

	void *look = o.props();
	add_look(look);
	o.add_bool(look, "anim", t("Neue Nachrichten gleiten herein", "New messages slide in"));
	o.add_group(p, "g_look", t("Aussehen", "Look"), 1, look);

	add_size(p);
	o.hint(o.add_bool(p, "demo", t("Beispiel-Nachrichten zeigen", "Show sample messages")),
	       t("Zum Einrichten, solange im Chat nichts los ist. Vor dem Stream wieder ausschalten.",
		 "For setting things up while the chat is quiet. Turn it off before you stream."));
	return p;
}

static void add()
{
	german = is_german();
	o.load();
	if (!o.ok)
		return;
	static Info info = {};
	info.id = "multichat_source";
	info.type = 0;                              // Eingabe
	info.output_flags = 1 | 1 << 3 | 1 << 15;   // Bild, zeichnet selbst, sRGB
	info.get_name = [](void *) { return "MultiChat"; };
	info.create = [](void *settings, void *source) { return create(settings, source, false); };
	info.destroy = destroy;
	info.get_width = [](void *s) { return static_cast<Source *>(s)->width; };
	info.get_height = [](void *s) { return static_cast<Source *>(s)->height; };
	info.get_defaults = chat_defaults;
	info.get_properties = chat_properties;
	info.update = update;
	info.video_render = [](void *s, void *) {
		if (static_cast<Source *>(s)->browser)
			o.render(static_cast<Source *>(s)->browser);
	};
	info.enum_active_sources = [](void *data, void (*each)(void *, void *, void *), void *param) {
		Source *s = static_cast<Source *>(data);
		if (s->browser)
			each(s->self, s->browser, param);
	};
	info.icon_type = 12; // Browser
	o.reg(&info, sizeof(info));

	static Info count = info;
	count.id = "multichat_viewers";
	count.get_name = [](void *) { return t("MultiChat Zuschauer", "MultiChat Viewers"); };
	count.create = [](void *settings, void *source) { return create(settings, source, true); };
	count.get_defaults = counter_defaults;
	count.get_properties = counter_properties;
	count.icon_type = 10; // Text
	o.reg(&count, sizeof(count));
}

} // namespace quelle
