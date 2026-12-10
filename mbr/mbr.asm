[BITS 16]
[ORG 0x7C00]

START:
	CLI
	XOR AX, AX
	MOV DS, AX
	MOV ES, AX
	MOV SS, AX
	MOV SP, 0x7C00
	STI

	MOV AX, 0x0013              ; video mode 13h
	INT 0x10

	IN AL, 0x61                 ; gate speaker on
	OR AL, 0x03
	OUT 0x61, AL

	MOV AX, 0xA000              ; vram segment
	MOV ES, AX

	XOR BP, BP                  ; frame tick

MAIN_LOOP:
	INC BP

	TEST BP, 3
	JNZ .SKIP_AUDIO
	MOV BX, BP
	SHR BX, 2
	AND BX, 7
	MOV AL, [NOTES + BX]
	MOV AH, AL
	MOV AL, 0xB6                ; PIT ch2 square wave
	OUT 0x43, AL
	MOV AL, AH
	OUT 0x42, AL
	OUT 0x42, AL
.SKIP_AUDIO:

	XOR DI, DI
	XOR DX, DX                  ; y
.ROW_LOOP:
	XOR CX, CX                  ; x
.COL_LOOP:
	MOV AX, CX
	ADD AX, BP
	XOR AX, DX

	MOV BX, DX
	SUB BX, BP
	ADD AX, BX

	SHR AX, 2
	AND AL, 0x3F
	ADD AL, 0x20                ; bright palette slice

	STOSB
	INC CX
	CMP CX, 320
	JL .COL_LOOP

	INC DX
	CMP DX, 200
	JL .ROW_LOOP

	MOV AH, 0x02                ; cursor (12, 14)
	XOR BH, BH
	MOV DX, 0x0C0E
	INT 0x10

	MOV SI, TITLE_STR
	MOV BX, BP
	AND BL, 0x0F
	ADD BL, 0x28
.PRINT_LOOP:
	LODSB
	TEST AL, AL
	JZ MAIN_LOOP
	MOV AH, 0x0E                ; BIOS teletype
	INT 0x10
	JMP .PRINT_LOOP

TITLE_STR DB "EPINEPHRINE", 0
NOTES     DB 0x24, 0x1E, 0x18, 0x12, 0x1E, 0x15, 0x10, 0x0C

TIMES 510 - ($ - $$) DB 0
DW 0xAA55
