/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/*
** SDL3GameEngine.cpp
**
** Linux implementation of GameEngine using SDL3 for windowing/input.
**
** TheSuperHackers @feature CnC_Generals_Linux 07/02/2026
** Provides SDL3-based input and window management for Linux builds.
** Based on fighter19 reference implementation.
*/

#ifndef _WIN32

#include "SDL3GameEngine.h"
#include "OpenALAudioManager.h"
#include "SDL3Device/GameClient/SDL3Mouse.h"
#include "SDL3Device/GameClient/SDL3Keyboard.h"
#include "GameClient/Mouse.h"
#include "GameClient/Keyboard.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/Gadget.h"
#include "W3DDevice/GameLogic/W3DGameLogic.h"
#include "W3DDevice/GameClient/W3DGameClient.h"
#include "W3DDevice/Common/W3DModuleFactory.h"
#include "W3DDevice/Common/W3DThingFactory.h"
#include "W3DDevice/Common/W3DFunctionLexicon.h"
#include "W3DDevice/Common/W3DRadar.h"
#include "W3DDevice/GameClient/W3DParticleSys.h"
#include "W3DDevice/GameClient/W3DWebBrowser.h"
#include "StdDevice/Common/StdLocalFileSystem.h"
#include "StdDevice/Common/StdBIGFileSystem.h"
#include "Common/GlobalData.h"
#include "GameClient/View.h"
#include "GameClient/Display.h"
#include "GameClient/CampaignMovieSkip.h"
#include "GameClient/InGameUI.h"
#include "GameClient/Shell.h"
#include "GameClient/ControlBarMobileLayout.h"
#include "GameLogic/GameLogic.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

// GeneralsX @feature android-port 06/07/2026
// Touch input, app-lifecycle render-gating, and the gesture state machine are
// shared by every mobile target. SAGE_MOBILE covers iOS and Android; the iOS
// branch names (iosShouldPauseRendering, iosLifecycleWatcher) are kept for
// history but now compile for Android too — Android destroys the drawing
// surface (ANativeWindow) on background, so halting render+sim is even more
// mandatory there than on iOS.
#if (defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE) || defined(__ANDROID__)
#define SAGE_MOBILE 1
#endif

// Extern globals for input devices (set by GameClient)
extern Mouse *TheMouse;
extern Keyboard *TheKeyboard;
extern GameWindowManager *TheWindowManager;

#ifdef SAGE_MOBILE
#include <atomic>

// ---------------------------------------------------------------------------
// Mobile app lifecycle
//
// Mobile OSes suspend the process when the app leaves the foreground. Any GPU
// work submitted around suspension is hazardous: on iOS it stalls on drawable
// acquisition (MoltenVK waits out a timeout per present); on Android the
// ANativeWindow backing the Vulkan surface is DESTROYED, so a present call
// fails hard with VK_ERROR_SURFACE_LOST_KHR. SDL warns that lifecycle events
// can arrive outside the normal poll cycle, so they are captured in an event
// watcher that fires immediately on the delivering thread; the engine update
// loop checks the flag and skips simulation + rendering while backgrounded.
// ---------------------------------------------------------------------------
// Two independent reasons to halt the render/sim loop:
//  - BACKGROUNDED (home / switched away): the process is about to be suspended.
//  - INACTIVE (multitasking switcher open, Control Center / Recents, a
//    notification banner): the OS snapshots the window and owns the drawing
//    surface during this window — and crucially, opening the app switcher
//    fires resign-active WITHOUT a full background transition.
// Acquiring a drawable during EITHER state fights the OS for the surface; across
// repeated suspend/switcher cycles the Vulkan/MoltenVK surface is driven into an
// unrecoverable state and the app crashes (the reported "crashes after
// backgrounding / multitasking a few times"). Pause whenever either is set.
static std::atomic<bool> s_appBackgrounded{false};
static std::atomic<bool> s_appInactive{false};

static inline bool iosShouldPauseRendering()
{
	return s_appBackgrounded.load() || s_appInactive.load();
}

static bool SDLCALL iosLifecycleWatcher(void *userdata, SDL_Event *event)
{
	switch (event->type) {
		case SDL_EVENT_WILL_ENTER_BACKGROUND:
		case SDL_EVENT_DID_ENTER_BACKGROUND:
			s_appBackgrounded.store(true);
			break;
		case SDL_EVENT_DID_ENTER_FOREGROUND:
			s_appBackgrounded.store(false);
			break;
		// Resign/become active. On iOS, SDL maps applicationWillResignActive ->
		// window focus lost and applicationDidBecomeActive -> window focus gained.
		// On Android, SDL maps onPause->FOCUS_LOST/MINIMIZED and onResume->
		// FOCUS_GAINED/RESTORED. Stay paused until fully active again (focus
		// regained), which arrives after DID_ENTER_FOREGROUND.
		case SDL_EVENT_WINDOW_FOCUS_LOST:
		case SDL_EVENT_WINDOW_MINIMIZED:
			s_appInactive.store(true);
			break;
		case SDL_EVENT_WINDOW_FOCUS_GAINED:
		case SDL_EVENT_WINDOW_RESTORED:
			s_appInactive.store(false);
			break;
		default:
			break;
	}
	return true;
}

// ---------------------------------------------------------------------------
// Mobile touch -> mouse gesture translation
//
// SDL's automatic touch-mouse synthesis is disabled on mobile (SDL3Main.cpp
// sets SDL_HINT_TOUCH_MOUSE_EVENTS=0); every mouse event the game sees on a
// touch device is synthesized here, through the same SDL3Mouse::addSDLEvent
// path real mice use. The same SDL_EVENT_FINGER_* events fire on iOS (UIKit)
// and Android (MotionEvent), so this state machine is shared verbatim.
//
// Gestures (мобильная схема «карта под пальцем»):
//   1 finger tap (мир)     -> левый клик, ОТЛОЖЕННЫЙ на окно двойного тапа
//                             (rally point/приказ только при одиночном тапе)
//   1 finger tap (UI/меню) -> левый клик сразу (кнопкам лаг не нужен)
//   1 finger drag (мир)    -> ПАНОРАМА карты, карта следует за пальцем 1:1
//   1 finger drag (над UI) -> LMB-драг (скроллбары, списки)
//   двойной тап (юниты)    -> двойной LMB-клик (все юниты типа на экране)
//   двойной тап (земля)    -> RMB-клик = сброс выделения
//   двойной тап + drag/hold-> LMB-рамка выделения (первый клик НЕ шлётся)
//   1 finger long-press    -> по миру: рамка выделения от точки касания (тянуть);
//                             по интерфейсу: правый клик (снять юнит с очереди)
//   кнопка «рамка»         -> тап: следующий свайп рисует рамку; удержание:
//                             свайпы другим пальцем рисуют рамки, пока держишь
//   2 fingers drag         -> панорама; pinch -> зум 1:1 (setZoom)
//   режим постройки: палец1 позиционирует здание, второй палец = поворот
//                    к нему (LMB-якорь + drag), отпуск = поставить
// ---------------------------------------------------------------------------
namespace {

struct TouchState {
	enum Phase {
		IDLE,           // no fingers tracked
		PENDING,        // finger1 down, gesture identity not yet known, nothing sent
		SELECT_PENDING, // второй тап прижат: чистый дабл или рамка — решаем
		UI_DRAG,        // LMB-драг по UI (скроллбары/списки), LMB held
		PANNING,        // однопальцевая панорама карты (без кнопок мыши)
		SELECTING,      // рамка выделения, LMB held
		LONGPRESSED,    // long-press fired (RMB click sent), swallow until lift
		PAN2,           // двухпальцевая панорама + pinch-зум (без кнопок мыши)
		PLACE_MOVE,     // постройка: палец1 водит здание (курсор), кнопок нет
		PLACE_ROTATE    // постройка: LMB-якорь, палец2 задаёт угол
	};

