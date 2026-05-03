/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Memory/romMapperGameReader.c,v $
**
** $Revision: 1.8 $
**
** $Date: 2008-03-30 18:38:44 $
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
* Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
**
******************************************************************************
*/
#include "romMapperMsxBus.h"
#include "MediaDb.h"
#include "SlotManager.h"
#include "DeviceManager.h"
#include "SaveState.h"
#include "IoPort.h"
#include "MsxBus.h"
#include "SCC.h"
#include "Board.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static FILE* f = NULL;

#define MSXBUS_CACHE_LINE_SIZE 64
#define MSXBUS_CACHE_LINES_PER_PAGE (0x2000 / MSXBUS_CACHE_LINE_SIZE)

typedef struct {
    int deviceHandle;
    MbHandle* msxBus;
    int slot;
    int sslot;
    int cartSlot;
//    SccType sccType;
    SccMode sccMode;
    SCC* scc;
	int sccEnable;
    UInt8* cache[4];
    UInt8 cacheValid[4][MSXBUS_CACHE_LINES_PER_PAGE];
    int cacheEnabled;
} RomMapperMsxBus;

static void invalidateCache(RomMapperMsxBus* rm)
{
    int i;
    for (i = 0; i < 4; i++) {
        memset(rm->cacheValid[i], 0, sizeof(rm->cacheValid[i]));
    }
}

static int isCacheableAddress(UInt16 address)
{
    if (address < 0x4000 || address > 0xbfff) {
        return 0;
    }

    /*
     * Physical cartridges are not just ROM arrays. Avoid common mapper and SCC
     * control windows so cache fill does not pre-read stateful hardware areas.
     */
    if ((address >= 0x5000 && address < 0x6000) ||
        (address >= 0x7000 && address < 0x8000) ||
        (address >= 0x9000 && address < 0xa000) ||
        (address >= 0xb000 && address < 0xc000)) {
        return 0;
    }

    return 1;
}

static void fillCacheLine(RomMapperMsxBus* rm, int page, int line)
{
    UInt16 base = 0x4000 + page * 0x2000 + line * MSXBUS_CACHE_LINE_SIZE;
    int i;

    if (rm->cache[page] == NULL) {
        rm->cache[page] = malloc(0x2000);
    }
    if (rm->cache[page] == NULL) {
        return;
    }

    for (i = 0; i < MSXBUS_CACHE_LINE_SIZE; i++) {
        rm->cache[page][line * MSXBUS_CACHE_LINE_SIZE + i] = msxBusRead(rm->msxBus, base + i);
    }
    rm->cacheValid[page][line] = 1;
}

static void saveState(RomMapperMsxBus* rm)
{
    SaveState* state = saveStateOpenForWrite("mapperMsxBus");
    saveStateClose(state);
}

static void loadState(RomMapperMsxBus* rm)
{
    SaveState* state = saveStateOpenForRead("mapperMsxBus");
    saveStateClose(state);
}


static void destroy(RomMapperMsxBus* rm)
{
    if (rm->msxBus != NULL) {
        msxBusDestroy(rm->msxBus);
        ioPortUnregisterUnused(rm->cartSlot);
        slotUnregister(rm->slot, rm->sslot, 0);
    }
    deviceManagerUnregister(rm->deviceHandle);

//    fclose(f);
    f = NULL;

    for (int i = 0; i < 4; i++) {
        free(rm->cache[i]);
    }

    free(rm);
}

static UInt8 readIo(RomMapperMsxBus* rm, UInt16 port)
{
	UInt8 value = msxBusReadIo(rm->msxBus, port);
//	printf("readIO:%02x,%02x\n", port, value);
    return value;
}

static void writeIo(RomMapperMsxBus* rm, UInt16 port, UInt8 value)
{
//	if (port >= 0x7c && port <= 0xa3)
//		printf("writeIO:%02x,%02x\n", port, value);
    invalidateCache(rm);
    msxBusWriteIo(rm->msxBus, port, value);
}

