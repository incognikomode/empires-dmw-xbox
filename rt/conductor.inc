// conductor.inc: Empires' music. Each piece is a DirectMusic script file (.spt): segments, styles and a small Basic-like script that picks the next part by how much is happening on the map.
// The rule from chord to note was fitted to the answers of Windows' own DirectMusic (ref/ask.py, ref/fit.py).

static bool s_mtest; static double s_mtime; static void mlog(const char* f, ...) { char b[600]; va_list v; va_start(v, f); vsnprintf(b, sizeof b, f, v); va_end(v); if (s_mtest) printf("%7.2f %s\n", s_mtime, b); else say("%s", b); }
static Harm plainChord() { Harm c{ 0 }; c.s.push_back({ 0x891, 0xAB5AB5, 1, 12, 0 }); c.scale = 0xAB5AB5; c.key = 0; return c; }
static int noteOf(const Harm& c, int lvl, u16 mv, int m) {   // -1: this note stays silent
	if (!m) return mv & 127; if (c.s.empty()) return -1; const Harm::S* s = &c.s[0]; for (auto& x : c.s) if (x.lv >> lvl & 1) { s = &x; break; }
	int o = mv >> 12, cp = mv >> 8 & 15, sp = mv >> 4 & 15, a = mv & 15, n; if (a > 7) a -= 16; bool in[12] = {}, any = false, snap = true; u32 sc = s->scale ? s->scale : c.scale; for (int i = 0; i < 24; i++) if (sc >> i & 1) in[(i + s->sr) % 12] = any = true; if (!any) for (bool& x : in) x = true;
	int P[24], np = 0; for (int i = 0; i < 24; i++) if (s->pat >> i & 1) P[np++] = i;
	if (m & 8 && cp < np) { if (m & 2) n = s->cr - 12 + P[cp]; else { std::vector<int> T; for (int i = 0; i < np; i++) for (int j = -3; j < 6; j++) T.push_back((s->cr % 12 + P[i] % 12) + 12 * j); std::sort(T.begin(), T.end()); T.erase(std::unique(T.begin(), T.end()), T.end()); size_t b = 0; for (size_t i = 1; i < T.size(); i++) if (std::abs(T[i] - c.key) <= std::abs(T[b] - c.key)) b = i; n = T[std::min(b + cp, T.size() - 1)]; } snap = sp > 0; }
	else if (m & 4) { n = m & 2 ? s->cr - 12 : c.key; sp += cp * 2; } else return -1;
	auto fits = [&](int x) { return in[((x % 12) + 12) % 12]; }; while (snap && !fits(n)) n++; while (sp > 0) if (fits(++n)) sp--; n += o * 12 + a; while (n < 0) n += 12; while (n > 127) n -= 12; return n;
}