	// (TAP_WAIT удалён: клик тапа уходит мгновенно, двойной тап — поверх него)
	Phase phase = IDLE;
	SDL_FingerID finger1 = 0;
	SDL_FingerID finger2 = 0;
	float downX = 0.0f, downY = 0.0f;   // finger1 down position (window points)
	float lastX = 0.0f, lastY = 0.0f;   // finger1 latest position
	float panX = 0.0f, panY = 0.0f;     // pan centroid (PAN2)
	float pinchDist = 0.0f;
	Uint64 downTicks = 0;
	float f1x = 0.0f, f1y = 0.0f, f2x = 0.0f, f2y = 0.0f; // normalized per finger
	// последний чистый тап (детект двойного; клик уходит МГНОВЕННО)
	float lastTapX = -10000.0f, lastTapY = -10000.0f;
	Uint64 lastTapUpTicks = 0;
	// pinch-зум 1:1 через фактическую высоту камеры
	float heightStart = 0.0f, distStart = 0.0f;
	// последняя позиция пальца2 (PLACE_ROTATE)
	float last2X = 0.0f, last2Y = 0.0f;
	// палец на кнопке «рамка» (ControlBarMobileLayout) — вне автомата жестов
	SDL_FingerID boxFinger = 0;
	Uint64 boxDownTicks = 0;
	bool boxUsed = false;   // пока кнопку держали, рамку уже рисовали
};

TouchState s_touch;
#if defined(GX_CAMPAIGN_MOVIE_SKIP)
SDL_FingerID s_campaignMovieFinger = 0;
#endif

// Трейс постройки для безглазой верификации жестов через logcat (adb-прогоны).
#if defined(__ANDROID__)
#include <android/log.h>
#define GX_TOUCH_LOG(...) __android_log_print(ANDROID_LOG_INFO, "GX-TOUCH", __VA_ARGS__)
#else
#define GX_TOUCH_LOG(...) ((void)0)
#endif

const Uint64 LONG_PRESS_MS = 600;
const Uint64 BOX_HOLD_MS = 400;        // палец неподвижен над миром = рамка от этой точки
const Uint64 BOX_BUTTON_TAP_MS = 400;  // короче — тап по кнопке «рамка» (фиксация режима)
const Uint64 DOUBLE_TAP_MS = 350;      // окно второго тапа
const Uint64 SELECT_HOLD_MS = 250;     // удержание второго тапа = рамка
const float DOUBLE_TAP_RADIUS_PX = 64.0f;
const float TAP_DEAD_ZONE_PX = 8.0f;   // jitter below this keeps a tap a tap

// Панорама и pinch-зум разрешены только в реальной партии и только если жест
// начался НЕ над окном интерфейса. Не в shell-меню и не в катсценах: там камерой
// правят скрипты — они отключают ввод и включают леттербокс (мышь движок так же
// не пускает), а зум пальцами срывал облёт и показывал край карты.
bool gxWorldPanAllowed()
{
	return TheTacticalView != nullptr && TheGameLogic != nullptr &&
	       TheGameLogic->isInGame() && !TheGameLogic->isInShellGame() &&
	       !(TheShell != nullptr && TheShell->isShellActive()) &&
	       (TheInGameUI == nullptr || TheInGameUI->getInputEnabled()) &&
	       (TheDisplay == nullptr || !TheDisplay->isLetterBoxed());
}

// Активен ли режим размещения здания (выбрано в панели строительства).
bool gxPlacementActive()
{
	return TheInGameUI != nullptr && TheInGameUI->getPendingPlaceType() != nullptr;
}

// Есть ли юнит/объект под точкой (оконные пиксели) — ветвление двойного тапа.
bool gxDrawableUnder(float px, float py, int winW, int winH)
{
	if (TheTacticalView == nullptr || TheDisplay == nullptr || winW <= 0 || winH <= 0)
		return false;
	ICoord2D s;
	s.x = (Int)(px * (float)TheDisplay->getWidth() / (float)winW);
	s.y = (Int)(py * (float)TheDisplay->getHeight() / (float)winH);
	return TheTacticalView->pickDrawable(&s, FALSE, (PickType)PICK_TYPE_ALL_DRAWABLES) != nullptr;
}

bool gxPointOverUI(float px, float py, int winW, int winH)
{
	if (TheWindowManager == nullptr || TheDisplay == nullptr || winW <= 0 || winH <= 0)
		return true;   // GUI ещё не готов — ведём себя консервативно (как UI)
	const Int gx = (Int)(px * (float)TheDisplay->getWidth() / (float)winW);
	const Int gy = (Int)(py * (float)TheDisplay->getHeight() / (float)winH);
	// Прозрачные (SEE_THRU) окна пропускают клики в мир: точка — UI, только если
	// у найденного окна есть непрозрачный предок. Иначе полноэкранный родитель
	// мобильной панели (ControlBarMobileLayout) съел бы пан и установку построек.
	for (GameWindow *win = TheWindowManager->getWindowUnderCursor(gx, gy); win; win = win->winGetParent())
	{
		if (!BitIsSet(win->winGetStatus(), WIN_STATUS_SEE_THRU))
			return true;
	}
	return false;
}

// Палец на кнопке «рамка» мобильной панели (оконные пиксели → пиксели игры).
bool gxPointOverBoxButton(float px, float py, int winW, int winH)
{
	if (TheDisplay == nullptr || winW <= 0 || winH <= 0)
		return false;
	const Int gx = (Int)(px * (float)TheDisplay->getWidth() / (float)winW);
	const Int gy = (Int)(py * (float)TheDisplay->getHeight() / (float)winH);
	return ControlBarMobileLayout::boxButtonContains(gx, gy);
}

// Панорама «точка мира остаётся под пальцем»: обе позиции пальца проецируются
// на террейн, камера смещается на разницу. Точное 1:1 на любом зуме.
// Проверка разрешения здесь, а не только на входе в жест: PAN2 после отпуска
// одного пальца переходит в PANNING, и тот сдвигал камеру меню/катсцены.
void gxPanBetween(float fromXpx, float fromYpx, float toXpx, float toYpx, int winW, int winH)
{
	if (!gxWorldPanAllowed() || TheDisplay == nullptr || winW <= 0 || winH <= 0)
		return;
	const float sx = (float)TheDisplay->getWidth() / (float)winW;
	const float sy = (float)TheDisplay->getHeight() / (float)winH;
	ICoord2D sFrom, sTo;
	sFrom.x = (Int)(fromXpx * sx);
	sFrom.y = (Int)(fromYpx * sy);
	sTo.x = (Int)(toXpx * sx);
	sTo.y = (Int)(toYpx * sy);
	Coord3D wFrom, wTo;
	TheTacticalView->screenToTerrain(&sFrom, &wFrom);
	TheTacticalView->screenToTerrain(&sTo, &wTo);
	const Coord3D &cur = TheTacticalView->getPosition();
	Coord3D p;
	p.x = cur.x + (wFrom.x - wTo.x);
	p.y = cur.y + (wFrom.y - wTo.y);
	p.z = 0.0f;   // z на земле → lookAt идёт простым путём (setPosition + recalc)
	TheTacticalView->lookAt(&p);
}

void sendSyntheticMouse(SDL3Mouse *mouse, SDL_Window *window, Uint32 type,
                        float x, float y, Uint8 button = 0, float wheelY = 0.0f)
{
	// The windowID must be valid: SDL3Mouse::scaleMouseCoordinates() looks the
	// window up by id to map window points into the game's internal resolution,
	// and silently skips scaling when the lookup fails.
	const SDL_WindowID windowID = SDL_GetWindowID(window);

	SDL_Event ev;
	SDL_zero(ev);
	ev.type = type;
	switch (type) {
		case SDL_EVENT_MOUSE_MOTION:
			ev.motion.windowID = windowID;
			ev.motion.x = x;
			ev.motion.y = y;
			break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
			ev.button.windowID = windowID;
			ev.button.button = button;
			ev.button.down = (type == SDL_EVENT_MOUSE_BUTTON_DOWN);
			ev.button.clicks = 1;
			ev.button.x = x;
			ev.button.y = y;
			break;
		case SDL_EVENT_MOUSE_WHEEL:
			ev.wheel.windowID = windowID;
			ev.wheel.x = 0.0f;
			ev.wheel.y = wheelY;
			ev.wheel.mouse_x = x;
			ev.wheel.mouse_y = y;
			break;
	}
	mouse->addSDLEvent(&ev);
}

void beginPan2(int winW, int winH)
{
	// Двухпальцевый жест: панорама по центроиду + pinch-зум 1:1. Кнопок мыши нет.
	s_touch.panX = (s_touch.f1x + s_touch.f2x) * 0.5f * (float)winW;
	s_touch.panY = (s_touch.f1y + s_touch.f2y) * 0.5f * (float)winH;
	const float dx = (s_touch.f1x - s_touch.f2x) * (float)winW;
	const float dy = (s_touch.f1y - s_touch.f2y) * (float)winH;
	s_touch.pinchDist = SDL_sqrtf(dx * dx + dy * dy);
	s_touch.distStart = s_touch.pinchDist;
	// ФАКТИЧЕСКАЯ высота камеры (не m_zoom: тот — «желаемое» значение в другой
	// шкале, из-за рассинхрона зум дёргался на первом же движении пальцев).
	s_touch.heightStart = TheTacticalView ? TheTacticalView->getHeightAboveGround() : 0.0f;
	s_touch.phase = TouchState::PAN2;
}

// Начать рамку выделения от точки (LMB зажат, дальше — движение пальца).
void beginSelectionBox(SDL3Mouse *mouse, SDL_Window *window, float x, float y)
{
	sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, x, y);
	sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_DOWN, x, y, SDL_BUTTON_LEFT);
	s_touch.phase = TouchState::SELECTING;
}

