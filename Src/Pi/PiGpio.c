/*****************************************************************************
**
** blueberryMSX
** https://github.com/pokebyte/blueberryMSX
**
** An MSX Emulator for Raspberry Pi based on blueMSX
**
** Copyright (C) 2014 Akop Karapetyan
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

#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/gpio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "Led.h"
#include "MsxBusPi.h"

//#ifdef RASPI_GPIO

#define CLOCK 23
#define LATCH 22
#define DATA  26

#define POWER 0x80
#define FDD0  0x40
#define FDD1  0x20

static int ledBitMap = 0;
static int gpioRequestFd = -1;

static void gpioShiftLeds();
static int gpioOpenLeds();
static int gpioOpenLedChip();
static int gpioChipHasLedLines(int chipFd);
static void gpioWrite(int offset, int value);

void gpioInit()
{
#ifdef __MSXBUS__
	/*
	 * The MSX bus owns GPIO 0-27 via /dev/gpiomem0. The old LED shifter
	 * used GPIO 22/23/26, which overlap the bus/front-led pins.
	 */
	return;
#endif

	if (gpioRequestFd >= 0) {
		return;
	}

	if (gpioOpenLeds() != 0) {
		fprintf(stderr, "GPIO LED init failed: %s\n", strerror(errno));
		return;
	}

	ledBitMap = POWER;
	//fprintf(stderr,"Calling gpioShiftLeds\n");
	gpioShiftLeds();
}

void gpioShutdown()
{
#ifdef __MSXBUS__
	return;
#endif

	ledBitMap = 0;
	gpioShiftLeds();
	if (gpioRequestFd >= 0) {
		close(gpioRequestFd);
		gpioRequestFd = -1;
	}
}

void gpioUpdateLeds()
{
	int oldBitMap = ledBitMap;

	if (ledGetFdd1()) {
		ledBitMap |= FDD0;
	} else {
		ledBitMap &= ~FDD0;
	}

	if (ledGetFdd2()) {
		ledBitMap |= FDD1;
	} else {
		ledBitMap &= ~FDD1;
	}

	if (oldBitMap != ledBitMap) {
		gpioShiftLeds();
	}
}

static void gpioShiftLeds()
{
	//fprintf(stderr,"Executing gpioShiftLeds()\n");
	if (gpioRequestFd < 0) {
		return;
	}

	gpioWrite(LATCH, 0);
	for (int i = 0; i < 8; i++) {
		gpioWrite(DATA, (ledBitMap >> i) & 1);
		gpioWrite(CLOCK, 1);
		gpioWrite(CLOCK, 0);
	}
	gpioWrite(LATCH, 1);
}

static int gpioOpenLeds()
{
	static const unsigned int offsets[] = { CLOCK, LATCH, DATA };
	int chipFd = gpioOpenLedChip();
	if (chipFd < 0) {
		return -1;
	}

	struct gpio_v2_line_request request;
	memset(&request, 0, sizeof(request));
	strcpy(request.consumer, "bluemsx-leds");
	request.num_lines = 3;
	request.config.flags = GPIO_V2_LINE_FLAG_OUTPUT;
	for (int i = 0; i < 3; i++) {
		request.offsets[i] = offsets[i];
	}

	if (ioctl(chipFd, GPIO_V2_GET_LINE_IOCTL, &request) < 0) {
		int savedErrno = errno;
		close(chipFd);
		errno = savedErrno;
		return -1;
	}

	close(chipFd);
	gpioRequestFd = request.fd;
	return 0;
}

static int gpioOpenLedChip()
{
	char path[32];
	for (int i = 0; i < 16; i++) {
		snprintf(path, sizeof(path), "/dev/gpiochip%d", i);
		int chipFd = open(path, O_RDONLY | O_CLOEXEC);
		if (chipFd < 0) {
			continue;
		}
		if (gpioChipHasLedLines(chipFd)) {
			return chipFd;
		}
		close(chipFd);
	}

	errno = ENODEV;
	return -1;
}

static int gpioChipHasLedLines(int chipFd)
{
	static const unsigned int offsets[] = { CLOCK, LATCH, DATA };
	static const char *names[] = { "GPIO23", "GPIO22", "GPIO26" };
	struct gpiochip_info chipInfo;

	memset(&chipInfo, 0, sizeof(chipInfo));
	if (ioctl(chipFd, GPIO_GET_CHIPINFO_IOCTL, &chipInfo) < 0) {
		return 0;
	}

	for (int i = 0; i < 3; i++) {
		struct gpio_v2_line_info lineInfo;
		if (offsets[i] >= chipInfo.lines) {
			return 0;
		}
		memset(&lineInfo, 0, sizeof(lineInfo));
		lineInfo.offset = offsets[i];
		if (ioctl(chipFd, GPIO_V2_GET_LINEINFO_IOCTL, &lineInfo) < 0) {
			return 0;
		}
		if (strcmp(lineInfo.name, names[i]) != 0) {
			return 0;
		}
	}

	return 1;
}

static void gpioWrite(int offset, int value)
{
	int index;
	struct gpio_v2_line_values values;

	switch (offset) {
	case CLOCK:
		index = 0;
		break;
	case LATCH:
		index = 1;
		break;
	case DATA:
		index = 2;
		break;
	default:
		return;
	}

	memset(&values, 0, sizeof(values));
	values.mask = 1ULL << index;
	if (value) {
		values.bits = 1ULL << index;
	}
	ioctl(gpioRequestFd, GPIO_V2_LINE_SET_VALUES_IOCTL, &values);
}

//#endif
