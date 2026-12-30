// pad.cpp: the controller plays mouse and keyboard of a strategy game (keys: db/dbuihotkey.dat of the game)
#include "pad.h"
#include <algorithm>
void inKey(int, bool); void inMouse(int, int); void inButton(int, bool); void inWheel(int); extern int g_mx, g_my, g_w, g_h; double g_arrow = -1;
// the world is drawn into a window that stops above the bottom panel, the menus fill the whole picture
static u64 s_world; void sawView(u32 x, u32 y, u32 w, u32 h) { if (!x && !y && w == (u32)g_w && h < (u32)g_h && h > (u32)g_h * 3 / 4) s_world = clockMs(); }
bool playing() { static int was = -1; bool p = clockMs() - s_world < 600; if (p != was) { was = p; say(p ? "in the match" : "in the menus"); } return p; }
// tap: a short press, hold: a long one, with: held together with the long one
struct Key { u32 m; int tap, hold, with; };
static const Key GAME[] = {
	{ P_Y, VK_TAB, 'H' },                    // next free citizen, long: town centre
	{ P_RB, 'A', 'T' },                      // attack while moving, long: stand ground
	{ P_VIEW, VK_OEM_COMMA, VK_F2 },         // next free soldier, long: all free citizens
	{ P_L3, VK_HOME }, { P_R3, VK_SPACE },   // view back to the middle, view to the last event
	{ P_MENU, VK_F10 },
	{ P_UP, '1', '1', VK_CONTROL }, { P_RIGHT, '2', '2', VK_CONTROL }, { P_DOWN, '3', '3', VK_CONTROL }, { P_LEFT, '4', '4', VK_CONTROL } },   // groups, long: make the group
	MENU[] = { { P_B, VK_ESCAPE }, { P_MENU, VK_ESCAPE }, { P_VIEW, VK_RETURN }, { P_UP, VK_UP }, { P_DOWN, VK_DOWN }, { P_LEFT, VK_LEFT }, { P_RIGHT, VK_RIGHT } };
void inChar(u32); static int s_typing = -1;   // the text field takes one key a picture: Home, 32 times Delete, then the name
static void typeStep() { if (s_typing < 0) return; int k = s_typing++, v = k < 2 ? VK_HOME : VK_DELETE; if (k < 66) { inKey(v, !(k & 1)); return; } SYSTEMTIME t; GetLocalTime(&t); char n[40]; snprintf(n, sizeof n, "Game %02d-%02d %02d-%02d", t.wDay, t.wMonth, t.wHour, t.wMinute); size_t i = k - 66; if (n[i]) inChar(n[i]); else s_typing = -1; }
void padTick(const Pad& p, float dt) {
	struct St { float t = 0, tap = 0; bool on = false, held = false; }; static St st[2][16]; static bool any, L, R, inGame, shift, del, esc; static float fx, fy, wheel, bt; static bool walk[4]; static u32 blocked;
	static const int WALK[] = { VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT }; auto key = [](bool& s, int k, bool on) { if (s != on) inKey(k, s = on); }; auto mouse = [](bool& s, int b, bool on) { if (s != on) inButton(b, s = on); };
	auto run = [&](const Key* K, size_t n, St* s, u32 b) { for (size_t i = 0; i < n; i++) { St& q = s[i]; const Key& k = K[i]; bool d = b & k.m; if (q.tap > 0 && (q.tap -= dt) <= 0) inKey(k.tap, false);
		if (!k.hold) { if (d != q.on) inKey(k.tap, d); } else if (d) { q.t += dt; if (!q.held && q.t > .45f) { q.held = true; if (k.with) inKey(k.with, true); inKey(k.hold, true); } } else if (q.on) { if (q.held) { inKey(k.hold, false); if (k.with) inKey(k.with, false); } else { inKey(k.tap, true); q.tap = .1f; } q.held = false; q.t = 0; }
		q.on = d; } };
	u32 b = p.there ? p.b : 0; bool game = playing();
	if (game != inGame) { run(inGame ? GAME : MENU, inGame ? std::size(GAME) : std::size(MENU), st[inGame], 0); for (int i = 0; i < 4; i++) key(walk[i], WALK[i], false); mouse(L, 0, false); mouse(R, 1, false); key(shift, VK_SHIFT, false); key(del, VK_DELETE, false); key(esc, VK_ESCAPE, false); inGame = game; blocked = b; }
	if (!p.there && !any) return; any = p.there; blocked &= b; b &= ~blocked;
	auto shape = [](float x, float y, float& ox, float& oy) { float l = std::sqrt(x * x + y * y); if (l < .16f) { ox = oy = 0; return 0.f; } float k = std::min(1.f, (l - .16f) / .78f), s = k * k * .75f + k * .25f; ox = x * s / l; oy = y * s / l; return k; };
	float lx, ly, rx, ry; shape(p.there ? p.lx : 0, p.there ? -p.ly : 0, lx, ly); float r = shape(p.there ? p.rx : 0, p.there ? -p.ry : 0, rx, ry), ax = std::abs(rx), ay = std::abs(ry);
	float v = 1000 * g_h / 720.f * dt; fx += lx * v; fy += ly * v; if (int x = (int)fx, y = (int)fy; x || y) { fx -= x; fy -= y; inMouse(g_mx + x, g_my + y); }
	if (game) { static float own; float& speed = M<float>(0x99E994); if (r > .2f) { if (!own) say("scroll speed %g", own = speed > 0 ? speed : .5f); speed = own * (.08f + .42f * r * r); } else if (own) speed = own, own = 0; }   // the map follows the stick slowly or fast
	mouse(L, 0, b & P_A); mouse(R, 1, b & P_X); bool go = r > .2f; key(walk[0], VK_UP, go && ry < 0 && ay > ax * .41f); key(walk[1], VK_DOWN, go && ry > 0 && ay > ax * .41f); key(walk[2], VK_LEFT, go && rx < 0 && ax > ay * .41f); key(walk[3], VK_RIGHT, go && rx > 0 && ax > ay * .41f);
	float z = p.there ? p.rt - p.lt : 0; if (std::abs(z) > .2f) { if ((wheel -= dt) <= 0) { inWheel(z > 0 ? 120 : -120); wheel = .16f - .1f * std::abs(z); } } else wheel = 0;
	if (game) { key(shift, VK_SHIFT, b & P_LB); bool d = (b & P_B) && (b & P_LB); bt = d ? bt + dt : 0; key(del, VK_DELETE, bt > .5f); key(esc, VK_ESCAPE, (b & P_B) && !(b & P_LB)); }   // LB with B held half a second: removes what is chosen
	{ static bool was; bool y = !game && b & P_Y; if (y && !was && s_typing < 0) s_typing = 0; typeStep(); was = y; }   // in a menu: Y writes a name for a saved game
	run(game ? GAME : MENU, game ? std::size(GAME) : std::size(MENU), st[game], b);
}