void handleTouchEvent(SDL3Mouse *mouse, SDL_Window *window, const SDL_Event &event)
{
	int winW = 0, winH = 0;
	SDL_GetWindowSize(window, &winW, &winH);
	const float px = event.tfinger.x * (float)winW;
	const float py = event.tfinger.y * (float)winH;

	// Кнопка «рамка»: её палец не участвует в жестах и кликов не шлёт.
	// Тап фиксирует режим на одну рамку; удержание держит режим, пока другой
	// палец рисует рамки.
	if (event.type == SDL_EVENT_FINGER_DOWN && s_touch.boxFinger == 0 &&
	    gxPointOverBoxButton(px, py, winW, winH)) {
		s_touch.boxFinger = event.tfinger.fingerID;
		s_touch.boxDownTicks = SDL_GetTicks();
		s_touch.boxUsed = false;
		ControlBarMobileLayout::setBoxSelectHeld(TRUE);
		return;
	}
	if (s_touch.boxFinger != 0 && event.tfinger.fingerID == s_touch.boxFinger) {
		if (event.type == SDL_EVENT_FINGER_UP || event.type == SDL_EVENT_FINGER_CANCELED) {
			const bool tap = event.type == SDL_EVENT_FINGER_UP && !s_touch.boxUsed &&
				(SDL_GetTicks() - s_touch.boxDownTicks) < BOX_BUTTON_TAP_MS;
			if (tap)
				ControlBarMobileLayout::setBoxSelectLatched(!ControlBarMobileLayout::isBoxSelectLatched());
			ControlBarMobileLayout::setBoxSelectHeld(FALSE);
			s_touch.boxFinger = 0;
		}
		return;
	}

	switch (event.type) {
	case SDL_EVENT_FINGER_DOWN:
		if (s_touch.phase == TouchState::IDLE) {
			s_touch.finger1 = event.tfinger.fingerID;
			s_touch.downX = s_touch.lastX = px;
			s_touch.downY = s_touch.lastY = py;
			s_touch.f1x = event.tfinger.x;
			s_touch.f1y = event.tfinger.y;
			s_touch.downTicks = SDL_GetTicks();

			// Второе касание рядом вскоре после чистого тапа по миру → жест
			// двойного тапа (клик первого уже ушёл мгновенно, как на десктопе).
			// Только по миру: быстрые тапы по кнопке (очередь производства) — это
			// отдельные клики; жест дал бы ПКМ, а ПКМ по кнопке снимает юнит с очереди.
			const bool doubleTap = gxWorldPanAllowed() &&
				(SDL_GetTicks() - s_touch.lastTapUpTicks) <= DOUBLE_TAP_MS &&
				SDL_fabsf(px - s_touch.lastTapX) + SDL_fabsf(py - s_touch.lastTapY) <= DOUBLE_TAP_RADIUS_PX &&
				!gxPointOverUI(px, py, winW, winH);
			if (doubleTap) {
				s_touch.phase = TouchState::SELECT_PENDING;   // дабл или рамка — решаем дальше
				s_touch.lastTapUpTicks = 0;   // тройной тап не зацикливает жест
				break;
			}
			// Режим «рамка» (кнопка у карты): касание мира сразу начинает рамку.
			if (ControlBarMobileLayout::isBoxSelectArmed() && gxWorldPanAllowed() &&
			    !gxPlacementActive() && !gxPointOverUI(px, py, winW, winH)) {
				beginSelectionBox(mouse, window, px, py);
				s_touch.boxUsed = true;
				break;
			}
			// Defer all BUTTON output: a finger landing could become a tap, a
			// pan, a long-press, or the first finger of a two-finger gesture.
			s_touch.phase = TouchState::PENDING;
			// Hover-подсветка виджетов до коммита тапа (см. Challenge-кнопки).
			sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, px, py);
		}
		else if (s_touch.phase == TouchState::PENDING || s_touch.phase == TouchState::PANNING ||
		         s_touch.phase == TouchState::SELECT_PENDING || s_touch.phase == TouchState::PLACE_MOVE) {
			s_touch.finger2 = event.tfinger.fingerID;
			s_touch.f2x = event.tfinger.x;
			s_touch.f2y = event.tfinger.y;
			s_touch.last2X = px;
			s_touch.last2Y = py;
			if (gxPlacementActive() &&
			    (s_touch.phase == TouchState::PENDING || s_touch.phase == TouchState::PLACE_MOVE)) {
				// Постройка: якорим LMB на позиции здания (палец1), второй палец
				// задаёт направление — движок вращает постройку за «курсором».
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, s_touch.lastX, s_touch.lastY);
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_DOWN,
				                   s_touch.lastX, s_touch.lastY, SDL_BUTTON_LEFT);
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, px, py);
				s_touch.phase = TouchState::PLACE_ROTATE;
				GX_TOUCH_LOG("PLACE_ROTATE enter: anchor=(%.0f,%.0f) f2=(%.0f,%.0f) anchored=%d",
				             s_touch.lastX, s_touch.lastY, px, py,
				             TheInGameUI ? (int)TheInGameUI->isPlacementAnchored() : -1);
			} else {
				beginPan2(winW, winH);
			}
		}
		else if (s_touch.phase == TouchState::UI_DRAG || s_touch.phase == TouchState::SELECTING) {
			// Второй палец при зажатом LMB: завершить драг/рамку, перейти в пан.
			s_touch.finger2 = event.tfinger.fingerID;
			s_touch.f2x = event.tfinger.x;
			s_touch.f2y = event.tfinger.y;
			sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_UP,
			                   s_touch.lastX, s_touch.lastY, SDL_BUTTON_LEFT);
			beginPan2(winW, winH);
		}
		// LONGPRESSED / PAN2 / PLACE_ROTATE with extra fingers: ignored
		break;

	case SDL_EVENT_FINGER_MOTION: {
		const float prevX = s_touch.lastX, prevY = s_touch.lastY;
		if (event.tfinger.fingerID == s_touch.finger1) {
			s_touch.f1x = event.tfinger.x;
			s_touch.f1y = event.tfinger.y;
			s_touch.lastX = px;
			s_touch.lastY = py;
		} else if ((s_touch.phase == TouchState::PAN2 || s_touch.phase == TouchState::PLACE_ROTATE) &&
		           event.tfinger.fingerID == s_touch.finger2) {
			s_touch.f2x = event.tfinger.x;
			s_touch.f2y = event.tfinger.y;
			s_touch.last2X = px;
			s_touch.last2Y = py;
		} else {
			break;
		}

		if (s_touch.phase == TouchState::PENDING && event.tfinger.fingerID == s_touch.finger1) {
			const float moved = SDL_fabsf(px - s_touch.downX) + SDL_fabsf(py - s_touch.downY);
			if (moved >= TAP_DEAD_ZONE_PX) {
				// Коммит жеста: постройка — здание за пальцем; мир — панорама;
				// интерфейс/меню — прежний LMB-драг (скроллбары, списки).
				if (gxPlacementActive() && !gxPointOverUI(s_touch.downX, s_touch.downY, winW, winH)) {
					s_touch.phase = TouchState::PLACE_MOVE;
					GX_TOUCH_LOG("PLACE_MOVE enter: (%.0f,%.0f)", px, py);
					sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, px, py);
				} else if (gxWorldPanAllowed() && !gxPointOverUI(s_touch.downX, s_touch.downY, winW, winH)) {
					s_touch.phase = TouchState::PANNING;
					gxPanBetween(s_touch.downX, s_touch.downY, px, py, winW, winH);
				} else {
					sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, s_touch.downX, s_touch.downY);
					sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_DOWN,
					                   s_touch.downX, s_touch.downY, SDL_BUTTON_LEFT);
					sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, px, py);
					s_touch.phase = TouchState::UI_DRAG;
				}
			}
		}
		else if (s_touch.phase == TouchState::SELECT_PENDING && event.tfinger.fingerID == s_touch.finger1) {
			const float moved = SDL_fabsf(px - s_touch.downX) + SDL_fabsf(py - s_touch.downY);
			if (moved >= TAP_DEAD_ZONE_PX) {
				// Двойной тап перерос в рамку: первый клик НЕ шлём вовсе.
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, s_touch.downX, s_touch.downY);
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_DOWN,
				                   s_touch.downX, s_touch.downY, SDL_BUTTON_LEFT);
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, px, py);
				s_touch.phase = TouchState::SELECTING;
			}
		}
		else if (s_touch.phase == TouchState::PANNING && event.tfinger.fingerID == s_touch.finger1) {
			// Курсор не двигаем: палец у кромки не должен включать edge-скролл.
			gxPanBetween(prevX, prevY, px, py, winW, winH);
		}
		else if (s_touch.phase == TouchState::PLACE_MOVE && event.tfinger.fingerID == s_touch.finger1) {
			sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, px, py);   // здание за пальцем
		}
		else if (s_touch.phase == TouchState::PLACE_ROTATE && event.tfinger.fingerID == s_touch.finger2) {
			sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, px, py);   // угол за пальцем2
		}
		else if ((s_touch.phase == TouchState::UI_DRAG || s_touch.phase == TouchState::SELECTING) &&
		         event.tfinger.fingerID == s_touch.finger1) {
			sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, px, py);
		}
		else if (s_touch.phase == TouchState::PAN2) {
			const float cx = (s_touch.f1x + s_touch.f2x) * 0.5f * (float)winW;
			const float cy = (s_touch.f1y + s_touch.f2y) * 0.5f * (float)winH;
			if (gxWorldPanAllowed())
				gxPanBetween(s_touch.panX, s_touch.panY, cx, cy, winW, winH);
			s_touch.panX = cx;
			s_touch.panY = cy;

			// pinch-зум 1:1: высота камеры обратно пропорциональна расстоянию
			// пальцев (движок сам клампит при m_zoomLimited)
			const float dx = (s_touch.f1x - s_touch.f2x) * (float)winW;
			const float dy = (s_touch.f1y - s_touch.f2y) * (float)winH;
			const float dist = SDL_sqrtf(dx * dx + dy * dy);
			if (s_touch.distStart > 1.0f && dist > 1.0f && s_touch.heightStart > 0.0f &&
			    TheTacticalView != nullptr && gxWorldPanAllowed()) {
				TheTacticalView->setHeightAboveGround(s_touch.heightStart * (s_touch.distStart / dist));
			}
		}
		break;
	}

	case SDL_EVENT_FINGER_UP:
	case SDL_EVENT_FINGER_CANCELED:
		if (event.tfinger.fingerID != s_touch.finger1 &&
		    !((s_touch.phase == TouchState::PAN2 || s_touch.phase == TouchState::PLACE_ROTATE) &&
		      event.tfinger.fingerID == s_touch.finger2)) {
			break;
		}
		switch (s_touch.phase) {
			case TouchState::PENDING:
				// A CANCELED touch (incoming call, notification shade, palm
				// rejection) must not become a committed tap — that would be a
				// phantom select/command/rally-point click at the cancel point.
				if (event.type == SDL_EVENT_FINGER_CANCELED) {
					break;
				}
				// Чистый тап: клик МГНОВЕННО (приказы без задержки); двойной тап
				// строится ПОВЕРХ уже ушедшего первого клика, как на десктопе.
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, s_touch.downX, s_touch.downY);
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_DOWN,
				                   s_touch.downX, s_touch.downY, SDL_BUTTON_LEFT);
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_UP,
				                   s_touch.downX, s_touch.downY, SDL_BUTTON_LEFT);
				s_touch.lastTapX = s_touch.downX;
				s_touch.lastTapY = s_touch.downY;
				s_touch.lastTapUpTicks = SDL_GetTicks();
				break;
			case TouchState::SELECT_PENDING:
				if (event.type == SDL_EVENT_FINGER_CANCELED) {
					break;
				}
				// Чистый двойной тап (без движения/удержания):
				// по юнитам — ещё один LMB-клик (первый уже ушёл → двойной клик,
				// все юниты типа); по пустой земле — RMB-клик (сброс выделения).
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, s_touch.downX, s_touch.downY);
				if (gxDrawableUnder(s_touch.downX, s_touch.downY, winW, winH)) {
					sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_DOWN,
					                   s_touch.downX, s_touch.downY, SDL_BUTTON_LEFT);
					sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_UP,
					                   s_touch.downX, s_touch.downY, SDL_BUTTON_LEFT);
				} else {
					sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_DOWN,
					                   s_touch.downX, s_touch.downY, SDL_BUTTON_RIGHT);
					sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_UP,
					                   s_touch.downX, s_touch.downY, SDL_BUTTON_RIGHT);
				}
				break;
			case TouchState::UI_DRAG:
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_UP, px, py, SDL_BUTTON_LEFT);
				break;
			case TouchState::SELECTING:
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_UP, px, py, SDL_BUTTON_LEFT);
				ControlBarMobileLayout::setBoxSelectLatched(FALSE);   // режим по тапу — на одну рамку
				break;
			case TouchState::PLACE_MOVE:
				// Отпуск пальца в режиме постройки = поставить здание здесь.
				if (event.type == SDL_EVENT_FINGER_CANCELED) {
					break;
				}
				GX_TOUCH_LOG("PLACE commit: (%.0f,%.0f)", s_touch.lastX, s_touch.lastY);
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, s_touch.lastX, s_touch.lastY);
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_DOWN,
				                   s_touch.lastX, s_touch.lastY, SDL_BUTTON_LEFT);
				sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_UP,
				                   s_touch.lastX, s_touch.lastY, SDL_BUTTON_LEFT);
				break;
			case TouchState::PLACE_ROTATE:
				// Отпуск пальца-ротатора лишь фиксирует угол: снимаем якорь
				// НАПРЯМУЮ (угол живёт на призраке — m_placeIcon->getOrientation()
				// — и переживает это), LMB-up НЕ шлём: без якоря такой клик
				// утёк бы вниз по транслятору как приказ. Оставшийся палец
				// снова ВОЗИТ здание (PLACE_MOVE).
				if (TheInGameUI != nullptr)
					TheInGameUI->setPlacementStart(nullptr);
				if (event.tfinger.fingerID == s_touch.finger1 && s_touch.finger2 != 0) {
					// поднят палец-держатель — ротатор становится держателем
					s_touch.finger1 = s_touch.finger2;
					s_touch.f1x = s_touch.f2x;
					s_touch.f1y = s_touch.f2y;
					s_touch.lastX = s_touch.last2X;
					s_touch.lastY = s_touch.last2Y;
				}
				s_touch.finger2 = 0;
				s_touch.phase = TouchState::PLACE_MOVE;
				GX_TOUCH_LOG("PLACE_ROTATE exit: unanchored=%d holder=(%.0f,%.0f)",
				             TheInGameUI ? (int)!TheInGameUI->isPlacementAnchored() : -1,
				             s_touch.lastX, s_touch.lastY);
				return;   // не сбрасывать в IDLE — постройка продолжается
			case TouchState::PAN2:
				// Один палец поднят — продолжаем панораму оставшимся.
				if (event.tfinger.fingerID == s_touch.finger1) {
					s_touch.finger1 = s_touch.finger2;
					s_touch.f1x = s_touch.f2x;
					s_touch.f1y = s_touch.f2y;
				}
				s_touch.lastX = s_touch.f1x * (float)winW;
				s_touch.lastY = s_touch.f1y * (float)winH;
				s_touch.finger2 = 0;
				s_touch.phase = TouchState::PANNING;
				return;   // не сбрасывать в IDLE
			default:
				break;
		}
		s_touch.phase = TouchState::IDLE;
		break;
	}
}

