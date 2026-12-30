// app.cpp: Empires: Dawn of the Modern World on the Xbox One (developer mode): a window, a picture chain, the controller, and the packed game files from the app's folder or a USB drive
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include <unknwn.h>
#include <windows.h>
#include <fileapifromapp.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <winrt/Windows.ApplicationModel.Activation.h>
#include <winrt/Windows.ApplicationModel.Core.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Gaming.Input.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.Search.h>
#include <winrt/Windows.System.Display.h>
#include <winrt/Windows.System.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.ViewManagement.h>
#include <array>
#include <atomic>
#include <filesystem>
#include <thread>
#include "../rt/rt.h"
#include "../rt/pad.h"
namespace fs = std::filesystem; using namespace winrt::Windows::ApplicationModel::Core; using namespace winrt::Windows::Gaming::Input; using namespace winrt::Windows::UI::Core;
int runGuest(const std::wstring&); bool mountPack(HANDLE); void inKey(int, bool); void sampler(HANDLE, double, double, std::wstring); void inChar(u32); void inMouse(int, int); void inButton(int, bool); void postMsg(u32, u32, u32); void setMuted(bool); extern bool g_trace; void countCalls();
static winrt::agile_ref<CoreWindow> g_window{ nullptr }; static std::atomic<bool> g_visible{ true }; static std::atomic<bool> g_test{ false };
static std::mutex s_pm; static Pad s_pad; static float s_lo, s_hi;
void padShake(float lo, float hi) { std::lock_guard l(s_pm); s_lo = lo; s_hi = hi; }
static void pads() { winrt::init_apartment(); GamepadVibration sent{}; for (;; Sleep(8)) { auto all = Gamepad::Gamepads(); Pad p; if (all.Size() && g_visible) { auto g = all.GetAt(0); auto r = g.GetCurrentReading(); p.there = true; p.b = (u32)r.Buttons; p.lt = (float)r.LeftTrigger; p.rt = (float)r.RightTrigger; p.lx = (float)r.LeftThumbstickX; p.ly = (float)r.LeftThumbstickY; p.rx = (float)r.RightThumbstickX; p.ry = (float)r.RightThumbstickY; GamepadVibration v{}; { std::lock_guard l(s_pm); v.LeftMotor = s_lo; v.RightMotor = s_hi; } if (!(v == sent)) { g.Vibration(v); sent = v; } } std::lock_guard l(s_pm); s_pad = p; } }
// a test without a controller: test.txt holds lines like the PC's script
static std::vector<std::array<std::string, 3>> s_script; static size_t s_at; static Pad s_fake; static std::string s_shotName; static double s_fps;
static double now() { LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return (double)c.QuadPart / f.QuadPart; }
bool pumpWindow() { return true; }
void frameDone() {
	while (!g_visible && !g_test) Sleep(50); static double t0 = now(), last = t0; double n = now(), t = n - t0; static int cnt; static double sec, worst; worst = std::max(worst, n - last); cnt++; if (t - sec >= 5) { s_fps = cnt / (t - sec); extern double g_presentMs, g_waitMs; say("%.1f pictures/s, slowest %.0f ms, screen %.1f ms, waiting for the drawing %.1f ms", s_fps, worst * 1000, g_presentMs / cnt, g_waitMs / cnt); g_presentMs = g_waitMs = 0; cnt = 0; sec = t; worst = 0; }
	Pad p; { std::lock_guard l(s_pm); p = s_pad; } if (g_test) { static float rx, ry, tx, ty; static double tap; if (rx || ry) { float a = std::clamp(rx, -200.f, 200.f), b = std::clamp(ry, -200.f, 200.f); rx -= a; ry -= b; inMouse(g_w / 2 + (int)a, g_h / 2 + (int)b); } else if (tx || ty) { rx = tx; ry = ty; tx = ty = 0; tap = t + .45; } static double up; if (tap && t > tap && !rx && !ry && !tx && !ty) { tap = 0; up = t + .3; } static int key; static bool dn; if (up && !key && !dn && t > up - .15) { inButton(0, true); dn = true; } if (up && t >= up) { if (key) inKey(key, false); else inButton(0, false); up = 0; key = 0; dn = false; } while (s_at < s_script.size() && t >= atof(s_script[s_at][0].c_str())) { auto& s = s_script[s_at++]; say("script: %s %s", s[1].c_str(), s[2].c_str()); if (s[1] == "pad") { s_fake = Pad{}; s_fake.there = true; sscanf(s[2].c_str(), "%x,%f,%f,%f,%f,%f,%f", &s_fake.b, &s_fake.lx, &s_fake.ly, &s_fake.rx, &s_fake.ry, &s_fake.lt, &s_fake.rt); } else if (s[1] == "click") { int x = 0, y = 0; sscanf(s[2].c_str(), "%d,%d", &x, &y); inMouse(x, y); up = t + .25; } else if (s[1] == "key") { key = atoi(s[2].c_str()); inKey(key, true); up = t + .25; } else if (s[1] == "tap") { rx = ry = -4000; float x = 0, y = 0; sscanf(s[2].c_str(), "%f,%f", &x, &y); tx = x / .4035f; ty = y / .4035f; tap = t + .4; } else if (s[1] == "prof") { int n = atoi(s[2].c_str()); HANDLE me; DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &me, 0, FALSE, DUPLICATE_SAME_ACCESS); std::thread(sampler, me, 0., 12., g_save + L"/prof" + std::to_wstring(n) + L".txt").detach(); } else if (s[1] == "quit") { countCalls(); CoreApplication::Exit(); } } if (s_fake.there) p = s_fake; } padTick(p, (float)std::min(.1, n - last)); last = n;
}
IDXGISwapChain1* makeSwap(ID3D11Device* d) {
	winrt::com_ptr<IDXGIDevice1> x; d->QueryInterface(IID_PPV_ARGS(x.put())); x->SetMaximumFrameLatency(1); winrt::com_ptr<IDXGIAdapter> a; x->GetAdapter(a.put()); winrt::com_ptr<IDXGIFactory2> f; a->GetParent(IID_PPV_ARGS(f.put()));
	DXGI_SWAP_CHAIN_DESC1 s = {}; s.Width = 1920; s.Height = 1080; s.Format = DXGI_FORMAT_B8G8R8A8_UNORM; s.SampleDesc.Count = 1; s.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; s.BufferCount = 3; s.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD; IDXGISwapChain1* sc = nullptr; HRESULT h = f->CreateSwapChainForCoreWindow(d, winrt::get_unknown(g_window.get()), &s, nullptr, &sc); if (FAILED(h)) die("no window picture %08X", (u32)h); return sc;
}
void saveShot(ID3D11Device*, ID3D11DeviceContext*, ID3D11Texture2D*, int) { }
void drawExtra(ID3D11Device*, ID3D11DeviceContext*, ID3D11RenderTargetView*, int, int) { }
static DWORD WINAPI game(void*) {
	winrt::init_apartment(); std::error_code e; fs::path local(std::wstring_view(winrt::Windows::Storage::ApplicationData::Current().LocalFolder().Path())); bool test = fs::exists(local / "test.txt", e); g_save = (local / (test ? "test" : "saves")).wstring(); fs::create_directories(g_save, e); fs::create_directories(local / "game", e); g_test = test;
	if (test) { FILE* f = _wfopen((local / "test.txt").c_str(), L"r"); char a[64], b[64], c[128]; while (f && fscanf(f, "%63s %63s %127s", a, b, c) == 3) s_script.push_back({ a, b, c }); if (f) fclose(f); }
	ULARGE_INTEGER sp = {}; GetDiskFreeSpaceExW(local.c_str(), &sp, nullptr, nullptr); say("free space %llu MB", sp.QuadPart >> 20);
	std::vector<fs::path> places = { local / "game" }; try { for (auto const& d : winrt::Windows::Storage::KnownFolders::RemovableDevices().GetFoldersAsync().get()) if (!d.Path().empty()) places.push_back(fs::path(std::wstring_view(d.Path())) / "EmpiresDMW"); } catch (winrt::hresult_error const& x) { say("USB drives: %ls", x.message().c_str()); }
	// the game's files come in several packs, em1.pak ... em9.pak. A pack that was sent to the console moves on to the USB drive: copied, read back, and only then deleted here
	if (places.size() > 1) for (int i = 1; i < 10; i++) { const std::string n = "em" + std::to_string(i) + ".pak"; const fs::path from = places[0] / n, to = places[1] / n; if (!fs::exists(from, e)) continue; CreateDirectoryFromAppW(places[1].c_str(), nullptr); double t = now(); HANDLE a = CreateFileW(from.c_str(), GENERIC_READ, 1, nullptr, OPEN_EXISTING, 0, nullptr), b = CreateFileFromAppW(to.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
		if (a != INVALID_HANDLE_VALUE && b != INVALID_HANDLE_VALUE) { std::vector<char> x(4 << 20), y(4 << 20); bool good = true; u64 z = 0; DWORD g, k; while (good && ReadFile(a, x.data(), (DWORD)x.size(), &g, nullptr) && g) { good = WriteFile(b, x.data(), g, &k, nullptr) && k == g; z += g; } good = good && FlushFileBuffers(b); SetFilePointer(a, 0, nullptr, 0); SetFilePointer(b, 0, nullptr, 0); u64 c = 0; while (good && ReadFile(a, x.data(), (DWORD)x.size(), &g, nullptr) && g) { good = ReadFile(b, y.data(), g, &k, nullptr) && k == g && !memcmp(x.data(), y.data(), g); c += g; } good = good && c == z && z; ULARGE_INTEGER us = {}; GetDiskFreeSpaceExW(places[1].c_str(), &us, nullptr, nullptr); say("%s moved to the USB drive: %s, %llu MB, %.0f s, %llu MB left there", n.c_str(), good ? "yes" : "NO", z >> 20, now() - t, us.QuadPart >> 20); CloseHandle(a); CloseHandle(b); if (good) DeleteFileW(from.c_str()); else DeleteFileFromAppW(to.c_str()); }
		else { say("cannot move %s (%u)", n.c_str(), GetLastError()); if (a != INVALID_HANDLE_VALUE) CloseHandle(a); if (b != INVALID_HANDLE_VALUE) CloseHandle(b); } }
	fs::path app(std::wstring_view(winrt::Windows::ApplicationModel::Package::Current().InstalledLocation().Path())); int want = 1; if (FILE* f = _wfopen((app / "img" / "packs.txt").c_str(), L"r")) { fscanf(f, "%d", &want); fclose(f); }
	// opening a file on the USB drive takes Windows a second each: all at the same time
	std::vector<std::pair<HANDLE, fs::path>> open(want + 1); { std::vector<std::thread> T; for (int i = 1; i <= want; i++) T.emplace_back([&, i] { for (auto const& p : places) { HANDLE h = CreateFileFromAppW((p / ("em" + std::to_string(i) + ".pak")).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr); if (h != INVALID_HANDLE_VALUE) { open[i] = { h, p }; return; } } }); for (auto& t : T) t.join(); }
	int packs = 0; for (int i = 1; i <= want; i++) if (open[i].first) { if (mountPack(open[i].first)) { packs++; say("em%d.pak: %ls", i, open[i].second.c_str()); } else { CloseHandle(open[i].first); say("%ls: em%d.pak is damaged", open[i].second.c_str(), i); } }
	if (packs < want) { say("only %d of %d packs are here", packs, want); Sleep(4000); CoreApplication::Exit(); return 0; }
	extern std::wstring g_fonts; g_fonts = (app / "img" / "fonts").wstring();
	for (auto& x : s_script) if (x[1] == "world") _putenv_s("CMDLINE", x[2].c_str());   // a test: starts a map directly
	extern std::wstring g_patch; g_patch = (app / "img" / "patch").wstring() + L"\\";
	runGuest((app / "img").wstring()); countCalls(); CoreApplication::Exit(); return 0;
}
void gameOver(int code) { say("closing (%d)", code); if (code) { Sleep(200); TerminateProcess(GetCurrentProcess(), code); } CoreApplication::Exit(); Sleep(INFINITE); }
struct App : winrt::implements<App, IFrameworkViewSource, IFrameworkView> {
	IFrameworkView CreateView() { return *this; } void Load(winrt::hstring const&) { } void Uninitialize() { }
	void Initialize(CoreApplicationView const& v) { v.Activated([](auto&&, auto&&) { CoreWindow::GetForCurrentThread().Activate(); }); }
	void SetWindow(CoreWindow const& w) {
		g_window = w; using namespace winrt::Windows::UI::ViewManagement; ApplicationView::GetForCurrentView().SetDesiredBoundsMode(ApplicationViewBoundsMode::UseCoreWindow);
		w.VisibilityChanged([](auto&&, VisibilityChangedEventArgs const& a) { g_visible = a.Visible(); setMuted(!a.Visible()); }); SystemNavigationManager::GetForCurrentView().BackRequested([](auto&&, BackRequestedEventArgs const& a) { a.Handled(true); });   // B would leave the app
		w.KeyDown([](auto&&, KeyEventArgs const& a) { int k = (int)a.VirtualKey(); if (k < 0xC0) inKey(k, true); a.Handled(true); }); w.KeyUp([](auto&&, KeyEventArgs const& a) { int k = (int)a.VirtualKey(); if (k < 0xC0) inKey(k, false); a.Handled(true); }); w.CharacterReceived([](auto&&, CharacterReceivedEventArgs const& a) { inChar(a.KeyCode()); });   // a USB keyboard works too
	}
	void Run() { auto w = g_window.get(); w.Activate(); w.PointerCursor(nullptr); winrt::Windows::System::Display::DisplayRequest keep; keep.RequestActive(); std::thread(pads).detach(); CloseHandle(CreateThread(nullptr, 256 << 20, game, nullptr, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr)); w.Dispatcher().ProcessEvents(CoreProcessEventsOption::ProcessUntilQuit); }
};
int __stdcall wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) { winrt::init_apartment(); CoreApplication::Run(winrt::make<App>()); return 0; }