// ---- the script ----
typedef std::vector<std::string> Line;
struct Piece { std::string name; std::shared_ptr<Dls> dls; std::map<std::string, std::shared_ptr<Style>> sty; std::map<std::string, std::shared_ptr<Song>> seg; std::map<std::string, std::vector<Line>> subs; std::vector<short> wave; int waveRate = 22050; };
static std::shared_ptr<Piece> s_piece; static std::map<std::string, int> s_vars; static std::map<std::string, std::string> s_objs; static bool s_musicLog = false;
static std::vector<Line> tokens(const std::string& t) {
	std::vector<Line> out(1); for (size_t i = 0; i < t.size();) { char c = (char)tolower(t[i]); if (c == '\n') { if (!out.back().empty()) out.emplace_back(); i++; } else if (c == '\'') while (i < t.size() && t[i] != '\n') i++; else if (c == '"') { size_t e = t.find_first_of("\"\n", i + 1); if (e == t.npos) e = t.size(); out.back().push_back(t.substr(i, e - i)); i = e < t.size() && t[e] == '"' ? e + 1 : e; }
		else if (isdigit((u8)c)) { std::string w; while (i < t.size() && isdigit((u8)t[i])) w += t[i++]; out.back().push_back(w); } else if (isalpha((u8)c) || c == '_') { std::string w; while (i < t.size() && (isalnum((u8)t[i]) || t[i] == '_')) w += (char)tolower(t[i++]); out.back().push_back(w); }
		else if ((u8)c <= 32) i++; else if (c == '<' && i + 1 < t.size() && (t[i + 1] == '>' || t[i + 1] == '=') || c == '>' && i + 1 < t.size() && t[i + 1] == '=') { out.back().push_back(t.substr(i, 2)); i += 2; } else { out.back().push_back(std::string(1, c)); i++; } } return out;
}
static int expr(const Line& l, size_t& i, int lv = 0) {
	static const std::map<std::string, int> K = { { "atimmediate", 0x40000000 }, { "issecondary", 0x80 }, { "iscontrol", 0x200 }, { "atgrid", 0x800 }, { "atbeat", 0x1000 }, { "atmeasure", 0x2000 }, { "nocutoff", 0x8000 }, { "atfinish", 0x800000 }, { "atmarker", 0x1000000 } };
	auto is = [&](const char* w) { return i < l.size() && l[i] == w; };
	if (lv == 0) { int v = expr(l, i, 1); while (is("or")) { i++; int w = expr(l, i, 1); v = v || w; } return v; } if (lv == 1) { int v = expr(l, i, 2); while (is("and")) { i++; int w = expr(l, i, 2); v = v && w; } return v; }
	if (lv == 2) { int v = expr(l, i, 3); for (;;) { std::string o = i < l.size() ? l[i] : ""; if (o != "=" && o != "<>" && o != "<" && o != ">" && o != "<=" && o != ">=") return v; i++; int w = expr(l, i, 3); v = o == "=" ? v == w : o == "<>" ? v != w : o == "<" ? v < w : o == ">" ? v > w : o == "<=" ? v <= w : v >= w; } }
	if (lv == 3) { int v = expr(l, i, 4); for (;;) { if (is("+")) { i++; v += expr(l, i, 4); } else if (is("-")) { i++; v -= expr(l, i, 4); } else return v; } }
	if (i >= l.size()) return 0; std::string w = l[i++]; if (w == "(") { int v = expr(l, i); if (is(")")) i++; return v; } if (w == "-") return -expr(l, i, 4); if (w == "not") return !expr(l, i, 4); if (w == "rand") { int n = expr(l, i, 4); return n > 0 ? 1 + rand() % n : 0; } if (isdigit((u8)w[0])) return atoi(w.c_str());
	auto k = K.find(w); return k != K.end() ? k->second : s_vars[w];
}
static void playSeg(const std::string& seg, u32 fl, const std::string& trans); static void stopSeg(const std::string& seg); static float s_vol, s_volTo, s_volStep;
static std::string objOfName(const std::string& n) { auto i = s_objs.find(n); return i != s_objs.end() ? i->second : n; }
static void runSub(const std::string& name, int deep = 0) {
	if (!s_piece || deep > 12) return; auto s = s_piece->subs.find(name); if (s == s_piece->subs.end()) return; auto keep = s_piece; const auto& L = s->second; if (s_musicLog) mlog("music: %s", name.c_str());
	auto skip = [&](size_t i, bool elses) { int d = 0; for (i++; i < L.size(); i++) { const Line& l = L[i]; if (l[0] == "if") d++; else if (l[0] == "end" && l.size() > 1 && l[1] == "if") { if (!d--) return i; } else if (!d && elses && (l[0] == "else" || l[0] == "elseif")) return i; } return i; };
	for (size_t i = 0; i < L.size(); i++) { const Line* l = &L[i]; const std::string& w = (*l)[0];
		if (w == "else" || w == "elseif") { i = skip(i, false); continue; } if (w == "end" || w == "dim" || w == "trace") continue;
		if (w == "if") { bool go = false; for (;;) { if (i >= L.size()) break; const Line& c = L[i]; if (c[0] == "end") break; if (c[0] == "else") { go = true; break; } size_t k = 1; if (expr(c, k)) { go = true; break; } i = skip(i, true); } (void)go; continue; }
		size_t k = 0; if (w == "set" && l->size() > 3) { if (l->size() == 4) { s_objs[(*l)[1]] = objOfName((*l)[3]); continue; } k = 3; } if (w == "call") k = 1;
		const std::string& a = (*l)[k]; if (l->size() > k + 2 && (*l)[k + 1] == ".") { const std::string& m = (*l)[k + 2]; std::string o = objOfName(a); if (m == "stop") stopSeg(o); else if (m == "play") { size_t q = k + 3; u32 fl = 0; std::string tr; if (q < l->size() && (*l)[q] != ",") fl = expr(*l, q); if (q + 1 < l->size() && (*l)[q] == ",") { q++; if ((*l)[q] != ",") expr(*l, q); if (q + 1 < l->size() && (*l)[q] == ",") tr = objOfName((*l)[q + 1]); } playSeg(o, fl, tr); } continue; }
		if (l->size() > k + 1 && (*l)[k + 1] == "=") { size_t q = k + 2; s_vars[a] = expr(*l, q); s_objs.erase(a); continue; }
		if (a == "setmastervolume") { size_t q = k + 1; int v = expr(*l, q), ms = 0; if (q < l->size() && (*l)[q] == ",") { q++; ms = expr(*l, q); } s_volTo = (float)v; s_volStep = ms > 0 ? std::fabs(s_volTo - s_vol) / (ms / 10.f) : 1e6f; continue; }
		if (s_piece->subs.count(a)) { runSub(a, deep + 1); if (s_piece != keep) return; } else { static int n; if (n++ < 10) mlog("music: unknown words in %s: %s", name.c_str(), a.c_str()); } }
}