// Called once per engine frame (not just per touch event): a perfectly
// stationary finger produces no SDL events, so timers must be polled from the
// frame loop or they would never fire.
void updateTouchLongPress(SDL3Mouse *mouse, SDL_Window *window)
{
	const Uint64 now = SDL_GetTicks();
	int winW = 0, winH = 0;
	SDL_GetWindowSize(window, &winW, &winH);

	// Кнопка «рамка» светится, пока рамку рисуют любым жестом.
	ControlBarMobileLayout::setBoxSelectActive(s_touch.phase == TouchState::SELECTING);

	if (s_touch.phase == TouchState::PENDING && (now - s_touch.downTicks) >= BOX_HOLD_MS &&
	    gxWorldPanAllowed() && !gxPlacementActive() &&
	    !gxPointOverUI(s_touch.downX, s_touch.downY, winW, winH)) {
		// Палец неподвижно держат над миром — рамка от точки касания (тянуть).
		beginSelectionBox(mouse, window, s_touch.downX, s_touch.downY);
	}
	else if (s_touch.phase == TouchState::PENDING && (now - s_touch.downTicks) >= LONG_PRESS_MS) {
		// No LMB was sent yet (deferred), so this is a pure right-click.
		sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, s_touch.downX, s_touch.downY);
		sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_DOWN,
		                   s_touch.downX, s_touch.downY, SDL_BUTTON_RIGHT);
		sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_UP,
		                   s_touch.downX, s_touch.downY, SDL_BUTTON_RIGHT);
		s_touch.phase = TouchState::LONGPRESSED;
	}
	else if (s_touch.phase == TouchState::SELECT_PENDING && (now - s_touch.downTicks) >= SELECT_HOLD_MS) {
		// Второй тап удерживается на месте — включаем рамку выделения.
		sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_MOTION, s_touch.downX, s_touch.downY);
		sendSyntheticMouse(mouse, window, SDL_EVENT_MOUSE_BUTTON_DOWN,
		                   s_touch.downX, s_touch.downY, SDL_BUTTON_LEFT);
		s_touch.phase = TouchState::SELECTING;
	}
}

#if defined(__ANDROID__)
// Отладочный инжектор мультитач-жестов для adb-прогонов: /dev/input требует
// рута, а `adb shell input` не умеет два пальца. Поток раз в полсекунды ищет
// <files>/gx_touch_script.txt (доступен через run-as — APK debuggable),
// исполняет его построчно и удаляет. Формат (координаты — пиксели окна):
//   d <fingerID> <x> <y>   палец коснулся
//   m <fingerID> <x> <y>   палец двигается
//   u <fingerID> <x> <y>   палец поднят
//   s <мс>                 пауза
// События уходят через SDL_PushEvent тем же маршрутом, что и настоящие.
void gxPushFinger(Uint32 type, Sint64 fingerId, float xPx, float yPx)
{
	SDL_Window *const *wins = SDL_GetWindows(nullptr);
	SDL_Window *win = wins != nullptr ? wins[0] : nullptr;
	if (win == nullptr)
		return;
	int w = 0, h = 0;
	SDL_GetWindowSize(win, &w, &h);
	if (w <= 0 || h <= 0)
		return;
	SDL_Event e;
	SDL_zero(e);
	e.tfinger.type = (SDL_EventType)type;
	e.tfinger.timestamp = SDL_GetTicksNS();
	e.tfinger.touchID = (SDL_TouchID)0x6758;   // 'gX' — синтетический тачскрин
	e.tfinger.fingerID = (SDL_FingerID)fingerId;
	e.tfinger.x = xPx / (float)w;
	e.tfinger.y = yPx / (float)h;
	e.tfinger.pressure = 1.0f;
	e.tfinger.windowID = SDL_GetWindowID(win);
	SDL_PushEvent(&e);
}

int gxTouchScriptThread(void *)
{
	const char *base = SDL_GetAndroidInternalStoragePath();  // SDL-owned
	if (base == nullptr)
		return 0;
	char path[1024];
	snprintf(path, sizeof(path), "%s/gx_touch_script.txt", base);
	for (;;) {
		SDL_Delay(500);
		FILE *f = fopen(path, "r");
		if (f == nullptr)
			continue;
		GX_TOUCH_LOG("script: executing %s", path);
		char line[128];
		while (fgets(line, sizeof(line), f) != nullptr) {
			long long id = 0;
			float x = 0.0f, y = 0.0f;
			int ms = 0;
			if (sscanf(line, "d %lld %f %f", &id, &x, &y) == 3)
				gxPushFinger(SDL_EVENT_FINGER_DOWN, id, x, y);
			else if (sscanf(line, "m %lld %f %f", &id, &x, &y) == 3)
				gxPushFinger(SDL_EVENT_FINGER_MOTION, id, x, y);
			else if (sscanf(line, "u %lld %f %f", &id, &x, &y) == 3)
				gxPushFinger(SDL_EVENT_FINGER_UP, id, x, y);
			else if (sscanf(line, "s %d", &ms) == 1)
				SDL_Delay((Uint32)ms);
		}
		fclose(f);
		remove(path);
		GX_TOUCH_LOG("script: done");
	}
}
#endif // __ANDROID__

} // anonymous namespace
#endif // SAGE_MOBILE

