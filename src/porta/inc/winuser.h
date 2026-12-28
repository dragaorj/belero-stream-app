// Janelas, mensagens e desenho simples: tudo aqui é do janela.cpp, menos o que diz outra coisa.
#pragma once
#include "windows.h"

// ---------- mensagens ----------
#define WM_CREATE 0x0001
#define WM_DESTROY 0x0002
#define WM_MOVE 0x0003
#define WM_SIZE 0x0005
#define WM_SETFOCUS 0x0007
#define WM_KILLFOCUS 0x0008
#define WM_SETTEXT 0x000C
#define WM_GETTEXT 0x000D
#define WM_PAINT 0x000F
#define WM_CLOSE 0x0010
#define WM_QUIT 0x0012
#define WM_ERASEBKGND 0x0014
#define WM_ENDSESSION 0x0016
#define WM_SHOWWINDOW 0x0018
#define WM_SETCURSOR 0x0020
#define WM_MOUSEACTIVATE 0x0021
#define WM_GETMINMAXINFO 0x0024
#define WM_SETFONT 0x0030
#define WM_CONTEXTMENU 0x007B
#define WM_SETICON 0x0080
#define WM_NCCREATE 0x0081
#define WM_NCDESTROY 0x0082
#define WM_NCCALCSIZE 0x0083
#define WM_NCHITTEST 0x0084
#define WM_NCACTIVATE 0x0086
#define WM_NCMOUSEMOVE 0x00A0
#define WM_NCLBUTTONDOWN 0x00A1
#define WM_NCLBUTTONUP 0x00A2
#define WM_NCLBUTTONDBLCLK 0x00A3
#define WM_KEYDOWN 0x0100
#define WM_KEYUP 0x0101
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSKEYUP 0x0105
#define WM_IME_COMPOSITION 0x010F
#define WM_COMMAND 0x0111
#define WM_TIMER 0x0113
#define WM_CTLCOLOREDIT 0x0133
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_LBUTTONDBLCLK 0x0203
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_MBUTTONDOWN 0x0207
#define WM_MBUTTONUP 0x0208
#define WM_MOUSEWHEEL 0x020A
#define WM_XBUTTONDOWN 0x020B
#define WM_XBUTTONUP 0x020C
#define WM_MOUSEHWHEEL 0x020E
#define WM_CAPTURECHANGED 0x0215
#define WM_ENTERSIZEMOVE 0x0231
#define WM_EXITSIZEMOVE 0x0232
#define WM_NCMOUSELEAVE 0x02A2
#define WM_MOUSELEAVE 0x02A3
#define WM_DPICHANGED 0x02E0
#define WM_CUT 0x0300
#define WM_COPY 0x0301
#define WM_PASTE 0x0302
#define WM_CLEAR 0x0303
#define WM_UNDO 0x0304
#define WM_HOTKEY 0x0312
#define WM_PRINTCLIENT 0x0318
#define WM_CLIPBOARDUPDATE 0x031D
#define WM_USER 0x0400
#define WM_APP 0x8000
#define EM_GETSEL 0x00B0
#define EM_SETSEL 0x00B1
#define EM_REPLACESEL 0x00C2
#define EM_CANUNDO 0x00C6
#define EM_UNDO 0x00C7
#define EM_SETMARGINS 0x00D3
#define EC_LEFTMARGIN 1
#define EC_RIGHTMARGIN 2
#define EN_SETFOCUS 0x0100
#define EN_KILLFOCUS 0x0200
#define EN_CHANGE 0x0300
#define ES_PASSWORD 0x0020
#define ES_AUTOHSCROLL 0x0080
#define ES_NUMBER 0x2000
#define PRF_CLIENT 4
#define PRF_ERASEBKGND 8
#define MA_NOACTIVATE 3
#define MK_LBUTTON 1
#define MK_RBUTTON 2
#define MK_SHIFT 4
#define MK_CONTROL 8
#define MK_MBUTTON 16
#define SIZE_RESTORED 0
#define SIZE_MINIMIZED 1
#define SIZE_MAXIMIZED 2
#define ICON_SMALL 0
#define ICON_BIG 1
#define GET_WHEEL_DELTA_WPARAM(w) ((short)HIWORD(w))
#define GET_KEYSTATE_WPARAM(w) (LOWORD(w))

