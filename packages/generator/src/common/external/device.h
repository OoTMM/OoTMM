#ifndef COMBO_EXTERNAL_DEVICE_H
#define COMBO_EXTERNAL_DEVICE_H

#include "pack.h"

void Pack_Lock(void);
void Pack_Unlock(void);
void Pack_Poll(int sleep);
void Pack_Begin(void);
int Pack_StartWorker(const uint32_t* index, int disk);
int Pack_TimedOut(void);
uint32_t Pack_RegRead(uint32_t address);
void Pack_RegWrite(uint32_t address, uint32_t value);
int Pack_Dma(uint8_t* dst, uint32_t address, uint32_t size);
int Pack_DrivePresent(void);
int Pack_ReadDisk(PackBuffer* buf);
int Pack_ReadDiskBlock(const PackBlock* block, uint8_t* data);
int Pack_ReadCard(PackBuffer* buf, const uint8_t* descriptor);

#endif