namespace {

Bool DecodeNextUtf8Codepoint(const char* text, size_t length, size_t& offset, UnsignedInt& outCodepoint)
{
	outCodepoint = 0;
	if (!text || offset >= length) {
		return false;
	}

	const unsigned char first = static_cast<unsigned char>(text[offset]);
	if (first == 0) {
		return false;
	}

	if (first < 0x80) {
		outCodepoint = first;
		offset += 1;
		return true;
	}

	if ((first & 0xE0) == 0xC0 && offset + 1 < length) {
		const unsigned char second = static_cast<unsigned char>(text[offset + 1]);
		if ((second & 0xC0) == 0x80) {
			outCodepoint = ((first & 0x1F) << 6) | (second & 0x3F);
			offset += 2;
			return true;
		}
	}

	if ((first & 0xF0) == 0xE0 && offset + 2 < length) {
		const unsigned char second = static_cast<unsigned char>(text[offset + 1]);
		const unsigned char third = static_cast<unsigned char>(text[offset + 2]);
		if ((second & 0xC0) == 0x80 && (third & 0xC0) == 0x80) {
			outCodepoint = ((first & 0x0F) << 12) | ((second & 0x3F) << 6) | (third & 0x3F);
			offset += 3;
			return true;
		}
	}

	if ((first & 0xF8) == 0xF0 && offset + 3 < length) {
		const unsigned char second = static_cast<unsigned char>(text[offset + 1]);
		const unsigned char third = static_cast<unsigned char>(text[offset + 2]);
		const unsigned char fourth = static_cast<unsigned char>(text[offset + 3]);
		if ((second & 0xC0) == 0x80 && (third & 0xC0) == 0x80 && (fourth & 0xC0) == 0x80) {
			outCodepoint = ((first & 0x07) << 18) | ((second & 0x3F) << 12) | ((third & 0x3F) << 6) | (fourth & 0x3F);
			offset += 4;
			return true;
		}
	}

	// Invalid UTF-8 sequence: skip one byte and keep processing.
	offset += 1;
	return false;
}

}

/**
 * Constructor: Initialize SDL3 game engine state
 */
SDL3GameEngine::SDL3GameEngine()
	: GameEngine(),
	  m_SDLWindow(nullptr),
	  m_IsInitialized(false),
	  m_IsActive(false),
	  m_IsTextInputActive(false),
	  m_TextInputFocusWindow(nullptr)
{
	fprintf(stderr, "DEBUG: SDL3GameEngine::SDL3GameEngine() created\n");
}

/**
 * Destructor: Cleanup SDL3 resources
 */
SDL3GameEngine::~SDL3GameEngine()
{
	if (m_SDLWindow && m_IsTextInputActive) {
		SDL_StopTextInput(m_SDLWindow);
		m_IsTextInputActive = false;
		m_TextInputFocusWindow = nullptr;
	}

	if (m_IsInitialized) {
		// Window cleanup is done in reset/shutdown
	}
	fprintf(stderr, "DEBUG: SDL3GameEngine::~SDL3GameEngine() destroyed\n");
}

/**
 * From GameEngine: init() - initialize subsystems
 * 
 * GeneralsX @bugfix felipebraz 16/02/2026
 * Simplified to follow fighter19 pattern - SDL3/Vulkan initialized in SDL3Main.cpp
 * before GameEngine is created. This init() only delegates to parent GameEngine::init().
 * ApplicationHWnd and TheSDL3Window are already set by main() before this is called.
 */
void SDL3GameEngine::init(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::init() starting\n");

	if (TheGlobalData && TheGlobalData->m_headless) {
		// GeneralsX @bugfix Copilot 17/05/2026 Allow headless replay path to initialize engine subsystems without an SDL window.
		fprintf(stderr, "INFO: SDL3GameEngine::init() headless mode - skipping SDL window binding\n");
		m_SDLWindow = nullptr;
		m_IsInitialized = true;
		m_IsActive = true;
		GameEngine::init();
		return;
	}

	// Verify window was created by SDL3Main.cpp
	extern SDL_Window* TheSDL3Window;
	extern HWND ApplicationHWnd;
	
	if (!TheSDL3Window || !ApplicationHWnd) {
		fprintf(stderr, "FATAL: SDL3 window not initialized before GameEngine::init()\n");
		fprintf(stderr, "FATAL: TheSDL3Window=%p, ApplicationHWnd=%p\n", TheSDL3Window, ApplicationHWnd);
		return;
	}

	// Store window reference locally
	m_SDLWindow = TheSDL3Window;
	m_IsInitialized = true;
	m_IsActive = true;

#ifdef SAGE_MOBILE
	// Lifecycle events can fire outside the poll cycle on mobile; catch them
	// immediately so rendering halts before the process is suspended.
	SDL_AddEventWatch(iosLifecycleWatcher, nullptr);
#endif

	fprintf(stderr, "INFO: SDL3GameEngine using pre-initialized window\n");

	// Call parent init to initialize game subsystems
	GameEngine::init();
}

/**
 * From GameEngine: reset() - reset system to starting state
 */
void SDL3GameEngine::reset(void)
{
	fprintf(stderr, "DEBUG: SDL3GameEngine::reset()\n");
	if (m_SDLWindow && m_IsTextInputActive) {
		SDL_StopTextInput(m_SDLWindow);
		m_IsTextInputActive = false;
		m_TextInputFocusWindow = nullptr;
	}
	GameEngine::reset();
}

/**
 * From GameEngine: update() - per-frame update
 */
void SDL3GameEngine::update(void)
{
#if defined(GX_CAMPAIGN_MOVIE_SKIP)
	CampaignMovieSkip::updateScriptedScene();
#endif
	pollSDL3Events();
#ifdef SAGE_MOBILE
	// Pause sim + render while backgrounded OR inactive (see iosLifecycleWatcher).
	// Acquiring a drawable in these windows fights the OS for the surface: on iOS
	// it stalls on the Metal layer and, across repeated suspend/switcher cycles,
	// crashes MoltenVK; on Android the ANativeWindow is destroyed and a present
	// call fails hard. Keep polling so we still catch the resume events; just
	// don't touch the GPU.
	if (iosShouldPauseRendering()) {
		SDL_Delay(50);
		return;
	}
#endif
#if defined(GX_CAMPAIGN_MOVIE_SKIP)
	CampaignMovieSkip::updateScriptedScene();
#endif
	GameEngine::update();
}

/**
 * From GameEngine: execute() - main game loop
 */
void SDL3GameEngine::execute(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::execute() - entering main loop\n");
	GameEngine::execute();
	fprintf(stderr, "INFO: SDL3GameEngine::execute() - exited main loop\n");
}

/**
 * From GameEngine: serviceWindowsOS() - native OS service
 * On Linux, process SDL3 events
 */
void SDL3GameEngine::serviceWindowsOS(void)
{
#if defined(__ANDROID__) && defined(SAGE_MOBILE)
	// Отладочный инжектор жестов (см. gxTouchScriptThread): стартуем после
	// инициализации SDL, один раз на процесс.
	static bool s_touchScriptStarted = false;
	if (!s_touchScriptStarted) {
		s_touchScriptStarted = true;
		SDL_DetachThread(SDL_CreateThread(gxTouchScriptThread, "gx-touch-script", nullptr));
	}
#endif
	pollSDL3Events();
}

/**
 * Check if game has OS focus
 */
Bool SDL3GameEngine::isActive(void)
{
	return m_IsActive;
}

/**
 * Set OS focus status
 */
void SDL3GameEngine::setIsActive(Bool isActive)
{
	m_IsActive = isActive;
}

/**
 * Poll and process SDL3 events
 * Handles keyboard, mouse, window, and quit events
 */
