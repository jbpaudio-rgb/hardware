// Entre FatFS et la carte microSD : on passe droit par le pilote SDMMC de libDaisy.
#include "ff.h"
#include "diskio.h"
#include "ff_gen_drv.h"
extern const Diskio_drvTypeDef SD_Driver;
DSTATUS disk_initialize(BYTE d) { return SD_Driver.disk_initialize(d); }
DSTATUS disk_status(BYTE d) { return SD_Driver.disk_status(d); }
DRESULT disk_read(BYTE d, BYTE *b, DWORD s, UINT n) { return SD_Driver.disk_read(d, b, s, n); }
DRESULT disk_write(BYTE d, const BYTE *b, DWORD s, UINT n) { return SD_Driver.disk_write(d, b, s, n); }
DRESULT disk_ioctl(BYTE d, BYTE c, void *b) { return SD_Driver.disk_ioctl(d, c, b); }
