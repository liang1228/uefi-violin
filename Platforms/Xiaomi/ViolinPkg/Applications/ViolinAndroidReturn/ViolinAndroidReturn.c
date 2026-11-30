/** @file
  Return from the violin boot menu to the stock Android slot.
  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Uefi.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/PcdLib.h>
#include <Library/UefiRuntimeServicesTableLib.h>

// XRING O1 SC_REG_USEC0. See MiCode ab_slot_bootable_ctrl.c and sys_ctrl_por_reg.h.
// BIT30 is the write-enable for BIT14. The value leaves slot A (BIT13) untouched.
#define XRING_SLOT_BOOTABLE_REG  0xE0009700U
#define XRING_SLOT_A_UNBOOTABLE  BIT13
#define XRING_SLOT_B_UNBOOTABLE  BIT14
#define XRING_WRITE_SLOT_B       BIT30

EFI_STATUS
EFIAPI
ViolinAndroidReturn (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  UINT32  Before;
  UINT32  After;

  if (FixedPcdGetBool (PcdViolinQemuTest)) {
    DEBUG ((DEBUG_INFO, "[ViolinAndroidReturn] QEMU has no XRING slot control\n"));
    return EFI_UNSUPPORTED;
  }

  Before = MmioRead32 (XRING_SLOT_BOOTABLE_REG);
  if ((Before & XRING_SLOT_A_UNBOOTABLE) != 0) {
    DEBUG ((DEBUG_ERROR, "[ViolinAndroidReturn] slot A is marked unbootable (reg=0x%08x)\n", Before));
    return EFI_ACCESS_DENIED;
  }

  MmioWrite32 (XRING_SLOT_BOOTABLE_REG, XRING_WRITE_SLOT_B | XRING_SLOT_B_UNBOOTABLE);
  After = MmioRead32 (XRING_SLOT_BOOTABLE_REG);
  if ((After & (XRING_SLOT_A_UNBOOTABLE | XRING_SLOT_B_UNBOOTABLE)) != XRING_SLOT_B_UNBOOTABLE) {
    DEBUG ((DEBUG_ERROR, "[ViolinAndroidReturn] slot register readback failed (before=0x%08x after=0x%08x)\n", Before, After));
    return EFI_DEVICE_ERROR;
  }

  DEBUG ((DEBUG_INFO, "[ViolinAndroidReturn] slot B disabled; resetting (before=0x%08x after=0x%08x)\n", Before, After));
  gRT->ResetSystem (EfiResetCold, EFI_SUCCESS, 0, NULL);
  return EFI_DEVICE_ERROR;
}