void SDL3GameEngine::pollSDL3Events(void)
{
	if (!m_SDLWindow) {
		return;
	}

	updateTextInputState();

	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		switch (event.type) {
			case SDL_EVENT_QUIT:
				m_quitting = true;
				break;

			case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
				m_quitting = true;
				break;

			case SDL_EVENT_WINDOW_FOCUS_GAINED:
				m_IsActive = true;
				if (TheMouse) {
					TheMouse->regainFocus();
					TheMouse->refreshCursorCapture();
				}
				break;

			case SDL_EVENT_WINDOW_FOCUS_LOST:
				m_IsActive = false;
#if defined(GX_CAMPAIGN_MOVIE_SKIP)
				if (TheDisplay)
					CampaignMovieSkip::setTouchHeld(FALSE);
#endif
				if (m_IsTextInputActive) {
					SDL_StopTextInput(m_SDLWindow);
					m_IsTextInputActive = false;
					m_TextInputFocusWindow = nullptr;
				}
				if (TheMouse) {
					TheMouse->loseFocus();
				}
				break;

#ifdef SAGE_MOBILE
			// App suspension/resume: mirror the desktop focus handling so audio
			// and mouse state pause cleanly (the render gate lives in update()).
			case SDL_EVENT_DID_ENTER_BACKGROUND:
				m_IsActive = false;
#if defined(GX_CAMPAIGN_MOVIE_SKIP)
				if (TheDisplay)
					CampaignMovieSkip::setTouchHeld(FALSE);
#endif
				if (TheMouse) {
					TheMouse->loseFocus();
				}
				break;

			case SDL_EVENT_DID_ENTER_FOREGROUND:
				m_IsActive = true;
				if (TheMouse) {
					TheMouse->regainFocus();
					TheMouse->refreshCursorCapture();
				}
				break;
#endif

			case SDL_EVENT_WINDOW_MOUSE_ENTER:
				if (TheMouse) {
					TheMouse->onCursorMovedInside();
				}
				break;

			case SDL_EVENT_WINDOW_MOUSE_LEAVE:
				if (TheMouse) {
					TheMouse->onCursorMovedOutside();
				}
				break;

			case SDL_EVENT_KEY_DOWN:
			case SDL_EVENT_KEY_UP:
#ifdef SAGE_MOBILE
				// Системный «назад» (жест/кнопка Android) = ESC: выход из «Авторов»,
				// шаг назад по меню, меню паузы в бою — как ESC на ПК. Скан-код
				// подменяем здесь: AC_BACK (270) не влезает в байтовый скан-код движка.
				if (event.key.scancode == SDL_SCANCODE_AC_BACK) {
					event.key.scancode = SDL_SCANCODE_ESCAPE;
					event.key.key = SDLK_ESCAPE;
				}
#endif
				// Fighter19 pattern: direct addSDLEvent() call
				// GeneralsX @refactor felipebraz 16/02/2026 Simplified event routing
				if (TheKeyboard) {
					SDL3Keyboard* keyboard = dynamic_cast<SDL3Keyboard*>(TheKeyboard);
					if (keyboard) {
						keyboard->addSDLEvent(&event);
					}
				}
				break;

			case SDL_EVENT_TEXT_INPUT:
				forwardTextInputEvent(event.text.text);
				break;

			case SDL_EVENT_MOUSE_MOTION:
			case SDL_EVENT_MOUSE_BUTTON_DOWN:
			case SDL_EVENT_MOUSE_BUTTON_UP:
			case SDL_EVENT_MOUSE_WHEEL:
#ifdef SAGE_MOBILE
				// Belt-and-braces: drop SDL's own touch-synthesized mouse events.
				// The gesture translator owns all touch->mouse conversion; double
				// delivery would produce phantom second clicks.
				if (event.motion.which == SDL_TOUCH_MOUSEID) {
					break;
				}
#endif
				// Fighter19 pattern: direct addSDLEvent() call with raw SDL_Event
				// GeneralsX @refactor felipebraz 16/02/2026 Simplified event routing
				if (TheMouse) {
					SDL3Mouse* mouse = dynamic_cast<SDL3Mouse*>(TheMouse);
					if (mouse) {
						mouse->addSDLEvent(&event);
					}
				}
				break;

#ifdef SAGE_MOBILE
			case SDL_EVENT_FINGER_DOWN:
			case SDL_EVENT_FINGER_MOTION:
			case SDL_EVENT_FINGER_UP:
			case SDL_EVENT_FINGER_CANCELED:
#if defined(GX_CAMPAIGN_MOVIE_SKIP)
				// GeneralsX @feature Codex 11/12/2026 Consume the skipping finger through release.
				if (s_campaignMovieFinger && event.tfinger.fingerID == s_campaignMovieFinger) {
					if (event.type == SDL_EVENT_FINGER_UP || event.type == SDL_EVENT_FINGER_CANCELED) {
						s_campaignMovieFinger = 0;
						if (TheDisplay)
							CampaignMovieSkip::setTouchHeld(FALSE);
					}
					break;
				}
				if (TheDisplay && CampaignMovieSkip::isEnabled()) {
					if (event.type == SDL_EVENT_FINGER_DOWN && m_IsActive && !s_campaignMovieFinger) {
						s_campaignMovieFinger = event.tfinger.fingerID;
						CampaignMovieSkip::setTouchHeld(TRUE);
					}
					break;
				}
#endif
				if (TheMouse && m_SDLWindow) {
					SDL3Mouse* mouse = dynamic_cast<SDL3Mouse*>(TheMouse);
					if (mouse) {
						handleTouchEvent(mouse, m_SDLWindow, event);
					}
				}
				break;
#endif

			case SDL_EVENT_WINDOW_RESIZED:
				handleWindowEvent(event.window);
				break;

			default:
				// Ignore other events for now
				break;
		}

		updateTextInputState();
	}

#ifdef SAGE_MOBILE
	// Poll the long-press timer every frame; a stationary finger emits no events.
	if (TheMouse && m_SDLWindow) {
		SDL3Mouse* touchMouse = dynamic_cast<SDL3Mouse*>(TheMouse);
		if (touchMouse) {
			updateTouchLongPress(touchMouse, m_SDLWindow);
		}
	}
#endif
}

// GeneralsX @bugfix felipebraz 01/04/2026 Enable SDL text input only while an entry gadget owns focus.
void SDL3GameEngine::updateTextInputState(void)
{
	if (!m_SDLWindow || !TheWindowManager) {
		return;
	}

	GameWindow* focusedWindow = TheWindowManager->winGetFocus();
	const Bool wantsTextInput =
		focusedWindow != nullptr && BitIsSet(focusedWindow->winGetStyle(), GWS_ENTRY_FIELD);

	if (wantsTextInput) {
		if (!m_IsTextInputActive) {
			if (SDL_StartTextInput(m_SDLWindow)) {
				m_IsTextInputActive = true;
			}
		}
		m_TextInputFocusWindow = focusedWindow;
	} else {
		if (m_IsTextInputActive) {
			SDL_StopTextInput(m_SDLWindow);
			m_IsTextInputActive = false;
		}
		m_TextInputFocusWindow = nullptr;
	}
}

// GeneralsX @bugfix felipebraz 01/04/2026 Forward SDL UTF-8 text input through existing GWM_IME_CHAR path.
void SDL3GameEngine::forwardTextInputEvent(const char* utf8Text)
{
	if (!utf8Text || !TheWindowManager) {
		return;
	}

	// GeneralsX @bugfix felipebraz 01/04/2026 Use tracked text-input focus window to keep SDL text delivery stable.
	GameWindow* targetWindow = m_TextInputFocusWindow;
	if (!targetWindow || !BitIsSet(targetWindow->winGetStyle(), GWS_ENTRY_FIELD)) {
		return;
	}

	const size_t textLength = strlen(utf8Text);
	size_t offset = 0;
	while (offset < textLength) {
		UnsignedInt codepoint = 0;
		if (!DecodeNextUtf8Codepoint(utf8Text, textLength, offset, codepoint)) {
			continue;
		}

		// GeneralsX @bugfix felipebraz 01/04/2026 Clamp IME char forwarding to BMP and reject UTF-16 surrogate range.
		if (codepoint == 0 || codepoint > 0x10FFFFU) {
			continue;
		}

		if (codepoint >= 0xD800U && codepoint <= 0xDFFFU) {
			continue;
		}

		if (codepoint > 0xFFFFU) {
			continue;
		}

		const WideChar wideCharacter = static_cast<WideChar>(codepoint);
		TheWindowManager->winSendInputMsg(targetWindow, GWM_IME_CHAR, static_cast<WindowMsgData>(wideCharacter), 0);
	}
}

/**
 * Handle keyboard event -dispatch to Keyboard manager
 * TheSuperHackers @build 10/02/2026 BenderAI - Phase 1.5 event wiring
 */
void SDL3GameEngine::handleKeyboardEvent(const SDL_KeyboardEvent& event)
{
	// Dispatch to SDL3Keyboard if available
	if (TheKeyboard) {
		SDL3Keyboard* sdlKeyboard = dynamic_cast<SDL3Keyboard*>(TheKeyboard);
		if (sdlKeyboard) {
			sdlKeyboard->addSDL3KeyEvent(event);
		}
	}
}

/**
 * Handle mouse motion event - dispatch to Mouse manager
 * TheSuperHackers @build 10/02/2026 BenderAI - Phase 1.5 event wiring
 */
void SDL3GameEngine::handleMouseMotionEvent(const SDL_MouseMotionEvent& event)
{
	// Dispatch to SDL3Mouse if available
	if (TheMouse) {
		SDL3Mouse* sdlMouse = dynamic_cast<SDL3Mouse*>(TheMouse);
		if (sdlMouse) {
			sdlMouse->addSDL3MouseMotionEvent(event);
		}
	}
}

/**
 * Handle mouse button event - dispatch to Mouse manager
 * TheSuperHackers @build 10/02/2026 BenderAI - Phase 1.5 event wiring
 */
void SDL3GameEngine::handleMouseButtonEvent(const SDL_MouseButtonEvent& event)
{
	// Dispatch to SDL3Mouse if available
	if (TheMouse) {
		SDL3Mouse* sdlMouse = dynamic_cast<SDL3Mouse*>(TheMouse);
		if (sdlMouse) {
			sdlMouse->addSDL3MouseButtonEvent(event);
		}
	}
}

/**
 * Handle mouse wheel event - dispatch to Mouse manager
 * TheSuperHackers @build 10/02/2026 BenderAI - Phase 1.5 event wiring
 */
