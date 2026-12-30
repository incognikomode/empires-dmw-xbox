// music.inc: the game's music. Its pieces are DirectMusic files: segments (.sgt) that name patterns in styles (.sty), played on sampled instruments (.dls).
// The pitch rule, pattern order and timing were checked against notes logged from Windows' own DirectMusic (ref/).

struct Wave { std::vector<short> s; int rate = 22050, root = 60, ls = 0, le = 0; float cents = 0, gain = 1; };
struct Env { float a = 0, d = 0, s = 1, r = 0, kd = 0; };
struct Art { Env v, p; float hold = 0, fc = 0, fv = 0; float pan = 0, cents = 0, pitchBy = 0, lfoHz = 5, lfoWait = 0, vib = 0, trem = 0; };
struct Region { int lo, hi, wave, root, ls, le; float cents, gain; bool own; Art a; int v0 = 0, v1 = 127; };
struct Instr { std::vector<Region> r; Art a; };
struct Dls { std::map<u32, Instr> ins; std::vector<Wave> w; };
struct Ev { int t, dur; u16 ch; u8 kind, key, vel, shape, back; u8 cc; short v0, v1, v2; int hold; u16 mv = 0; u8 mode = 0, lvl = 0; int gt = 0; };   // kind 0: a note, else what a curve moves (3 bend, 4 controller)
struct Chan { std::shared_ptr<Dls> dls; u32 patch = ~0u; float vol = 100, pan = 64; int move = 0; u32 fl = 0; };
struct Sig { int beat = 768, bar = 3072, grids = 4; };
struct Part { Sig sg; u32 vars[32] = {}; std::string id; int bars = 1; u8 mode = 0; struct N { int g; u32 var; int dur; short off; u16 mv; u8 vel, mode; }; struct C { int g; u32 var; int dur, hold; short off, v0, v1, v2; u8 kind, shape, cc, fl; }; std::vector<N> n; std::vector<C> c; };
struct Pat { Sig sg; int lo = 0, hi = 0, emb = 0, bars = 1; std::string name; struct R { std::string id; int ch; u8 lock; u8 lvl; }; std::vector<R> refs; std::vector<std::pair<int, Chan>> bands; };
struct Band { std::string name; std::vector<std::pair<int, Chan>> ch; };
struct Style { std::string name; Sig sg; std::map<std::string, Part> parts; std::vector<Pat> pats; std::vector<Band> bands; };
struct Harm { int t; struct S { u32 pat, scale, lv; int cr, sr; }; std::vector<S> s; u32 scale; int key; };
struct Trig { int t; u32 fl; std::string to; };
struct Song { std::vector<Harm> chords; std::vector<int> marks; std::vector<std::pair<int, std::string>> calls; std::vector<Trig> trigs; std::vector<std::pair<u32, std::shared_ptr<Style>>> emb; float wet = 99; std::string wave; float waveVol = 0; std::vector<double> waveFrom; std::string name; int len = 0, from = 0, to = 0, reps = 0; u32 res = 0; std::vector<std::pair<int, double>> tempo; std::vector<std::pair<int, Sig>> sigs; std::vector<std::pair<int, Chan>> band; std::vector<Ev> fixed;
	struct T { u32 grp; std::vector<std::pair<int, std::shared_ptr<Style>>> st; }; struct G { u32 grp; std::vector<std::pair<int, int>> v; }; struct M { u32 grp; std::vector<std::array<int, 3>> v; }; std::vector<T> styles; std::vector<G> grooves; std::vector<M> mutes; std::vector<std::pair<u32, Ev>> seq; };
struct Loader { std::function<std::shared_ptr<Dls>(const std::wstring&)> dls; std::function<std::shared_ptr<Style>(const std::wstring&)> sty; };

