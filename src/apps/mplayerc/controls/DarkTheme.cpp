/*
 * (C) 2026 see Authors.txt
 *
 * This file is part of MPC-BE.
 *
 * MPC-BE is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or
 * (at your option) any later version.
 *
 * MPC-BE is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "stdafx.h"
#include "DarkTheme.h"
#include "../MainFrm.h" // AfxGetAppSettings()
#include "DSUtil/SysVersion.h"
#include <dwmapi.h>
#include <uxtheme.h>
#include <vssym32.h>  // BP_CHECKBOX / BP_RADIOBUTTON / CBS_* / RBS_*
#include <commctrl.h> // SetWindowSubclass
#include <shellapi.h> // SHGetStockIconInfo (UAC shield)

#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")

namespace DarkTheme
{
	namespace {
		// ---- undocumented uxtheme.dll ordinals (Windows 10 1809+) ----
		enum PreferredAppMode { APPMODE_DEFAULT, APPMODE_ALLOWDARK, APPMODE_FORCEDARK, APPMODE_FORCELIGHT, APPMODE_MAX };

		using fnAllowDarkModeForWindow          = bool (WINAPI*)(HWND, bool);
		using fnAllowDarkModeForApp             = bool (WINAPI*)(bool);              // 1809 (ord 135)
		using fnSetPreferredAppMode             = PreferredAppMode (WINAPI*)(PreferredAppMode); // 1903+ (ord 135)
		using fnFlushMenuThemes                 = void (WINAPI*)();
		using fnRefreshImmersiveColorPolicyState = void (WINAPI*)();

		fnAllowDarkModeForWindow           pAllowDarkModeForWindow = nullptr;
		fnAllowDarkModeForApp              pAllowDarkModeForApp    = nullptr;
		fnSetPreferredAppMode              pSetPreferredAppMode    = nullptr;
		fnFlushMenuThemes                  pFlushMenuThemes        = nullptr;
		fnRefreshImmersiveColorPolicyState pRefreshImmersiveColorPolicyState = nullptr;

		bool g_bApiChecked = false;
		bool g_bApiOk      = false;
		bool g_bAppAllowed = false;

		// cached theme brushes (owned by the OS at exit; never handed to MFC to delete)
		COLORREF g_clrFace = CLR_INVALID;
		COLORREF g_clrCtrl = CLR_INVALID;
		HBRUSH   g_hbrFace = nullptr;
		HBRUSH   g_hbrCtrl = nullptr;

		// Snapshot of the colours used by the R/G/B/Brightness sliders. Those sliders control the
		// theme, so painting them with the *live* colour makes the one being dragged change colour
		// under the cursor while the others wait for release. Instead they paint from this snapshot,
		// updated only when a drag ends (CommitThemeColors), so all four move together on release.
		COLORREF g_committedFace   = CLR_INVALID;
		COLORREF g_committedGroove = CLR_INVALID;
		COLORREF g_committedBorder = CLR_INVALID;

		bool Build1903orLater() {
			static const bool b = IsWindowsVersionOrGreaterBuild(HIBYTE(_WIN32_WINNT_WIN10), LOBYTE(_WIN32_WINNT_WIN10), 18362);
			return b;
		}

		// GetDpiForWindow and GetSystemMetricsForDpi are Windows 10 1607+. The dark dialogs need 1809, so
		// they are never CALLED on an older system - but a static import is resolved by the loader when the
		// process starts, so importing them would stop the player from starting at all on Windows 7 / 8.
		// Load them at runtime (as HighDPI.h does) and fall back to the screen DPI / unscaled metrics.
		using fnGetDpiForWindow        = UINT (WINAPI*)(HWND);
		using fnGetSystemMetricsForDpi = int  (WINAPI*)(int, UINT);
		fnGetDpiForWindow        pGetDpiForWindow        = nullptr;
		fnGetSystemMetricsForDpi pGetSystemMetricsForDpi = nullptr;
		bool g_bDpiApiChecked = false;

		void LoadDpiApi() {
			if (g_bDpiApiChecked) {
				return;
			}
			g_bDpiApiChecked = true;
			if (HMODULE hUser = GetModuleHandleW(L"user32.dll")) {
				pGetDpiForWindow        = (fnGetDpiForWindow)GetProcAddress(hUser, "GetDpiForWindow");
				pGetSystemMetricsForDpi = (fnGetSystemMetricsForDpi)GetProcAddress(hUser, "GetSystemMetricsForDpi");
			}
		}

		UINT DpiForWindow(HWND h) {
			LoadDpiApi();
			if (pGetDpiForWindow) {
				const UINT dpi = pGetDpiForWindow(h);
				if (dpi) {
					return dpi;
				}
			}
			UINT dpi = 96;
			if (HDC hdc = ::GetDC(nullptr)) {
				const int x = ::GetDeviceCaps(hdc, LOGPIXELSX);
				if (x > 0) {
					dpi = static_cast<UINT>(x);
				}
				::ReleaseDC(nullptr, hdc);
			}
			return dpi;
		}

		int SystemMetricsForDpi(int nIndex, UINT dpi) {
			LoadDpiApi();
			if (pGetSystemMetricsForDpi) {
				return pGetSystemMetricsForDpi(nIndex, dpi);
			}
			return ::GetSystemMetrics(nIndex);
		}

		void LoadApi() {
			if (g_bApiChecked) {
				return;
			}
			g_bApiChecked = true;

			if (!SysVersion::IsWin10v1809orLater()) {
				return;
			}

			HMODULE hUx = GetModuleHandleW(L"uxtheme.dll");
			if (!hUx) {
				hUx = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
			}
			if (!hUx) {
				return;
			}

			pAllowDarkModeForWindow = (fnAllowDarkModeForWindow)GetProcAddress(hUx, MAKEINTRESOURCEA(133));
			if (Build1903orLater()) {
				pSetPreferredAppMode = (fnSetPreferredAppMode)GetProcAddress(hUx, MAKEINTRESOURCEA(135));
			} else {
				pAllowDarkModeForApp = (fnAllowDarkModeForApp)GetProcAddress(hUx, MAKEINTRESOURCEA(135));
			}
			pFlushMenuThemes                  = (fnFlushMenuThemes)GetProcAddress(hUx, MAKEINTRESOURCEA(136));
			pRefreshImmersiveColorPolicyState = (fnRefreshImmersiveColorPolicyState)GetProcAddress(hUx, MAKEINTRESOURCEA(104));

			g_bApiOk = pAllowDarkModeForWindow && (pSetPreferredAppMode || pAllowDarkModeForApp);
		}

		// Structural colours - outlines, grid lines, sunken interiors, button faces - are derived from the
		// background with a FIXED offset rather than being ThemeRGB() bases of their own.
		//
		// A ThemeRGB base is scaled by the colour sliders, so the gap between two of them shrinks with the
		// tint and vanishes entirely as the theme colour approaches black: at R/G/B = 0 every one of them
		// evaluates to the same black and the dialog loses all its boundaries - buttons, text boxes, drop-
		// downs, group boxes and the slider channel are simply not there any more. Offsetting from the
		// background instead keeps the separation constant whatever the tint is. The offsets below are the
		// gaps the old bases produced at the default settings, so nothing shifts for anyone who has not
		// turned the colour right down.
		COLORREF Shade(COLORREF c, int delta) {
			// delta > 0 lightens, < 0 darkens. If there is no headroom that way - a theme at either extreme -
			// it goes the other, so the two colours can never land on each other.
			const int lum = (GetRValue(c) * 30 + GetGValue(c) * 59 + GetBValue(c) * 11) / 100;
			int d = delta;
			if ((delta > 0 && lum + delta > 255) || (delta < 0 && lum + delta < 0)) {
				d = -delta;
			}
			auto ch = [d](int v) { const int r = v + d; return r < 0 ? 0 : (r > 255 ? 255 : r); };
			return RGB(ch(GetRValue(c)), ch(GetGValue(c)), ch(GetBValue(c)));
		}

		void EnsureBrushes() {
			const COLORREF clrFace = FaceColor();
			const COLORREF clrCtrl = CtrlBackColor();
			if (clrFace != g_clrFace || !g_hbrFace) {
				if (g_hbrFace) {
					::DeleteObject(g_hbrFace);
				}
				g_hbrFace = ::CreateSolidBrush(clrFace);
				g_clrFace = clrFace;
			}
			if (clrCtrl != g_clrCtrl || !g_hbrCtrl) {
				if (g_hbrCtrl) {
					::DeleteObject(g_hbrCtrl);
				}
				g_hbrCtrl = ::CreateSolidBrush(clrCtrl);
				g_clrCtrl = clrCtrl;
			}
		}

		// Windows' DrawFocusRect XORs against whatever is underneath, which on this dark palette lands almost
		// invisible - so the dotted keyboard-focus marker effectively vanished when tabbing between controls.
		// Draw the same dotted rectangle ourselves in a light colour so it actually reads on dark.
		void DrawDarkFocusRect(HDC hdc, const RECT& rc) {
			LOGBRUSH lb = { BS_SOLID, RGB(150, 155, 160), 0 };
			HPEN pen = ::ExtCreatePen(PS_COSMETIC | PS_ALTERNATE, 1, &lb, 0, nullptr);
			if (!pen) {
				return;
			}
			HGDIOBJ oldPen = ::SelectObject(hdc, pen);
			HGDIOBJ oldBrush = ::SelectObject(hdc, ::GetStockObject(NULL_BRUSH));
			::Rectangle(hdc, rc.left, rc.top, rc.right, rc.bottom);
			::SelectObject(hdc, oldBrush);
			::SelectObject(hdc, oldPen);
			::DeleteObject(pen);
		}

		// Group boxes (BS_GROUPBOX) are not repainted by Windows' native dark mode
		// (their frame and caption stay drawn with the classic black-on-light system
		// colors) and they do not emit NM_CUSTOMDRAW, so we subclass them and paint
		// the frame + caption ourselves.
		const UINT_PTR kGroupBoxSubclassId = 1;

		LRESULT CALLBACK GroupBoxSubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR /*uId*/, DWORD_PTR /*dw*/) {
			switch (msg) {
				case WM_ERASEBKGND: {
					CDC* pDC = CDC::FromHandle(reinterpret_cast<HDC>(wParam));
					CRect rc;
					::GetClientRect(hWnd, &rc);
					pDC->FillSolidRect(rc, FaceColor());
					return 1;
				}
				case WM_PAINT: {
					PAINTSTRUCT ps;
					CDC* pDC = CDC::FromHandle(::BeginPaint(hWnd, &ps));

					CRect rc;
					::GetClientRect(hWnd, &rc);
					pDC->FillSolidRect(rc, FaceColor());

					CString text;
					const int len = ::GetWindowTextLengthW(hWnd);
					if (len > 0) {
						::GetWindowTextW(hWnd, text.GetBuffer(len + 1), len + 1);
						text.ReleaseBuffer();
					}

					HFONT hFont = reinterpret_cast<HFONT>(::SendMessageW(hWnd, WM_GETFONT, 0, 0));
					CFont* pOldFont = hFont ? pDC->SelectObject(CFont::FromHandle(hFont)) : nullptr;

					const int textH = pDC->GetTextExtent(L"Ag").cy;

					CRect rcFrame = rc;
					rcFrame.top += textH / 2;
					CBrush brFrame(CtrlBorderColor()); // the shared control border, not a brighter one of its own
					pDC->FrameRect(rcFrame, &brFrame);

					if (!text.IsEmpty()) {
						const int x = rc.left + 9;
						const CSize ext = pDC->GetTextExtent(text);
						CRect rcGap(x - 2, rc.top, x + ext.cx + 2, rc.top + textH);
						pDC->FillSolidRect(rcGap, FaceColor()); // break the frame behind the caption

						const bool disabled = (::GetWindowLongW(hWnd, GWL_STYLE) & WS_DISABLED) != 0;
						pDC->SetBkMode(TRANSPARENT);
						pDC->SetTextColor(disabled ? RGB(110, 115, 120) : TextColor());
						CRect rcLabel(x, rc.top, rc.right - 4, rc.top + textH);
						pDC->DrawTextW(text, rcLabel, DT_LEFT | DT_SINGLELINE | DT_TOP);
					}

					if (pOldFont) {
						pDC->SelectObject(pOldFont);
					}

					::EndPaint(hWnd, &ps);
					return 0;
				}
				case WM_NCDESTROY:
					RemoveWindowSubclass(hWnd, GroupBoxSubclassProc, kGroupBoxSubclassId);
					break;
			}
			return DefSubclassProc(hWnd, msg, wParam, lParam);
		}

		// Push buttons: Windows 11 draws them rounded, optionally with an icon, but the dark
		// BUTTON visual style ("DarkMode_Explorer") is flat and drops the icon, while leaving
		// them un-themed keeps them light. So we owner-draw them: a rounded dark face (with
		// hover/pressed shades from the themed palette), the shared border (an accent for
		// the default button), the native icon + text, and a
		// focus rectangle. The default window proc still runs all the click/keyboard logic; we
		// only take over painting. dwRefData carries the hot (hover) state.
		const UINT_PTR kButtonSubclassId = 9;

		LRESULT CALLBACK ButtonSubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR /*uId*/, DWORD_PTR dwHot) {
			switch (msg) {
				case WM_MOUSEMOVE:
					if (!dwHot) {
						TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hWnd, 0 };
						::TrackMouseEvent(&tme);
						SetWindowSubclass(hWnd, ButtonSubclassProc, kButtonSubclassId, 1);
						::InvalidateRect(hWnd, nullptr, FALSE);
					}
					break;
				case WM_MOUSELEAVE:
					SetWindowSubclass(hWnd, ButtonSubclassProc, kButtonSubclassId, 0);
					::InvalidateRect(hWnd, nullptr, FALSE);
					break;
				case WM_ENABLE:
					// The property sheet enables/disables Apply as pages are modified. On that
					// transition the default button proc repaints itself light, bypassing our
					// owner-draw; swallow it and force our own dark repaint instead.
					::InvalidateRect(hWnd, nullptr, FALSE);
					return 0;
				case WM_ERASEBKGND:
					return 1;
				case WM_PAINT: {
					PAINTSTRUCT ps;
					HDC hdc = ::BeginPaint(hWnd, &ps);
					CDC* pDC = CDC::FromHandle(hdc);

					CRect rc;
					::GetClientRect(hWnd, &rc);

					const LONG    style    = ::GetWindowLongW(hWnd, GWL_STYLE);
					const LRESULT bst      = ::SendMessageW(hWnd, BM_GETSTATE, 0, 0);
					const bool    disabled = (style & WS_DISABLED) != 0;
					const bool    pressed  = (bst & BST_PUSHED) != 0;
					const bool    focused  = (bst & BST_FOCUS) != 0;
					const bool    hot      = dwHot != 0 && !disabled;
					const bool    isDef    = (style & BS_TYPEMASK) == BS_DEFPUSHBUTTON;

					pDC->FillSolidRect(rc, FaceColor()); // dialog bg behind the rounded corners

					const COLORREF face = ButtonFaceColor(disabled, pressed, hot);
					const COLORREF border = disabled ? Shade(FaceColor(), 38)
										  : isDef    ? RGB(76, 194, 255)
													 : Shade(FaceColor(), 62);

					CBrush brFace(face);
					CPen   penBd(PS_SOLID, 1, border);
					HGDIOBJ ob = pDC->SelectObject(brFace);
					HGDIOBJ op = pDC->SelectObject(penBd);
					pDC->RoundRect(rc.left, rc.top, rc.right, rc.bottom, 8, 8);
					pDC->SelectObject(ob);
					pDC->SelectObject(op);

					CString text;
					const int len = ::GetWindowTextLengthW(hWnd);
					if (len > 0) {
						::GetWindowTextW(hWnd, text.GetBuffer(len + 1), len + 1);
						text.ReleaseBuffer();
					}
					HICON hIcon = reinterpret_cast<HICON>(::SendMessageW(hWnd, BM_GETIMAGE, IMAGE_ICON, 0));
					// The UAC elevation shield (BCM_SETSHIELD) is drawn internally by the button and
					// is NOT returned by BM_GETIMAGE, so owner-drawing dropped it. When the button is
					// flagged (MarkUacShield), draw the system shield ourselves.
					if (::GetPropW(hWnd, L"MPC_UAC_SHIELD")) {
						static HICON s_hShield = nullptr; // cached once for the process lifetime
						if (!s_hShield) {
							// Load the large (32px) shield rather than the small (16px) one: we scale
							// it to the DPI-adjusted size below, and downscaling 32->size stays crisp
							// where upscaling a 16px source would blur (visible at 150-200% DPI).
							SHSTOCKICONINFO sii = { sizeof(sii) };
							if (SUCCEEDED(::SHGetStockIconInfo(SIID_SHIELD, SHGSI_ICON, &sii))) {
								s_hShield = sii.hIcon;
							} else {
								s_hShield = ::LoadIconW(nullptr, IDI_SHIELD);
							}
						}
						if (s_hShield) {
							hIcon = s_hShield;
						}
					}

					HFONT hFont = reinterpret_cast<HFONT>(::SendMessageW(hWnd, WM_GETFONT, 0, 0));
					CFont* pOldFont = hFont ? pDC->SelectObject(CFont::FromHandle(hFont)) : nullptr;
					pDC->SetBkMode(TRANSPARENT);
					pDC->SetTextColor(disabled ? RGB(120, 125, 130) : TextColor());

					// Scale the icon (UAC shield) by the DC's DPI so it isn't a tiny 16px glyph on a
					// button that Windows has scaled up at 150-200% display scaling.
					const int icon = hIcon ? ::MulDiv(16, pDC->GetDeviceCaps(LOGPIXELSY), 96) : 0;
					if (!text.IsEmpty() && (style & BS_MULTILINE)) {
						// Multi-line captions (e.g. the "AVI Splitter\nconfiguration" filter buttons)
						// must wrap: a single-line draw collapses the line break and overflows the
						// button. Word-wrap and centre the text block vertically.
						CRect rt(rc.left + 4, rc.top, rc.right - 4, rc.bottom);
						CRect calc = rt;
						pDC->DrawTextW(text, calc, DT_CENTER | DT_WORDBREAK | DT_CALCRECT);
						const int oy = (rc.Height() - calc.Height()) / 2;
						rt.top = rc.top + (oy > 0 ? oy : 0);
						pDC->DrawTextW(text, rt, DT_CENTER | DT_WORDBREAK);
					} else {
						// Measure the *rendered* width with DT_CALCRECT so the "&" accelerator prefix
						// isn't counted (GetTextExtent includes it, which shifted the caption left).
						int textW = 0;
						if (!text.IsEmpty()) {
							CRect calc(0, 0, 0, 0);
							pDC->DrawTextW(text, calc, DT_SINGLELINE | DT_CALCRECT);
							textW = calc.Width();
						}
						const int gap  = (hIcon && !text.IsEmpty()) ? 4 : 0;
						int x = rc.left + (rc.Width() - (icon + gap + textW)) / 2;
						const int cy = rc.top + rc.Height() / 2;
						if (hIcon) {
							::DrawIconEx(hdc, x, cy - icon / 2, hIcon, icon, icon, 0, nullptr, DI_NORMAL);
							x += icon + gap;
						}
						if (!text.IsEmpty()) {
							CRect rt(x, rc.top, rc.right, rc.bottom);
							pDC->DrawTextW(text, rt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
						}
					}
					if (pOldFont) {
						pDC->SelectObject(pOldFont);
					}

					if (focused && !disabled) {
						CRect fr = rc;
						fr.DeflateRect(3, 3);
						DrawDarkFocusRect(hdc, fr);
					}
					::EndPaint(hWnd, &ps);
					return 0;
				}
				case WM_NCDESTROY:
					::RemovePropW(hWnd, L"MPC_UAC_SHIELD");
					RemoveWindowSubclass(hWnd, ButtonSubclassProc, kButtonSubclassId);
					break;
			}
			return DefSubclassProc(hWnd, msg, wParam, lParam);
		}

		// The native LVS_EX_GRIDLINES are drawn with a light system colour that dark
		// mode does not change. We strip that style (see ThemeControl) and draw our own
		// grid, a shade darker than the control borders, over the default paint.
		void DrawListGridlines(HWND hWnd) {
			if ((GetWindowLongW(hWnd, GWL_STYLE) & LVS_TYPEMASK) != LVS_REPORT) {
				return;
			}
			const int count = static_cast<int>(::SendMessageW(hWnd, LVM_GETITEMCOUNT, 0, 0));
			if (count <= 0) {
				return;
			}

			HDC hdc = ::GetDC(hWnd);
			if (!hdc) {
				return;
			}

			CRect rcClient;
			::GetClientRect(hWnd, &rcClient);

			HWND hHeader = reinterpret_cast<HWND>(::SendMessageW(hWnd, LVM_GETHEADER, 0, 0));


			// The same colour the visual style uses for the separator between columns (a thin white
			// wash over the face), so every line of the grid looks alike.
			const COLORREF clrGrid = Shade(FaceColor(), 33);
			HPEN pen = ::CreatePen(PS_SOLID, 1, clrGrid);
			HGDIOBJ oldPen = ::SelectObject(hdc, pen);

			// Column geometry first: the grid must stop at the right edge of the LAST column. Header_GetItemRect
			// is relative to the header window, which is scrolled left when the list is scrolled horizontally, so
			// map the header's client origin into the list-view's client (otherwise everything stays at the
			// unscrolled positions).
			POINT hdrOrg = { 0, 0 };
			int cols = 0;
			int gridRight = rcClient.right;
			if (hHeader) {
				::ClientToScreen(hHeader, &hdrOrg);
				::ScreenToClient(hWnd, &hdrOrg); // hdrOrg.x = -horizontal scroll offset
				cols = static_cast<int>(::SendMessageW(hHeader, HDM_GETITEMCOUNT, 0, 0));
				int right = rcClient.left;
				for (int c = 0; c < cols; ++c) {
					RECT hr{};
					if (Header_GetItemRect(hHeader, c, &hr)) {
						const int r = hdrOrg.x + hr.right; // columns can be reordered, so take the furthest edge
						if (r > right) {
							right = r;
						}
					}
				}
				if (cols > 0 && right < gridRight) {
					gridRight = right;
				}
			}

			// horizontal line under each visible row, stopping at the last column. Running these out to the client
			// edge ruled the empty trailing space to the right of the last column, which the header itself leaves
			// blank - so the rows looked lined where the header was not.
			//
			// The vertical ones are the style's own: it draws a separator between the columns of a report list,
			// a couple of pixels left of the column edge - not under the header divider, which is why the grid
			// looked out of line (and why drawing ours at the edge as well made it a double line). So each row
			// paints that strip out and puts the line back on the edge. The background it paints with is read
			// from the row itself, so a selected or hot-tracked row keeps its own colour.
			const int band = ::MulDiv(2, static_cast<int>(DpiForWindow(hWnd)), 96);
			HBRUSH brGrid = ::CreateSolidBrush(clrGrid);
			const int top = static_cast<int>(::SendMessageW(hWnd, LVM_GETTOPINDEX, 0, 0));
			const int per = static_cast<int>(::SendMessageW(hWnd, LVM_GETCOUNTPERPAGE, 0, 0));
			for (int i = top; i <= top + per && i < count; ++i) {
				RECT r{}; r.left = LVIR_BOUNDS;
				::SendMessageW(hWnd, LVM_GETITEMRECT, i, reinterpret_cast<LPARAM>(&r));
				::MoveToEx(hdc, rcClient.left, r.bottom - 1, nullptr);
				::LineTo(hdc, gridRight, r.bottom - 1);

				if (r.bottom - 1 <= r.top) {
					continue;
				}
				for (int c = 0; c < cols; ++c) {
					RECT hr{};
					if (!Header_GetItemRect(hHeader, c, &hr)) {
						continue;
					}
					const int x = hdrOrg.x + hr.right - 1; // the pixel the header divider is drawn on
					if (x <= rcClient.left || x >= rcClient.right) {
						continue;
					}
					const int xSample = x - band - 1;
					if (xSample > hdrOrg.x + hr.left) {
						const COLORREF clrRow = ::GetPixel(hdc, xSample, r.top + 1);
						if (clrRow != CLR_INVALID) {
							RECT rcStrip = { x - band, r.top, x, r.bottom - 1 };
							HBRUSH brRow = ::CreateSolidBrush(clrRow);
							::FillRect(hdc, &rcStrip, brRow);
							::DeleteObject(brRow);
						}
					}
					RECT rcLine = { x, r.top, x + 1, r.bottom - 1 };
					::FillRect(hdc, &rcLine, brGrid);
				}
			}
			::DeleteObject(brGrid);

			::SelectObject(hdc, oldPen);
			::DeleteObject(pen);
			::ReleaseDC(hWnd, hdc);
		}

		// A report list-view draws faint column separators (and, past the last item, a light
		// "empty" strip) that the light system theme provides; on the dark background they show as
		// a bright vertical line (e.g. the empty Organize Favorites list) or a light band. Overpaint
		// the area from the last item's bottom down to the client bottom with the dark face colour.
		// For an empty list that is the whole body, which covers the stray column separator.
		void FillListEmptyArea(HWND hWnd) {
			if ((GetWindowLongW(hWnd, GWL_STYLE) & LVS_TYPEMASK) != LVS_REPORT) {
				return;
			}
			CRect rcClient;
			::GetClientRect(hWnd, &rcClient);

			int top = rcClient.top;
			const int count = static_cast<int>(::SendMessageW(hWnd, LVM_GETITEMCOUNT, 0, 0));
			if (count > 0) {
				RECT rcLast{}; rcLast.left = LVIR_BOUNDS;
				::SendMessageW(hWnd, LVM_GETITEMRECT, count - 1, reinterpret_cast<LPARAM>(&rcLast));
				top = rcLast.bottom;
			} else if (HWND hHeader = reinterpret_cast<HWND>(::SendMessageW(hWnd, LVM_GETHEADER, 0, 0))) {
				if (::IsWindowVisible(hHeader)) {
					RECT rh; ::GetClientRect(hHeader, &rh);
					top = rcClient.top + rh.bottom;
				}
			}
			if (top < rcClient.bottom) {
				if (HDC hdc = ::GetDC(hWnd)) {
					RECT rcEmpty = { rcClient.left, top, rcClient.right, rcClient.bottom };
					HBRUSH br = ::CreateSolidBrush(FaceColor());
					::FillRect(hdc, &rcEmpty, br);
					::DeleteObject(br);
					::ReleaseDC(hWnd, hdc);
				}
			}
		}

		// A list-view's column header (SysHeader32) is not darkened by SetWindowTheme
		// and it sends its NM_CUSTOMDRAW to the list-view (its parent), not to the
		// dialog, so we subclass the list-view and paint the header ourselves. When the
		// list originally had grid lines, dwRefData is 1 and we also draw a dark grid.
		const UINT_PTR kListViewSubclassId = 2;

		LRESULT CALLBACK ListViewSubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR /*uId*/, DWORD_PTR dwRefData) {
			if (msg == WM_CTLCOLOREDIT) {
				// The in-place label-edit control a list-view creates for renaming an item (e.g. the
				// Organize Favorites list, the Subresync grid) is a child of the list-view, so its
				// WM_CTLCOLOREDIT is sent here, not to the dialog. Give it the dark edit colours so it
				// isn't a bright white box hovering over the dark list.
				CDC* pDC = CDC::FromHandle(reinterpret_cast<HDC>(wParam));
				if (HBRUSH hbr = OnCtlColor(pDC, CTLCOLOR_EDIT)) {
					return reinterpret_cast<LRESULT>(hbr);
				}
			}
			if (msg == LVM_SETEXTENDEDLISTVIEWSTYLE) {
				// Whoever turns the native grid lines on, turns them on again: the pages set them while
				// they build themselves and some of them do it more than once. Take the bit out of every
				// request and remember that this list wants a grid, so ours is the only one drawn - the
				// native one is a lighter line one pixel off ours, so both showed as a double line.
				const DWORD mask = wParam ? static_cast<DWORD>(wParam) : 0xFFFFFFFFu;
				DWORD values = static_cast<DWORD>(lParam);
				if ((mask & LVS_EX_GRIDLINES) && (values & LVS_EX_GRIDLINES)) {
					values &= ~LVS_EX_GRIDLINES;
					SetWindowSubclass(hWnd, ListViewSubclassProc, kListViewSubclassId, 1);
					::InvalidateRect(hWnd, nullptr, FALSE);
				}
				return DefSubclassProc(hWnd, msg, wParam, static_cast<LPARAM>(values));
			}
			if (msg == WM_PAINT) {
				const LRESULT res = DefSubclassProc(hWnd, msg, wParam, lParam);
				if (dwRefData) {
					DrawListGridlines(hWnd);  // dark grid (only for lists that originally had grid lines)
				}
				// Fill the empty area AFTER the grid so it also backstops it: any grid line drawn past the
				// last item ("unnecessary rows" in the empty space below a short list) is overpainted dark.
				FillListEmptyArea(hWnd);      // dark over the light empty strip / stray column separator
				return res;
			}
			if (msg == WM_HSCROLL && dwRefData) {
				// A horizontal scroll bit-blts the client, smearing our overpainted vertical grid lines
				// (they end up doubled / misaligned, e.g. the Keys list). Force a full repaint so they
				// are redrawn at the new offset. Only needed for grid lists (double-buffered → no flicker).
				const LRESULT res = DefSubclassProc(hWnd, msg, wParam, lParam);
				::InvalidateRect(hWnd, nullptr, FALSE);
				return res;
			}
			if (msg == WM_NOTIFY) {
				NMHDR* pNM = reinterpret_cast<NMHDR*>(lParam);
				HWND hHeader = reinterpret_cast<HWND>(::SendMessageW(hWnd, LVM_GETHEADER, 0, 0));
				if (pNM && pNM->hwndFrom == hHeader
						&& (pNM->code == HDN_ITEMCHANGEDA || pNM->code == HDN_ITEMCHANGEDW
							|| pNM->code == HDN_ENDTRACKA || pNM->code == HDN_ENDTRACKW)) {
					// A column resize — dragging a header divider, or double-clicking the divider
					// "gripper" to auto-size the column — bit-blts the rows to the right of that divider,
					// which smears our hand-drawn grid lines / dark header-fill (they double up or stay at
					// the old offsets). Let the list process the size change, then force a clean repaint.
					const LRESULT res = DefSubclassProc(hWnd, msg, wParam, lParam);
					::InvalidateRect(hWnd, nullptr, FALSE);
					return res;
				}
				if (pNM && pNM->code == NM_CUSTOMDRAW && pNM->hwndFrom == hHeader) {
					LPNMCUSTOMDRAW p = reinterpret_cast<LPNMCUSTOMDRAW>(lParam);
					switch (p->dwDrawStage) {
						case CDDS_PREPAINT: {
							CDC* pDC = CDC::FromHandle(p->hdc);
							CRect rcHdr;
							::GetClientRect(hHeader, &rcHdr); // p->rc is often empty for headers
							pDC->FillSolidRect(rcHdr, FaceColor());
							return CDRF_NOTIFYITEMDRAW | CDRF_NOTIFYPOSTPAINT;
						}
						case CDDS_ITEMPREPAINT: {
							CDC* pDC = CDC::FromHandle(p->hdc);
							CRect rc(p->rc);
							pDC->FillSolidRect(rc, FaceColor());
							// Shared border colour: at 70/75/80 these separators were the brightest lines on screen
							// (and vivid rather than grey wherever the theme sliders amplify them).
							const COLORREF clrSep = CtrlBorderColor();
							pDC->FillSolidRect(rc.right - 1, rc.top, 1, rc.Height(), clrSep);
							pDC->FillSolidRect(rc.left, rc.bottom - 1, rc.Width(), 1, clrSep);

							wchar_t buf[256] = {};
							HDITEMW hdi = {};
							hdi.mask = HDI_TEXT | HDI_FORMAT;
							hdi.pszText = buf;
							hdi.cchTextMax = _countof(buf) - 1;
							::SendMessageW(hHeader, HDM_GETITEMW, p->dwItemSpec, reinterpret_cast<LPARAM>(&hdi));

							HFONT hFont = reinterpret_cast<HFONT>(::SendMessageW(hHeader, WM_GETFONT, 0, 0));
							CFont* pOldFont = hFont ? pDC->SelectObject(CFont::FromHandle(hFont)) : nullptr;

							pDC->SetBkMode(TRANSPARENT);
							pDC->SetTextColor(TextColor());
							CRect rcText = rc;
							rcText.left += 6;
							rcText.right -= 6;
							const UINT just = hdi.fmt & HDF_JUSTIFYMASK;
							const UINT fmt = DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS
								| (just == HDF_CENTER ? DT_CENTER : just == HDF_RIGHT ? DT_RIGHT : DT_LEFT);
							if (buf[0] && rcText.right > rcText.left) {
								pDC->DrawTextW(buf, rcText, fmt);
							}

							if (pOldFont) {
								pDC->SelectObject(pOldFont);
							}
							return CDRF_SKIPDEFAULT;
						}
						case CDDS_POSTPAINT: {
							// Windows repaints the empty area past the last column with the
							// light theme background; overpaint it dark so it does not show
							// up as a white "extra column".
							const int count = static_cast<int>(::SendMessageW(hHeader, HDM_GETITEMCOUNT, 0, 0));
							if (count > 0) {
								RECT rcLast{};
								if (::SendMessageW(hHeader, HDM_GETITEMRECT, count - 1, reinterpret_cast<LPARAM>(&rcLast))) {
									CRect rcHdr;
									::GetClientRect(hHeader, &rcHdr);
									if (rcLast.right < rcHdr.right) {
										CDC* pDC = CDC::FromHandle(p->hdc);
										pDC->FillSolidRect(rcLast.right, rcHdr.top, rcHdr.right - rcLast.right, rcHdr.Height(), FaceColor());
									}
								}
							}
							return CDRF_DODEFAULT;
						}
					}
					return CDRF_DODEFAULT;
				}
			} else if (msg == WM_NCDESTROY) {
				RemoveWindowSubclass(hWnd, ListViewSubclassProc, kListViewSubclassId);
			}
			return DefSubclassProc(hWnd, msg, wParam, lParam);
		}

		// Draws a small filled triangle (spin-button arrow) centred in rc.
		void DrawArrow(CDC* pDC, CRect rc, bool up, COLORREF clr) {
			const int w = 7;                     // arrow width in px
			const int h = 4;                     // arrow height in px
			const int cx = rc.left + rc.Width() / 2;
			const int cy = rc.top + rc.Height() / 2;
			POINT pts[3];
			if (up) {
				pts[0] = { cx,          cy - h / 2 - 1 };
				pts[1] = { cx - w / 2,  cy + h / 2 };
				pts[2] = { cx + w / 2 + 1, cy + h / 2 };
			} else {
				pts[0] = { cx - w / 2,  cy - h / 2 };
				pts[1] = { cx + w / 2 + 1, cy - h / 2 };
				pts[2] = { cx,          cy + h / 2 + 1 };
			}
			CBrush br(clr);
			CBrush* pOldBr = pDC->SelectObject(&br);
			CPen pen(PS_SOLID, 1, clr);
			CPen* pOldPen = pDC->SelectObject(&pen);
			pDC->SetPolyFillMode(WINDING);
			pDC->Polygon(pts, 3);
			pDC->SelectObject(pOldPen);
			pDC->SelectObject(pOldBr);
		}

		// Same as DrawArrow but pointing left/right (for horizontal up-down controls).
		void DrawArrowLR(CDC* pDC, CRect rc, bool left, COLORREF clr) {
			const int w = 7;                     // arrow length along its axis
			const int h = 4;                     // arrow half-thickness base
			const int cx = rc.left + rc.Width() / 2;
			const int cy = rc.top + rc.Height() / 2;
			POINT pts[3];
			if (left) {
				pts[0] = { cx - h / 2 - 1, cy };
				pts[1] = { cx + h / 2,     cy - w / 2 };
				pts[2] = { cx + h / 2,     cy + w / 2 + 1 };
			} else {
				pts[0] = { cx - h / 2,     cy - w / 2 };
				pts[1] = { cx + h / 2 + 1, cy };
				pts[2] = { cx - h / 2,     cy + w / 2 + 1 };
			}
			CBrush br(clr);
			CBrush* pOldBr = pDC->SelectObject(&br);
			CPen pen(PS_SOLID, 1, clr);
			CPen* pOldPen = pDC->SelectObject(&pen);
			pDC->SetPolyFillMode(WINDING);
			pDC->Polygon(pts, 3);
			pDC->SelectObject(pOldPen);
			pDC->SelectObject(pOldBr);
		}

		// Spin (up-down) controls are drawn by Windows as two light 3D buttons that
		// native dark mode does not darken, so we owner-draw them: a dark button face
		// with a light-grey arrow in each half and a subtle border/divider.
		const UINT_PTR kSpinSubclassId = 4;

		LRESULT CALLBACK SpinSubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR /*uId*/, DWORD_PTR /*dw*/) {
			switch (msg) {
				case WM_ERASEBKGND:
					return 1;
				case WM_PAINT: {
					PAINTSTRUCT ps;
					CDC* pDC = CDC::FromHandle(::BeginPaint(hWnd, &ps));

					CRect rc;
					::GetClientRect(hWnd, &rc);

					const COLORREF clrFace   = Shade(FaceColor(), 16);
					const COLORREF clrBorder = Shade(FaceColor(), 48);
					const COLORREF clrArrow   = RGB(170, 175, 180); // fixed: foreground glyph never tints

					pDC->FillSolidRect(rc, clrFace);

					if (::GetWindowLongW(hWnd, GWL_STYLE) & UDS_HORZ) {
						// Two side-by-side buttons with left/right arrows.
						const int mid = rc.left + rc.Width() / 2;
						CRect rcL(rc.left, rc.top, mid, rc.bottom);
						CRect rcR(mid, rc.top, rc.right, rc.bottom);
						DrawArrowLR(pDC, rcL, true,  clrArrow);
						DrawArrowLR(pDC, rcR, false, clrArrow);
						pDC->Draw3dRect(rc, clrBorder, clrBorder);            // outer border
						pDC->FillSolidRect(mid, rc.top, 1, rc.Height(), clrBorder); // divider
					} else {
						// Two stacked buttons with up/down arrows.
						const int mid = rc.top + rc.Height() / 2;
						CRect rcUp(rc.left, rc.top, rc.right, mid);
						CRect rcDn(rc.left, mid, rc.right, rc.bottom);
						DrawArrow(pDC, rcUp, true,  clrArrow);
						DrawArrow(pDC, rcDn, false, clrArrow);
						pDC->Draw3dRect(rc, clrBorder, clrBorder);            // outer border
						pDC->FillSolidRect(rc.left, mid, rc.Width(), 1, clrBorder); // divider
					}

					::EndPaint(hWnd, &ps);
					return 0;
				}
				case WM_NCDESTROY:
					RemoveWindowSubclass(hWnd, SpinSubclassProc, kSpinSubclassId);
					break;
			}
			return DefSubclassProc(hWnd, msg, wParam, lParam);
		}

		// Some trackbars stop honouring the NM_CUSTOMDRAW channel colour after a
		// programmatic value change (e.g. the "Reset" button on the subtitle Default Style
		// page repaints them with the light theme channel). For those we fully owner-draw
		// the trackbar here instead of relying on custom draw: dark background, dark groove
		// and a celeste thumb, painted deterministically in WM_PAINT.
		const UINT_PTR kTrackbarSubclassId = 6;

		LRESULT CALLBACK TrackbarSubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR /*uId*/, DWORD_PTR dwData) {
			switch (msg) {
				case WM_ERASEBKGND:
					return 1; // background is painted in WM_PAINT
				case WM_PAINT: {
					PAINTSTRUCT ps;
					CDC* pDC = CDC::FromHandle(::BeginPaint(hWnd, &ps));

					CRect rc;
					::GetClientRect(hWnd, &rc);

					// The R/G/B/Brightness sliders (dwData != 0) paint from the committed snapshot so
					// the one being dragged doesn't recolour live; other sliders use the live colour.
					const bool frozen = (dwData != 0 && g_committedFace != CLR_INVALID);
					const COLORREF face   = frozen ? g_committedFace   : FaceColor();
					const COLORREF groove = frozen ? g_committedGroove : CtrlBackColor();
					const COLORREF border = frozen ? g_committedBorder : CtrlBorderColor();
					pDC->FillSolidRect(rc, face);

					RECT rcCh{};
					::SendMessageW(hWnd, TBM_GETCHANNELRECT, 0, reinterpret_cast<LPARAM>(&rcCh));
					CRect ch(rcCh);
					pDC->FillSolidRect(ch, groove);      // dark groove
					pDC->Draw3dRect(ch, border, border); // subtle border

					RECT rcTh{};
					::SendMessageW(hWnd, TBM_GETTHUMBRECT, 0, reinterpret_cast<LPARAM>(&rcTh));
					CRect th(rcTh);
					// Thumb states: dragged (pressed) > hovered > normal, so the slider gives the same
					// visual feedback as a native one. Disabled overrides all.
					const bool disabled = (::GetWindowLongW(hWnd, GWL_STYLE) & WS_DISABLED) != 0;
					const bool pressed  = ::GetPropW(hWnd, L"MPC_TB_PRESSED") != nullptr;
					const bool hover    = ::GetPropW(hWnd, L"MPC_TB_HOVER")   != nullptr;
					COLORREF thumbClr;
					if (disabled)     { thumbClr = RGB(90, 95, 100); } // fixed, like the celeste below: a tinted thumb vanished at a black theme
					else if (pressed) { thumbClr = RGB(150, 224, 255); } // brightest while dragging
					else if (hover)   { thumbClr = RGB(115, 210, 255); } // lighter on hover
					else              { thumbClr = RGB(76, 194, 255); }  // celeste
					pDC->FillSolidRect(th, thumbClr);

					// Keyboard-focus marker: sliders had none, so tabbing onto one (Interface brightness/R/G/B)
					// gave no clue it had focus. Hidden until the keyboard is actually used, like the others.
					if (::GetFocus() == hWnd && !disabled
						&& !(::SendMessageW(hWnd, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS)) {
						CRect rcFocus(rc);
						rcFocus.DeflateRect(1, 1);
						DrawDarkFocusRect(pDC->GetSafeHdc(), rcFocus);
					}

					::EndPaint(hWnd, &ps);
					return 0;
				}
				case WM_MOUSEMOVE: {
					// Hover only when the cursor is over the thumb itself, not the whole track.
					RECT rcTh{};
					::SendMessageW(hWnd, TBM_GETTHUMBRECT, 0, reinterpret_cast<LPARAM>(&rcTh));
					const POINT pt = { static_cast<short>(LOWORD(lParam)), static_cast<short>(HIWORD(lParam)) };
					const bool over = ::PtInRect(&rcTh, pt) != FALSE;
					if (over != (::GetPropW(hWnd, L"MPC_TB_HOVER") != nullptr)) {
						if (over) { ::SetPropW(hWnd, L"MPC_TB_HOVER", reinterpret_cast<HANDLE>(1)); }
						else      { ::RemovePropW(hWnd, L"MPC_TB_HOVER"); }
						::InvalidateRect(hWnd, nullptr, FALSE);
					}
					if (over) {
						TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hWnd, 0 };
						::TrackMouseEvent(&tme); // so we get WM_MOUSELEAVE to clear the hover
					}
					break; // pass through so the trackbar still handles the move
				}
				case WM_MOUSELEAVE:
					if (::GetPropW(hWnd, L"MPC_TB_HOVER")) {
						::RemovePropW(hWnd, L"MPC_TB_HOVER");
						::InvalidateRect(hWnd, nullptr, FALSE);
					}
					break;
				case WM_LBUTTONDOWN:
					::SetPropW(hWnd, L"MPC_TB_PRESSED", reinterpret_cast<HANDLE>(1));
					::InvalidateRect(hWnd, nullptr, FALSE);
					break; // pass through so the trackbar drags
				case WM_LBUTTONUP:
					if (::GetPropW(hWnd, L"MPC_TB_PRESSED")) {
						::RemovePropW(hWnd, L"MPC_TB_PRESSED");
						::InvalidateRect(hWnd, nullptr, FALSE);
					}
					break;
				case WM_NCDESTROY:
					::RemovePropW(hWnd, L"MPC_TB_HOVER");
					::RemovePropW(hWnd, L"MPC_TB_PRESSED");
					RemoveWindowSubclass(hWnd, TrackbarSubclassProc, kTrackbarSubclassId);
					break;
			}
			return DefSubclassProc(hWnd, msg, wParam, lParam);
		}

		// Subclass for auxiliary top-level dialogs (opened from the Options pages, e.g. the
		// "Add filter" choosers): paints the dialog background and control colours dark via
		// WM_CTLCOLOR* / WM_ERASEBKGND, mirroring what CPPageBase does for the pages.
		const UINT_PTR kDialogSubclassId = 7;

		LRESULT CALLBACK DialogSubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR /*uId*/, DWORD_PTR /*dw*/) {
			switch (msg) {
				case WM_CTLCOLORMSGBOX:
				case WM_CTLCOLOREDIT:
				case WM_CTLCOLORLISTBOX:
				case WM_CTLCOLORBTN:
				case WM_CTLCOLORDLG:
				case WM_CTLCOLORSCROLLBAR:
				case WM_CTLCOLORSTATIC: {
					CDC* pDC = CDC::FromHandle(reinterpret_cast<HDC>(wParam));
					// WM_CTLCOLOR* run consecutively starting at WM_CTLCOLORMSGBOX, matching
					// the CTLCOLOR_* constants in the same order.
					if (HBRUSH hbr = OnCtlColor(pDC, msg - WM_CTLCOLORMSGBOX)) {
						return reinterpret_cast<LRESULT>(hbr);
					}
					break;
				}
				case WM_NOTIFY: {
					// Radio buttons keep black text under native dark mode (checkboxes go light);
					// draw radios/checkboxes (and any sliders) ourselves via NM_CUSTOMDRAW, like the
					// Options pages do, so their captions match.
					NMHDR* pNMHDR = reinterpret_cast<NMHDR*>(lParam);
					if (pNMHDR && pNMHDR->code == NM_CUSTOMDRAW) {
						LRESULT result = 0;
						if (TrackbarCustomDraw(pNMHDR, &result) || ButtonCustomDraw(pNMHDR, &result)) {
							return result;
						}
					}
					break;
				}
				case WM_ERASEBKGND: {
					CDC* pDC = CDC::FromHandle(reinterpret_cast<HDC>(wParam));
					CRect rc;
					::GetClientRect(hWnd, &rc);
					pDC->FillSolidRect(rc, FaceColor());
					// Draw the dividers we hid while theming (localized SS_ETCHED* separators). CPPageBase pages
					// do this in their own OnEraseBkgnd; dialogs themed through ThemeDialog (File Properties
					// Details/Clip, aux dialogs like Pan&Scan Edit) reach US instead.
					DrawHiddenSeparators(hWnd, pDC);
					return 1;
				}
				case WM_NCDESTROY:
					RemoveWindowSubclass(hWnd, DialogSubclassProc, kDialogSubclassId);
					break;
			}
			return DefSubclassProc(hWnd, msg, wParam, lParam);
		}

		// ---- Owning-border subclass (replaces the overpaint BorderSubclassProc) --------------------
		// The overpaint approach let the theme draw the light client-edge, then painted dark over it =
		// a light->dark FLASH on every non-client repaint (hover, tooltip, tab-switch, focus). Instead
		// we REMOVE the light source: strip WS_EX_CLIENTEDGE / WS_BORDER so DefWindowProc draws no edge,
		// re-reserve the identical band in WM_NCCALCSIZE (client metrics/text don't shift), and paint the
		// band ourselves (fill the interior colour, then a 1px stroke). The control keeps its DarkMode_*
		// theme only for the SCROLLBAR / dropdown, which Def still paints — but there is no border style
		// left for it to draw light, so nothing can flash. (Mirrors Notepad++/darkmodelib.)
		const UINT_PTR kOwnerBorderSubclassId = 13;
		const UINT_PTR kComboBorderSubclassId = 12;
		const UINT_PTR kListBoxSubclassId = 16;
		// Painting of plain list rows; defined further down, used by the combo drop-down too.
		LRESULT CALLBACK ListBoxSubclassProc(HWND h, UINT msg, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref);

		enum { OB_CLIENTEDGE = 1, OB_STATICEDGE = 2, OB_WSBORDER = 4, OB_SSSUNKEN = 8 };

		struct OwnerBorderData {
			DWORD stripped = 0; // OB_* bits we removed — so toggle-off can restore them exactly
			int   logical  = 0; // 0 / 1 / 2 logical px of the owned border band
			bool  hot      = false;
			bool  focus    = false;
		};

		int OwnerBorderDpi(HWND h) {
			const UINT dpi = DpiForWindow(h);
			return dpi ? static_cast<int>(dpi) : 96;
		}

		int PhysBorder(HWND h, int logical) { // reserve width == stroke-band width, per-DPI
			if (logical <= 0) {
				return 0;
			}
			return logical * SystemMetricsForDpi(SM_CXBORDER, OwnerBorderDpi(h));
		}

		// Interior colour of the reserved band, matched to what OnCtlColor gives each control's client
		// so the band blends seamlessly with the interior (edits/listbox = sunken CtrlBackColor; lists/
		// trees/statics = FaceColor).
		COLORREF OwnerBorderFill(HWND h) {
			wchar_t cls[32] = {};
			GetClassNameW(h, cls, _countof(cls));
			const bool isEdit = (_wcsicmp(cls, L"Edit") == 0 || _wcsicmp(cls, L"MFCMaskedEdit") == 0);
			// Editable edits and list boxes get the sunken CtrlBackColor interior (WM_CTLCOLOREDIT/LISTBOX);
			// read-only edits (WM_CTLCOLORSTATIC) and lists/trees/statics use FaceColor. Match the band fill
			// to each control's real interior so the reserved band blends with the client (no seam).
			if ((isEdit && !(GetWindowLongW(h, GWL_STYLE) & ES_READONLY)) || _wcsicmp(cls, L"ListBox") == 0) {
				return CtrlBackColor();
			}
			return FaceColor();
		}

		COLORREF OwnerBorderFrame(const OwnerBorderData* /*d*/, HWND h) {
			// A consistent dark border in every state. (A hover/focus accent was tried to restore the
			// hover/click feedback, but a bright celeste frame around a big focused panel — the Options
			// nav tree — read as garish and "followed" the focus around, so it's dropped.)
			return (::GetWindowLongW(h, GWL_STYLE) & WS_DISABLED) ? Shade(FaceColor(), 28) : CtrlBorderColor();
		}

		void OwnerBorderRefreshFrame(HWND h) {
			// Frame ONLY — SWP_FRAMECHANGED re-runs WM_NCCALCSIZE + WM_NCPAINT WITHOUT invalidating the
			// CLIENT, so a hover/focus border repaint never touches (nor flickers) the list/edit content.
			::SetWindowPos(h, nullptr, 0, 0, 0, 0,
				SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
		}

		LRESULT CALLBACK OwnerBorderSubclassProc(HWND h, UINT msg, WPARAM w, LPARAM l, UINT_PTR /*id*/, DWORD_PTR ref) {
			auto* d = reinterpret_cast<OwnerBorderData*>(ref);
			switch (msg) {
				case WM_NCCALCSIZE: {
					// Def reserves the SCROLLBAR strip FIRST (list/tree/scrolling edit); THEN we carve our
					// band out of the client so text/rows never sit under the stroke. Def-first is mandatory
					// (shrinking before Def mis-sizes the scrollbar). Reserve == the thickness we removed, so
					// the client rect stays pixel-identical to the light baseline (no reflow).
					const LRESULT r = DefSubclassProc(h, msg, w, l);
					if (w) {
						const int t = PhysBorder(h, d->logical);
						::InflateRect(&reinterpret_cast<NCCALCSIZE_PARAMS*>(l)->rgrc[0], -t, -t);
					}
					return r;
				}
				case WM_NCPAINT: {
					// Def paints ONLY the dark scrollbar — it CANNOT paint a light edge (we stripped the
					// border styles), so no light state ever exists to flash from. Then we fill the reserved
					// band with the interior colour (no sub-pixel gap can leak light on any DPI) and stroke
					// a 1px outer border, keeping our paint OFF the scrollbar so we never touch it.
					const LRESULT r = DefSubclassProc(h, msg, w, l);
					const int t = PhysBorder(h, d->logical);
					if (t <= 0) {
						return r;
					}
					if (HDC hdc = ::GetWindowDC(h)) {
						RECT wr;
						::GetWindowRect(h, &wr);
						RECT band = { 0, 0, wr.right - wr.left, wr.bottom - wr.top };
						// CRITICAL: GetWindowDC is the WHOLE window (client included). Exclude the CLIENT rect
						// so our fill/stroke only touch the reserved border band — otherwise FillRect(band)
						// paints the interior colour over the whole control (blanking the list content on every
						// hover repaint). Map the client rect into window coordinates first.
						RECT client;
						::GetClientRect(h, &client);
						::MapWindowPoints(h, nullptr, reinterpret_cast<POINT*>(&client), 2); // client -> screen
						::OffsetRect(&client, -wr.left, -wr.top);                            // screen -> window
						::ExcludeClipRect(hdc, client.left, client.top, client.right, client.bottom);
						const LONG st = ::GetWindowLongW(h, GWL_STYLE);
						const int dpi = OwnerBorderDpi(h);
						// Exclude the scrollbar so we don't overpaint it, but leave its INNER 2px unexcluded so
						// our dark fill covers the light edge DarkMode_Explorer draws between the list and the
						// scrollbar. Use the scrollbar's REAL rect from GetScrollBarInfo — the earlier
						// band.right - sw guess was wrong after our custom WM_NCCALCSIZE, so it never covered it.
						// Do not paint into the scrollbar at all. This used to overlap it by a pixel or two to
						// cover a light seam the style drew between the control and the bar, but the bar does
						// not always repaint over it - the arrow box at the end came out a pixel narrow until
						// it did (#1299).
						const int inner = 0;
						if (st & WS_VSCROLL) {
							SCROLLBARINFO sbi = { sizeof(sbi) };
							if (::GetScrollBarInfo(h, OBJID_VSCROLL, &sbi) && !(sbi.rgstate[0] & STATE_SYSTEM_INVISIBLE)) {
								RECT sb = sbi.rcScrollBar;
								::OffsetRect(&sb, -wr.left, -wr.top); // screen -> window
								::ExcludeClipRect(hdc, sb.left + inner, sb.top, sb.right, sb.bottom);
							}
						}
						if (st & WS_HSCROLL) {
							SCROLLBARINFO sbi = { sizeof(sbi) };
							if (::GetScrollBarInfo(h, OBJID_HSCROLL, &sbi) && !(sbi.rgstate[0] & STATE_SYSTEM_INVISIBLE)) {
								RECT sb = sbi.rcScrollBar;
								::OffsetRect(&sb, -wr.left, -wr.top);
								::ExcludeClipRect(hdc, sb.left, sb.top + inner, sb.right, sb.bottom);
							}
						}
						HBRUSH fill = ::CreateSolidBrush(OwnerBorderFill(h));
						::FillRect(hdc, &band, fill);
						::DeleteObject(fill);
						// Stroke the border. GDI FrameRect is always 1px, so a 2px reserved band (WS_EX_CLIENTEDGE
						// lists/trees/listboxes, logical=2) showed only a 1px line with 1px of interior fill — half
						// the native client-edge thickness ("borders too thin"). Stroke the FULL band with
						// concentric 1px frames so the visible border matches what it replaced. Keep single-line
						// edits and the small value-box statics at 1px (a 2px frame reads heavy on a one-line field);
						// their inner band keeps the interior fill. The inner frames stay strictly inside the
						// reserved band (client is ExcludeClipRect'd) and the scrollbar strip is still excluded, so
						// no list content or scrollbar is touched — SWP_FRAMECHANGED keeps it flicker-free.
						wchar_t obcls[32] = {};
						GetClassNameW(h, obcls, _countof(obcls));
						const bool thinBorder = (_wcsicmp(obcls, L"Edit") == 0 || _wcsicmp(obcls, L"MFCMaskedEdit") == 0
											|| _wcsicmp(obcls, L"Static") == 0);
						const int stroke = thinBorder ? SystemMetricsForDpi(SM_CXBORDER, dpi) : t;
						HBRUSH edge = ::CreateSolidBrush(OwnerBorderFrame(d, h));
						RECT fr = band;
						for (int i = 0; i < stroke; ++i) {
							::FrameRect(hdc, &fr, edge);
							::InflateRect(&fr, -1, -1);
						}
						::DeleteObject(edge);
						::ReleaseDC(h, hdc);
					}
					return r;
				}
				case WM_ENABLE:
					OwnerBorderRefreshFrame(h);
					break;
				case WM_SHOWWINDOW:
					// A control that is shown again (the Internal Filters page swaps its three lists when you
					// switch tab) repaints its client, but nothing asks for the non-client band - so the
					// owned border and the scrollbar stayed blank until a hover made Windows repaint the
					// frame. Ask for it here. (It used to be hidden by the page repainting over its children;
					// the dialogs clip their children now, so the control has to do it itself.)
					if (w) {
						OwnerBorderRefreshFrame(h);
					}
					break;
				case WM_DPICHANGED_AFTERPARENT:
					OwnerBorderRefreshFrame(h); // SWP_FRAMECHANGED re-runs NCCALCSIZE (new-DPI reserve) + NCPAINT
					break;
				case WM_NCDESTROY:
					delete d;
					RemoveWindowSubclass(h, OwnerBorderSubclassProc, kOwnerBorderSubclassId);
					break;
			}
			return DefSubclassProc(h, msg, w, l);
		}

		// Frees the heap OwnerBorderData and removes the subclass on a runtime toggle-OFF (where
		// RemoveWindowSubclass does NOT send WM_NCDESTROY, so the proc's delete never runs). Restores
		// the exact border styles we stripped, so DefWindowProc redraws the native edge and the client
		// metrics return to the light baseline.
		void FreeOwnerBorder(HWND h) {
			OwnerBorderData* d = nullptr;
			if (::GetWindowSubclass(h, OwnerBorderSubclassProc, kOwnerBorderSubclassId, reinterpret_cast<DWORD_PTR*>(&d))) {
				if (d) {
					LONG ex = ::GetWindowLongW(h, GWL_EXSTYLE);
					LONG st = ::GetWindowLongW(h, GWL_STYLE);
					if (d->stripped & OB_CLIENTEDGE) ex |= WS_EX_CLIENTEDGE;
					if (d->stripped & OB_STATICEDGE) ex |= WS_EX_STATICEDGE;
					if (d->stripped & OB_WSBORDER)   st |= WS_BORDER;
					if (d->stripped & OB_SSSUNKEN)   st |= SS_SUNKEN;
					::SetWindowLongW(h, GWL_EXSTYLE, ex);
					::SetWindowLongW(h, GWL_STYLE, st);
					delete d;
				}
				::RemoveWindowSubclass(h, OwnerBorderSubclassProc, kOwnerBorderSubclassId);
			}
		}

		void ApplyOwnerBorder(HWND h) {
			OwnerBorderData* existing = nullptr;
			if (::GetWindowSubclass(h, OwnerBorderSubclassProc, kOwnerBorderSubclassId, reinterpret_cast<DWORD_PTR*>(&existing))) {
				return; // idempotent: never re-strip / re-capture (would lose the restore flags)
			}

			const LONG ex = ::GetWindowLongW(h, GWL_EXSTYLE);
			const LONG st = ::GetWindowLongW(h, GWL_STYLE);

			auto* d = new OwnerBorderData;
			if (ex & WS_EX_CLIENTEDGE) { d->stripped |= OB_CLIENTEDGE; d->logical = 2; }
			else if (st & WS_BORDER)   { d->stripped |= OB_WSBORDER;   d->logical = 1; }
			if (ex & WS_EX_STATICEDGE) { d->stripped |= OB_STATICEDGE; if (d->logical == 0) { d->logical = 1; } }

			// A light 1px edge that is NOT WS_EX_CLIENTEDGE/WS_BORDER still needs owning, or it stays light
			// under dark mode: the Color Correction value boxes (Brightness/Contrast/Hue/Saturation, IDC_STATIC1..4)
			// are RTEXT SS_SUNKEN statics. Their sunken edge is drawn in the CLIENT (not the non-client), so we
			// STRIP SS_SUNKEN (below) — else it keeps painting itself light under our band — and own a 1px band.
			// SS_SUNKEN (0x1000) aliases ES_WANTRETURN on edits, so gate it to the Static class.
			if (d->logical == 0 && (st & SS_SUNKEN)) {
				wchar_t cls[32] = {};
				GetClassNameW(h, cls, _countof(cls));
				if (_wcsicmp(cls, L"Static") == 0) { d->stripped |= OB_SSSUNKEN; d->logical = 1; }
			}

			// Borderless control (e.g. the MediaInfo IDC_MIEDIT: NOT WS_BORDER, no client edge) → logical 0:
			// reserve nothing, paint nothing, no subclass. It stays genuinely borderless, so its
			// ScrollWindowEx has no client-drawn frame to smear into the text. (Decided from the REAL styles,
			// never the old org.y heuristic that produced the white-border regression.)
			if (d->logical == 0) {
				delete d;
				return;
			}

			::SetWindowLongW(h, GWL_EXSTYLE, ex & ~(WS_EX_CLIENTEDGE | WS_EX_STATICEDGE));
			LONG newSt = st;
			if (st & WS_BORDER)            { newSt &= ~WS_BORDER; }
			if (d->stripped & OB_SSSUNKEN) { newSt &= ~SS_SUNKEN; } // its edge is client-drawn; remove it so only our band shows
			if (newSt != st) {
				::SetWindowLongW(h, GWL_STYLE, newSt);
			}
			::SetWindowSubclass(h, OwnerBorderSubclassProc, kOwnerBorderSubclassId, reinterpret_cast<DWORD_PTR>(d));
			::SetWindowPos(h, nullptr, 0, 0, 0, 0,
				SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED); // re-run NCCALCSIZE + NCPAINT
		}

		// Dark-theme a combo's dropdown LIST popup (class ComboLBox) directly. It is a WS_POPUP owned by the
		// combo, NOT a child of the page, so ApplyThemeToChildren's EnumChildWindows never reaches it — it
		// only looked dark because comctl32 propagated the combo's DarkMode_CFD theme when it built the list.
		// A disable->enable cycle (Color-Correction Reset, Audio Sound-processing Default, which toggle the
		// combo's WS_DISABLED) makes comctl32 rebuild the list and drop that theme, so it repaints in a second
		// shade. Assert the theme on the list ourselves so its shade is the same in every state.
		void ThemeComboDropList(HWND hCombo) {
			COMBOBOXINFO cbi = { sizeof(cbi) };
			if (::GetComboBoxInfo(hCombo, &cbi) && cbi.hwndList) {
				if (pAllowDarkModeForWindow) { pAllowDarkModeForWindow(cbi.hwndList, true); }
				// The style gives the drop-down its dark scrollbar, which a long list needs - the font
				// list on the OSD page is hundreds of entries - but it no longer draws the selected row
				// on current Windows 11 builds (#1296). Dropping the style fixed the row and left a
				// light scrollbar instead; keep the style and draw the rows ourselves, the way the plain
				// list boxes are handled. A combo that owner-draws its items paints its own rows.
				::SetWindowTheme(cbi.hwndList, L"DarkMode_Explorer", nullptr);
				const LONG cbStyle = GetWindowLongW(hCombo, GWL_STYLE);
				if (!(cbStyle & (CBS_OWNERDRAWFIXED | CBS_OWNERDRAWVARIABLE))) {
					SetWindowSubclass(cbi.hwndList, ListBoxSubclassProc, kListBoxSubclassId, 0);
				}
			}
		}

		// Invalidate ONLY the 1px border ring of a combo (never InvalidateRect(nullptr) — that twitched the
		// interior + dropdown button). The WM_PAINT re-stroke then repaints the dark border over it.
		void InvalidateComboBorderEdges(HWND h) {
			RECT rc;
			::GetClientRect(h, &rc);
			const RECT e[4] = {
				{ rc.left,      rc.top,        rc.right,     rc.top + 1 },
				{ rc.left,      rc.bottom - 1, rc.right,     rc.bottom  },
				{ rc.left,      rc.top,        rc.left + 1,  rc.bottom  },
				{ rc.right - 1, rc.top,        rc.right,     rc.bottom  },
			};
			for (const auto& x : e) {
				::InvalidateRect(h, &x, FALSE);
			}
		}

		// Combos draw their border in the CLIENT area (not the non-client), so they get their own subclass.
		// Style-split: CBS_DROPDOWNLIST (no child edit) is double-buffered so its border can't flash; the
		// editable CBS_DROPDOWN (has a self-painting child edit — WM_PRINTCLIENT would be unfaithful) keeps a
		// post-Def client re-stroke with a border-ONLY invalidate on focus/hover.
		LRESULT CALLBACK ComboBorderSubclassProc(HWND h, UINT msg, WPARAM w, LPARAM l, UINT_PTR /*id*/, DWORD_PTR /*ref*/) {
			const bool listType = (::GetWindowLongW(h, GWL_STYLE) & CBS_DROPDOWNLIST) == CBS_DROPDOWNLIST;
			switch (msg) {
				case WM_CTLCOLOREDIT: {
					// The editable combo's child Edit sends WM_CTLCOLOREDIT to the combo (its parent), not to
					// the page, so the page's dark handler never sees it and the edit interior renders light
					// ("highlighted" the moment the sheet opens). Give it the same dark edit brush a standalone
					// edit gets. Mirrors the list-view in-place edit handler (WM_CTLCOLOREDIT above).
					CDC* pDC = CDC::FromHandle(reinterpret_cast<HDC>(w));
					if (HBRUSH hbr = OnCtlColor(pDC, CTLCOLOR_EDIT)) {
						return reinterpret_cast<LRESULT>(hbr);
					}
					break;
				}
				case WM_PAINT:
					if (listType) {
						// Paint the closed field ourselves rather than letting the system draw it (via WM_PRINTCLIENT)
						// and only re-stroking the border. The system's dark rendering of a drop-down list changes shade
						// between states - most visibly it goes pale when the control is disabled - so the same combo
						// looked 'washed out' after Apply / Reset / Default while its neighbours stayed dark. The control
						// cannot be switched to owner-drawn after creation (a combo picks its drawing routine when it is
						// created, exactly like the static separators did), and the style cannot go in the resources
						// because the translated resource files are separate and would drift - so we draw it here, which
						// also makes every state ours. Input is untouched: this only replaces the painting.
						RECT rc;
						::GetClientRect(h, &rc);
						PAINTSTRUCT ps;
						HDC hdc = ::BeginPaint(h, &ps);
						HDC mem = ::CreateCompatibleDC(hdc);
						HBITMAP bmp = ::CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
						HBITMAP old = static_cast<HBITMAP>(::SelectObject(mem, bmp));

						const bool disabled = (::GetWindowLongW(h, GWL_STYLE) & WS_DISABLED) != 0;

						// Interior: the SAME colour whether enabled or disabled, so the shade never shifts under the
						// user; only the text and arrow dim.
						HBRUSH bg = ::CreateSolidBrush(CtrlBackColor());
						::FillRect(mem, &rc, bg);
						::DeleteObject(bg);

						// Drop-down arrow, in its own button-width strip on the right.
						const UINT dpi = DpiForWindow(h);
						const int btnW = SystemMetricsForDpi(SM_CXVSCROLL, dpi ? dpi : 96);
						CRect rcBtn(rc.right - btnW, rc.top, rc.right, rc.bottom);
						DrawArrow(CDC::FromHandle(mem), rcBtn, false,
							disabled ? RGB(110, 115, 120) : RGB(170, 175, 180));

						// Selected item text.
						const int sel = static_cast<int>(::SendMessageW(h, CB_GETCURSEL, 0, 0));
						if (sel >= 0) {
							const int len = static_cast<int>(::SendMessageW(h, CB_GETLBTEXTLEN, sel, 0));
							if (len > 0 && len < 4096) {
								CString text;
								::SendMessageW(h, CB_GETLBTEXT, sel, reinterpret_cast<LPARAM>(text.GetBuffer(len + 1)));
								text.ReleaseBuffer();
								CDC* pMem = CDC::FromHandle(mem);
								HFONT hFont = reinterpret_cast<HFONT>(::SendMessageW(h, WM_GETFONT, 0, 0));
								CFont* pOldFont = hFont ? pMem->SelectObject(CFont::FromHandle(hFont)) : nullptr;
								pMem->SetBkMode(TRANSPARENT);
								pMem->SetTextColor(disabled ? RGB(110, 115, 120) : TextColor());
								CRect rcText(rc.left + 4, rc.top, rc.right - btnW - 2, rc.bottom);
								pMem->DrawTextW(text, rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
								if (pOldFont) {
									pMem->SelectObject(pOldFont);
								}
							}
						}

						HBRUSH br = ::CreateSolidBrush(CtrlBorderColor()); // consistent dark border in every state
						::FrameRect(mem, &rc, br);
						::DeleteObject(br);

						// Keyboard focus marker, so tabbing onto the combo is visible.
						if (::GetFocus() == h && !disabled) {
							RECT rcFocus = { rc.left + 2, rc.top + 2, rc.right - btnW - 1, rc.bottom - 2 };
							DrawDarkFocusRect(mem, rcFocus);
						}

						::BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
						::SelectObject(mem, old);
						::DeleteObject(bmp);
						::DeleteDC(mem);
						::EndPaint(h, &ps);
						return 0;
					} else {
						const LRESULT r = DefSubclassProc(h, msg, w, l);
						if (HDC hdc = ::GetDC(h)) {
							RECT rc;
							::GetClientRect(h, &rc);
							HBRUSH br = ::CreateSolidBrush(CtrlBorderColor()); // consistent dark border in every state (incl. focused)
							::FrameRect(hdc, &rc, br);
							::DeleteObject(br);
							::ReleaseDC(h, hdc);
						}
						return r;
					}
				case WM_SETFOCUS:
				case WM_KILLFOCUS: {
					const LRESULT r = DefSubclassProc(h, msg, w, l);
					if (!listType) {
						// editable: border-only re-stroke on focus change.
						InvalidateComboBorderEdges(h);
					} else {
						// The keyboard-focus marker we now draw only appeared once something else repainted the
						// combo (hovering it, or changing its value). Invalidate on focus so it shows straight
						// away. This used to twitch the drop-down as it opened, but that was when the system
						// still drew the field; the whole field is ours and buffered now, so a repaint is clean.
						::InvalidateRect(h, nullptr, FALSE);
					}
					return r;
				}
				case WM_MOUSEMOVE:
					// DarkMode_CFD repaints the editable combo's border in a light "hot" colour on hover (the
					// white line xLn2 saw). Overpaint it dark by re-stroking the border once per hover-enter.
					// One-shot prop so we don't invalidate on every move (that would churn/flicker).
					if (!listType && !::GetPropW(h, L"MPC_CB_HOT")) {
						::SetPropW(h, L"MPC_CB_HOT", reinterpret_cast<HANDLE>(1));
						TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, h, 0 };
						::TrackMouseEvent(&tme); // so we get WM_MOUSELEAVE to clear the flag
						InvalidateComboBorderEdges(h);
					}
					break; // pass through so the combo still handles the move
				case WM_MOUSELEAVE:
					if (::GetPropW(h, L"MPC_CB_HOT")) {
						::RemovePropW(h, L"MPC_CB_HOT");
						InvalidateComboBorderEdges(h); // re-stroke dark once the CFD hot border clears
					}
					break;
				case CB_SETCURSEL:
				case CB_SELECTSTRING: {
					// Changing the selection makes the combo redraw its field immediately, straight to a DC of its
					// own, and nothing invalidates it afterwards - so the system's pale field and arrow button were
					// left sitting on top of ours for good. This is what Reset/Default do on Colour Correction and
					// Sound Processing (pages whose Default does not touch a combo, like Player/Mouse, looked fine).
					// Same treatment as the enable change: hold the redraw off across it, then repaint as ourselves.
					::SendMessageW(h, WM_SETREDRAW, FALSE, 0);
					const LRESULT r = DefSubclassProc(h, msg, w, l);
					::SendMessageW(h, WM_SETREDRAW, TRUE, 0);
					::InvalidateRect(h, nullptr, TRUE);
					::UpdateWindow(h);
					return r;
				}
				case WM_ENABLE: {
					// Reset/Default toggle the combo's WS_DISABLED, which makes comctl32 rebuild the drop list
					// and lose its theme -> it reopens in a different shade. Re-assert the dark theme on it.
					//
					// The combo ALSO paints itself immediately on this message, straight to a DC of its own
					// rather than through WM_PAINT - which put the system's own (pale) field and drop-down
					// button back on top of ours and left it there, so the control looked washed out after
					// Apply/Reset/Default. Suppress that by switching redraw off across the default handling,
					// then repaint through our own painting at once.
					::SendMessageW(h, WM_SETREDRAW, FALSE, 0);
					const LRESULT r = DefSubclassProc(h, msg, w, l);
					::SendMessageW(h, WM_SETREDRAW, TRUE, 0);
					ThemeComboDropList(h);
					::InvalidateRect(h, nullptr, TRUE);
					::UpdateWindow(h);
					return r;
				}
				case WM_NCDESTROY:
					::RemovePropW(h, L"MPC_CB_HOT");
					RemoveWindowSubclass(h, ComboBorderSubclassProc, kComboBorderSubclassId);
					break;
			}
			return DefSubclassProc(h, msg, w, l);
		}

		void ApplyComboBorder(HWND h) {
			SetWindowSubclass(h, ComboBorderSubclassProc, kComboBorderSubclassId, 0);
			::InvalidateRect(h, nullptr, FALSE);
		}

		// The colour-well buttons on the Interface / OSD / Subtitle-style pages are push buttons
		// that each page paints with the selected colour via NM_CUSTOMDRAW (its OnCustomDrawBtns).
		// Owner-drawing them here would steal WM_PAINT and show the button caption ("B", "O", ...)
		// instead of the colour swatch, so ThemeControl skips them and lets the page draw them.
		bool IsOwnerColorButton(HWND hCtrl) {
			switch (::GetDlgCtrlID(hCtrl)) {
				case IDC_BUTTON_CLRFACE:
				case IDC_BUTTON_CLROUTLINE:
				case IDC_BUTTON_CLRFONT:
				case IDC_BUTTON_CLRGRAD1:
				case IDC_BUTTON_CLRGRAD2:
				case IDC_COLORPRI:
				case IDC_COLORSEC:
				case IDC_COLOROUTL:
				case IDC_COLORSHAD:
					return true;
				default:
					return false;
			}
		}

		// Disabled text statics are drawn by Windows with an embossed grey (a light 1px shadow),
		// which looks bad on a dark background. Owner-draw disabled text labels flat instead — a
		// plain grey caption, no emboss. Enabled statics fall through to the default painting.
		// The resize grip in the corner of a resizable dialog (ResizableLib) is a real scroll bar with
		// SBS_SIZEGRIP. It paints the classic grip on an opaque box in the system face colour, which
		// disappears into a light dialog and shows as a light square in the corner of a dark one. Own its
		// paint: dark background and the same three dotted diagonals, so the affordance stays visible.
		const UINT_PTR kGripSubclassId = 15;

		LRESULT CALLBACK GripSubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR /*uId*/, DWORD_PTR /*dw*/) {
			switch (msg) {
				case WM_ERASEBKGND:
					return 1;
				case WM_PAINT: {
					PAINTSTRUCT ps;
					HDC hdc = ::BeginPaint(hWnd, &ps);
					RECT rc;
					::GetClientRect(hWnd, &rc);
					HBRUSH bg = ::CreateSolidBrush(FaceColor());
					::FillRect(hdc, &rc, bg);
					::DeleteObject(bg);
					// Dots on the bottom-right diagonal, like the classic grip: rows of 1, 2 and 3.
					const UINT dpi = DpiForWindow(hWnd);
					const int step = ::MulDiv(4, dpi ? dpi : 96, 96);
					const int dot  = ::MulDiv(2, dpi ? dpi : 96, 96);
					HBRUSH dotBrush = ::CreateSolidBrush(Shade(FaceColor(), 55));
					for (int row = 1; row <= 3; ++row) {
						for (int col = 1; col <= row; ++col) {
							RECT d = { rc.right - col * step, rc.bottom - (row - col + 1) * step, 0, 0 };
							d.right = d.left + dot;
							d.bottom = d.top + dot;
							::FillRect(hdc, &d, dotBrush);
						}
					}
					::DeleteObject(dotBrush);
					::EndPaint(hWnd, &ps);
					return 0;
				}
				case WM_NCDESTROY:
					RemoveWindowSubclass(hWnd, GripSubclassProc, kGripSubclassId);
					break;
			}
			return DefSubclassProc(hWnd, msg, wParam, lParam);
		}

		// ---- Plain list boxes --------------------------------------------------------------------
		// A list box that is not owner-drawn lets the visual style draw its selected row, and on current
		// Windows 11 builds the dark style no longer provides it: the row comes out a solid white bar
		// with the text lost in it, the same way combo drop-downs did (#1296). Dropping the style fixes
		// the row but takes the dark scrollbar with it, and unlike a drop-down these lists do scroll, so
		// that trade is not worth it. Instead the style stays (it still gives the scrollbar) and we draw
		// the items ourselves, double-buffered so nothing flashes.

		// Draws the whole client: background, every visible row, the selected one in the system
		// highlight, and the focus rectangle. Used from WM_PAINT and from WM_PRINTCLIENT, which is
		// how a combo drop-down gets its first paint.
		void PaintListBoxClient(HWND h, HDC hdc) {
			if (!hdc) {
				return;
			}
			RECT rcClient;
			::GetClientRect(h, &rcClient);
			const int cw = rcClient.right - rcClient.left;
			const int ch = rcClient.bottom - rcClient.top;

			HDC mem = ::CreateCompatibleDC(hdc);
			HBITMAP bmp = ::CreateCompatibleBitmap(hdc, cw, ch);
			HGDIOBJ oldBmp = ::SelectObject(mem, bmp);

			HBRUSH back = ::CreateSolidBrush(CtrlBackColor());
			::FillRect(mem, &rcClient, back);
			::DeleteObject(back);

			const LONG style = ::GetWindowLongW(h, GWL_STYLE);
			const bool disabled = (style & WS_DISABLED) != 0;
			const bool multiSel = (style & (LBS_MULTIPLESEL | LBS_EXTENDEDSEL)) != 0;
			const int  count    = static_cast<int>(::SendMessageW(h, LB_GETCOUNT, 0, 0));
			const int  top      = static_cast<int>(::SendMessageW(h, LB_GETTOPINDEX, 0, 0));
			const int  caret    = static_cast<int>(::SendMessageW(h, LB_GETCARETINDEX, 0, 0));
			const int  curSel   = static_cast<int>(::SendMessageW(h, LB_GETCURSEL, 0, 0));
			const bool focused  = (::GetFocus() == h);
			const bool hideFocus = (::SendMessageW(h, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS) != 0;

			HFONT hFont = reinterpret_cast<HFONT>(::SendMessageW(h, WM_GETFONT, 0, 0));
			HGDIOBJ oldFont = hFont ? ::SelectObject(mem, hFont) : nullptr;
			::SetBkMode(mem, TRANSPARENT);

			const int pad = ::MulDiv(2, static_cast<int>(DpiForWindow(h)), 96);
			const int hExtent = static_cast<int>(::SendMessageW(h, LB_GETHORIZONTALEXTENT, 0, 0));
			const int scrollX = (hExtent > cw) ? ::GetScrollPos(h, SB_HORZ) : 0;

			wchar_t text[1024];
			for (int i = (top > 0 ? top : 0); i < count; ++i) {
				RECT rcItem;
				if (::SendMessageW(h, LB_GETITEMRECT, i, reinterpret_cast<LPARAM>(&rcItem)) == LB_ERR) {
					break;
				}
				if (rcItem.top >= ch) {
					break;
				}
				const bool sel = multiSel
					? (::SendMessageW(h, LB_GETSEL, i, 0) > 0)
					: (i == curSel);
				if (sel) {
					HBRUSH hi = ::CreateSolidBrush(::GetSysColor(COLOR_HIGHLIGHT));
					::FillRect(mem, &rcItem, hi);
					::DeleteObject(hi);
				}
				const int len = static_cast<int>(::SendMessageW(h, LB_GETTEXTLEN, i, 0));
				if (len > 0 && len < _countof(text)) {
					text[0] = L'\0';
					if (::SendMessageW(h, LB_GETTEXT, i, reinterpret_cast<LPARAM>(text)) != LB_ERR) {
						::SetTextColor(mem, disabled ? RGB(110, 115, 120)
							: sel ? ::GetSysColor(COLOR_HIGHLIGHTTEXT) : TextColor());
						RECT rcText = rcItem;
						rcText.left += pad - scrollX;
						rcText.right -= pad;
						::DrawTextW(mem, text, -1, &rcText,
							DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_NOCLIP);
					}
				}
				if (focused && !hideFocus && i == caret && count > 0) {
					DrawDarkFocusRect(mem, rcItem);
				}
			}

			if (oldFont) {
				::SelectObject(mem, oldFont);
			}
			::BitBlt(hdc, 0, 0, cw, ch, mem, 0, 0, SRCCOPY);
			::SelectObject(mem, oldBmp);
			::DeleteObject(bmp);
			::DeleteDC(mem);
		}

		LRESULT CALLBACK ListBoxSubclassProc(HWND h, UINT msg, WPARAM w, LPARAM l, UINT_PTR /*id*/, DWORD_PTR /*ref*/) {
			switch (msg) {
				case WM_ERASEBKGND:
					return 1; // the WM_PAINT below covers every pixel of the client
				// A list box repaints the row that gains or loses the selection by itself, without going
				// through WM_PAINT, so picking another entry brought the white row back (reported on the
				// DVD language list). Let the control do its work, then ask for a full repaint whenever
				// the selection, the contents or the scroll position can have changed - it is one blit.
				case WM_LBUTTONDOWN:
				case WM_LBUTTONUP:
				case WM_LBUTTONDBLCLK:
				case WM_MOUSEMOVE:
				case WM_KEYDOWN:
				case WM_CHAR:
				case WM_SETFOCUS:
				case WM_KILLFOCUS:
				case WM_VSCROLL:
				case WM_HSCROLL:
				case WM_MOUSEWHEEL:
				case LB_SETCURSEL:
				case LB_SETSEL:
				case LB_SELECTSTRING:
				case LB_SETCARETINDEX:
				case LB_SETTOPINDEX:
				case LB_ADDSTRING:
				case LB_INSERTSTRING:
				case LB_DELETESTRING:
				case LB_RESETCONTENT: {
					// Repainting after the fact is not enough: the control draws the row straight to the
					// screen, so the white one was visible while scrolling and only corrected once the
					// scroll stopped. Hold the drawing off while the control does its work, then paint
					// the whole thing ourselves in one blit - the same trick the combo field uses.
					const int selBefore = static_cast<int>(::SendMessageW(h, LB_GETCURSEL, 0, 0));
					const int topBefore = static_cast<int>(::SendMessageW(h, LB_GETTOPINDEX, 0, 0));
					::SendMessageW(h, WM_SETREDRAW, FALSE, 0);
					const LRESULT r = DefSubclassProc(h, msg, w, l);
					::SendMessageW(h, WM_SETREDRAW, TRUE, 0);
					const bool always = (msg == WM_SETFOCUS || msg == WM_KILLFOCUS
						|| msg == LB_ADDSTRING || msg == LB_INSERTSTRING
						|| msg == LB_DELETESTRING || msg == LB_RESETCONTENT);
					if (always
						|| static_cast<int>(::SendMessageW(h, LB_GETCURSEL, 0, 0)) != selBefore
						|| static_cast<int>(::SendMessageW(h, LB_GETTOPINDEX, 0, 0)) != topBefore) {
						::InvalidateRect(h, nullptr, FALSE);
						::UpdateWindow(h);
					}
					return r;
				}
				case WM_PRINTCLIENT:
					// A drop-down gets its first paint through this, not WM_PAINT, which is why it opened
					// on the white row until the selection moved.
					PaintListBoxClient(h, reinterpret_cast<HDC>(w));
					return 0;
				case WM_SHOWWINDOW:
				case WM_WINDOWPOSCHANGED:
					if (::IsWindowVisible(h)) { // a drop-down is shown over and over: start from scratch
						::InvalidateRect(h, nullptr, FALSE);
					}
					break;
				case WM_PAINT: {
					PAINTSTRUCT ps;
					HDC hdc = ::BeginPaint(h, &ps);
					PaintListBoxClient(h, hdc);
					::EndPaint(h, &ps);
					return 0;
				}
				case WM_NCDESTROY:
					RemoveWindowSubclass(h, ListBoxSubclassProc, kListBoxSubclassId);
					break;
			}
			return DefSubclassProc(h, msg, w, l);
		}

		const UINT_PTR kStaticSubclassId = 10;

		LRESULT CALLBACK StaticSubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR /*uId*/, DWORD_PTR /*dw*/) {
			switch (msg) {
				case WM_ENABLE:
					// Like WM_SETTEXT below, a static paints itself IMMEDIATELY when the enable state changes,
					// so letting the control handle this draws Windows' own (near-white) disabled text and only
					// then does our repaint replace it - a visible white flash. Seen on Video when Default swaps
					// the renderer and a row of labels enable/disable at once. Nothing needs the control's own
					// handling here (EnableWindow has already flipped the style bit), so just repaint.
					::InvalidateRect(hWnd, nullptr, TRUE);
					return 0;
				case WM_SETTEXT: {
					// A static repaints itself IMMEDIATELY when its text changes, grabbing a DC of its own instead of
					// going through WM_PAINT - which bypasses the disabled owner-draw below, so Windows' disabled text
					// (near-white under force-dark) is what lands on screen. Sound Processing hits this: Default rewrites
					// its "Level"/"Release time" captions while they are disabled.
					//
					// Repainting AFTER that is not enough: the white is drawn first and only then replaced, which shows
					// as a flash when Default is clicked repeatedly. So while disabled, skip the control's own WM_SETTEXT
					// handler and let DefWindowProc merely STORE the caption - then no self-paint happens at all - and
					// invalidate so our WM_PAINT is the only thing that ever draws it.
					if (::GetWindowLongW(hWnd, GWL_STYLE) & WS_DISABLED) {
						const LRESULT res = ::DefWindowProcW(hWnd, msg, wParam, lParam);
						::InvalidateRect(hWnd, nullptr, TRUE);
						return res;
					}
					break; // enabled: its own paint uses the colours the parent hands it via WM_CTLCOLORSTATIC
				}
				case WM_PAINT:
					if (::GetWindowLongW(hWnd, GWL_STYLE) & WS_DISABLED) {
						PAINTSTRUCT ps;
						CDC* pDC = CDC::FromHandle(::BeginPaint(hWnd, &ps));
						CRect rc;
						::GetClientRect(hWnd, &rc);
						pDC->FillSolidRect(rc, FaceColor());

						HFONT hFont = reinterpret_cast<HFONT>(::SendMessageW(hWnd, WM_GETFONT, 0, 0));
						CFont* pOldFont = hFont ? pDC->SelectObject(CFont::FromHandle(hFont)) : nullptr;
						pDC->SetBkMode(TRANSPARENT);
						pDC->SetTextColor(RGB(110, 115, 120)); // flat disabled grey, no emboss

						CString text;
						const int len = ::GetWindowTextLengthW(hWnd);
						if (len > 0) {
							::GetWindowTextW(hWnd, text.GetBuffer(len + 1), len + 1);
							text.ReleaseBuffer();
						}

						const LONG st = ::GetWindowLongW(hWnd, GWL_STYLE) & SS_TYPEMASK;
						UINT fmt = DT_NOPREFIX;
						if (st == SS_CENTER)     fmt |= DT_CENTER;
						else if (st == SS_RIGHT) fmt |= DT_RIGHT;
						if (st == SS_LEFTNOWORDWRAP || st == SS_SIMPLE) fmt |= DT_SINGLELINE | DT_VCENTER;
						else                                            fmt |= DT_WORDBREAK;
						pDC->DrawTextW(text, rc, fmt);

						if (pOldFont) {
							pDC->SelectObject(pOldFont);
						}
						::EndPaint(hWnd, &ps);
						return 0;
					}
					break; // enabled: let the default painting run (colour via WM_CTLCOLORSTATIC)
				case WM_NCDESTROY:
					RemoveWindowSubclass(hWnd, StaticSubclassProc, kStaticSubclassId);
					break;
			}
			return DefSubclassProc(hWnd, msg, wParam, lParam);
		}

		// Separator statics: see the SS_ETCHED* handling in ThemeControl. The base (English) .rc draws the
		// Options-page dividers as SS_OWNERDRAW statics that CPPageBase::OnDrawItem paints dark; the
		// per-language resources still carry the OLD SS_ETCHEDHORZ dividers. We convert those to SS_OWNERDRAW
		// at theme time so the SAME OnDrawItem path draws them and there is NO native etched line to leak
		// (a WM_PAINT-only subclass couldn't suppress the native etched — it bled through at the ends).

		// Clip a themed dialog's children out of its own painting. Every control we theme paints its
		// full background itself, so the dialog never needs to paint under them - and it must not: a
		// plain Invalidate() on a dialog that does not clip its children also invalidates every child
		// it overlaps, and repainting a page of owner-drawn controls takes more than a frame, so the
		// whole page visibly flickered (group-box lines first) on things like Apply or a "Default"
		// button that simply call Invalidate(). Remembered in a prop so toggling the theme off puts the
		// dialog back exactly as it was.
		void ClipChildren(HWND hDlg) {
			const LONG style = GetWindowLongW(hDlg, GWL_STYLE);
			if (!(style & WS_CLIPCHILDREN)) {
				SetWindowLongW(hDlg, GWL_STYLE, style | WS_CLIPCHILDREN);
				::SetPropW(hDlg, L"MPC_CLIPCHILDREN", reinterpret_cast<HANDLE>(1));
			}
		}

		void UnclipChildren(HWND hDlg) {
			if (::GetPropW(hDlg, L"MPC_CLIPCHILDREN")) {
				::RemovePropW(hDlg, L"MPC_CLIPCHILDREN");
				SetWindowLongW(hDlg, GWL_STYLE, GetWindowLongW(hDlg, GWL_STYLE) & ~WS_CLIPCHILDREN);
			}
		}

		void ThemeControl(HWND hCtrl) {
			if (pAllowDarkModeForWindow) {
				pAllowDarkModeForWindow(hCtrl, true);
			}

			wchar_t cls[64] = {};
			GetClassNameW(hCtrl, cls, _countof(cls));

			if (_wcsicmp(cls, L"#32770") == 0) {
				// A dialog nested in the tree we are theming (an Options page under its sheet, a hosted
				// filter page): clip its children like ThemeDialog does for the root.
				ClipChildren(hCtrl);
				return;
			}

			if (_wcsicmp(cls, L"Button") == 0) {
				const LONG bt = GetWindowLongW(hCtrl, GWL_STYLE) & BS_TYPEMASK;
				if (bt == BS_GROUPBOX) {
					SetWindowSubclass(hCtrl, GroupBoxSubclassProc, kGroupBoxSubclassId, 0);
					InvalidateRect(hCtrl, nullptr, TRUE);
				} else if (bt == BS_PUSHBUTTON || bt == BS_DEFPUSHBUTTON) {
					if (IsOwnerColorButton(hCtrl)) {
						// Colour-well button: leave it for its page's NM_CUSTOMDRAW handler, which
						// fills it with the selected colour (owner-drawing would show its caption).
					} else {
						// Owner-draw so they stay dark AND keep the Win11 rounding + icon.
						SetWindowSubclass(hCtrl, ButtonSubclassProc, kButtonSubclassId, 0);
						InvalidateRect(hCtrl, nullptr, TRUE);
					}
				} else {
					// checkboxes, radios
					SetWindowTheme(hCtrl, L"DarkMode_Explorer", nullptr);
				}
			} else if (_wcsicmp(cls, L"ComboBox") == 0) {
				SetWindowTheme(hCtrl, L"DarkMode_CFD", nullptr); // dark dropdown list + interior
				ThemeComboDropList(hCtrl); // theme the ComboLBox popup directly (EnumChildWindows never reaches it)
				// A combo paints its border in the CLIENT area (not the non-client), so it gets its own
				// subclass that re-strokes the border dark flash-free (buffered for CBS_DROPDOWNLIST,
				// border-only invalidate for the editable CBS_DROPDOWN).
				ApplyComboBorder(hCtrl);
			} else if (_wcsicmp(cls, L"Edit") == 0 || _wcsicmp(cls, L"MFCMaskedEdit") == 0) {
				// CMFCMaskedEdit (the GoTo dialog's time field) registers class "MFCMaskedEdit" by
				// superclassing WC_EDIT, so it isn't class "Edit" and fell through un-themed (light). It
				// doesn't reflect WM_CTLCOLOR, so the parent's WM_CTLCOLOREDIT still darkens the interior —
				// it just needs the same single-line handling as a normal edit.
				const LONG est = GetWindowLongW(hCtrl, GWL_STYLE);
				if (est & (WS_VSCROLL | WS_HSCROLL)) {
					SetWindowTheme(hCtrl, L"DarkMode_Explorer", nullptr); // dark scrollbar
				} else {
					// Single-line edits: DISABLE the visual style (empty theme) rather than DarkMode_CFD.
					// CFD owns a hover/hot border state and self-invalidates the edit's non-client on every
					// mouse-move; our WM_NCPAINT overpaint then flashed light->dark on each hover repaint
					// (About / History / Format / Keys filter / Logo fields). A style-less edit has no hover
					// border, so nothing repaints the NC on hover — the dark overpaint below is drawn once
					// (on show/focus/resize) and stays. Interior stays dark via WM_CTLCOLOR* (OnCtlColor),
					// which a classic edit honours fully, so dropping CFD doesn't lighten the interior.
					SetWindowTheme(hCtrl, L"", L"");
				}
				// Own the border dark: ApplyOwnerBorder strips the light client-edge/border, reserves the
				// same band in WM_NCCALCSIZE, and paints it itself — there is no light source, so no
				// hover/tab-switch flash. Self-skips a borderless edit (the MediaInfo dump), which stays
				// borderless so nothing gets dragged into the text on scroll.
				ApplyOwnerBorder(hCtrl);
			} else if (_wcsicmp(cls, L"SysListView32") == 0) {
				// List-view controls ignore WM_CTLCOLOR: their background (the area
				// not covered by columns/rows) must be set explicitly, otherwise it
				// stays the default white.
				SetWindowTheme(hCtrl, L"DarkMode_Explorer", nullptr);
				const COLORREF clrBk = FaceColor();
				::SendMessageW(hCtrl, LVM_SETBKCOLOR,     0, static_cast<LPARAM>(clrBk));
				::SendMessageW(hCtrl, LVM_SETTEXTBKCOLOR, 0, static_cast<LPARAM>(clrBk));
				::SendMessageW(hCtrl, LVM_SETTEXTCOLOR,   0, static_cast<LPARAM>(TextColor()));
				// Double-buffer so the full repaint we force on horizontal scroll (to clear the
				// hand-drawn grid-line ghosts) doesn't flicker.
				::SendMessageW(hCtrl, LVM_SETEXTENDEDLISTVIEWSTYLE, LVS_EX_DOUBLEBUFFER, LVS_EX_DOUBLEBUFFER);
				// Replace the light native grid lines with our own dark ones: strip the style and
				// remember (via the subclass ref-data) that this list wants a grid. The style is checked
				// on every pass, not only the first: a page is themed before it builds itself and again
				// when it is done, and the Mouse and Fullscreen pages ask for the grid in between - which
				// is how the native, light grid came back on those two. A flag that was remembered is
				// never cleared, since by then the style is gone because we took it away.
				DWORD_PTR gridFlag = 0;
				GetWindowSubclass(hCtrl, ListViewSubclassProc, kListViewSubclassId, &gridFlag);
				if (::SendMessageW(hCtrl, LVM_GETEXTENDEDLISTVIEWSTYLE, 0, 0) & LVS_EX_GRIDLINES) {
					::SendMessageW(hCtrl, LVM_SETEXTENDEDLISTVIEWSTYLE, LVS_EX_GRIDLINES, 0);
					gridFlag = 1;
				}
				// Dark-paint the column header (and grid) via a subclass (see ListViewSubclassProc).
				SetWindowSubclass(hCtrl, ListViewSubclassProc, kListViewSubclassId, gridFlag);
				if (HWND hHeader = reinterpret_cast<HWND>(::SendMessageW(hCtrl, LVM_GETHEADER, 0, 0))) {
					InvalidateRect(hHeader, nullptr, TRUE);
				}
				ApplyOwnerBorder(hCtrl); // owned dark border (scrollbar stays DarkMode_Explorer)
			} else if (_wcsicmp(cls, L"SysTreeView32") == 0) {
				// Tree-views, like list-views, need their background/text colors set
				// explicitly (SetWindowTheme only handles the glyphs and scrollbar).
				SetWindowTheme(hCtrl, L"DarkMode_Explorer", nullptr);
				::SendMessageW(hCtrl, TVM_SETBKCOLOR,   0, static_cast<LPARAM>(FaceColor()));
				::SendMessageW(hCtrl, TVM_SETTEXTCOLOR, 0, static_cast<LPARAM>(TextColor()));
				ApplyOwnerBorder(hCtrl); // owned dark border (scrollbar stays DarkMode_Explorer)
			} else if (_wcsicmp(cls, UPDOWN_CLASSW) == 0) {
				// Spin buttons: fully owner-drawn (native dark mode leaves them light).
				SetWindowSubclass(hCtrl, SpinSubclassProc, kSpinSubclassId, 0);
				InvalidateRect(hCtrl, nullptr, TRUE);
			} else if (_wcsicmp(cls, L"ListBox") == 0) {
				// Plain list boxes (e.g. DVD preferred-language, the Internal Filters lists) get their
				// interior from WM_CTLCOLORLISTBOX (handled by the page), but their sunken border stays
				// light — repaint it dark. Unlike a multiline edit, a list box doesn't drag the overpaint
				// on scroll, so keep the custom border even when it scrolls (the theme's own border
				// rendered white on some machines).
				SetWindowTheme(hCtrl, L"DarkMode_Explorer", nullptr);
				// An owner-drawn list box is painted by the page that owns it; a plain one is painted by
				// the style, which no longer darkens the selected row - draw those ourselves.
				if (!(GetWindowLongW(hCtrl, GWL_STYLE) & (LBS_OWNERDRAWFIXED | LBS_OWNERDRAWVARIABLE))) {
					SetWindowSubclass(hCtrl, ListBoxSubclassProc, kListBoxSubclassId, 0);
					InvalidateRect(hCtrl, nullptr, TRUE);
				}
				ApplyOwnerBorder(hCtrl); // owned dark border (scrollbar stays DarkMode_Explorer)
			} else if (_wcsicmp(cls, L"Static") == 0) {
				// Sunken value boxes (e.g. Brightness/Contrast/Hue/Saturation on the
				// Color correction page are SS_SUNKEN RTEXT statics) keep a light 3D edge
				// under native dark mode. Their interior comes from WM_CTLCOLORSTATIC
				// (handled by the page); repaint just the edge with the dark border.
				const LONG st = GetWindowLongW(hCtrl, GWL_STYLE);
				const LONG ex = GetWindowLongW(hCtrl, GWL_EXSTYLE);
				const LONG sType = st & SS_TYPEMASK;
				if (sType == SS_ETCHEDHORZ || sType == SS_ETCHEDVERT || sType == SS_ETCHEDFRAME) {
					// Localized-resource dividers use SS_ETCHED* (a light 3D line native dark mode never
					// darkens) where the base .rc uses SS_OWNERDRAW, so every non-English UI showed a white
					// separator. Two earlier attempts failed: overpainting in a WM_PAINT subclass (the native
					// etched still bled through) and converting the style to SS_OWNERDRAW at runtime (a static
					// picks its paint routine when it is CREATED, so the conversion silently did nothing and
					// the native etched line was drawn in full).
					//
					// So stop trying to out-paint the control: HIDE it, and draw the divider ourselves from the
					// parent's background paint (DrawHiddenSeparators, called after the dark FillSolidRect in
					// CPPageBase::OnEraseBkgnd and in DialogSubclassProc). A hidden window is never painted by
					// anyone, so there is no native rendering left to leak on any repaint path or timing.
					// The marker prop records the original type so a runtime toggle-off can restore it.
					if (!::GetPropW(hCtrl, L"MPC_ETCHED_ORIG")) {
						::SetPropW(hCtrl, L"MPC_ETCHED_ORIG", reinterpret_cast<HANDLE>(static_cast<INT_PTR>(sType) + 1));
					}
					::ShowWindow(hCtrl, SW_HIDE);
					if (HWND hParent = ::GetParent(hCtrl)) {
						::InvalidateRect(hParent, nullptr, TRUE); // repaint the strip the control used to cover
					}
				} else if ((st & SS_SUNKEN) || (ex & (WS_EX_CLIENTEDGE | WS_EX_STATICEDGE))) {
					ApplyOwnerBorder(hCtrl);
				} else if (sType == SS_LEFT || sType == SS_CENTER || sType == SS_RIGHT
						|| sType == SS_LEFTNOWORDWRAP || sType == SS_SIMPLE) {
					// Plain text labels: owner-draw disabled ones flat (Windows would emboss them,
					// which looks bad on dark). Enabled ones keep the default painting.
					SetWindowSubclass(hCtrl, StaticSubclassProc, kStaticSubclassId, 0);
					// Force a repaint so a label that is ALREADY disabled when we theme it (e.g. Sound
					// Processing disables its Level/Release labels in OnInitDialog, before OnSetActive themes
					// the page) gets owner-drawn now. Without this it keeps Windows' light disabled text — which
					// under force-dark reads as near-white — until some later invalidate that may never come.
					InvalidateRect(hCtrl, nullptr, TRUE);
				}
			} else if (_wcsicmp(cls, TRACKBAR_CLASSW) == 0) {
				// Owner-draw every slider (dark groove + celeste thumb with hover / pressed states).
				// The native DarkMode trackbar thumb renders ugly black-on-hover / white-when-pressed
				// states otherwise. Skip trackbars already owner-drawn explicitly: the theme
				// R/G/B/Brightness sliders carry dwData = 1 for their frozen-colour snapshot, and
				// re-subclassing here (dwData = 0) would clobber that.
				DWORD_PTR existing = 0;
				if (!GetWindowSubclass(hCtrl, TrackbarSubclassProc, kTrackbarSubclassId, &existing)) {
					SetWindowSubclass(hCtrl, TrackbarSubclassProc, kTrackbarSubclassId, 0);
					InvalidateRect(hCtrl, nullptr, TRUE);
				}
			} else {
				// Note: SysTabControl32 is handled by CDarkTabCtrl (a CTabCtrl-derived
				// owner-drawn control), not here — installing a comctl subclass would sit
				// in front of MFC's WndProc and steal WM_PAINT from that class.
				// The resize grip of a resizable dialog: a scroll bar with SBS_SIZEGRIP that paints an opaque
				// light box. Owner-draw it dark instead of theming it (see GripSubclassProc).
				if (_wcsicmp(cls, L"ScrollBar") == 0 && (GetWindowLongW(hCtrl, GWL_STYLE) & (SBS_SIZEGRIP | SBS_SIZEBOX))) {
					SetWindowSubclass(hCtrl, GripSubclassProc, kGripSubclassId, 0);
					InvalidateRect(hCtrl, nullptr, TRUE);
				} else {
					// up-down, scrollbar, ...
					SetWindowTheme(hCtrl, L"DarkMode_Explorer", nullptr);
				}
			}
		}

		BOOL CALLBACK EnumChildProc(HWND hChild, LPARAM) {
			ThemeControl(hChild);
			return TRUE;
		}

		// Reverses everything ThemeControl may have installed on a control, so it returns to its
		// default (light) look when the dark theme is switched off while the Options dialog is
		// open. Removing a subclass that isn't present is a safe no-op.
		BOOL CALLBACK StripThemeChildProc(HWND hChild, LPARAM) {
			UnclipChildren(hChild); // a nested dialog we clipped while themed
			RemoveWindowSubclass(hChild, GroupBoxSubclassProc, kGroupBoxSubclassId);
			RemoveWindowSubclass(hChild, ButtonSubclassProc,   kButtonSubclassId);
			RemoveWindowSubclass(hChild, SpinSubclassProc,     kSpinSubclassId);
			FreeOwnerBorder(hChild); // owning border: restores the stripped WS_EX_CLIENTEDGE/WS_BORDER + frees the heap data
			RemoveWindowSubclass(hChild, ComboBorderSubclassProc, kComboBorderSubclassId);
			{   // the drop-down list of a combo is not a child of the dialog, so undo it from here
				COMBOBOXINFO cbi = { sizeof(cbi) };
				if (::GetComboBoxInfo(hChild, &cbi) && cbi.hwndList) {
					RemoveWindowSubclass(cbi.hwndList, ListBoxSubclassProc, kListBoxSubclassId);
					SetWindowTheme(cbi.hwndList, nullptr, nullptr);
					if (pAllowDarkModeForWindow) {
						pAllowDarkModeForWindow(cbi.hwndList, false);
					}
				}
			}
			RemoveWindowSubclass(hChild, TrackbarSubclassProc, kTrackbarSubclassId);
			RemoveWindowSubclass(hChild, StaticSubclassProc,   kStaticSubclassId);
			RemoveWindowSubclass(hChild, GripSubclassProc,     kGripSubclassId);
			RemoveWindowSubclass(hChild, ListBoxSubclassProc,  kListBoxSubclassId);
			// Un-hide a separator we hid while dark (see the SS_ETCHED* branch in ThemeControl) so it draws
			// its own native etched line again, which is the correct look in the light theme.
			if (::GetPropW(hChild, L"MPC_ETCHED_ORIG")) {
				::RemovePropW(hChild, L"MPC_ETCHED_ORIG");
				::ShowWindow(hChild, SW_SHOW);
			}

			DWORD_PTR gridFlag = 0;
			const bool hadGrid = GetWindowSubclass(hChild, ListViewSubclassProc, kListViewSubclassId, &gridFlag) && gridFlag;
			RemoveWindowSubclass(hChild, ListViewSubclassProc, kListViewSubclassId);

			wchar_t cls[64] = {};
			GetClassNameW(hChild, cls, _countof(cls));
			if (_wcsicmp(cls, L"SysListView32") == 0) {
				::SendMessageW(hChild, LVM_SETBKCOLOR,     0, static_cast<LPARAM>(::GetSysColor(COLOR_WINDOW)));
				::SendMessageW(hChild, LVM_SETTEXTBKCOLOR, 0, static_cast<LPARAM>(::GetSysColor(COLOR_WINDOW)));
				::SendMessageW(hChild, LVM_SETTEXTCOLOR,   0, static_cast<LPARAM>(::GetSysColor(COLOR_WINDOWTEXT)));
				if (hadGrid) { // we had stripped the native grid lines; put them back
					::SendMessageW(hChild, LVM_SETEXTENDEDLISTVIEWSTYLE, LVS_EX_GRIDLINES, LVS_EX_GRIDLINES);
				}
			} else if (_wcsicmp(cls, L"SysTreeView32") == 0) {
				::SendMessageW(hChild, TVM_SETBKCOLOR,   0, static_cast<LPARAM>(-1)); // -1 = default
				::SendMessageW(hChild, TVM_SETTEXTCOLOR, 0, static_cast<LPARAM>(-1));
			}

			SetWindowTheme(hChild, nullptr, nullptr); // drop the DarkMode_* visual style override
			if (pAllowDarkModeForWindow) {
				pAllowDarkModeForWindow(hChild, false);
			}
			::SetWindowPos(hChild, nullptr, 0, 0, 0, 0,
				SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
			InvalidateRect(hChild, nullptr, TRUE);
			return TRUE;
		}
	} // anonymous namespace

	bool IsActive() {
		// Opt-in on top of the dark theme itself: the player's own dark chrome (toolbar, seek bar, menu,
		// title, playlist) is unchanged by this flag, so anyone who has the dark theme on today sees
		// nothing different until they also turn the dialogs on.
		const CAppSettings& s = AfxGetAppSettings();
		return s.bUseDarkTheme && s.bDarkDialogs && SysVersion::IsWin10v1809orLater();
	}

	namespace {
		// ThemeRGB with the colour channels floored at 50 - for the DIALOGS only. Every themed colour is
		// the channel value multiplied in, so at R/G/B = 0 the dialog background is pure black and the
		// fixed-offset palette below has nothing to offset from: text boxes, buttons and group boxes all
		// end up the same black. The player's own chrome keeps the full 0..255 range of the sliders
		// (that is upstream behaviour and not ours to limit); only what this file paints is floored.
		COLORREF DialogThemeRGB(int iR, int iG, int iB) {
			const CAppSettings& s = AfxGetAppSettings();
			constexpr int kFloor = 50;
			const int r = (s.nThemeBrightness + iR) * std::max(s.nThemeRed,   kFloor) / 256;
			const int g = (s.nThemeBrightness + iG) * std::max(s.nThemeGreen, kFloor) / 256;
			const int b = (s.nThemeBrightness + iB) * std::max(s.nThemeBlue,  kFloor) / 256;
			return RGB(std::clamp(r, 0, 255), std::clamp(g, 0, 255), std::clamp(b, 0, 255));
		}
	}

	// The background palette follows the R/G/B/Brightness sliders (ThemeRGB), so the Options
	// dialog tints in real time to match the player. The TEXT colour is deliberately FIXED (not
	// run through ThemeRGB) so it stays readable wherever the sliders are, instead of being
	// driven to black when a channel is lowered.
	COLORREF FaceColor()       { return DialogThemeRGB(22, 27, 32); }
	COLORREF TextColor()       { return RGB(190, 195, 200); }
	// Sunken interiors (edits, list boxes, the combo field, the slider groove) sit a little darker than
	// the background - or lighter, if the theme is so dark there is no room to go down.
	COLORREF CtrlBackColor()   { return Shade(FaceColor(), -12); }
	// The shared outline for every control: edits, drop-downs, spins, colour wells, group boxes, tabs,
	// list/tree borders, header separators and the slider channel. Offset from the background rather
	// than tinted, so the outline survives a theme colour set to (or near) black, where a tinted one
	// collapsed onto the background and every boundary in the dialog disappeared. A little stronger
	// than the old value, since low contrast was the complaint that prompted this.
	COLORREF CtrlBorderColor() { return Shade(FaceColor(), 22); }
	COLORREF ButtonFaceColor(bool bDisabled, bool bPressed, bool bHot) {
		return bDisabled ? Shade(FaceColor(), 16)
			 : bPressed  ? Shade(FaceColor(), 14)
			 : bHot      ? Shade(FaceColor(), 40)
						 : Shade(FaceColor(), 28);
	}
	// Grid lines stay subtler than the control outlines, as the name of the game is separating rows
	// without drawing a table.
	COLORREF GridlineColor()   { return Shade(FaceColor(), 11); }

	void AllowDarkModeForApp() {
		if (!IsActive()) {
			return;
		}
		LoadApi();
		if (!g_bApiOk || g_bAppAllowed) {
			return;
		}
		if (pSetPreferredAppMode) {
			pSetPreferredAppMode(APPMODE_FORCEDARK);
		} else if (pAllowDarkModeForApp) {
			pAllowDarkModeForApp(true);
		}
		if (pRefreshImmersiveColorPolicyState) {
			pRefreshImmersiveColorPolicyState();
		}
		if (pFlushMenuThemes) {
			pFlushMenuThemes();
		}
		g_bAppAllowed = true;
	}

	void DisallowDarkModeForApp() {
		LoadApi();
		if (!g_bApiOk) {
			return;
		}
		// Undo the process-wide force-dark set by AllowDarkModeForApp, so turning the dark theme off
		// at runtime reverts the main window's menus: they use the immersive dark menu theme, which
		// would otherwise stay dark until the app restarts. FORCELIGHT keeps the app light here.
		if (pSetPreferredAppMode) {
			pSetPreferredAppMode(APPMODE_FORCELIGHT);
		} else if (pAllowDarkModeForApp) {
			pAllowDarkModeForApp(false);
		}
		if (pRefreshImmersiveColorPolicyState) {
			pRefreshImmersiveColorPolicyState();
		}
		if (pFlushMenuThemes) {
			pFlushMenuThemes();
		}
		g_bAppAllowed = false;
	}

	void EnableForWindow(HWND hWnd) {
		if (!IsActive() || !hWnd) {
			return;
		}
		LoadApi();
		if (g_bApiOk && pAllowDarkModeForWindow) {
			pAllowDarkModeForWindow(hWnd, true);
			if (pRefreshImmersiveColorPolicyState) {
				pRefreshImmersiveColorPolicyState();
			}
		}

		// Dark title bar: attribute 20 (DWMWA_USE_IMMERSIVE_DARK_MODE) on 2004+,
		// attribute 19 on 1809/1903.
		BOOL bDark = TRUE;
		if (FAILED(DwmSetWindowAttribute(hWnd, 20, &bDark, sizeof(bDark)))) {
			DwmSetWindowAttribute(hWnd, 19, &bDark, sizeof(bDark));
		}
		// Win11: tint the title-bar background with the same colour as the player's caption
		// (ThemeRGB(45,50,55)), so the Options title matches the player and follows the sliders.
		if (SysVersion::IsWin11orLater()) {
			COLORREF cap = DialogThemeRGB(45, 50, 55);
			DwmSetWindowAttribute(hWnd, 35 /*DWMWA_CAPTION_COLOR*/, &cap, sizeof(cap));
		}
	}

	void ClipDialogChildren(HWND hDlg) {
		if (IsActive() && hDlg) {
			ClipChildren(hDlg);
		}
	}

	void ApplyThemeToChildren(HWND hWndParent) {
		if (!IsActive() || !hWndParent) {
			return;
		}
		LoadApi();
		if (!g_bApiOk) {
			return;
		}
		EnumChildWindows(hWndParent, EnumChildProc, 0);
	}

	void FixGroupBoxes(HWND hWndParent) {
		if (!IsActive() || !hWndParent) {
			return;
		}
		// Collect the group boxes first — moving a window's z-order while walking the sibling
		// list would disturb the walk. Only the direct children of the page can overlap here.
		HWND boxes[32];
		int n = 0;
		for (HWND c = ::GetWindow(hWndParent, GW_CHILD); c && n < _countof(boxes); c = ::GetWindow(c, GW_HWNDNEXT)) {
			wchar_t cls[16] = {};
			GetClassNameW(c, cls, _countof(cls));
			if (_wcsicmp(cls, L"Button") == 0 && (GetWindowLongW(c, GWL_STYLE) & BS_TYPEMASK) == BS_GROUPBOX) {
				boxes[n++] = c;
			}
		}
		if (n == 0) {
			return;
		}
		// WS_CLIPSIBLINGS is what actually keeps a group box from painting over the controls it frames:
		// without it, painting is not clipped against siblings at all, whatever the z-order says. Always
		// apply it - a dialog whose template already declares the boxes in the right order would
		// otherwise never get it, and its lists would lose their border and scrollbar on a repaint.
		for (int i = 0; i < n; ++i) {
			SetWindowLongW(boxes[i], GWL_STYLE, GetWindowLongW(boxes[i], GWL_STYLE) | WS_CLIPSIBLINGS);
		}
		// The z-order shuffle below, on the other hand, is skipped when it is already right: this runs on
		// every page activation (and the property sheet re-activates the page after each Apply), and
		// pushing to HWND_BOTTOM again is not a no-op with two or more boxes - they rotate, the z-order
		// really changes and Windows invalidates them, which flickered.
		int nBottom = 0;
		for (HWND c = ::GetWindow(hWndParent, GW_CHILD); c; c = ::GetWindow(c, GW_HWNDNEXT)) {
			bool isBox = false;
			for (int i = 0; i < n; ++i) {
				if (boxes[i] == c) { isBox = true; break; }
			}
			nBottom = isBox ? nBottom + 1 : 0; // run length of group boxes ending at the bottom
		}
		if (nBottom == n) {
			return;
		}
		for (int i = 0; i < n; ++i) {
			::SetWindowPos(boxes[i], HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
		}
	}

	void ApplyThemeToControl(HWND hCtrl) {
		if (!IsActive() || !hCtrl) {
			return;
		}
		LoadApi();
		if (!g_bApiOk) {
			return;
		}
		ThemeControl(hCtrl);
	}

	void RefreshThemeForControl(HWND hCtrl) {
		if (!hCtrl) {
			return;
		}
		LoadApi();
		if (IsActive()) {
			if (g_bApiOk) {
				ThemeControl(hCtrl);
			}
		} else {
			// Undo everything ThemeControl installed (subclasses that paint dark unconditionally,
			// the DarkMode_* visual style, the dark list/tree background) so the control goes back to
			// its native light look instead of leaving a half-dark control after a runtime toggle-off.
			StripThemeChildProc(hCtrl, 0);
		}
		::InvalidateRect(hCtrl, nullptr, TRUE);
	}

	void CommitThemeColors() {
		// Snapshot the current theme colours for the R/G/B/Brightness sliders. Call this when a
		// slider drag ends so all four repaint together to the final colour (see TrackbarSubclassProc).
		g_committedFace   = FaceColor();
		g_committedGroove = CtrlBackColor();
		g_committedBorder = CtrlBorderColor();
	}

	void MakeTrackbarOwnerDrawn(HWND hTrackbar, bool bThemeControl) {
		if (!IsActive() || !hTrackbar) {
			return;
		}
		SetWindowSubclass(hTrackbar, TrackbarSubclassProc, kTrackbarSubclassId, bThemeControl ? 1 : 0);
		::InvalidateRect(hTrackbar, nullptr, TRUE);
	}

	void MarkUacShield(HWND hButton) {
		if (!hButton) {
			return;
		}
		// Flag a push button so its owner-draw (ButtonSubclassProc) paints the UAC elevation shield.
		// Needed because BCM_SETSHIELD's glyph is drawn internally and lost when we owner-draw.
		::SetPropW(hButton, L"MPC_UAC_SHIELD", reinterpret_cast<HANDLE>(1));
		::InvalidateRect(hButton, nullptr, FALSE);
	}

	void ThemeDialog(HWND hDlg) {
		if (!IsActive() || !hDlg) {
			return;
		}
		LoadApi();
		// Ensure the process-wide immersive dark mode is on. Without it the native scrollbars of
		// child edits/lists render light and the DarkMode_CFD border stays a light "frame" — visible
		// when an auxiliary dialog (Command Line Switches, Shader Editor, ...) is opened directly,
		// before the Options sheet (which used to be the only caller of this) has ever been shown.
		AllowDarkModeForApp();
		EnableForWindow(hDlg);                 // dark title bar + allow dark mode
		ClipChildren(hDlg);                    // the dialog paints only between its controls
		SetWindowSubclass(hDlg, DialogSubclassProc, kDialogSubclassId, 0); // dark bg / ctl colours
		ApplyThemeToChildren(hDlg);            // theme the child controls
		// Group boxes must sit BELOW the controls they frame: our group-box paint fills its whole
		// rectangle, so a group box declared after its contents in the dialog template (as third-party
		// filter pages such as XySubFilter's do) would paint right over them and they'd vanish -
		// edits, spins and combos alike, until something happened to repaint them individually.
		// CPPageBase pages do this in OnSetActive; everything themed through here needs it too.
		FixGroupBoxes(hDlg);
		// Repaint the dialog AND its child controls: InvalidateRect alone doesn't reach the
		// child windows, so freshly-themed checkboxes/statics would keep their stale light paint.
		// RDW_UPDATENOW forces a synchronous repaint so controls that otherwise only redraw on the
		// next interaction (some third-party filter property-page widgets stayed light until hovered)
		// pick up the theme immediately; RDW_FRAME also refreshes their non-client border.
		::RedrawWindow(hDlg, nullptr, nullptr,
			RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN | RDW_UPDATENOW);
	}

	// --- Dark message boxes (MessageBox / AfxMessageBox) via a WH_CBT hook -------------------------
	// A message box is a standard "#32770" dialog the OS creates and paints with system colours; the
	// only way to theme it is to catch it as it activates and re-theme it. A persistent hook on the UI
	// thread (InstallMessageBoxHook) covers all main-thread message boxes; CDarkMessageBoxHook is a
	// scoped guard for the few shown from a worker thread (a thread hook only sees its own thread).
	namespace {
		HHOOK g_msgBoxHook = nullptr;           // scoped (CDarkMessageBoxHook)
		HHOOK g_persistentMsgBoxHook = nullptr; // process-lifetime (InstallMessageBoxHook)
		const UINT_PTR kMsgBoxSubclassId = 11;

		// The message box repaints its lower button "band" with a light system colour in its own
		// WM_PAINT, over the dark erase ThemeDialog installs. Paint the whole client dark ourselves and
		// skip the default paint so the band stays dark; the icon / text / buttons are child windows and
		// repaint on top. Installed on top of ThemeDialog's subclass, so WM_CTLCOLOR* still go dark.
		LRESULT CALLBACK MsgBoxSubclassProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR /*uId*/, DWORD_PTR /*dw*/) {
			switch (msg) {
				case WM_PAINT: {
					PAINTSTRUCT ps;
					HDC hdc = ::BeginPaint(hWnd, &ps);
					CRect rc;
					::GetClientRect(hWnd, &rc);
					CDC::FromHandle(hdc)->FillSolidRect(rc, FaceColor());
					::EndPaint(hWnd, &ps);
					return 0;
				}
				case WM_NCDESTROY:
					RemoveWindowSubclass(hWnd, MsgBoxSubclassProc, kMsgBoxSubclassId);
					break;
			}
			return DefSubclassProc(hWnd, msg, wParam, lParam);
		}

		// A standard message box holds only static labels / icon and push buttons. Any other control
		// class (edit, combo, tree, tab, list, or a nested dialog / property page) means it's a real
		// dialog that themes itself — the hook must not blanket-theme those (that would re-theme the
		// Options sheet and every aux dialog on activation and risk breaking them).
		BOOL CALLBACK MsgBoxChildProc(HWND hChild, LPARAM lParam) {
			auto* flags = reinterpret_cast<bool*>(lParam); // [0] = only statics/buttons, [1] = has a button
			wchar_t cls[32] = {};
			GetClassNameW(hChild, cls, _countof(cls));
			if (_wcsicmp(cls, L"Button") == 0) {
				flags[1] = true;
			} else if (_wcsicmp(cls, L"Static") != 0) {
				flags[0] = false;
				return FALSE; // found a non-message-box control, stop
			}
			return TRUE;
		}

		bool LooksLikeMessageBox(HWND hWnd) {
			bool flags[2] = { true, false };
			EnumChildWindows(hWnd, MsgBoxChildProc, reinterpret_cast<LPARAM>(flags));
			return flags[0] && flags[1];
		}

		void ThemeMessageBoxWindow(HWND hWnd) {
			if (!IsActive() || !hWnd) {
				return;
			}
			wchar_t cls[16] = {};
			::GetClassNameW(hWnd, cls, _countof(cls));
			if (wcscmp(cls, L"#32770") != 0) {
				return; // not the dialog class MessageBox uses
			}
			DWORD_PTR ref = 0;
			if (GetWindowSubclass(hWnd, DialogSubclassProc, kDialogSubclassId, &ref)) {
				return; // one of our own dialogs (it themes itself) — leave it alone
			}
			if (!LooksLikeMessageBox(hWnd)) {
				return; // a real dialog, not a message box
			}
			ThemeDialog(hWnd);
			SetWindowSubclass(hWnd, MsgBoxSubclassProc, kMsgBoxSubclassId, 0);
			::RedrawWindow(hWnd, nullptr, nullptr,
				RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
		}

		LRESULT CALLBACK MsgBoxCBTProc(int code, WPARAM wParam, LPARAM lParam) {
			if (code == HCBT_ACTIVATE) {
				ThemeMessageBoxWindow(reinterpret_cast<HWND>(wParam));
			}
			return ::CallNextHookEx(nullptr, code, wParam, lParam); // hhk is ignored on modern Windows
		}
	}

	void InstallMessageBoxHook() {
		// Persistent, checks IsActive() per message box (so it follows the theme toggle), installed once.
		if (!g_persistentMsgBoxHook) {
			g_persistentMsgBoxHook = ::SetWindowsHookExW(WH_CBT, MsgBoxCBTProc, nullptr, ::GetCurrentThreadId());
		}
	}

	CDarkMessageBoxHook::CDarkMessageBoxHook() : m_hooked(false) {
		// One scoped hook per thread at a time; nested message boxes reuse the outer guard's hook.
		if (IsActive() && !g_msgBoxHook) {
			g_msgBoxHook = ::SetWindowsHookExW(WH_CBT, MsgBoxCBTProc, nullptr, ::GetCurrentThreadId());
			m_hooked = (g_msgBoxHook != nullptr);
		}
	}

	CDarkMessageBoxHook::~CDarkMessageBoxHook() {
		if (m_hooked && g_msgBoxHook) {
			::UnhookWindowsHookEx(g_msgBoxHook);
			g_msgBoxHook = nullptr;
		}
	}

	void RefreshTheme(HWND hRoot) {
		if (!hRoot) {
			return;
		}
		LoadApi();
		if (IsActive()) {
			// Turned on at runtime: (re)apply to the sheet and every already-created page.
			AllowDarkModeForApp();             // re-arm the process-wide force-dark (menus etc.)
			EnableForWindow(hRoot);            // dark title bar (checks IsActive internally)
			ApplyThemeToChildren(hRoot);       // recurses into all descendant controls
		} else {
			// Turned off at runtime: strip every subclass/override so everything goes light, and
			// undo the process-wide force-dark so the main window's menus revert to light (they use
			// the immersive dark menu theme, which otherwise stays dark until the app restarts).
			DisallowDarkModeForApp();
			DisableForWindow(hRoot);
			UnclipChildren(hRoot);
			EnumChildWindows(hRoot, StripThemeChildProc, 0);
		}
		::RedrawWindow(hRoot, nullptr, nullptr,
			RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN | RDW_UPDATENOW);
	}

	void DisableForWindow(HWND hWnd) {
		if (!hWnd) {
			return;
		}
		LoadApi();
		if (g_bApiOk && pAllowDarkModeForWindow) {
			pAllowDarkModeForWindow(hWnd, false);
		}
		BOOL bDark = FALSE;                 // restore the light title bar
		if (FAILED(DwmSetWindowAttribute(hWnd, 20, &bDark, sizeof(bDark)))) {
			DwmSetWindowAttribute(hWnd, 19, &bDark, sizeof(bDark));
		}
		// EnableForWindow also pins an explicit caption colour on Win11, and that outranks the
		// light/dark preference above - so clearing only the dark-mode attribute left the title bar
		// dark until the window was closed and reopened (a fresh window has no override). Hand the
		// caption back to the system.
		if (SysVersion::IsWin11orLater()) {
			COLORREF cap = 0xFFFFFFFF; // DWMWA_COLOR_DEFAULT
			DwmSetWindowAttribute(hWnd, 35 /*DWMWA_CAPTION_COLOR*/, &cap, sizeof(cap));
		}
	}

	void RefreshDialog(HWND hDlg) {
		if (!hDlg) {
			return;
		}
		const bool bThemed = !!GetWindowSubclass(hDlg, DialogSubclassProc, kDialogSubclassId, nullptr);
		if (IsActive()) {
			if (!bThemed) {
				ThemeDialog(hDlg);
			}
			return;
		}
		if (!bThemed) {
			return;
		}
		// Turned off: the dialog keeps living, so undo ThemeDialog completely - the dialog's own
		// background/colour subclass (it paints dark unconditionally), every child override, and the
		// per-window dark-mode flag - then repaint frame and children.
		LoadApi();
		RemoveWindowSubclass(hDlg, DialogSubclassProc, kDialogSubclassId);
		UnclipChildren(hDlg);
		EnumChildWindows(hDlg, StripThemeChildProc, 0);
		if (g_bApiOk && pAllowDarkModeForWindow) {
			pAllowDarkModeForWindow(hDlg, false);
		}
		::RedrawWindow(hDlg, nullptr, nullptr,
			RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN | RDW_UPDATENOW);
	}

	void RefreshColors(HWND hRoot) {
		if (!IsActive() || !hRoot) {
			return;
		}
		// Re-apply the themed background colours the sliders just changed (tree/list backgrounds
		// are stored in the control, so they don't re-tint on their own), then invalidate the
		// sheet. WM_CTLCOLOR* refreshes the cached brushes (EnsureBrushes) for everything else.
		// The text colour is fixed, so nothing there needs updating. Called when a slider drag
		// ends (not on every tick), so this one repaint doesn't produce visible flicker.
		EnumChildWindows(hRoot, [](HWND h, LPARAM) -> BOOL {
			wchar_t cls[32] = {};
			GetClassNameW(h, cls, _countof(cls));
			if (_wcsicmp(cls, L"SysTreeView32") == 0) {
				::SendMessageW(h, TVM_SETBKCOLOR, 0, static_cast<LPARAM>(FaceColor()));
			} else if (_wcsicmp(cls, L"SysListView32") == 0) {
				const COLORREF bk = FaceColor();
				::SendMessageW(h, LVM_SETBKCOLOR,     0, static_cast<LPARAM>(bk));
				::SendMessageW(h, LVM_SETTEXTBKCOLOR, 0, static_cast<LPARAM>(bk));
			}
			return TRUE;
		}, 0);
		// Also re-tint the title bar (Win11) so the caption follows the sliders, like the player's.
		if (SysVersion::IsWin11orLater()) {
			COLORREF cap = DialogThemeRGB(45, 50, 55);
			DwmSetWindowAttribute(hRoot, 35 /*DWMWA_CAPTION_COLOR*/, &cap, sizeof(cap));
		}
		::RedrawWindow(hRoot, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
	}

	bool MakeCheckStateImageList(CImageList& il, int size, HWND hRef, bool bDisabled) {
		if (!IsActive() || size <= 0) {
			return false;
		}

		if (bDisabled) {
			// Hand-drawn grey checkboxes for the inactive (locked) list. The theme's
			// disabled glyph renders almost fully transparent through buffered paint,
			// which made the checkboxes vanish; a solid grey box + grey tick reads clearly
			// as an inactive checkbox and never disappears.
			const COLORREF mask   = RGB(255, 0, 255);
			const COLORREF fill   = Shade(FaceColor(), 12);
			const COLORREF border = RGB(90, 95, 100);
			const COLORREF mark   = RGB(120, 125, 130);

			CClientDC screen(nullptr);
			CDC dc;
			dc.CreateCompatibleDC(&screen);
			CBitmap bmp;
			bmp.CreateCompatibleBitmap(&screen, size * 3, size);
			CBitmap* pOld = dc.SelectObject(&bmp);
			dc.FillSolidRect(0, 0, size * 3, size, mask);

			for (int i = 1; i <= 2; ++i) { // index 0 = blank, 1 = unchecked, 2 = checked
				CRect box(i * size, 0, i * size + size, size);
				box.DeflateRect(2, 2);
				dc.FillSolidRect(box, fill);
				dc.Draw3dRect(box, border, border);
				if (i == 2) {
					CPen pen(PS_SOLID, 2, mark);
					CPen* pp = dc.SelectObject(&pen);
					const int l = box.left, t = box.top, w = box.Width(), h = box.Height();
					dc.MoveTo(l + w * 25 / 100, t + h * 50 / 100);
					dc.LineTo(l + w * 45 / 100, t + h * 70 / 100);
					dc.LineTo(l + w * 75 / 100, t + h * 28 / 100);
					dc.SelectObject(pp);
				}
			}

			dc.SelectObject(pOld);
			il.DeleteImageList();
			il.Create(size, size, ILC_COLOR24 | ILC_MASK, 3, 0);
			il.Add(&bmp, mask);
			return il.GetImageCount() == 3;
		}

		AllowDarkModeForApp(); // ensure force-dark so the BUTTON theme is the dark one

		HTHEME hTheme = ::OpenThemeData(hRef, L"BUTTON");
		if (!hTheme) {
			return false;
		}

		il.DeleteImageList();
		if (!il.Create(size, size, ILC_COLOR32, 3, 0)) {
			::CloseThemeData(hTheme);
			return false;
		}

		::BufferedPaintInit();

		// State index 0 = no image, 1 = unchecked, 2 = checked (LVS_EX_CHECKBOXES layout).
		const int states[3] = { 0, CBS_UNCHECKEDNORMAL, CBS_CHECKEDNORMAL };
		HDC hdcScreen = ::GetDC(nullptr);
		HDC hdcMem    = ::CreateCompatibleDC(hdcScreen);
		bool ok = true;

		for (int i = 0; i < 3 && ok; ++i) {
			BITMAPINFO bmi = {};
			bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
			bmi.bmiHeader.biWidth       = size;
			bmi.bmiHeader.biHeight      = -size; // top-down
			bmi.bmiHeader.biPlanes      = 1;
			bmi.bmiHeader.biBitCount    = 32;
			bmi.bmiHeader.biCompression = BI_RGB;

			void* pBits = nullptr;
			HBITMAP hDib = ::CreateDIBSection(hdcScreen, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
			if (!hDib) {
				ok = false;
				break;
			}
			HBITMAP hOldBmp = (HBITMAP)::SelectObject(hdcMem, hDib);

			RECT rcFull = { 0, 0, size, size };
			BP_PAINTPARAMS pp = { sizeof(pp) };
			pp.dwFlags = BPPF_ERASE;
			HDC hdcPaint = nullptr;
			HPAINTBUFFER hbp = ::BeginBufferedPaint(hdcMem, &rcFull, BPBF_TOPDOWNDIB, &pp, &hdcPaint);
			if (hbp) {
				if (states[i] != 0) { // index 0 stays fully transparent (no checkbox)
					SIZE gsz = { size, size };
					::GetThemePartSize(hTheme, hdcPaint, BP_CHECKBOX, states[i], nullptr, TS_DRAW, &gsz);
					RECT rg;
					rg.left   = (size - gsz.cx) / 2; if (rg.left < 0) { rg.left = 0; }
					rg.top    = (size - gsz.cy) / 2; if (rg.top  < 0) { rg.top  = 0; }
					rg.right  = rg.left + gsz.cx;
					rg.bottom = rg.top  + gsz.cy;
					::DrawThemeBackground(hTheme, hdcPaint, BP_CHECKBOX, states[i], &rg, nullptr);
				}
				::EndBufferedPaint(hbp, TRUE);
			} else {
				ok = false;
			}

			::SelectObject(hdcMem, hOldBmp);
			if (ok) {
				il.Add(CBitmap::FromHandle(hDib), (CBitmap*)nullptr);
			}
			::DeleteObject(hDib);
		}

		::DeleteDC(hdcMem);
		::ReleaseDC(nullptr, hdcScreen);
		::BufferedPaintUnInit();
		::CloseThemeData(hTheme);

		if (ok && il.GetImageCount() == 3) {
			return true;
		}
		il.DeleteImageList();
		return false;
	}

	void DrawHiddenSeparators(HWND hWndParent, CDC* pDC) {
		if (!IsActive() || !hWndParent || !pDC) {
			return;
		}
		// Draw a divider for every child ThemeControl hid (marker prop MPC_ETCHED_ORIG). Their window rects
		// are still valid while hidden, so the line lands exactly where the resource put it. Direct children
		// only: a hidden divider always belongs to the page/dialog whose background is being painted.
		struct Ctx { HWND parent; CDC* dc; };
		Ctx ctx = { hWndParent, pDC };
		::EnumChildWindows(hWndParent, [](HWND hChild, LPARAM lp) -> BOOL {
			auto* c = reinterpret_cast<Ctx*>(lp);
			if (::GetParent(hChild) != c->parent || !::GetPropW(hChild, L"MPC_ETCHED_ORIG")) {
				return TRUE;
			}
			RECT rc;
			::GetWindowRect(hChild, &rc);
			::MapWindowPoints(nullptr, c->parent, reinterpret_cast<POINT*>(&rc), 2); // screen -> parent client
			const int w = rc.right - rc.left;
			const int h = rc.bottom - rc.top;
			if (w <= 0 || h <= 0) {
				return TRUE;
			}
			// The localized dividers are 1 dialog unit tall (~2px) where the English SS_OWNERDRAW ones are 3,
			// so centre a single 1px line in the control's own rect exactly like CPPageBase::OnDrawItem does.
			const COLORREF line = CtrlBorderColor();
			const LONG type = static_cast<LONG>(reinterpret_cast<INT_PTR>(::GetPropW(hChild, L"MPC_ETCHED_ORIG")) - 1);
			if (type == SS_ETCHEDVERT) {
				c->dc->FillSolidRect(rc.left + w / 2, rc.top, 1, h, line);
			} else if (type == SS_ETCHEDFRAME) {
				CBrush br(line);
				CRect r(rc);
				c->dc->FrameRect(r, &br);
			} else { // SS_ETCHEDHORZ
				c->dc->FillSolidRect(rc.left, rc.top + h / 2, w, 1, line);
			}
			return TRUE;
		}, reinterpret_cast<LPARAM>(&ctx));
	}

	HBRUSH OnCtlColor(CDC* pDC, UINT nCtlColor) {
		if (!IsActive() || !pDC) {
			return nullptr;
		}
		EnsureBrushes();

		switch (nCtlColor) {
			case CTLCOLOR_EDIT:
			case CTLCOLOR_LISTBOX:
				pDC->SetTextColor(TextColor());
				pDC->SetBkColor(g_clrCtrl);
				return g_hbrCtrl;
			default: // CTLCOLOR_DLG, CTLCOLOR_STATIC, CTLCOLOR_BTN, CTLCOLOR_MSGBOX, CTLCOLOR_SCROLLBAR
				pDC->SetTextColor(TextColor());
				pDC->SetBkColor(g_clrFace);
				return g_hbrFace;
		}
	}

	bool TrackbarCustomDraw(NMHDR* pNMHDR, LRESULT* pResult) {
		if (!IsActive() || !pNMHDR || !pResult) {
			return false;
		}

		wchar_t cls[64] = {};
		GetClassNameW(pNMHDR->hwndFrom, cls, _countof(cls));
		if (_wcsicmp(cls, L"msctls_trackbar32") != 0) {
			return false;
		}

		LPNMCUSTOMDRAW p = reinterpret_cast<LPNMCUSTOMDRAW>(pNMHDR);
		switch (p->dwDrawStage) {
			case CDDS_PREPAINT: {
				// Fill the whole trackbar dark up front. Otherwise the background relies on
				// WM_CTLCOLOR, which is not honoured on some repaints (e.g. after the
				// "Reset" button on the subtitle Default Style page), leaving it white.
				CDC* pDC = CDC::FromHandle(p->hdc);
				pDC->FillSolidRect(&p->rc, FaceColor());
				*pResult = CDRF_NOTIFYITEMDRAW;
				return true;
			}
			case CDDS_ITEMPREPAINT:
				if (p->dwItemSpec == TBCD_CHANNEL) {
					CDC* pDC = CDC::FromHandle(p->hdc);
					CRect rc(p->rc);
					pDC->FillSolidRect(rc, CtrlBackColor());                             // dark groove
					pDC->Draw3dRect(rc, CtrlBorderColor(), CtrlBorderColor());           // subtle border
					*pResult = CDRF_SKIPDEFAULT;
				} else {
					*pResult = CDRF_DODEFAULT; // keep the default thumb and tick marks
				}
				return true;
		}

		*pResult = CDRF_DODEFAULT;
		return true;
	}

	bool ButtonCustomDraw(NMHDR* pNMHDR, LRESULT* pResult) {
		if (!IsActive() || !pNMHDR || !pResult) {
			return false;
		}

		HWND hCtrl = pNMHDR->hwndFrom;
		wchar_t cls[64] = {};
		GetClassNameW(hCtrl, cls, _countof(cls));
		if (_wcsicmp(cls, L"Button") != 0) {
			return false;
		}

		const LONG style = GetWindowLongW(hCtrl, GWL_STYLE);
		const LONG btype = style & BS_TYPEMASK;
		const bool isCheck = (btype == BS_CHECKBOX || btype == BS_AUTOCHECKBOX || btype == BS_3STATE || btype == BS_AUTO3STATE);
		const bool isRadio = (btype == BS_RADIOBUTTON || btype == BS_AUTORADIOBUTTON);
		const bool isPush  = (btype == BS_PUSHBUTTON || btype == BS_DEFPUSHBUTTON);
		if (!isCheck && !isRadio && !isPush) {
			return false; // group boxes and owner-draw color pickers are handled elsewhere
		}

		LPNMCUSTOMDRAW p = reinterpret_cast<LPNMCUSTOMDRAW>(pNMHDR);
		if (p->dwDrawStage != CDDS_PREPAINT) {
			*pResult = CDRF_DODEFAULT;
			return true;
		}

		CDC* pDC = CDC::FromHandle(p->hdc);
		CRect rc(p->rc);
		pDC->FillSolidRect(rc, FaceColor());

		const bool disabled = (p->uItemState & CDIS_DISABLED) != 0;
		const bool pressed  = (p->uItemState & CDIS_SELECTED) != 0;
		const bool hot      = (p->uItemState & CDIS_HOT) != 0;

		if (isPush) {
			// Flat dark push button (face darkens when pressed, lightens on hover).
			const bool focus = (p->uItemState & CDIS_FOCUS) != 0;
			const COLORREF face = disabled ? Shade(FaceColor(), 8)
								: pressed  ? Shade(FaceColor(), 6)
								: hot      ? Shade(FaceColor(), 30)
								:            Shade(FaceColor(), 22);
			pDC->FillSolidRect(rc, face);
			pDC->Draw3dRect(rc, Shade(FaceColor(), 58), Shade(FaceColor(), 58));

			CString btext;
			const int blen = ::GetWindowTextLengthW(hCtrl);
			if (blen > 0) {
				::GetWindowTextW(hCtrl, btext.GetBuffer(blen + 1), blen + 1);
				btext.ReleaseBuffer();
			}

			HFONT hbf = reinterpret_cast<HFONT>(::SendMessageW(hCtrl, WM_GETFONT, 0, 0));
			CFont* pOldBf = hbf ? pDC->SelectObject(CFont::FromHandle(hbf)) : nullptr;
			pDC->SetBkMode(TRANSPARENT);
			pDC->SetTextColor(disabled ? RGB(110, 115, 120) : TextColor());

			// Centre the caption vertically even when it wraps to two lines.
			CRect rcCalc = rc;
			pDC->DrawTextW(btext, rcCalc, DT_CENTER | DT_WORDBREAK | DT_CALCRECT);
			CRect rcText = rc;
			if (rcCalc.Height() < rc.Height()) {
				rcText.top += (rc.Height() - rcCalc.Height()) / 2;
			}
			pDC->DrawTextW(btext, rcText, DT_CENTER | DT_WORDBREAK);

			if (pOldBf) {
				pDC->SelectObject(pOldBf);
			}
			if (focus) {
				CRect rf = rc;
				rf.DeflateRect(3, 3);
				DrawDarkFocusRect(pDC->GetSafeHdc(), rf);
			}
			*pResult = CDRF_SKIPDEFAULT;
			return true;
		}

		const LRESULT check = ::SendMessageW(hCtrl, BM_GETCHECK, 0, 0);

		const int partId = isRadio ? BP_RADIOBUTTON : BP_CHECKBOX;
		int stateBase;
		if (isRadio) {
			stateBase = (check == BST_CHECKED) ? RBS_CHECKEDNORMAL : RBS_UNCHECKEDNORMAL;
		} else if (check == BST_INDETERMINATE) {
			stateBase = CBS_MIXEDNORMAL;
		} else if (check == BST_CHECKED) {
			stateBase = CBS_CHECKEDNORMAL;
		} else {
			stateBase = CBS_UNCHECKEDNORMAL;
		}
		// each group is ordered Normal, Hot, Pressed, Disabled
		const int stateId = stateBase + (disabled ? 3 : pressed ? 2 : hot ? 1 : 0);

		const int dpi = static_cast<int>(DpiForWindow(hCtrl));
		SIZE glyph = { ::MulDiv(13, dpi, 96), ::MulDiv(13, dpi, 96) };
		HTHEME hTheme = OpenThemeData(hCtrl, L"Button");
		if (hTheme) {
			GetThemePartSize(hTheme, pDC->GetSafeHdc(), partId, stateId, nullptr, TS_DRAW, &glyph);
		}
		// Never ask for more room than the control has. The dialog templates give these buttons 8
		// dialog units, which at 200% is the same 26px the theme wants for the glyph, so the two tie -
		// and a machine that rounds either of them the other way clips the circle or the box (#1299).
		// Windows fits its own glyph into the control; do the same instead of overflowing it.
		const int avail = std::min<int>(rc.Height(), rc.Width());
		if (avail > 0 && glyph.cy > avail) {
			glyph.cx = glyph.cy = avail;
		}

		CRect rcGlyph;
		rcGlyph.left   = rc.left;
		rcGlyph.top    = (style & BS_MULTILINE) ? rc.top + ::MulDiv(1, dpi, 96) : rc.top + (rc.Height() - glyph.cy) / 2;
		rcGlyph.right  = rcGlyph.left + glyph.cx;
		rcGlyph.bottom = rcGlyph.top + glyph.cy;

		if (hTheme) {
			DrawThemeBackground(hTheme, pDC->GetSafeHdc(), partId, stateId, &rcGlyph, nullptr);
			CloseThemeData(hTheme);
		} else {
			UINT dfcState = (isRadio ? DFCS_BUTTONRADIO : DFCS_BUTTONCHECK)
				| (check == BST_CHECKED ? DFCS_CHECKED : 0u)
				| (disabled ? DFCS_INACTIVE : 0u);
			pDC->DrawFrameControl(rcGlyph, DFC_BUTTON, dfcState);
		}

		CString text;
		const int len = ::GetWindowTextLengthW(hCtrl);
		if (len > 0) {
			::GetWindowTextW(hCtrl, text.GetBuffer(len + 1), len + 1);
			text.ReleaseBuffer();
		}

		CRect rcText = rc;
		// The gap between the glyph and the caption is 4px at 96 dpi and has to grow with the DPI, or
		// the caption ends up against the box (measured at 200%: Windows leaves 7px, this one left 5).
		rcText.left = rcGlyph.right + ::MulDiv(4, dpi, 96);

		HFONT hFont = reinterpret_cast<HFONT>(::SendMessageW(hCtrl, WM_GETFONT, 0, 0));
		CFont* pOldFont = hFont ? pDC->SelectObject(CFont::FromHandle(hFont)) : nullptr;

		pDC->SetBkMode(TRANSPARENT);
		pDC->SetTextColor(disabled ? RGB(110, 115, 120) : TextColor());

		UINT fmt = DT_LEFT;
		if (style & BS_MULTILINE) {
			fmt |= DT_WORDBREAK;
		} else {
			fmt |= DT_SINGLELINE | DT_VCENTER;
		}
		pDC->DrawTextW(text, rcText, fmt);

		if (pOldFont) {
			pDC->SelectObject(pOldFont);
		}

		// Keyboard focus marker. Check boxes and radio buttons had none at all - only push buttons and
		// edit fields showed one - so tabbing across a page of them gave no clue where focus was.
		// It wraps the CAPTION, not the whole control: the light theme draws it tight around the text,
		// and using the full control rect made it noticeably bigger than its light-theme counterpart.
		// Windows keeps focus markers hidden until the keyboard is actually used, so honour that state
		// (WM_QUERYUISTATE) instead of drawing it on every click as well.
		if ((p->uItemState & CDIS_FOCUS) && !disabled
			&& !(::SendMessageW(hCtrl, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS)) {
			CFont* pFocusFont = hFont ? pDC->SelectObject(CFont::FromHandle(hFont)) : nullptr;
			CRect rcFocus = rcText;
			pDC->DrawTextW(text, rcFocus, fmt | DT_CALCRECT);
			if (pFocusFont) {
				pDC->SelectObject(pFocusFont);
			}
			if (!(style & BS_MULTILINE)) {
				// DT_CALCRECT ignores DT_VCENTER, so it comes back top-aligned; put it back where the
				// caption is actually drawn.
				const int textH = rcFocus.Height();
				rcFocus.top = rc.top + (rc.Height() - textH) / 2;
				rcFocus.bottom = rcFocus.top + textH;
			}
			rcFocus.InflateRect(1, 1);
			// Keep it inside the control on EVERY side: the caption can reach the control's own edge, and
			// the extra pixel then falls outside and is clipped away - which is what hid the top border.
			if (rcFocus.top    < rc.top)    { rcFocus.top    = rc.top;    }
			if (rcFocus.left   < rc.left)   { rcFocus.left   = rc.left;   }
			if (rcFocus.bottom > rc.bottom) { rcFocus.bottom = rc.bottom; }
			if (rcFocus.right  > rc.right)  { rcFocus.right  = rc.right;  }
			DrawDarkFocusRect(pDC->GetSafeHdc(), rcFocus);
		}

		*pResult = CDRF_SKIPDEFAULT;
		return true;
	}
}