// ---- playing ----
struct Tone { const Wave* w; std::shared_ptr<Dls> keep; const Art* a; u16 ch; u32 play; double pos, step, left; float g, pan, l = -1, r = -1, f1 = 0, f2 = 0, fk = 0; float sus, decay, age = 0, db = 0, off = -1, rel; int ls, le; };
struct Play { std::string name; std::shared_ptr<Song> s; u32 id; bool second, ring = false, over = false; int rep; double tick = 0; size_t next = 0; std::vector<Ev> ev; struct Cv { Ev e; double t0; }; std::vector<Cv> cv; double wait = 0, wave = -1; size_t call = 0, trig = 0; float fade = 1; };
struct Live { std::shared_ptr<Dls> dls; u32 patch = ~0u; float vol = 100, pan = 64, expr = 127, bend = 0; int move = 0; };
struct Fire { std::string sub, seg; u32 fl; double late; };
static Live s_ch[256]; static std::shared_ptr<Play> s_now; static std::vector<std::shared_ptr<Play>> s_queue, s_more; static std::vector<Tone> s_tones; static std::vector<Fire> s_fire; static u32 s_playId; static float s_user = 1, s_wet = -8; static int s_bar = 3072, s_beat = 768; static double s_late;
static double tempoAt(const Song& s, double t) { double v = 0; for (auto& x : s.tempo) if (x.first <= t) v = x.second; return v; }
static double s_bpm = 120;
static void setBand(const std::vector<std::pair<int, Chan>>& b) { for (auto& [n, c] : b) { Live& l = s_ch[n]; if (c.fl & 3) { l.patch = c.patch; l.dls = c.dls; } if (c.fl & 0x20) l.pan = c.pan; if (c.fl & 0x40) l.vol = c.vol; if (c.fl & 0x80) l.move = c.move; } }
static void unrollFor(Play& p) { p.ev = unroll(*p.s); if (!p.second) { const Harm plain = plainChord(); for (auto& e : p.ev) if (!e.kind && e.mode) { const Harm* c = &plain; for (auto& x : p.s->chords) if (x.t <= e.gt || c == &plain) c = &x; int n = noteOf(*c, e.lvl, e.mv, e.mode); if (n < 0) e.vel = 0; e.key = (u8)std::max(n, 0); e.mode = 0; } } }
static void begin(Play& p) {
	setBand(p.s->band); unrollFor(p); p.next = p.call = p.trig = 0; if (p.s->wet < 90) s_wet = p.s->wet; if (!p.second) { s_bar = 3072; s_beat = 768; if (auto g = lastAt(p.s->sigs, 0)) { s_bar = g->second.bar; s_beat = g->second.beat; } }
	if (!p.s->waveFrom.empty() && s_piece && !s_piece->wave.empty()) p.wave = p.s->waveFrom[rand() % p.s->waveFrom.size()] * s_piece->waveRate; if (s_musicLog) mlog("music: >> %s", p.name.c_str());
}
static void strike(const Ev& n, u32 play, double perTick) {
	Live& c = s_ch[n.ch]; if (!c.dls || !n.vel) return; int k0 = n.key; if (n.mode) { static const Harm plain = plainChord(); const Harm* h = &plain; if (s_now) for (auto& x : s_now->s->chords) if (x.t <= s_now->tick || h == &plain) h = &x; k0 = noteOf(*h, n.lvl, n.mv, n.mode); if (k0 < 0) return; }
	auto i = c.dls->ins.find(c.patch); if (i == c.dls->ins.end()) return; int key = std::clamp(k0 + c.move, 0, 127);
	for (auto& r : i->second.r) if (key >= r.lo && key <= r.hi && n.vel >= r.v0 && n.vel <= r.v1 && r.wave >= 0 && r.wave < (int)c.dls->w.size()) {
		const Wave& w = c.dls->w[r.wave]; if (w.s.size() < 2) continue; Tone t{ &w, c.dls, &r.a, n.ch, play }; t.g = (r.own ? r.gain : w.gain) * (n.vel * n.vel / 16129.f); t.pan = r.a.pan; if (r.a.fc > 0) { float hz = 440 * std::pow(2.f, (r.a.fc + r.a.fv * n.vel / 127 - 6900) / 1200); t.fk = 1 - std::exp(-6.2831853f * hz * 1.55f / 48000); } double semi = key - (r.own ? r.root : w.root) + ((r.own ? r.cents : w.cents) + r.a.cents) / 100.; t.pos = 0; t.step = w.rate / 48000. * std::pow(2., semi / 12); t.left = std::max(1, n.dur) * perTick;
		t.ls = r.own ? r.ls : w.ls; t.le = std::min<int>(r.own ? r.le : w.le, (int)w.s.size() - 1); if (t.le <= t.ls + 1) t.le = 0; t.sus = -96 * (1 - std::clamp(r.a.v.s, 0.f, 1.f)); t.decay = r.a.v.d * (r.a.v.kd ? (float)std::pow(2., r.a.v.kd * key / 128 / 1200) : 1); t.rel = std::max(.006f, r.a.v.r);
		if (s_tones.size() >= 128) { size_t q = 0; for (size_t k = 1; k < s_tones.size(); k++) if ((s_tones[k].off >= 0) > (s_tones[q].off >= 0) || (s_tones[k].off >= 0) == (s_tones[q].off >= 0) && s_tones[k].age > s_tones[q].age) q = k; s_tones.erase(s_tones.begin() + q); } s_tones.push_back(t); }
}
static float shapeOf(int k, float x) { x = std::clamp(x, 0.f, 1.f); switch (k) { case 1: return 1; case 2: return x * x * x; case 3: return 1 - (1 - x) * (1 - x) * (1 - x); case 4: return .5f - .5f * std::cos(x * 3.14159265f); } return x; }
static void curve(const Ev& e, float v) { Live& c = s_ch[e.ch]; if (e.kind == 3) c.bend = (v - 8192) / 8192 * 2; else if (e.kind == 4) { if (e.cc == 7) c.vol = v; if (e.cc == 10) c.pan = v; if (e.cc == 11) c.expr = v; } }
static void run(Play& p, double perTick) {   // moves one piece on by a block
	double to = p.tick + N / perTick; for (;;) { int end = p.rep > 0 ? p.s->to : p.s->len; double lim = std::min<double>(to, end);
		while (p.next < p.ev.size() && p.ev[p.next].t < lim) { const Ev& e = p.ev[p.next++]; if (!e.kind) strike(e, p.id, perTick); else { std::erase_if(p.cv, [&](auto& c) { return c.e.ch == e.ch && c.e.kind == e.kind && c.e.cc == e.cc; }); p.cv.push_back({ e, (double)e.t }); } }
		while (p.call < p.s->calls.size() && p.s->calls[p.call].first < lim) { auto& c = p.s->calls[p.call++]; s_fire.push_back({ c.second, "", 0, to - c.first }); } while (p.trig < p.s->trigs.size() && p.s->trigs[p.trig].t < lim) { auto& c = p.s->trigs[p.trig++]; s_fire.push_back({ "", c.to, c.fl, to - c.t }); }
		for (auto i = p.cv.begin(); i != p.cv.end();) { double x = to - i->t0; curve(i->e, i->e.v0 + (i->e.v1 - i->e.v0) * shapeOf(i->e.shape, i->e.dur > 0 ? (float)(x / i->e.dur) : 1)); if (x >= i->e.dur && (!i->e.back || x >= i->e.dur + i->e.hold)) { if (i->e.back) curve(i->e, i->e.v2); i = p.cv.erase(i); } else ++i; }
		if (to < end) break; if (p.rep <= 0) { p.over = true; break; } if (p.rep < 1 << 30) p.rep--; double back = end - p.s->from; to -= back; for (auto& c : p.cv) c.t0 -= back; unrollFor(p); p.next = p.call = p.trig = 0; while (p.next < p.ev.size() && p.ev[p.next].t < p.s->from) p.next++; while (p.call < p.s->calls.size() && p.s->calls[p.call].first < p.s->from) p.call++; } p.tick = to; }