void SDL3GameEngine::handleMouseWheelEvent(const SDL_MouseWheelEvent& event)
{
	// Dispatch to SDL3Mouse if available
	if (TheMouse) {
		SDL3Mouse* sdlMouse = dynamic_cast<SDL3Mouse*>(TheMouse);
		if (sdlMouse) {
			sdlMouse->addSDL3MouseWheelEvent(event);
		}
	}
}

/**
 * Handle window event (resize, etc.)
 */
void SDL3GameEngine::handleWindowEvent(const SDL_WindowEvent& event)
{
	// TODO: Phase 2 - Handle window resize, notify graphics subsystem
	// fprintf(stderr, "DEBUG: Window event (type=%d)\n", event.type);
}

/**
 * Factory Methods for GameEngine subsystems
 * TheSuperHackers @build felipebraz 13/02/2026
 * Implementations in .cpp to provide complete type definitions and avoid circular includes
 */

LocalFileSystem *SDL3GameEngine::createLocalFileSystem(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createLocalFileSystem() -> StdLocalFileSystem\n");
	return NEW StdLocalFileSystem;
}

ArchiveFileSystem *SDL3GameEngine::createArchiveFileSystem(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createArchiveFileSystem() -> StdBIGFileSystem\n");
	return NEW StdBIGFileSystem;
}

GameLogic *SDL3GameEngine::createGameLogic(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createGameLogic() -> W3DGameLogic\n");
	return NEW W3DGameLogic;
}

GameClient *SDL3GameEngine::createGameClient(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createGameClient() -> W3DGameClient\n");
	return NEW W3DGameClient;
}

ModuleFactory *SDL3GameEngine::createModuleFactory(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createModuleFactory() -> W3DModuleFactory\n");
	return NEW W3DModuleFactory;
}

ThingFactory *SDL3GameEngine::createThingFactory(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createThingFactory() -> W3DThingFactory\n");
	return NEW W3DThingFactory;
}

FunctionLexicon *SDL3GameEngine::createFunctionLexicon(void)
{
	fprintf(stderr, "INFO: SDL3GameEngine::createFunctionLexicon() -> W3DFunctionLexicon\n");
	return NEW W3DFunctionLexicon;
}

// GeneralsX @bugfix Copilot 15/04/2026 Match upstream GameEngine pure-virtual signature after sync.
Radar *SDL3GameEngine::createRadar(Bool dummy)
{
	// GeneralsX @bugfix fbraz 04/05/2026 Respect headless mode and create dummy radar.
	// Upstream reference: Win32GameEngine headless factory behavior, TheSuperHackers/GeneralsGameCode
	// https://github.com/TheSuperHackers/GeneralsGameCode
	if (dummy) {
		fprintf(stderr, "INFO: SDL3GameEngine::createRadar() -> RadarDummy (headless)\n");
		return NEW RadarDummy;
	}
	fprintf(stderr, "INFO: SDL3GameEngine::createRadar() -> W3DRadar\n");
	return NEW W3DRadar;
}

// GeneralsX @bugfix Copilot 24/03/2026 Match upstream GameEngine pure-virtual signature after sync.
ParticleSystemManager* SDL3GameEngine::createParticleSystemManager(Bool dummy)
{
	// GeneralsX @bugfix fbraz 04/05/2026 Respect headless mode and create dummy particle manager.
	if (dummy) {
		fprintf(stderr, "INFO: SDL3GameEngine::createParticleSystemManager() -> ParticleSystemManagerDummy (headless)\n");
		return NEW ParticleSystemManagerDummy;
	}
	fprintf(stderr, "INFO: SDL3GameEngine::createParticleSystemManager() -> W3DParticleSystemManager\n");
	return NEW W3DParticleSystemManager;
}

WebBrowser *SDL3GameEngine::createWebBrowser(void)
{
	// WebBrowser uses Windows COM (CComObject<W3DWebBrowser>)
	// Not available on Linux - return nullptr
	fprintf(stderr, "WARNING: WebBrowser not available on Linux platform\n");
	return nullptr;
}

/**
 * Factory method: AudioManager
 * Select audio backend based on compile flags
 * GeneralsX @bugfix Copilot 15/04/2026 Match upstream GameEngine pure-virtual signature after sync.
 */
AudioManager *SDL3GameEngine::createAudioManager(Bool dummy)
{
	(void)dummy;
	fprintf(stderr, "INFO: SDL3GameEngine::createAudioManager()\n");

#ifdef SAGE_USE_OPENAL
	fprintf(stderr, "INFO: Creating OpenAL audio backend\n");
	return new OpenALAudioManager();
#else
	fprintf(stderr, "INFO: Audio backend not available (SAGE_USE_OPENAL not defined)\n");
	fprintf(stderr, "WARNING: Falls back to parent implementation or silent mode\n");
	return GameEngine::createAudioManager();  // Call parent (may return stub)
#endif
}

#endif // !_WIN32


#if defined(__ANDROID__)
#include <jni.h>
#include "GameClient/MobileSafeArea.h"

static MobileCutouts s_mobileCutouts = {};

// GeneralsX @feature Codex 02/11/2026 Query the current window, including rotation.
MobileSafeInsets getMobileSafeInsets(int renderWidth, int renderHeight)
{
	MobileSafeInsets result = {0, 0, 0, 0};
	extern SDL_Window *TheSDL3Window;
	int w = 0, h = 0;
	if (!TheSDL3Window || !SDL_GetWindowSize(TheSDL3Window, &w, &h) || w <= 0 || h <= 0)
		return result;
	static MobileSafeInsets cached = {0, 0, 0, 0};
	static Uint64 queriedAt = 0;
	static int cachedW = 0, cachedH = 0, cachedRW = 0, cachedRH = 0;
	const Uint64 now = SDL_GetTicks();
	if (queriedAt && now - queriedAt < 1000 && w == cachedW && h == cachedH &&
	    renderWidth == cachedRW && renderHeight == cachedRH)
		return cached;
	SDL_Rect safe;
	if (SDL_GetWindowSafeArea(TheSDL3Window, &safe)) {
		result = {safe.x, safe.y, w - safe.x - safe.w, h - safe.y - safe.h};
	}
	// JNI local references are bounded by a local frame. Older Android versions
	// simply lack getRoundedCorner; clear that lookup exception and use SDL insets.
	JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
	if (env && env->PushLocalFrame(32) == 0) {
		jobject activity = (jobject)SDL_GetAndroidActivity();
		auto method = [&](jobject object, const char *name, const char *signature) -> jmethodID {
			if (!object) return nullptr;
			jmethodID id = env->GetMethodID(env->GetObjectClass(object), name, signature);
			if (env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; }
			return id;
		};
		auto call = [&](jobject object, const char *name, const char *signature) -> jobject {
			jmethodID id = method(object, name, signature);
			if (!id) return nullptr;
			jobject value = env->CallObjectMethod(object, id);
			if (env->ExceptionCheck()) { env->ExceptionClear(); return nullptr; }
			return value;
		};
		jobject window = call(activity, "getWindow", "()Landroid/view/Window;");
		jobject decor = call(window, "getDecorView", "()Landroid/view/View;");
		jobject insets = call(decor, "getRootWindowInsets", "()Landroid/view/WindowInsets;");
		// Keep the camera exclusion rectangles separate from the corner insets.
		// A centered cutout should only move panels intersecting its actual bounds.
		s_mobileCutouts = {};
		jobject cutout = call(insets, "getDisplayCutout", "()Landroid/view/DisplayCutout;");
		jobject bounds = call(cutout, "getBoundingRects", "()Ljava/util/List;");
		jmethodID sizeMethod = method(bounds, "size", "()I");
		jmethodID getMethod = method(bounds, "get", "(I)Ljava/lang/Object;");
		if (sizeMethod && getMethod) {
			int count = env->CallIntMethod(bounds, sizeMethod);
			if (env->ExceptionCheck()) { env->ExceptionClear(); count = 0; }
			int pw = w, ph = h;
			SDL_GetWindowSizeInPixels(TheSDL3Window, &pw, &ph);
			for (int i = 0; i < count && i < 4; ++i) {
				jobject rect = env->CallObjectMethod(bounds, getMethod, i);
				if (env->ExceptionCheck()) { env->ExceptionClear(); break; }
				if (!rect) continue;
				jclass cls = env->GetObjectClass(rect);
				const char *fields[] = {"left", "top", "right", "bottom"};
				int values[4] = {};
				bool valid = true;
				for (int j = 0; j < 4; ++j) {
					jfieldID field = env->GetFieldID(cls, fields[j], "I");
					if (env->ExceptionCheck()) { env->ExceptionClear(); valid = false; break; }
					values[j] = env->GetIntField(rect, field);
				}
				if (valid && pw > 0 && ph > 0) {
					MobileCutoutRect r = {
						values[0] * renderWidth / pw, values[1] * renderHeight / ph,
						(values[2] * renderWidth + pw - 1) / pw,
						(values[3] * renderHeight + ph - 1) / ph};
					if (r.right > r.left && r.bottom > r.top)
						s_mobileCutouts.rects[s_mobileCutouts.count++] = r;
				}
				env->DeleteLocalRef(cls);
				env->DeleteLocalRef(rect);
			}
		}
		jmethodID cornerMethod = method(insets, "getRoundedCorner", "(I)Landroid/view/RoundedCorner;");
		if (cornerMethod) {
			// Edge-wide cutout insets unnecessarily move HUD blocks far from corners.
			// Use the actual rounded corners for the corner-anchored HUD.
			result = {0, 0, 0, 0};
			for (int i = 0; i < 4; ++i) {
				jobject corner = env->CallObjectMethod(insets, cornerMethod, i);
				if (env->ExceptionCheck()) { env->ExceptionClear(); break; }
				jmethodID radiusMethod = method(corner, "getRadius", "()I");
				if (!radiusMethod) continue;
				int radius = env->CallIntMethod(corner, radiusMethod);
				if (env->ExceptionCheck()) { env->ExceptionClear(); continue; }
				// Equal x/y insets reach the circle at r*(1-1/sqrt(2)).
				// Decor coordinates are physical pixels on Android.
				int pw = w, ph = h;
				SDL_GetWindowSizeInPixels(TheSDL3Window, &pw, &ph);
				int dx = (int)ceilf(radius * 0.293f * w / (float)pw);
				int dy = (int)ceilf(radius * 0.293f * h / (float)ph);
				int &side = (i == 0 || i == 3) ? result.left : result.right;
				int &vertical = (i < 2) ? result.top : result.bottom;
				side = side > dx ? side : dx;
				vertical = vertical > dy ? vertical : dy;
			}
		}
		env->PopLocalFrame(nullptr);
	}
	result.left = (result.left * renderWidth + w - 1) / w;
	result.right = (result.right * renderWidth + w - 1) / w;
	result.top = (result.top * renderHeight + h - 1) / h;
	result.bottom = (result.bottom * renderHeight + h - 1) / h;
	cached = result;
	queriedAt = now;
	cachedW = w; cachedH = h; cachedRW = renderWidth; cachedRH = renderHeight;
	return result;
}
MobileCutouts getMobileCutouts(int renderWidth, int renderHeight)
{
	getMobileSafeInsets(renderWidth, renderHeight);
	return s_mobileCutouts;
}

