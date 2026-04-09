/*
 * QEMU Erizo generic board
 *
 * Copyright (C) 2016, 2017, 2026 Antony Pavlov <antonynpavlov@gmail.com>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 */

#include "qemu/osdep.h"
#include "qemu/error-report.h"
#include "qapi/error.h"
#include "hw/core/boards.h"
#include "hw/core/loader.h"
#include "hw/core/sysbus.h"
#include "hw/char/serial-mm.h"
#include "target/riscv/cpu.h"
#include "hw/riscv/riscv_hart.h"

#include "qemu/datadir.h"
#include "system/system.h"


#define SRAM_ADDR 0x40000000LL
#define SRAM_SIZE (256 * 1024)

#define UART0_ADDR 0x90000000LL

#define BIOS_ADDR 0x00000000LL
#define BIOS_SIZE (256 * 1024)
#define BIOS_FILENAME "riscv_bios.bin"

typedef struct {
    /*< private >*/
    SysBusDevice parent_obj;

    /*< public >*/
    RISCVHartArrayState harts;
} ErizoState;

static void erizo_init(MachineState *machine)
{
    RISCVHartArrayState *harts;
    char *filename;

    ErizoState *s = g_new0(ErizoState, 1);
    MemoryRegion *system_memory = get_system_memory();
    MemoryRegion *bios = g_new(MemoryRegion, 1);
    MemoryRegion *sram = g_new(MemoryRegion, 1);

    harts = &s->harts;

    object_initialize_child(OBJECT(machine), "soc", harts,
                            TYPE_RISCV_HART_ARRAY);
    object_property_set_str(OBJECT(harts) ,"cpu-type",
                            machine->cpu_type, &error_abort);
    object_property_set_int(OBJECT(harts), "num-harts", 1,
                            &error_abort);
    object_property_set_uint(OBJECT(harts), "resetvec", BIOS_ADDR,
                            &error_abort);

    sysbus_realize(SYS_BUS_DEVICE(harts), &error_abort);

    memory_region_init_ram(sram, NULL, "sram", SRAM_SIZE, &error_fatal);
    memory_region_add_subregion(system_memory, SRAM_ADDR, sram);

    memory_region_init_ram(bios, NULL, "bios", BIOS_SIZE, &error_fatal);
    memory_region_set_readonly(bios, true);

    memory_region_add_subregion(system_memory, BIOS_ADDR, bios);

    filename = qemu_find_file(QEMU_FILE_TYPE_BIOS, machine->firmware);
    if (filename) {
        load_image_targphys(filename, BIOS_ADDR, BIOS_SIZE, NULL);
        g_free(filename);
    }

    serial_mm_init(system_memory, UART0_ADDR, 2, NULL,
        115200, serial_hd(0), DEVICE_NATIVE_ENDIAN);
}

static void erizo_machine_init(MachineClass *mc)
{
    mc->desc = "generic Erizo Board";
    mc->init = erizo_init;
    mc->max_cpus = 1;
    mc->default_cpu_type = TYPE_RISCV_CPU_BASE;
}

DEFINE_MACHINE("erizo", erizo_machine_init)
