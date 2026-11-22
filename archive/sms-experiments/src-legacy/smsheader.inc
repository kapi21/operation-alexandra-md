; SEGA Master System ROM Header
; This file must be included to make the ROM bootable

.MEMORYMAP
SLOTSIZE $4000
SLOT 0 $0000
SLOT 1 $4000
SLOT 2 $8000
DEFAULTSLOT 2
.ENDME

.ROMBANKMAP
BANKSTOTAL 2
BANKSIZE $4000
BANKS 2
.ENDRO

.SDSCTAG 1.0,"Operation Alexandra","SMS Port of CPC game","4MHz"

.bank 0 slot 0
.org $0000

.section "SEGA_Header" force
    .db "TMR SEGA"
    .dw $0000  ; Reserved
    .dw $0000  ; Checksum (will be calculated)
    .db $00,$4C ; Product code and region (Export)
.ends
