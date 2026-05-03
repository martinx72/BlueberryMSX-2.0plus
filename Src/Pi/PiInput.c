/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Sdl/SdlInput.c,v $
**
** $Revision: 1.11 $
**
** $Date: 2008-03-31 19:42:23 $
**
** More info: http://www.bluemsx.com
**
** Copyright (C) 2003-2006 Daniel Vik
**
** This program is free software; you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation; either version 2 of the License, or
** (at your option) any later version.
** 
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with this program; if not, write to the Free Software
** Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
**
******************************************************************************
*/
#include "ArchInput.h"
#include "Language.h"
#include "Properties.h"
#include "InputEvent.h"
#include "JoystickPort.h"
#include <stdio.h>
#include <string.h>
#include <SDL.h>
#include <SDL_keyboard.h>

static int inputTypeScanStart = 0;
static int inputTypeScanEnd = 1;

extern Properties *properties;

static int keyToEventCode(SDL_Keycode key)
{
	switch (key) {
	case SDLK_0: return EC_0;
	case SDLK_1: return EC_1;
	case SDLK_2: return EC_2;
	case SDLK_3: return EC_3;
	case SDLK_4: return EC_4;
	case SDLK_5: return EC_5;
	case SDLK_6: return EC_6;
	case SDLK_7: return EC_7;
	case SDLK_8: return EC_8;
	case SDLK_9: return EC_9;
	case SDLK_MINUS: return EC_NEG;
	case SDLK_EQUALS: return EC_CIRCFLX;
	case SDLK_BACKSLASH: return EC_BKSLASH;
	case SDLK_LEFTBRACKET: return EC_AT;
	case SDLK_RIGHTBRACKET: return EC_LBRACK;
	case SDLK_SEMICOLON: return EC_SEMICOL;
	case SDLK_QUOTE: return EC_COLON;
	case SDLK_CARET: return EC_RBRACK;
	case SDLK_COMMA: return EC_COMMA;
	case SDLK_PERIOD: return EC_PERIOD;
	case SDLK_SLASH: return EC_DIV;
	case SDLK_RCTRL: return EC_UNDSCRE;
	case SDLK_a: return EC_A;
	case SDLK_b: return EC_B;
	case SDLK_c: return EC_C;
	case SDLK_d: return EC_D;
	case SDLK_e: return EC_E;
	case SDLK_f: return EC_F;
	case SDLK_g: return EC_G;
	case SDLK_h: return EC_H;
	case SDLK_i: return EC_I;
	case SDLK_j: return EC_J;
	case SDLK_k: return EC_K;
	case SDLK_l: return EC_L;
	case SDLK_m: return EC_M;
	case SDLK_n: return EC_N;
	case SDLK_o: return EC_O;
	case SDLK_p: return EC_P;
	case SDLK_q: return EC_Q;
	case SDLK_r: return EC_R;
	case SDLK_s: return EC_S;
	case SDLK_t: return EC_T;
	case SDLK_u: return EC_U;
	case SDLK_v: return EC_V;
	case SDLK_w: return EC_W;
	case SDLK_x: return EC_X;
	case SDLK_y: return EC_Y;
	case SDLK_z: return EC_Z;
	case SDLK_F1: return EC_F1;
	case SDLK_F2: return EC_F2;
	case SDLK_F3: return EC_F3;
	case SDLK_F4: return EC_F4;
	case SDLK_F5: return EC_F5;
	case SDLK_ESCAPE: return EC_ESC;
	case SDLK_TAB: return EC_TAB;
	case SDLK_PAGEUP: return EC_STOP;
	case SDLK_BACKSPACE: return EC_BKSPACE;
	case SDLK_END: return EC_SELECT;
	case SDLK_RETURN: return EC_RETURN;
	case SDLK_SPACE: return EC_SPACE;
	case SDLK_HOME: return EC_CLS;
	case SDLK_INSERT: return EC_INS;
	case SDLK_DELETE: return EC_DEL;
	case SDLK_LEFT: return EC_LEFT;
	case SDLK_UP: return EC_UP;
	case SDLK_RIGHT: return EC_RIGHT;
	case SDLK_DOWN: return EC_DOWN;
	case SDLK_KP_MULTIPLY: return EC_NUMMUL;
	case SDLK_KP_PLUS: return EC_NUMADD;
	case SDLK_KP_DIVIDE: return EC_NUMDIV;
	case SDLK_KP_MINUS: return EC_NUMSUB;
	case SDLK_KP_PERIOD: return EC_NUMPER;
	case SDLK_PAGEDOWN: return EC_NUMCOM;
	case SDLK_KP_0: return EC_NUM0;
	case SDLK_KP_1: return EC_NUM1;
	case SDLK_KP_2: return EC_NUM2;
	case SDLK_KP_3: return EC_NUM3;
	case SDLK_KP_4: return EC_NUM4;
	case SDLK_KP_5: return EC_NUM5;
	case SDLK_KP_6: return EC_NUM6;
	case SDLK_KP_7: return EC_NUM7;
	case SDLK_KP_8: return EC_NUM8;
	case SDLK_KP_9: return EC_NUM9;
	case SDLK_LGUI: return EC_TORIKE;
	case SDLK_RGUI: return EC_JIKKOU;
	case SDLK_LSHIFT: return EC_LSHIFT;
	case SDLK_RSHIFT: return EC_RSHIFT;
	case SDLK_LCTRL: return EC_CTRL;
	case SDLK_LALT: return EC_GRAPH;
	case SDLK_RALT: return EC_CODE;
	case SDLK_CAPSLOCK: return EC_CAPS;
	case SDLK_KP_ENTER: return EC_PAUSE;
	case SDLK_SYSREQ: return EC_PRINT;
	default: return EC_NONE;
	}
}