static double waitFor(u32 fl) {   // ticks until the asked-for spot in the piece that is playing
	if (!s_now || s_now->over || fl & 0x40000000) return 0; const Song& s = *s_now->s; bool loop = s_now->rep > 0; double t = s_now->tick - s_late, end = loop ? s.to : s.len, at = -1;
	if (fl & 0x1000000 && !s.marks.empty()) { for (int m : s.marks) if (m >= t - .5 && m < end) { at = m; break; } if (at < 0) at = loop ? end + std::max(0, s.marks[0] - s.from) : end; }
	else if (fl & 0x800000) at = end; else if (int g = fl & 0x3000000 || fl & 0x2000 ? s_bar : fl & 0x1000 ? s_beat : fl & 0x800 ? s_beat / 4 : 0) at = std::min(std::ceil((t - .5) / g) * g, end); else return 0;
	return std::max(0., at - s_now->tick);
}
static std::shared_ptr<Play> makePlay(const std::string& n) { auto i = s_piece->seg.find(n); if (i == s_piece->seg.end()) { static int k; if (k++ < 10) mlog("music: no part %s in %s", n.c_str(), s_piece->name.c_str()); return nullptr; } auto p = std::make_shared<Play>(); p->name = n; p->s = i->second; p->id = ++s_playId; p->rep = p->s->reps == -1 ? 1 << 30 : p->s->reps; p->second = false; return p; }
static void playSeg(const std::string& n, u32 fl, const std::string& trans) {
	auto p = makePlay(n); if (!p) return; if (!(fl & 0x41803800)) fl |= p->s->res & 0x1803800; p->second = fl & 0x280; p->ring = fl & 0x8000; p->wait = waitFor(fl); if (s_musicLog) mlog("music: %s%s in %.0f ticks%s%s", p->second ? "+ " : "", n.c_str(), p->wait, trans.empty() ? "" : ", through ", trans.c_str());
	if (p->second) { s_more.push_back(p); return; } s_queue.clear(); if (auto t = trans.empty() ? nullptr : makePlay(trans)) { t->wait = p->wait; t->ring = p->ring; p->wait = -1; s_queue.push_back(t); } s_queue.push_back(p);
}
static void letGo(u32 play) { for (auto& t : s_tones) if (!play || t.play == play) t.left = std::min(t.left, 0.); }
static void stopSeg(const std::string& n) { if (s_now && s_now->name == n) { letGo(s_now->id); s_now = nullptr; } for (auto& p : s_more) if (p->name == n) letGo(p->id); std::erase_if(s_more, [&](auto& p) { return p->name == n; }); std::erase_if(s_queue, [&](auto& p) { return p->name == n; }); }
static void quiet() { s_now = nullptr; s_queue.clear(); s_more.clear(); s_fire.clear(); letGo(0); }
// a small hall: eight combs and two all-passes a side, after the reverb block of the game's Reverb.aud (3 s, highs .75 of that)
static void hall(const float* in, float* out, float wet) {
	static const int C[4] = { 1687, 1601, 2053, 2251 }, A[2] = { 347, 113 }; static struct Line2 { std::vector<float> b; size_t i = 0; float lp = 0; } comb[2][4], ap[2][2]; static bool up; if (!up) { up = true; for (int c = 0; c < 2; c++) { for (int k = 0; k < 4; k++) comb[c][k].b.assign(C[k] + c * 37, 0.f); for (int k = 0; k < 2; k++) ap[c][k].b.assign(A[k] + c * 19, 0.f); } }
	for (int i = 0; i < N; i++) for (int c = 0; c < 2; c++) { float x = in[2 * i + c] * .85f + in[2 * i + 1 - c] * .15f + 1e-18f, y = 0; for (auto& q : comb[c]) { float v = q.b[q.i], g = std::pow(10.f, -3.f * (float)q.b.size() / 48000 / 3.f); q.lp += (v - q.lp) * .72f; q.b[q.i] = x + q.lp * g; if (++q.i == q.b.size()) q.i = 0; y += v; } y *= .16f; for (auto& q : ap[c]) { float v = q.b[q.i], z = y + v * .6f; q.b[q.i] = z; if (++q.i == q.b.size()) q.i = 0; y = v - z * .6f; } out[2 * i + c] += y * wet; }
}
static void music(float* o) {   // adds the next N samples; the sound lock is held
	if (!s_piece) return; { static bool seeded; if (!seeded && !s_mtest) { LARGE_INTEGER q; QueryPerformanceCounter(&q); srand((u32)q.QuadPart); } seeded = true; } s_vol += std::clamp(s_volTo - s_vol, -s_volStep, s_volStep); static float g0; float g1 = .8f * s_user * std::pow(10.f, s_vol / 2000); if (s_now) if (double b = tempoAt(*s_now->s, s_now->tick); b >= 10 && b < 1000) s_bpm = b; double perTick = 60. * 48000 / (s_bpm * 768); static float dry[2 * N]; memset(dry, 0, sizeof dry);
	{ auto had = s_more; for (auto& p : had) { if (p->wait > 0) { p->wait -= N / perTick; if (p->wait <= 0) { begin(*p); p->tick = 0; p->wait = -1; } } else { if (p->wait == 0) { begin(*p); p->wait = -1; } run(*p, perTick); } } } std::erase_if(s_more, [](auto& p) { return p->over; });
	bool swap = !s_queue.empty() && s_queue[0]->wait >= 0 && (s_queue[0]->wait -= N / perTick) <= 0; if (s_now && !swap) { run(*s_now, perTick); if (s_now->over) { s_now = nullptr; swap = !s_queue.empty(); } } else if (!s_now && !s_queue.empty()) swap = true;
	if (swap) { if (s_now && !s_queue[0]->ring) letGo(s_now->id); s_now = s_queue[0]; s_queue.erase(s_queue.begin()); begin(*s_now); }
	if (!s_fire.empty()) { auto f = std::move(s_fire); s_fire.clear(); for (auto& x : f) { s_late = x.late; if (!x.sub.empty()) runSub(x.sub); else { std::string n = x.seg.substr(0, x.seg.rfind('.')); playSeg(n, x.fl, ""); } } s_late = 0; }
	{ auto wv = [&](Play& p) { if (p.wave < 0) return; auto& w = s_piece->wave; double st = s_piece->waveRate / 48000.; float g = std::pow(10.f, p.s->waveVol / 2000) / 32768; for (int k = 0; k < N; k++) { size_t i = (size_t)p.wave; if (i + 1 >= w.size()) { p.wave = 0; break; } float f = (float)(p.wave - i), x = (w[i] + (w[i + 1] - w[i]) * f) * g * p.fade; dry[2 * k] += x; dry[2 * k + 1] += x; p.wave += st; } }; if (s_now) wv(*s_now); for (auto& p : s_more) wv(*p); }
	for (auto& t : s_tones) { const Live& c = s_ch[t.ch]; const Art& a = *t.a; float dt = N / 48000.f; t.age += dt; float lv, pe = 0;
		if (t.age < a.v.a) { lv = t.age / a.v.a; t.db = 20 * std::log10(std::max(lv, 1e-4f)); } else if (t.off < 0) { t.db = t.decay > 0 ? std::max(t.sus, -96 * std::max(0.f, t.age - a.v.a - a.hold) / t.decay) : t.sus; }
		if (t.left <= 0 && t.off < 0) t.off = t.db; if (t.off >= 0 || t.left <= 0) { if (t.off <= 0 && t.rel > 0) t.db -= 96 * dt / t.rel; t.off = 0; } t.left -= N; lv = t.db <= -96 ? 0 : std::pow(10.f, t.db / 20);
		if (a.pitchBy) { pe = t.age < a.p.a ? t.age / a.p.a : a.p.d > 0 ? std::max(a.p.s, 1 - (t.age - a.p.a) / a.p.d) : a.p.s; pe *= a.pitchBy / 100; } float lfo = t.age > a.lfoWait ? std::sin((t.age - a.lfoWait) * a.lfoHz * 6.2831853f) : 0;
		float g = t.g * lv * c.vol * c.vol / 16129 * c.expr * c.expr / 16129 * (a.trem ? std::pow(10.f, a.trem * lfo / 20) : 1), pan = std::clamp((c.pan - 64) / 127 + t.pan + .5f, 0.f, 1.f), l = g * std::sqrt(1 - pan), r = g * std::sqrt(pan); if (t.l < 0) { t.l = a.v.a > 0 ? 0 : l; t.r = a.v.a > 0 ? 0 : r; }
		double step = t.step * (c.bend || pe || a.vib ? std::pow(2., (c.bend + pe + a.vib / 100 * lfo) / 12) : 1); const short* s = t.w->s.data(); size_t n = t.w->s.size() - 1;
		for (int k = 0; k < N; k++) { if (t.le) while (t.pos >= t.le) t.pos -= t.le - t.ls; size_t i = (size_t)t.pos; if (i >= n) { t.db = -200; break; } float f = (float)(t.pos - i), u = k / (float)N, x = (s[i] + (s[t.le && (int)i + 1 >= t.le ? t.ls : i + 1] - s[i]) * f) / 32768.f; if (t.fk) { t.f1 += (x - t.f1) * t.fk; t.f2 += (t.f1 - t.f2) * t.fk; x = t.f2; } dry[2 * k] += x * (t.l + (l - t.l) * u); dry[2 * k + 1] += x * (t.r + (r - t.r) * u); t.pos += step; } t.l = l; t.r = r; }
	std::erase_if(s_tones, [](const Tone& t) { return t.db <= -96 && (t.left <= 0 || t.db <= -200); });
	static float wet; wet += (std::pow(10.f, std::clamp(s_wet, -60.f, 0.f) / 20) - wet) * .05f; static float mix2[2 * N]; memcpy(mix2, dry, sizeof dry); hall(dry, mix2, wet); for (int k = 0; k < N; k++) { float g = g0 + (g1 - g0) * k / N; o[2 * k] += mix2[2 * k] * g; o[2 * k + 1] += mix2[2 * k + 1] * g; } g0 = g1;
}