// ---------- estilos e medidas ----------
#define WS_OVERLAPPED 0u
#define WS_POPUP 0x80000000u
#define WS_CHILD 0x40000000u
#define WS_MINIMIZE 0x20000000u
#define WS_VISIBLE 0x10000000u
#define WS_CLIPCHILDREN 0x02000000u
#define WS_MAXIMIZE 0x01000000u
#define WS_CAPTION 0x00C00000u
#define WS_SYSMENU 0x00080000u
#define WS_THICKFRAME 0x00040000u
#define WS_MINIMIZEBOX 0x00020000u
#define WS_MAXIMIZEBOX 0x00010000u
#define WS_OVERLAPPEDWINDOW (WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)
#define WS_EX_TOPMOST 0x00000008u
#define WS_EX_TRANSPARENT 0x00000020u
#define WS_EX_TOOLWINDOW 0x00000080u
#define WS_EX_LAYERED 0x00080000u
#define WS_EX_NOACTIVATE 0x08000000u
#define CW_USEDEFAULT ((int)0x80000000)
#define GWL_STYLE (-16)
#define GWL_EXSTYLE (-20)
#define GWLP_WNDPROC (-4)
#define GWLP_USERDATA (-21)
#define GCLP_HCURSOR (-12)
#define GCLP_HICON (-14)
#define GCLP_HICONSM (-34)
#define GW_HWNDNEXT 2
#define GW_OWNER 4
#define HTTRANSPARENT (-1)
#define HTNOWHERE 0
#define HTCLIENT 1
#define HTCAPTION 2
#define HTMINBUTTON 8
#define HTMAXBUTTON 9
#define HTLEFT 10
#define HTRIGHT 11
#define HTTOP 12
#define HTTOPLEFT 13
#define HTTOPRIGHT 14
#define HTBOTTOM 15
#define HTBOTTOMLEFT 16
#define HTBOTTOMRIGHT 17
#define HTCLOSE 20
#define HWND_TOP ((HWND)0)
#define HWND_TOPMOST ((HWND)(LONG_PTR)-1)
#define HWND_NOTOPMOST ((HWND)(LONG_PTR)-2)
#define SWP_NOSIZE 0x0001
#define SWP_NOMOVE 0x0002
#define SWP_NOZORDER 0x0004
#define SWP_NOREDRAW 0x0008
#define SWP_NOACTIVATE 0x0010
#define SWP_FRAMECHANGED 0x0020
#define SWP_SHOWWINDOW 0x0040
#define SWP_HIDEWINDOW 0x0080
#define SWP_NOCOPYBITS 0x0100
#define SWP_NOOWNERZORDER 0x0200
#define SW_HIDE 0
#define SW_SHOWNORMAL 1
#define SW_SHOWMAXIMIZED 3
#define SW_MAXIMIZE 3
#define SW_SHOWNOACTIVATE 4
#define SW_SHOW 5
#define SW_MINIMIZE 6
#define SW_SHOWNA 8
#define SW_RESTORE 9
#define SW_SHOWDEFAULT 10
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define SM_CXICON 11
#define SM_CYICON 12
#define SM_CYFRAME 33
#define SM_CXSMICON 49
#define SM_CYSMICON 50
#define SM_CXPADDEDBORDER 92
#define SPI_GETCLIENTAREAANIMATION 0x1042
#define SPI_GETCARETWIDTH 0x2006
#define LWA_ALPHA 2
#define ULW_ALPHA 2
#define AC_SRC_OVER 0
#define AC_SRC_ALPHA 1
#define RDW_INVALIDATE 0x0001
#define RDW_UPDATENOW 0x0100
#define TME_LEAVE 0x02
#define TME_NONCLIENT 0x10
#define MONITOR_DEFAULTTONULL 0
#define MONITOR_DEFAULTTOPRIMARY 1
#define MONITOR_DEFAULTTONEAREST 2
#define DISPLAY_DEVICE_ATTACHED_TO_DESKTOP 1
#define DISPLAY_DEVICE_PRIMARY_DEVICE 4
#define EDD_GET_DEVICE_INTERFACE_NAME 1
#define ENUM_CURRENT_SETTINGS ((DWORD)-1)
#define CURSOR_SHOWING 1
#define CF_UNICODETEXT 13
#define IMAGE_ICON 1
#define LR_SHARED 0x8000
#define MB_OK 0
#define MB_ICONERROR 0x10
#define IDC_ARROW MAKEINTRESOURCEW(32512)
#define IDC_IBEAM MAKEINTRESOURCEW(32513)
#define IDC_CROSS MAKEINTRESOURCEW(32515)
#define IDC_SIZENWSE MAKEINTRESOURCEW(32642)
#define IDC_SIZENESW MAKEINTRESOURCEW(32643)
#define IDC_SIZEWE MAKEINTRESOURCEW(32644)
#define IDC_SIZENS MAKEINTRESOURCEW(32645)
#define IDC_SIZEALL MAKEINTRESOURCEW(32646)
#define IDC_HAND MAKEINTRESOURCEW(32649)

