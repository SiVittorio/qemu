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

#define UARTL0_ADDR 0x5500a000UL

#define RCC_ADDR 0x55012000UL
#define RCC_SIZE (32)

#define BIOS_ADDR 0x20000000UL
#define BIOS_START_ADDR (BIOS_ADDR + 0x200)
#define BIOS_SIZE (32 * 1024)

typedef struct {
    /*< private >*/
    SysBusDevice parent_obj;

    /*< public >*/
    RISCVHartArrayState harts;
} MagesState;

static void mages_init(MachineState *machine)
{
    RISCVHartArrayState *harts;
    char *filename;

    MagesState *s = g_new0(MagesState, 1);
    MemoryRegion *system_memory = get_system_memory();
    MemoryRegion *bios = g_new(MemoryRegion, 1);
    MemoryRegion *rcc = g_new(MemoryRegion, 1);

    harts = &s->harts;

    object_initialize_child(OBJECT(machine), "soc", harts,
                            TYPE_RISCV_HART_ARRAY);
    object_property_set_str(OBJECT(harts) ,"cpu-type",
                            machine->cpu_type, &error_abort);
    object_property_set_int(OBJECT(harts), "num-harts", 1,
                            &error_abort);
    object_property_set_uint(OBJECT(harts), "resetvec", BIOS_START_ADDR,
                            &error_abort);

    sysbus_realize(SYS_BUS_DEVICE(harts), &error_abort);

    memory_region_init_ram(rcc, NULL, "rcc", RCC_SIZE, &error_fatal);

    memory_region_init_ram(bios, NULL, "bios", BIOS_SIZE, &error_fatal);
//    memory_region_set_readonly(bios, true);

    memory_region_add_subregion(system_memory, RCC_ADDR, rcc);
    memory_region_add_subregion(system_memory, BIOS_ADDR, bios);

    filename = qemu_find_file(QEMU_FILE_TYPE_BIOS, machine->firmware);
    if (filename) {
        load_image_targphys(filename, BIOS_ADDR, BIOS_SIZE, NULL);
        g_free(filename);
    }

    serial_mm_init(system_memory, UARTL0_ADDR, 2, NULL,
        115200, serial_hd(0), DEVICE_NATIVE_ENDIAN);
}

static void mages_machine_init(MachineClass *mc)
{
    mc->desc = "MAGES Board";
    mc->init = mages_init;
    mc->max_cpus = 1;
    mc->default_cpu_type = TYPE_RISCV_CPU_BASE;
}

DEFINE_MACHINE("mages", mages_machine_init)