template <class F> static void chunks(const std::string& d, size_t o, size_t e, F&& f) { while (o + 8 <= e) { u32 id, s; memcpy(&id, &d[o], 4); memcpy(&s, &d[o + 4], 4); size_t b = o + 8, x = std::min(e, b + s); if ((id == 'FFIR' || id == 'TSIL') && b + 4 <= x) { memcpy(&id, &d[b], 4); f(id, b + 4, x, true); } else f(id, b, x, false); o = b + (size_t)s + (s & 1); } }
template <class T> static T at(const std::string& d, size_t o) { T v{}; if (o + sizeof v <= d.size()) memcpy(&v, &d[o], sizeof v); return v; }
static std::wstring wstr(const std::string& d, size_t b, size_t e) { std::wstring w; for (; b + 1 < e && at<u16>(d, b); b += 2) w += (wchar_t)at<u16>(d, b); return w; }
static std::string narrow(const std::wstring& w) { std::string s; for (wchar_t c : w) s += (char)c; return s; }
static Sig sigOf(const std::string& d, size_t o) { Sig s; int n = std::max<int>(1, (u8)d[o]), b = (u8)d[o + 1]; s.beat = 3072 / (b ? b : 256); s.bar = s.beat * n; s.grids = std::max<int>(1, at<u16>(d, o + 2)); return s; }
static int gridTime(const Sig& s, int g) { return g / s.grids * s.beat + g % s.grids * (s.beat / s.grids); }
static float secs(int v) { return v == (int)0x80000000 ? 0 : (float)std::pow(2., v / 65536. / 1200); }
static std::shared_ptr<Dls> parseDls(const std::string& d) {
	auto o = std::make_shared<Dls>(); if (d.size() < 12) return nullptr;
	auto wsmp = [&](size_t b, int& root, float& cents, float& gain, int& ls, int& le) { root = at<u16>(d, b + 4); cents = at<short>(d, b + 6); gain = std::pow(10.f, at<int>(d, b + 8) / 655360.f / 20); if (at<u32>(d, b + 16)) { size_t q = b + at<u32>(d, b); ls = at<int>(d, q + 8); le = ls + at<int>(d, q + 12); } };
	auto art = [&](size_t b, Art& a) { u32 n = at<u32>(d, b + 4); for (u32 k = 0; k < n && k < 64; k++) { size_t q = b + 8 + 12 * k; int src = at<u16>(d, q), ctl = at<u16>(d, q + 2), to = at<u16>(d, q + 4), v = at<int>(d, q + 8); float f = v / 65536.f; if (ctl) continue;
		if (!src) switch (to) { case 4: a.pan = f / 1000; break; case 3: a.cents = f; break; case 0x20C: a.hold = secs(v); break; case 0x500: a.fc = f < 14000 ? f : 0; break; case 0x206: a.v.a = secs(v); break; case 0x207: a.v.d = secs(v); break; case 0x209: a.v.r = secs(v); break; case 0x20A: a.v.s = f / 1000; break; case 0x30A: a.p.a = secs(v); break; case 0x30B: a.p.d = secs(v); break; case 0x30D: a.p.r = secs(v); break; case 0x30E: a.p.s = f / 1000; break; case 0x104: a.lfoHz = 440 * (float)std::pow(2., (f - 6900) / 1200); break; case 0x105: a.lfoWait = secs(v); break; }
		if (src == 1 && to == 3) a.vib = f; if (src == 1 && to == 1) a.trem = f / 10; if (src == 5 && to == 3) a.pitchBy = f; if (src == 2 && to == 0x500) a.fv = f; if (src == 3 && to == 0x207) a.v.kd = f; } };
	auto arts = [&](size_t b, size_t e, Art& a) { chunks(d, b, e, [&](u32 id, size_t b, size_t, bool) { if (id == '1tra' || id == '2tra') art(b, a); }); };
	chunks(d, 12, d.size(), [&](u32 id, size_t b, size_t e, bool) {
		if (id == 'snil') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id != ' sni') return; Instr in; u32 patch = 0; std::vector<bool> has; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) {
			if (id == 'hsni') { u32 k = at<u32>(d, b + 4); patch = (k & 0x7F7F) << 8 | at<u32>(d, b + 8) | (k & 0x80000000); }
			if (id == 'tral' || id == '2ral') arts(b, e, in.a);
			if (id == 'ngrl') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id != ' ngr' && id != '2ngr') return; Region r{ 0, 127, -1, -1, 0, 0, 0, 1, false }; bool own = false; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'hngr') { r.lo = at<u16>(d, b); r.hi = at<u16>(d, b + 2); r.v0 = at<u16>(d, b + 4); r.v1 = at<u16>(d, b + 6); if (r.v1 <= r.v0) { r.v0 = 0; r.v1 = 127; } } if (id == 'pmsw') { wsmp(b, r.root, r.cents, r.gain, r.ls, r.le); r.own = true; } if (id == 'knlw') r.wave = at<int>(d, b + 8); if (id == 'tral' || id == '2ral') { arts(b, e, r.a); own = true; } }); has.push_back(own); in.r.push_back(r); }); });
			for (size_t i = 0; i < in.r.size(); i++) if (!has[i]) in.r[i].a = in.a; o->ins[patch] = std::move(in); });
		if (id == 'lpvw') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id != 'evaw') return; Wave w; int bits = 16, ch = 1; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) {
			if (id == ' tmf') { ch = std::max<int>(1, at<u16>(d, b + 2)); w.rate = at<int>(d, b + 4); bits = std::max<int>(8, at<u16>(d, b + 14)); } if (id == 'pmsw') wsmp(b, w.root, w.cents, w.gain, w.ls, w.le);
			if (id == 'atad') { size_t n = (e - b) / (bits / 8 * ch); w.s.resize(n + 1); for (size_t i = 0; i < n; i++) w.s[i] = bits == 8 ? (short)(((u8)d[b + i * ch] - 128) << 8) : at<short>(d, b + i * 2 * ch); } }); o->w.push_back(std::move(w)); }); });
	return o;
}
static std::vector<std::pair<int, Chan>> parseBand(const std::string& d, size_t b, size_t e, const Loader& L, std::string* name = nullptr) {   // the inside of a DMBD form
	std::vector<std::pair<int, Chan>> out; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'OFNU' && name) chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'MANU') *name = narrow(wstr(d, b, e)); });
		if (id == 'libl') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id != 'nibl') return; Chan c; int ch = -1; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) {
			if (id == 'snib') { ch = at<int>(d, b + 24); u32 fl = c.fl = at<u32>(d, b + 28), p = at<u32>(d, b); if (fl & 3) c.patch = (p >> 16 & 127) << 16 | (p & 0x7F7F) | (p & 0x80000000); if (fl & 0x20) c.pan = (u8)d[b + 32]; if (fl & 0x40) c.vol = (u8)d[b + 33]; if (fl & 0x80) c.move = at<short>(d, b + 34); }
			if (id == 'FRMD') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'elif') c.dls = L.dls(wstr(d, b, e)); }); }); if (ch >= 0 && ch < 256) out.push_back({ ch, c }); }); });
	return out;
}
static std::shared_ptr<Style> parseStyle(const std::string& d, const Loader& L, size_t from = 12, size_t till = 0) {
	if (d.size() < 12) return nullptr; if (!till) till = d.size(); auto s = std::make_shared<Style>(); auto nameOf = [&](size_t b, size_t e, std::string& n) { chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'MANU') n = narrow(wstr(d, b, e)); }); };
	auto part = [&](size_t b, size_t e) { Part p; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) {
			if (id == 'htrp') { p.sg = sigOf(d, b); memcpy(p.vars, &d[b + 4], 128); p.id = d.substr(b + 132, 16); p.bars = std::max<int>(1, at<u16>(d, b + 148)); p.mode = (u8)d[b + 150]; }
			if (id == 'eton') { u32 z = std::max(22u, at<u32>(d, b)); for (size_t q = b + 4; q + 22 <= e; q += z) p.n.push_back({ at<int>(d, q), at<u32>(d, q + 4), at<int>(d, q + 8), at<short>(d, q + 12), at<u16>(d, q + 14), (u8)d[q + 16], (u8)d[q + 21] }); }
			if (id == 'evrc') { u32 z = std::max(28u, at<u32>(d, b)); for (size_t q = b + 4; q + 28 <= e; q += z) p.c.push_back({ at<int>(d, q), at<u32>(d, q + 4), at<int>(d, q + 8), at<int>(d, q + 12), at<short>(d, q + 16), at<short>(d, q + 18), at<short>(d, q + 20), at<short>(d, q + 22), (u8)d[q + 24], (u8)d[q + 25], (u8)d[q + 26], (u8)d[q + 27] }); } }); s->parts[p.id] = std::move(p); };
	chunks(d, from, till, [&](u32 id, size_t b, size_t e, bool) {
		if (id == 'hyts') s->sg = sigOf(d, b); if (id == 'OFNU') nameOf(b, e, s->name); if (id == 'DBMD') { Band x; x.ch = parseBand(d, b, e, L, &x.name); s->bands.push_back(std::move(x)); }
		if (id == 'trap') part(b, e);
		if (id == 'nttp') { Pat p; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) {
			if (id == 'trap') part(b, e);
			if (id == 'hntp') { p.sg = sigOf(d, b); p.lo = (u8)d[b + 4]; p.hi = (u8)d[b + 5]; p.emb = at<u16>(d, b + 6); p.bars = std::max<int>(1, at<u16>(d, b + 8)); } if (id == 'OFNU') nameOf(b, e, p.name); if (id == 'DBMD') p.bands = parseBand(d, b, e, L);
			if (id == 'ferp') chunks(d, b, e, [&](u32 id, size_t b, size_t, bool) { if (id == 'cfrp') p.refs.push_back({ d.substr(b, 16), at<u16>(d, b + 16), (u8)d[b + 18], (u8)d[b + 19] }); }); }); s->pats.push_back(std::move(p)); } });
	return s;
}
static std::shared_ptr<Song> parseSong(const std::string& d, const Loader& L) {
	if (d.size() < 12) return nullptr; auto s = std::make_shared<Song>();
	chunks(d, 12, d.size(), [&](u32 id, size_t b, size_t e, bool) {
		if (id == 'hges') { s->reps = at<int>(d, b); s->len = at<int>(d, b + 4); s->from = at<int>(d, b + 12); s->to = at<int>(d, b + 16); s->res = at<u32>(d, b + 20); }
		if (id == 'OFNU') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'MANU') s->name = narrow(wstr(d, b, e)); });
		if (id == 'lkrt') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { u32 grp = ~0u; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) {
			if (id == 'hkrt') grp = at<u32>(d, b + 20); u32 z = std::max(1u, at<u32>(d, b));
			if (id == 'rtet') for (size_t q = b + 4; q + 16 <= e; q += z) s->tempo.push_back({ at<int>(d, q), at<double>(d, q + 8) });
			if (id == 'smit') for (size_t q = b + 4; q + 8 <= e; q += z) s->sigs.push_back({ at<int>(d, q), sigOf(d, q + 4) });
			if (id == 'dnmc') { Song::G g{ grp }; for (size_t q = b + 4; q + 9 <= e; q += z) g.v.push_back({ at<int>(d, q), (u8)d[q + 8] }); s->grooves.push_back(std::move(g)); }
			if (id == 'droc') { u32 head = 0; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'hdrc') head = at<u32>(d, b); if (id != 'bdrc') return; Harm c{ at<int>(d, b + 36) }; c.scale = head & 0xFFFFFF; c.key = head >> 24; size_t q = b + 4 + at<u32>(d, b); u32 n = at<u32>(d, q), z = at<u32>(d, q + 4); for (u32 i = 0; i < n && i < 8; i++) { size_t k = q + 8 + i * z; c.s.push_back({ at<u32>(d, k), at<u32>(d, k + 4), at<u32>(d, k + 12), (u8)d[k + 16], (u8)d[k + 17] }); } if (n) s->chords.push_back(c); }); }
			if (id == 'KRAM') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'yalp') for (size_t q = b + 4; q + 4 <= e; q += 4) s->marks.push_back(at<int>(d, q)); });
			if (id == 'trcs') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'lrcs') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { int t = 0; std::string n; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'hrcs') t = at<int>(d, b + 4); if (id == 'nrcs') n = narrow(wstr(d, b, e)); }); for (char& c : n) c = (char)tolower(c); s->calls.push_back({ t, n }); }); });
			if (id == 'tges') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'lgsl') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { Trig t{}; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'higs') { t.t = at<int>(d, b); t.fl = at<u32>(d, b + 8); } if (id == 'FRMD') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'elif') t.to = narrow(wstr(d, b, e)); }); }); for (char& c : t.to) c = (char)tolower(c); s->trigs.push_back(t); }); });
			if (id == 'TPMD') s->emb.push_back({ grp, parseStyle(d, L, b, e) });
			if (id == 'tmrp') for (size_t q = b; q + 36 <= e; q++) if (at<u32>(d, q) == 'ccrp') { s->wet = at<float>(d, q + 24); break; }
			if (id == 'tvaw') for (size_t q = b; q + 80 <= e; q++) { if (at<u32>(d, q) == 'htaw') s->waveVol = (float)at<int>(d, q + 8); if (at<u32>(d, q) == 'hiaw') s->waveFrom.push_back((double)at<long long>(d, q + 8 + 24) / 1e7); if (at<u32>(d, q) == 'elif') s->wave = narrow(wstr(d, q + 8, e)); }
			if (id == 'etum') { Song::M m{ grp }; for (size_t q = b + 4; q + 12 <= e; q += z) m.v.push_back({ at<int>(d, q), at<int>(d, q + 4), at<int>(d, q + 8) }); s->mutes.push_back(std::move(m)); }
			if (id == 'rtts') { Song::T t{ grp }; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id != 'frts') return; int when = 0; std::shared_ptr<Style> st; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'pmts') when = at<int>(d, b); if (id == 'FRMD') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'elif') st = L.sty(wstr(d, b, e)); }); }); t.st.push_back({ when, st }); }); s->styles.push_back(std::move(t)); }
			if (id == 'TBMD') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'ldbl') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'dnbl') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'DBMD') for (auto& c : parseBand(d, b, e, L)) s->band.push_back(c); }); }); });
			if (id == 'tqes') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { u32 z = std::max(17u, at<u32>(d, b));
				if (id == 'ltve') for (size_t q = b + 4; q + 17 <= e; q += z) if ((u8)(d[q + 14] & 0xF0) == 0x90) { Ev v{ at<int>(d, q) + at<short>(d, q + 12), at<int>(d, q + 4), (u16)at<u32>(d, q + 8), 0, (u8)d[q + 15], (u8)d[q + 16] }; s->seq.push_back({ grp, v }); }
				if (id == 'lruc') for (size_t q = b + 4; q + 28 <= e; q += z) { Ev v{ at<int>(d, q) + at<short>(d, q + 16), at<int>(d, q + 4), (u16)at<u32>(d, q + 12), (u8)d[q + 24], 0, 0, (u8)d[q + 25], (u8)(d[q + 27] & 1), (u8)d[q + 26], at<short>(d, q + 18), at<short>(d, q + 20), at<short>(d, q + 22), at<int>(d, q + 8) }; if (v.kind) s->seq.push_back({ grp, v }); } }); }); }); });
	std::sort(s->marks.begin(), s->marks.end()); s->marks.erase(std::unique(s->marks.begin(), s->marks.end()), s->marks.end()); std::sort(s->tempo.begin(), s->tempo.end(), [](auto& a, auto& b) { return a.first < b.first; }); if (s->to <= s->from) s->to = s->len; return s->len > 0 ? s : nullptr;
}
template <class V> static const typename V::value_type* lastAt(const V& v, int t) { const typename V::value_type* r = nullptr; for (auto& x : v) if (std::get<0>(x) <= t && (!r || std::get<0>(x) >= std::get<0>(*r))) r = &x; return r; }
static bool muted(const Song& s, u32 grp, int t, u16& ch) { for (auto& m : s.mutes) if (m.grp & grp) { int best = -1, to = ch; for (auto& v : m.v) if (v[1] == ch && v[0] <= t && v[0] >= best) { best = v[0]; to = v[2]; } if (to == -1) return true; ch = (u16)to; break; } return false; }
static void addPat(const Style& st, const Pat& p, int pos, int end, std::vector<Ev>& out, const Song* s, u32 grp) {
	int lock[256]; memset(lock, -1, sizeof lock); for (auto& r : p.refs) { auto it = st.parts.find(r.id); if (it == st.parts.end()) continue; const Part& q = it->second; int var = r.lock && lock[r.lock] >= 0 ? lock[r.lock] : -1; if (var < 0) { std::vector<int> c; for (int i = 0; i < 32; i++) if (q.vars[i] & 0x1FFFFFFF) c.push_back(i); /* bit 29 alone: switched off */ if (c.empty()) continue; var = c[rand() % c.size()]; if (r.lock) lock[r.lock] = var; }
		int patEnd = pos + p.bars * p.sg.bar, len = q.bars * q.sg.bar; for (int at0 = pos; at0 < patEnd && at0 < end; at0 += len) {
			for (auto& n : q.n) if (n.var >> var & 1) { int g = at0 + gridTime(q.sg, n.g), t = g + n.off; if (g >= patEnd || g >= end) continue; u16 ch = (u16)r.ch; if (s && muted(*s, grp, g, ch)) continue; out.push_back({ t, n.dur, ch, 0, (u8)(n.mv & 127), n.vel, 0, 0, 0, 0, 0, 0, 0, n.mv, (u8)(n.mode & 16 ? q.mode : n.mode), r.lvl, g }); }
			for (auto& c : q.c) if (c.var >> var & 1 && c.kind) { int g = at0 + gridTime(q.sg, c.g), t = g + c.off; if (g >= patEnd || g >= end) continue; u16 ch = (u16)r.ch; if (s && muted(*s, grp, g, ch)) continue; out.push_back({ t, c.dur, ch, c.kind, 0, 0, c.shape, (u8)(c.fl & 1), c.cc, c.v0, c.v1, c.v2, c.hold }); } } }
}
static std::vector<Ev> unroll(const Song& s) {   // all notes of one pass; variations are drawn anew each time
	std::vector<Ev> out = s.fixed; for (auto& q : s.seq) { Ev v = q.second; if (!muted(s, q.first, v.t, v.ch)) out.push_back(v); }
	for (auto& t : s.styles) { const Song::G* g = nullptr; for (auto& x : s.grooves) if (x.grp & t.grp) { g = &x; break; }
		for (int pos = 0; pos < s.len;) { int next = s.len; for (auto& x : t.st) if (x.first > pos) next = std::min(next, x.first); if (g) for (auto& x : g->v) if (x.first > pos) next = std::min(next, x.first); auto st = lastAt(t.st, pos); auto gr = g ? lastAt(g->v, pos) : nullptr; int lv = gr ? gr->second : 1; std::vector<const Pat*> c; if (st && st->second) for (auto& p : st->second->pats) if (!p.emb && p.lo <= lv && lv <= p.hi && !p.refs.empty()) c.push_back(&p);
			if (c.empty()) { pos = next; continue; } const Pat& p = *c[rand() % c.size()]; int end = std::min(next, pos + p.bars * p.sg.bar); addPat(*st->second, p, pos, end, out, &s, t.grp); pos = end; } }
	for (auto& x : s.emb) if (x.second) for (auto& p : x.second->pats) for (int pos = 0; pos < s.len; pos += p.bars * p.sg.bar) addPat(*x.second, p, pos, s.len, out, &s, x.first);
	std::stable_sort(out.begin(), out.end(), [](const Ev& a, const Ev& b) { return a.t < b.t; }); return out;
}