// ---------- teclado ----------
#define VK_LBUTTON 0x01
#define VK_RBUTTON 0x02
#define VK_MBUTTON 0x04
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_PAUSE 0x13
#define VK_CAPITAL 0x14
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_SNAPSHOT 0x2C
#define VK_INSERT 0x2D
#define VK_DELETE 0x2E
#define VK_LWIN 0x5B
#define VK_RWIN 0x5C
#define VK_APPS 0x5D
#define VK_NUMPAD0 0x60
#define VK_NUMPAD9 0x69
#define VK_MULTIPLY 0x6A
#define VK_ADD 0x6B
#define VK_SUBTRACT 0x6D
#define VK_DECIMAL 0x6E
#define VK_DIVIDE 0x6F
#define VK_F1 0x70
#define VK_F2 0x71
#define VK_F3 0x72
#define VK_F4 0x73
#define VK_F5 0x74
#define VK_F6 0x75
#define VK_F7 0x76
#define VK_F8 0x77
#define VK_F9 0x78
#define VK_F10 0x79
#define VK_F11 0x7A
#define VK_F12 0x7B
#define VK_F24 0x87
#define VK_NUMLOCK 0x90
#define VK_SCROLL 0x91
#define VK_LSHIFT 0xA0
#define VK_RSHIFT 0xA1
#define VK_LCONTROL 0xA2
#define VK_RCONTROL 0xA3
#define VK_LMENU 0xA4
#define VK_RMENU 0xA5
#define VK_MEDIA_NEXT_TRACK 0xB0
#define VK_MEDIA_PREV_TRACK 0xB1
#define VK_MEDIA_PLAY_PAUSE 0xB3
#define VK_OEM_1 0xBA
#define VK_OEM_PLUS 0xBB
#define VK_OEM_COMMA 0xBC
#define VK_OEM_MINUS 0xBD
#define VK_OEM_PERIOD 0xBE
#define VK_OEM_2 0xBF
#define VK_OEM_3 0xC0
#define VK_OEM_4 0xDB
#define VK_OEM_5 0xDC
#define VK_OEM_6 0xDD
#define VK_OEM_7 0xDE
#define VK_OEM_102 0xE2
#define MOD_ALT 1
#define MOD_CONTROL 2
#define MOD_SHIFT 4
#define MOD_WIN 8
#define MOD_NOREPEAT 0x4000
#define MAPVK_VSC_TO_VK_EX 3
#define MAPVK_VK_TO_VSC_EX 4
#define INPUT_KEYBOARD 1
#define KEYEVENTF_EXTENDEDKEY 1
#define KEYEVENTF_KEYUP 2
#define KEYEVENTF_UNICODE 4
#define KEYEVENTF_SCANCODE 8