static UInt8 read(RomMapperMsxBus* rm, UInt16 address) 
{
#if 0
    if (rm->sccEnable  && ((address >= 0x9800 && address < 0xa000)) {
//		printf("rm->sccEnable = %d\n", rm->sccEnable);
        return sccRead(rm->scc, (UInt8)(address & 0xff));
    }
#endif	
    if (address > 0xbfff) {
        return 0xff;
    }
    if (rm->cacheEnabled && isCacheableAddress(address)) {
        int page = (address - 0x4000) >> 13;
        int line = (address & 0x1fff) / MSXBUS_CACHE_LINE_SIZE;
        if (page >= 0 && page < 4) {
            if (!rm->cacheValid[page][line]) {
                fillCacheLine(rm, page, line);
            }
            if (rm->cacheValid[page][line]) {
                return rm->cache[page][address & 0x1fff];
            }
        }
    }
    return msxBusRead(rm->msxBus, address);
}

static void write(RomMapperMsxBus* rm, UInt16 address, UInt8 value) 
{
#if 1	
	if (((address & 0x97ff) == 0x9000) && ((value & 0x3f) == 0x3f))
	{
		rm->sccEnable = 1;
	}
    else if (rm->sccEnable && (address >= 0x9800) && (address <= 0x98ff)) {
        sccWrite(rm->scc, address & 0xff, value);
    }
#endif
//	printf("mw:%04x-%02x\n", address, value);
    if (address >= 0x4000 && address <= 0xbfff) {
        invalidateCache(rm);
    }
	msxBusWrite(rm->msxBus, address, value);
}

static const int mon_ports[] = {}; // 0x7c, 0x7d, 0x7e, 0x7f, 0xa0, 0xa1, 0xa2, 0xa3, 0 };

int romMapperMsxBusCreate(int cartSlot, int slot, int sslot) 
{
    DeviceCallbacks callbacks = { destroy, NULL, saveState, loadState };
    RomMapperMsxBus* rm;
    int i;
	
    rm = malloc(sizeof(RomMapperMsxBus));

    rm->deviceHandle = deviceManagerRegister(ROM_MSXBUS, &callbacks, rm);

    rm->slot     	= slot;
    rm->sslot    	= sslot;
    rm->cartSlot 	= cartSlot;
	rm->scc         = sccCreate(boardGetMixer());
    rm->sccMode     = SCC_COMPATIBLE;
	rm->sccEnable	= 0;
    rm->cacheEnabled = getenv("MSXBUS_CACHE_DISABLE") == NULL;
    for (i = 0; i < 4; i++) {
        rm->cache[i] = NULL;
        memset(rm->cacheValid[i], 0, sizeof(rm->cacheValid[i]));
    }
    printf("MSXBUS cache %s\n", rm->cacheEnabled ? "enabled" : "disabled");
	
    rm->msxBus = msxBusCreate(cartSlot, slot);
	if (rm->msxBus)
		printf("MSXBus created. cartSlot=%d slot=%d sslot=%d\n", cartSlot, slot, sslot);

    //if (rm->msxBus != NULL && cartSlot == 0) {
    if (rm->msxBus != NULL && (cartSlot == 0 || cartSlot == 1)) {
//		for(i = 1; i < 255; i++)
//			ioPortRegisterUnused(i, readIo, writeIo, rm);
        slotRegister(slot, sslot, 0, 8, read, read, write, destroy, rm);
        for (i = 0; i < 8; i++) {   
            slotMapPage(rm->slot, rm->sslot, i, NULL, 0, 0);
        }
		printf("MSXBus created. cartSlot=%d slot=%d sslot=%d\n", cartSlot, slot, sslot);
		for(i = 0; mon_ports[i] > 0; i++)
			ioMonPortRegister(mon_ports[i], NULL, writeIo, rm);
    }

    return 1;
}