// ---- loading ----
static std::vector<short> adpcm(const u8* d, size_t n, int ch, int block) {   // Microsoft ADPCM, both sides joined and every second sample dropped
	static const int AD[16] = { 230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230 }, C1[7] = { 256, 512, 0, 192, 240, 460, 392 }, C2[7] = { 0, -256, 0, 64, 0, -208, -232 }; std::vector<short> out; if (ch < 1 || ch > 2 || block < 7 * ch) return out; int hold = 0, cnt = 0, sum = 0; auto put = [&](int v) { sum += v; if (++cnt == ch) { sum /= ch; cnt = 0; if (hold++ & 1) out.push_back((short)sum); sum = 0; } };
	for (size_t b = 0; b + block <= n; b += block) { const u8* p = d + b; int pr[2], de[2], s1[2], s2[2]; for (int c = 0; c < ch; c++) pr[c] = std::min<int>(*p++, 6); auto w = [&] { short v; memcpy(&v, p, 2); p += 2; return (int)v; }; for (int c = 0; c < ch; c++) de[c] = w(); for (int c = 0; c < ch; c++) s1[c] = w(); for (int c = 0; c < ch; c++) s2[c] = w(); for (int c = 0; c < ch; c++) put(s2[c]); for (int c = 0; c < ch; c++) put(s1[c]);
		int c = 0; for (const u8* e = d + b + block; p < e; p++) for (int h = 4; h >= 0; h -= 4) { int q = *p >> h & 15, sq = q > 7 ? q - 16 : q, v = std::clamp((s1[c] * C1[pr[c]] + s2[c] * C2[pr[c]]) / 256 + sq * de[c], -32768, 32767); s2[c] = s1[c]; s1[c] = v; de[c] = std::max(16, AD[q] * de[c] / 256); put(v); if (ch == 2) c ^= 1; } } return out;
}
static std::string unstorage(const std::vector<u8>& f, const wchar_t* name) {   // one stream of a compound file
	auto rd = [&](size_t o) { u32 v = 0; if (o + 4 <= f.size()) memcpy(&v, &f[o], 4); return v; }; const u32 ss = 512; std::vector<u32> D, fat; for (int i = 0; i < 109; i++) D.push_back(rd(76 + 4 * i)); for (u32 x = rd(68), k = 0; x < 0xFFFFFFF0 && k < 9999; k++) { for (int i = 0; i < 127; i++) D.push_back(rd((x + 1) * ss + 4 * i)); x = rd((x + 1) * ss + 508); }
	for (u32 x : D) if (x < 0xFFFFFFF0) for (int i = 0; i < 128; i++) fat.push_back(rd((x + 1) * ss + 4 * i)); auto chain = [&](u32 n) { std::string o; for (size_t k = 0; n < 0xFFFFFFF0 && n < fat.size() && k < fat.size(); k++) { size_t a = (size_t)(n + 1) * ss; if (a + ss > f.size()) break; o.append((const char*)&f[a], ss); n = fat[n]; } return o; };
	std::string d = chain(rd(48)); for (size_t i = 0; i + 128 <= d.size(); i += 128) if (!wcsncmp((const wchar_t*)&d[i], name, 31)) { u32 a, z; memcpy(&a, &d[i + 116], 4); memcpy(&z, &d[i + 120], 4); std::string o = chain(a); if (z < o.size()) o.resize(z); return o; } return {};
}
static std::shared_ptr<Dls> bankFrom(const std::vector<u8>& f, bool good) { std::string b = unstorage(f, good ? L"High Quality Instruments.dls" : L"Low Quality Instruments.dls"); if (b.size() < 40) return nullptr; b.erase(0, 24); return parseDls(b); }   // 24 letters stand before the bank
static std::shared_ptr<Piece> loadPiece(const std::string& name, const std::string& d, std::shared_ptr<Dls> dls) {
	auto P = std::make_shared<Piece>(); P->name = name; P->dls = dls; auto low = [](std::string s) { for (char& c : s) c = (char)tolower(c); return s; }; struct Item { std::string alias; u32 id; size_t b, e; }; std::vector<Item> it;
	if (d.size() < 12 || at<u32>(d, 8) != 'CSMD') return nullptr;
	chunks(d, 12, d.size(), [&](u32 id, size_t b, size_t e, bool) { if (id == 'NCMD') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id == 'lsoc') chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool) { if (id != 'lboc') return; Item x{}; chunks(d, b, e, [&](u32 id, size_t b, size_t e, bool form) { if (id == 'aboc') x.alias = low(narrow(wstr(d, b, e))); else if (form && !x.id) { x.id = id; x.b = b; x.e = e; } }); it.push_back(x); }); });
		if (id == 'rscs') { std::string cur; for (auto& l : tokens(narrow(wstr(d, b, e)))) { if (l.empty()) continue; if (l[0] == "sub" && l.size() > 1) { cur = l[1]; P->subs[cur]; } else if (l[0] == "end" && l.size() > 1 && l[1] == "sub") cur.clear(); else if (!cur.empty()) P->subs[cur].push_back(l); } } });
	Loader L; L.dls = [&](const std::wstring&) { return dls; }; L.sty = [&](const std::wstring& f) { std::string n = low(narrow(f)); n = n.substr(0, n.rfind('.')); auto i = P->sty.find(n); if (i == P->sty.end()) { mlog("music: no style %s", n.c_str()); return std::shared_ptr<Style>(); } return i->second; };
	for (auto& x : it) if (x.id == 'TSMD') P->sty[x.alias] = parseStyle(d, L, x.b, x.e); for (auto& x : it) if (x.id == 'GSMD') if (auto s = parseSong(d.substr(x.b - 12, x.e - x.b + 12), L)) P->seg[x.alias] = s;
	for (auto& x : it) if (x.id == 'EVAW') { int ch = 0, bl = 0; chunks(d, x.b, x.e, [&](u32 id, size_t b, size_t e, bool) { if (id == ' tmf' && at<u16>(d, b) == 2) { ch = at<u16>(d, b + 2); P->waveRate = at<int>(d, b + 4) / 2; bl = at<u16>(d, b + 12); } if (id == 'atad' && ch) P->wave = adpcm((const u8*)&d[b], e - b, ch, bl); }); }
	return P;
}
static bool pieceReady() { return s_piece != nullptr; }
#ifndef MUSICTEST
bool readWhole(const std::wstring&, std::vector<u8>&); std::wstring hostPath(const char*);
static std::atomic<int> s_loadNo; static std::vector<std::string> s_later; static std::string s_musDir;
static void loadLater(std::string dir, std::string file, int no) {
	std::thread([=] { static std::mutex one; std::lock_guard o(one); static std::shared_ptr<Dls> bank; LARGE_INTEGER a, b, f; QueryPerformanceCounter(&a); std::vector<u8> d; if (!bank) { size_t q = dir.rfind("\\Music\\"); std::string p = (q == dir.npos ? std::string("C:\\FREE\\Data") : dir.substr(0, q)) + "\\moredata.ssa"; if (readWhole(hostPath(p.c_str()), d)) bank = bankFrom(d, true); mlog("music: the instruments are %s", bank ? "loaded" : "MISSING"); }
		d.clear(); std::shared_ptr<Piece> p; if (bank && readWhole(hostPath((dir + "\\" + file).c_str()), d)) p = loadPiece(file, std::string(d.begin(), d.end()), bank); QueryPerformanceCounter(&b); QueryPerformanceFrequency(&f); mlog("music: %s%s, %.1f s", file.c_str(), p ? "" : " could not be loaded", (b.QuadPart - a.QuadPart) / (double)f.QuadPart);
		std::lock_guard l(s_m); if (no != s_loadNo || !p) return; quiet(); s_objs.clear(); s_piece = p; auto w = std::move(s_later); s_later.clear(); for (auto& x : w) runSub(x); }).detach();
}
static u32 vtOf(const char* cls, int n, std::initializer_list<std::pair<int, Import>> own) { static u32 (*nope)(u32*) = [](u32*) -> u32 { static int k; if (k++ < 40) mlog("music: a function that is missing here, %s", where()); return 0x80004001; }; std::vector<Import> t(n, Import{ "?", 1, nope }); t[0] = { "QueryInterface", 3, FN { M(a[2]) = a[0]; M(a[0] + 8)++; return 0; } }; t[1] = { "AddRef", 1, FN { return ++M(a[0] + 8); } }; t[2] = { "Release", 1, FN { return M(a[0] + 8) ? --M(a[0] + 8) : 0; } }; for (auto& i : own) t[i.first] = i.second; return makeVtable(cls, t.data(), n); }
static u32 objOf(u32 vt) { u32 o = galloc(16); M(o) = vt; M(o + 4) = 0; M(o + 8) = 1; return o; }
static std::string wtext(u32 a) { std::string s; for (; a && M<u16>(a); a += 2) s += (char)M<u16>(a); return s; } static std::string wlow(u32 a) { std::string s = wtext(a); for (char& c : s) c = (char)tolower(c); return s; }
u32 newMusic(u32 cls, u32, u32 out) {
	static u32 script = vtOf("MusicScript", 13, { { 3, { "Init", 3, zero } }, { 4, { "CallRoutine", 3, FN { std::string n = wlow(a[1]); std::lock_guard l(s_m); if (s_piece && M(a[0] + 4) == (u32)s_loadNo) runSub(n); else s_later.push_back(n); return 0; } } }, { 7, { "SetVariableNumber", 4, FN { std::lock_guard l(s_m); s_vars[wlow(a[1])] = (int)a[2]; return 0; } } }, { 8, { "GetVariableNumber", 4, FN { std::lock_guard l(s_m); M(a[2]) = s_vars[wlow(a[1])]; return 0; } } } });
	static u32 path = vtOf("MusicPath", 8, { { 3, { "GetObjectInPath", 8, one } }, { 4, { "Activate", 2, zero } }, { 5, { "SetVolume", 3, zero } }, { 6, { "ConvertPChannel", 3, FN { M(a[2]) = a[1]; return 0; } } } });
	static u32 perf = vtOf("MusicPerformance", 54, { { 5, { "Stop", 5, FN { std::lock_guard l(s_m); quiet(); return 0; } } }, { 34, { "SetGlobalParam", 4, FN { if (M(a[1]) == 0xD2AC28B1 && a[3] == 4) { std::lock_guard l(s_m); int v = M<int>(a[2]); s_user = v <= -9000 ? 0.f : std::pow(10.f, std::min(v, 1000) / 2000.f); } return 0; } } }, { 38, { "CloseDown", 1, FN { std::lock_guard l(s_m); quiet(); return 0; } } }, { 44, { "InitAudio", 8, zero } }, { 48, { "CreateAudioPath", 4, FN { M(a[3]) = objOf(path); return 0; } } }, { 49, { "CreateStandardAudioPath", 5, FN { M(a[4]) = objOf(path); return 0; } } }, { 50, { "SetDefaultAudioPath", 2, zero } }, { 51, { "GetDefaultAudioPath", 2, FN { M(a[1]) = objOf(path); return 0; } } } });
	static u32 loader = vtOf("MusicLoader", 15, { { 3, { "GetObject", 4, FN { std::string f = wtext(a[1] + 0x138); int no; { std::lock_guard l(s_m); no = ++s_loadNo; quiet(); s_piece = nullptr; s_later.clear(); } size_t q = f.rfind('\\'); if (q != f.npos) f = f.substr(q + 1); loadLater(s_musDir, f, no); u32 o = objOf(script); M(o + 4) = no; M(a[3]) = o; return 0; } } }, { 4, { "SetObject", 2, zero } }, { 5, { "SetSearchDirectory", 4, FN { std::string d = wtext(a[2]); while (!d.empty() && d.back() == '\\') d.pop_back(); if (d.size() > 3 && d.compare(d.size() - 3, 3, "Low") == 0) d.replace(d.size() - 3, 3, "High"); s_musDir = d; mlog("music: folder %s", d.c_str()); return 0; } } }, { 6, { "ScanDirectory", 4, zero } }, { 7, { "CacheObject", 2, zero } }, { 8, { "ReleaseObject", 2, zero } }, { 9, { "ClearCache", 2, zero } }, { 10, { "EnableCache", 3, zero } }, { 11, { "EnumObject", 4, one } }, { 12, { "CollectGarbage", 1, zero } }, { 13, { "ReleaseObjectByUnknown", 2, zero } }, { 14, { "LoadObjectFromFile", 5, FN { M(a[4]) = objOf(path); return 0; } } } });
	static u32 composer = vtOf("MusicComposer", 10, {}); if (getenv("MUSLOG")) s_musicLog = true; startMixer();
	u32 vt = cls == 0xd2ac2881 ? perf : cls == 0xd2ac2892 ? loader : cls == 0xd2ac2890 ? composer : 0; if (!vt) { mlog("music: a kind of object that is missing, %08X", cls); return 0x80040154; } M(out) = objOf(vt); return 0;
}
u32 openStorage(u32 out) { static u32 stream = vtOf("Stream", 14, { { 3, { "Read", 4, FN { if (a[3]) M(a[3]) = a[2]; memset(P(a[1]), 0, a[2]); return 0; } } }, { 5, { "Seek", 5, zero } } }), stor = vtOf("Storage", 18, { { 3, { "CreateStream", 6, one } }, { 4, { "OpenStream", 6, FN { M(a[5]) = objOf(stream); return 0; } } } }); M(out) = objOf(stor); return 0; }   // the instruments are read by loadLater
#endif