// ---------- estruturas ----------
typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef BOOL (*WNDENUMPROC)(HWND, LPARAM);
struct MSG { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; };
struct WNDCLASSEXW { UINT cbSize, style; WNDPROC lpfnWndProc; int cbClsExtra, cbWndExtra; HINSTANCE hInstance; HICON hIcon; HCURSOR hCursor; HBRUSH hbrBackground; LPCWSTR lpszMenuName, lpszClassName; HICON hIconSm; };
struct PAINTSTRUCT { HDC hdc; BOOL fErase; RECT rcPaint; BOOL fRestore, fIncUpdate; BYTE rgbReserved[32]; };
struct MINMAXINFO { POINT ptReserved, ptMaxSize, ptMaxPosition, ptMinTrackSize, ptMaxTrackSize; };
struct WINDOWPOS { HWND hwnd, hwndInsertAfter; int x, y, cx, cy; UINT flags; };
struct NCCALCSIZE_PARAMS { RECT rgrc[3]; WINDOWPOS *lppos; };
struct WINDOWPLACEMENT { UINT length, flags, showCmd; POINT ptMinPosition, ptMaxPosition; RECT rcNormalPosition; };
struct MONITORINFO { DWORD cbSize; RECT rcMonitor, rcWork; DWORD dwFlags; };
struct TRACKMOUSEEVENT { DWORD cbSize, dwFlags; HWND hwndTrack; DWORD dwHoverTime; };
struct GUITHREADINFO { DWORD cbSize, flags; HWND hwndActive, hwndFocus, hwndCapture, hwndMenuOwner, hwndMoveSize, hwndCaret; RECT rcCaret; };
struct CURSORINFO { DWORD cbSize, flags; HCURSOR hCursor; POINT ptScreenPos; };
struct ICONINFO { BOOL fIcon; DWORD xHotspot, yHotspot; HBITMAP hbmMask, hbmColor; };
struct KEYBDINPUT { WORD wVk, wScan; DWORD dwFlags, time; ULONG_PTR dwExtraInfo; };
struct MOUSEINPUT { LONG dx, dy; DWORD mouseData, dwFlags, time; ULONG_PTR dwExtraInfo; };
struct INPUT { DWORD type; union { MOUSEINPUT mi; KEYBDINPUT ki; }; };
struct DISPLAY_DEVICEW { DWORD cb; WCHAR DeviceName[32], DeviceString[128]; DWORD StateFlags; WCHAR DeviceID[128], DeviceKey[128]; };
struct DEVMODEW { WORD dmSize; POINT dmPosition; DWORD dmPelsWidth, dmPelsHeight, dmDisplayFrequency; };
struct BLENDFUNCTION { BYTE BlendOp, BlendFlags, SourceConstantAlpha, AlphaFormat; };

