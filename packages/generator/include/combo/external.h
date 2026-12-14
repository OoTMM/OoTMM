#ifndef COMBO_EXTERNAL_H
#define COMBO_EXTERNAL_H

void External_Init(void);
void External_Read(u32 address, void* dst, u32 size);
const char* External_Status(void);

#endif