#endif

#if defined(__ANDROID__)
#include "Common/MobileFrameProfile.h"
#include "Common/NameKeyGenerator.h"
#include "Common/GameLOD.h"
#include "GameClient/ParticleSys.h"
#include <android/log.h>
#include <dlfcn.h>
#include <algorithm>
#include <array>

namespace MobileFrameProfile {
namespace {
const char *names[Count] = {"engine", "client", "logic", "messages", "views_update", "particle_update",
    "water_rt", "shadow_rt", "scene", "shadow_prepare", "shadow_decals", "opaque",
    "occlusion", "trees", "shadow_volumes", "water_draw", "translucent", "particles", "ui", "present", "logic_scripts", "logic_terrain", "logic_crc", "logic_recorder",
    "logic_commands", "logic_normal", "logic_sleepy", "logic_ai", "logic_build",
    "logic_partition", "logic_cleanup", "pathfind", "closest_path", "attack_path", "target_search"};
using Clock = std::chrono::steady_clock;
using GpuFn = void (*)(const char *, int, unsigned long long);
GpuFn gpuFn = nullptr;
bool active = false, gpuEnabled = true;
Uint64 lastPoll = 0, expires = 0, reportAt = 0;
unsigned long long frame = 0;
int samples = 0;
std::array<double, Count> times{}, sums{}, maxima{};
std::array<unsigned int, Count> calls{}, totalCalls{};
struct ModuleCost {
    unsigned int key = 0, calls = 0;
    bool used = false;
    double totalMs = 0, maxMs = 0;
};
ModuleCost moduleCosts[128];
unsigned int droppedModuleCalls = 0;
Clock::time_point previousEnd, frameStart;
double gapMs = 0;
}
bool enabled() { return active; }
void gpu(Stage stage, bool begin) {
    if (gpuFn && gpuEnabled) gpuFn(names[stage], begin ? 1 : 0, frame);
}
void record(Stage stage, double milliseconds) { times[stage] += milliseconds; ++calls[stage]; }
void recordModule(unsigned int key, double milliseconds) {
    for (auto &entry : moduleCosts) {
        if (!entry.used || entry.key == key) {
            entry.used = true; entry.key = key;
            entry.totalMs += milliseconds;
            entry.maxMs = std::max(entry.maxMs, milliseconds);
            ++entry.calls;
            return;
        }
    }
    ++droppedModuleCalls;
}
void beginFrame() {
    const Uint64 now = SDL_GetTicks();
    if (now - lastPoll >= 500 || lastPoll == 0) {
        lastPoll = now;
        const char *base = SDL_GetAndroidInternalStoragePath();
        if (base) {
            char path[1024];
            snprintf(path, sizeof(path), "%s/gx_profile.txt", base);
            if (FILE *file = fopen(path, "r")) {
                int seconds = 120, gpuRequested = 1;
                if (fscanf(file, "%d %d", &seconds, &gpuRequested) < 1) seconds = 120;
                gpuEnabled = gpuRequested != 0;
                fclose(file);
                remove(path);
                expires = seconds > 0 ? now + (Uint64)std::min(seconds, 600) * 1000 : 0;
            }
        }
    }
    const bool wasActive = active;
    active = now < expires;
    if (active != wasActive) {
        __android_log_print(ANDROID_LOG_INFO, "GX-PROFILE", "capture=%s duration_remaining_ms=%llu gpu=%d",
            active ? "on" : "off", (unsigned long long)(active ? expires - now : 0), (int)gpuEnabled);
        sums.fill(0); maxima.fill(0); totalCalls.fill(0); samples = 0; reportAt = now;
        for (auto &entry : moduleCosts) entry = ModuleCost{};
        droppedModuleCalls = 0;
        previousEnd = Clock::time_point();
    }
    if (!active) return;
    if (!gpuFn) {
        if (void *lib = dlopen("libd3d8_gles.so", RTLD_NOW | RTLD_NOLOAD)) {
            gpuFn = (GpuFn)dlsym(lib, "GX_ProfileStage");
            dlclose(lib); // the rendering subsystem owns the loaded library
        }
    }
    ++frame;
    times.fill(0); calls.fill(0);
    frameStart = Clock::now();
    gapMs = previousEnd == Clock::time_point() ? 0 :
        std::chrono::duration<double, std::milli>(frameStart - previousEnd).count();
}
void endFrame() {
    if (!active) return;
    previousEnd = Clock::now();
    if (gpuFn) gpuFn(nullptr, 2, frame); // poll only available GPU results
    ++samples;
    for (int i = 0; i < Count; ++i) {
        sums[i] += times[i];
        totalCalls[i] += calls[i];
        maxima[i] = std::max(maxima[i], times[i]);
    }
    if (times[Engine] + gapMs >= 100) {
        char detail[1536] = {};
        size_t used = 0;
        for (int i = 0; i < Count && used < sizeof(detail) - 64; ++i)
            used += snprintf(detail + used, sizeof(detail) - used, " %s=%.2f", names[i], times[i]);
        __android_log_print(ANDROID_LOG_INFO, "GX-PROFILE", "slow frame=%llu gap_ms=%.2f cpu_ms:%s", frame, gapMs, detail);
    }
    const Uint64 now = SDL_GetTicks();
    if (now - reportAt >= 2000) {
        __android_log_print(ANDROID_LOG_INFO, "GX-PROFILE",
            "load frame=%llu objects=%u particles=%u emitters=%u dynamic_lod=%d lod_enabled=%d",
            frame, TheGameLogic ? TheGameLogic->getObjectCount() : 0,
            TheParticleSystemManager ? TheParticleSystemManager->getParticleCount() : 0,
            TheParticleSystemManager ? TheParticleSystemManager->getParticleSystemCount() : 0,
            TheGameLODManager ? (int)TheGameLODManager->getDynamicLODLevel() : -1,
            TheGlobalData ? (int)TheGlobalData->m_enableDynamicLOD : 0);
        for (int i = 0; i < Count; ++i)
            if (sums[i] > 0)
                __android_log_print(ANDROID_LOG_INFO, "GX-PROFILE", "cpu frame=%llu n=%d stage=%s mean_ms=%.3f max_ms=%.3f calls=%u",
                    frame, samples, names[i], sums[i] / samples, maxima[i], totalCalls[i]);
        // Bounded type aggregates: no per-object logs or allocations in the hot loop.
        std::array<ModuleCost*, 128> ranked;
        for (size_t i = 0; i < ranked.size(); ++i) ranked[i] = &moduleCosts[i];
        std::sort(ranked.begin(), ranked.end(), [](const ModuleCost *a, const ModuleCost *b) {
            return a->totalMs > b->totalMs;
        });
        for (int i = 0; i < 8 && ranked[i]->calls; ++i) {
            const ModuleCost &entry = *ranked[i];
            const AsciiString name = TheNameKeyGenerator ? TheNameKeyGenerator->keyToName((NameKeyType)entry.key) : AsciiString("unknown");
            __android_log_print(ANDROID_LOG_INFO, "GX-PROFILE",
                "module frame=%llu type=%s key=%u calls=%u total_ms=%.3f max_call_ms=%.3f",
                frame, name.str(), entry.key, entry.calls, entry.totalMs, entry.maxMs);
        }
        if (droppedModuleCalls)
            __android_log_print(ANDROID_LOG_INFO, "GX-PROFILE", "module_overflow calls=%u", droppedModuleCalls);
        for (auto &entry : moduleCosts) { entry.calls = 0; entry.totalMs = entry.maxMs = 0; }
        droppedModuleCalls = 0;
        sums.fill(0); maxima.fill(0); totalCalls.fill(0); samples = 0; reportAt = now;
    }
}
}
#endif