// ---------- janelas ----------
WORD RegisterClassExW(const WNDCLASSEXW *c);
HWND CreateWindowExW(DWORD ex, LPCWSTR cls, LPCWSTR text, DWORD style, int x, int y, int w, int h, HWND parent, HMENU id, HINSTANCE, void *);
BOOL DestroyWindow(HWND h);
BOOL IsWindow(HWND h);
BOOL IsWindowVisible(HWND h);
BOOL IsIconic(HWND h);
BOOL IsZoomed(HWND h);
BOOL ShowWindow(HWND h, int how);
BOOL MoveWindow(HWND h, int x, int y, int w, int hh, BOOL paint);
BOOL SetWindowPos(HWND h, HWND after, int x, int y, int w, int hh, UINT fl);
BOOL GetWindowPlacement(HWND h, WINDOWPLACEMENT *p);
BOOL SetWindowPlacement(HWND h, const WINDOWPLACEMENT *p);
BOOL GetClientRect(HWND h, RECT *r);
BOOL GetWindowRect(HWND h, RECT *r);
BOOL ClientToScreen(HWND h, POINT *p);
BOOL ScreenToClient(HWND h, POINT *p);
int MapWindowPoints(HWND from, HWND to, POINT *p, UINT n);
BOOL AdjustWindowRectExForDpi(RECT *r, DWORD style, BOOL menu, DWORD ex, UINT dpi);
UINT GetDpiForWindow(HWND h);
int GetSystemMetrics(int i);
int GetSystemMetricsForDpi(int i, UINT dpi);
LONG_PTR GetWindowLongPtrW(HWND h, int i);
LONG_PTR SetWindowLongPtrW(HWND h, int i, LONG_PTR v); // mudar WS_EX_LAYERED/TOPMOST/TRANSPARENT vale na hora
ULONG_PTR GetClassLongPtrW(HWND h, int i);
ULONG_PTR SetClassLongPtrW(HWND h, int i, LONG_PTR v);
BOOL SetWindowTextW(HWND h, LPCWSTR s);
int GetWindowTextW(HWND h, LPWSTR b, int n);
int GetWindowTextLengthW(HWND h);
int GetClassNameW(HWND h, LPWSTR b, int n);
HWND GetWindow(HWND h, UINT what);
HWND FindWindowW(LPCWSTR cls, LPCWSTR text); // também acha a outra cópia aberta do app
HWND FindWindowExW(HWND parent, HWND after, LPCWSTR cls, LPCWSTR text);
BOOL EnumWindows(WNDENUMPROC f, LPARAM l); // inclui as janelas dos outros programas (X11: _NET_CLIENT_LIST)
HWND WindowFromPoint(POINT p);
HWND GetForegroundWindow();
BOOL SetForegroundWindow(HWND h);
BOOL AllowSetForegroundWindow(DWORD pid);
DWORD GetWindowThreadProcessId(HWND h, DWORD *pid);
BOOL SetPropW(HWND h, LPCWSTR k, HANDLE v);
BOOL GetUpdateRect(HWND h, RECT *r, BOOL erase); // TRUE: ainda há o que pintar
inline BOOL GetWindowDisplayAffinity(HWND, DWORD *how) { *how = 0; return TRUE; }
BOOL SetWindowDisplayAffinity(HWND h, DWORD how); // FALSE quando a plataforma não esconde a janela da captura
int SetWindowRgn(HWND h, HRGN r, BOOL paint); // passa a ser dona da região
BOOL SetLayeredWindowAttributes(HWND h, COLORREF, BYTE alpha, DWORD fl);
BOOL UpdateLayeredWindow(HWND h, HDC, const POINT *at, const SIZE *sz, HDC src, const POINT *from, COLORREF, const BLENDFUNCTION *b, DWORD fl);
BOOL SystemParametersInfoW(UINT what, UINT, void *out, UINT);
UINT RegisterWindowMessageW(LPCWSTR n);
int MessageBoxW(HWND h, LPCWSTR text, LPCWSTR title, UINT fl);
HMONITOR MonitorFromPoint(POINT p, DWORD fl);
HMONITOR MonitorFromRect(const RECT *r, DWORD fl);
HMONITOR MonitorFromWindow(HWND h, DWORD fl);
BOOL GetMonitorInfoW(HMONITOR m, MONITORINFO *i);
// DeviceName "\\.\DISPLAY1" e, com EDD_GET_DEVICE_INTERFACE_NAME, DeviceID: o mesmo id que PxAparelhos(2) devolve.
BOOL EnumDisplayDevicesW(LPCWSTR dev, DWORD i, DISPLAY_DEVICEW *d, DWORD fl);
BOOL EnumDisplaySettingsW(LPCWSTR dev, DWORD mode, DEVMODEW *d);