void piInputResetJoysticks()
{
	SDL_QuitSubSystem(SDL_INIT_JOYSTICK);
	SDL_InitSubSystem(SDL_INIT_JOYSTICK);
	SDL_JoystickEventState(SDL_ENABLE);
	SDL_JoystickOpen(0);
	SDL_JoystickOpen(1);
}

void piInputResetMSXDevices(int realMice, int realJoysticks)
{
	int port = 0;
	// Any connected joysticks take priority
	while (realJoysticks > 0 && port < 2) {
		if (port == 0) {
			properties->joy1.typeId = JOYSTICK_PORT_JOYSTICK;
			joystickPortSetType(port, JOYSTICK_PORT_JOYSTICK);
		} else if (port == 1) {
			properties->joy2.typeId = JOYSTICK_PORT_JOYSTICK;
			joystickPortSetType(port, JOYSTICK_PORT_JOYSTICK);
		}
		
		realJoysticks--;
		port++;

		fprintf(stderr, "Connecting a joystick to port %d\n", port);
	}

	// If there are still open ports and a mouse,
	// connect it to the remaining port 
	if (realMice > 0) {
		if (port == 0) {
			properties->joy1.typeId = JOYSTICK_PORT_MOUSE;
			joystickPortSetType(port++, properties->joy1.typeId);
			fprintf(stderr, "Connecting a mouse to port 1\n");
		} else if (port == 1) {
			properties->joy2.typeId = JOYSTICK_PORT_MOUSE;
			joystickPortSetType(port++, properties->joy2.typeId);
			fprintf(stderr, "Connecting a mouse to port 2\n");
		}
		
		realMice--;
	}
}

void keyboardInit(Properties *properties)
{
	if (strncmp(properties->emulation.machineName, "COL", 3) == 0) {
		inputTypeScanStart = 1;
		inputTypeScanEnd = 2;
		fprintf(stderr, "Initializing ColecoVision input\n");
	}

	inputEventReset();
}

void keyboardUpdate(SDL_KeyboardEvent *event)
{
	int eventCode;

	(void)inputTypeScanStart;
	(void)inputTypeScanEnd;

	if (event->keysym.scancode == 0x7A) {
		eventCode = EC_CODE;
	} else if (event->keysym.scancode == 0x2e) {
		eventCode = EC_CIRCFLX;
	} else if (event->keysym.scancode == 0x3b) {
		eventCode = EC_F2;
	} else {
		eventCode = keyToEventCode(event->keysym.sym);
	}

	if (eventCode == EC_NONE) {
		return;
	}

	if (event->type == SDL_KEYUP) {
		inputEventUnset(eventCode);
	} else if (event->type == SDL_KEYDOWN) {
		inputEventSet(eventCode);
	}
}

void joystickAxisUpdate(SDL_JoyAxisEvent *event)
{
	if (event->which == 0) {
		if (event->axis == 0) {
			// Left/right
			if (event->value < -3200) {
				inputEventSet(EC_JOY1_LEFT);
				inputEventUnset(EC_JOY1_RIGHT);
			} else if (event->value > 3200) {
				inputEventUnset(EC_JOY1_LEFT);
				inputEventSet(EC_JOY1_RIGHT);
			} else {
				inputEventUnset(EC_JOY1_RIGHT);
				inputEventUnset(EC_JOY1_LEFT);
			}
		} else if (event->axis == 1) {
			// Up/down
			if (event->value < -3200) {
				inputEventSet(EC_JOY1_UP);
				inputEventUnset(EC_JOY1_DOWN);
			} else if (event->value > 3200) {
				inputEventUnset(EC_JOY1_UP);
				inputEventSet(EC_JOY1_DOWN);
			} else {
				inputEventUnset(EC_JOY1_UP);
				inputEventUnset(EC_JOY1_DOWN);
			}
		}
	} else if (event->which == 1) {
		if (event->axis == 0) {
			// Left/right
			if (event->value < -3200) {
				inputEventSet(EC_JOY2_LEFT);
				inputEventUnset(EC_JOY2_RIGHT);
			} else if (event->value > 3200) {
				inputEventUnset(EC_JOY2_LEFT);
				inputEventSet(EC_JOY2_RIGHT);
			} else {
				inputEventUnset(EC_JOY2_RIGHT);
				inputEventUnset(EC_JOY2_LEFT);
			}
		} else if (event->axis == 1) {
			// Up/down
			if (event->value < -3200) {
				inputEventSet(EC_JOY2_UP);
				inputEventUnset(EC_JOY2_DOWN);
			} else if (event->value > 3200) {
				inputEventUnset(EC_JOY2_UP);
				inputEventSet(EC_JOY2_DOWN);
			} else {
				inputEventUnset(EC_JOY2_UP);
				inputEventUnset(EC_JOY2_DOWN);
			}
		}
	}
}

void joystickButtonUpdate(SDL_JoyButtonEvent *event)
{
	if (event->type == SDL_JOYBUTTONDOWN) {
		if (event->which == 0) {
			if (event->button == 0) {
				inputEventSet(EC_JOY1_BUTTON1);
			} else if (event->button == 1) {
				inputEventSet(EC_JOY1_BUTTON2);
			}
		} else if (event->which == 1) {
			if (event->button == 0) {
				inputEventSet(EC_JOY2_BUTTON1);
			} else if (event->button == 1) {
				inputEventSet(EC_JOY2_BUTTON2);
			}
		}
	} else if (event->type == SDL_JOYBUTTONUP) {
		if (event->which == 0) {
			if (event->button == 0) {
				inputEventUnset(EC_JOY1_BUTTON1);
			} else if (event->button == 1) {
				inputEventUnset(EC_JOY1_BUTTON2);
			}
		} else if (event->which == 1) {
			if (event->button == 0) {
				inputEventUnset(EC_JOY2_BUTTON1);
			} else if (event->button == 1) {
				inputEventUnset(EC_JOY2_BUTTON2);
			}
		}
	}
}

void  archUpdateJoystick() {}
UInt8 archJoystickGetState(int joystickNo) { return 0; }
int   archJoystickGetCount() { return 0; }
char* archJoystickGetName(int index) { return ""; }
void  archMouseSetForceLock(int lock) { }
void  archPollInput() { }
void  archKeyboardSetSelectedKey(int keyCode) {}
char* archGetSelectedKey() { return ""; }
char* archGetMappedKey() { return ""; }
int   archKeyboardIsKeyConfigured(int msxKeyCode) { return 0; }
int   archKeyboardIsKeySelected(int msxKeyCode) { return 0; }
char* archKeyconfigSelectedKeyTitle() { return ""; }
char* archKeyconfigMappedToTitle() { return ""; }
char* archKeyconfigMappingSchemeTitle() { return ""; }