// ---------- mensagens e relógios ----------
BOOL GetMessageW(MSG *m, HWND h, UINT a, UINT b);
BOOL TranslateMessage(const MSG *m);
LRESULT DispatchMessageW(const MSG *m);
LRESULT DefWindowProcW(HWND h, UINT m, WPARAM w, LPARAM l);
LRESULT CallWindowProcW(WNDPROC f, HWND h, UINT m, WPARAM w, LPARAM l);
LRESULT SendMessageW(HWND h, UINT m, WPARAM w, LPARAM l); // de outra linha de execução: espera a da janela responder
BOOL PostMessageW(HWND h, UINT m, WPARAM w, LPARAM l); // de qualquer linha de execução
void PostQuitMessage(int code);
UINT_PTR SetTimer(HWND h, UINT_PTR id, UINT ms, void *);
BOOL KillTimer(HWND h, UINT_PTR id);
BOOL InvalidateRect(HWND h, const RECT *r, BOOL erase);
BOOL UpdateWindow(HWND h);
BOOL RedrawWindow(HWND h, const RECT *r, HRGN, UINT fl);
HDC BeginPaint(HWND h, PAINTSTRUCT *p);
BOOL EndPaint(HWND h, const PAINTSTRUCT *p);

// ---------- mouse, teclado, área de transferência ----------
HWND SetCapture(HWND h);
HWND GetCapture();
BOOL ReleaseCapture();
BOOL TrackMouseEvent(TRACKMOUSEEVENT *t);
BOOL GetCursorPos(POINT *p);
BOOL GetCursorInfo(CURSORINFO *c); // a setinha de agora, até sobre outros programas
HCURSOR LoadCursorW(HINSTANCE, LPCWSTR id);
#define LoadCursor LoadCursorW
HCURSOR SetCursor(HCURSOR c);
HCURSOR GetCursor();
BOOL DestroyCursor(HCURSOR c);
HICON LoadIconW(HINSTANCE, LPCWSTR id);
HANDLE LoadImageW(HINSTANCE, LPCWSTR id, UINT type, int w, int h, UINT fl);
BOOL DestroyIcon(HICON i);
HICON CreateIconIndirect(ICONINFO *i);
BOOL GetIconInfo(HICON i, ICONINFO *o);
HWND SetFocus(HWND h);
HWND GetFocus();
SHORT GetKeyState(int vk);
SHORT GetAsyncKeyState(int vk);
UINT MapVirtualKeyW(UINT c, UINT how);
UINT MapVirtualKeyExW(UINT c, UINT how, HKL);
SHORT VkKeyScanExW(WCHAR c, HKL);
int ToUnicodeEx(UINT vk, UINT sc, const BYTE *state, LPWSTR b, int n, UINT fl, HKL);
int GetKeyNameTextW(LONG l, LPWSTR b, int n);
HKL GetKeyboardLayout(DWORD tid);
UINT SendInput(UINT n, INPUT *in, int size); // 0 quando a plataforma não deixa
void keybd_event(BYTE vk, BYTE sc, DWORD fl, ULONG_PTR);
BOOL RegisterHotKey(HWND h, int id, UINT mod, UINT vk);
BOOL UnregisterHotKey(HWND h, int id);
BOOL GetGUIThreadInfo(DWORD tid, GUITHREADINFO *g);
BOOL CreateCaret(HWND h, HBITMAP, int w, int hh);
BOOL ShowCaret(HWND h);
BOOL SetCaretPos(int x, int y);
BOOL GetCaretPos(POINT *p);
UINT GetCaretBlinkTime();
BOOL OpenClipboard(HWND h);
BOOL EmptyClipboard();
BOOL CloseClipboard();
BOOL IsClipboardFormatAvailable(UINT f);
HANDLE SetClipboardData(UINT f, HANDLE m); // fica com a memória
HANDLE GetClipboardData(UINT f);
BOOL AddClipboardFormatListener(HWND h);

// ---------- retângulos (prontos aqui) ----------
inline BOOL PtInRect(const RECT *r, POINT p) { return p.x >= r->left && p.x < r->right && p.y >= r->top && p.y < r->bottom; }
inline BOOL OffsetRect(RECT *r, int x, int y) { r->left += x; r->right += x; r->top += y; r->bottom += y; return TRUE; }
inline BOOL EqualRect(const RECT *a, const RECT *b) { return !memcmp(a, b, sizeof *a); }

#include "wingdi.h"
