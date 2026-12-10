#pragma once
#include "Epinephrine.h"

#pragma region GDI
typedef void ( GDI_SHADER )( int w, int h, int i );
typedef void ( GDI_EFFECT )( int w, int h, int i );

extern GDI_EFFECT *GdiEffects[ ];
extern GDI_SHADER *GdiShaders[ ];

extern uint32_t EffectCount;
extern uint32_t ShaderCount;

extern int X;
extern int Y;
extern int Width;
extern int Height;
extern HDC hDeskDC;

void InitScreen( void );
void FreeScreen( void );
void ExecuteGDI( GDI_EFFECT *PreGdi, GDI_SHADER *GdiShader, GDI_EFFECT *PostGdi, DWORD sec );
void GdiShaderThread( GDI_SHADER *ppShader );
#pragma endregion

#pragma region AUDIO
typedef void ( AUDIO_FUNC )( int sampleRate, int sampleCount, short *samples );
typedef void ( AUDIO_DSP )( int sampleRate, int sampleCount, short *samples );

typedef struct tagAUDIO_SEQUENCE {
	int         sampleRate;
	int         sampleCount;
	AUDIO_FUNC *sequence;
	AUDIO_DSP *preOp;
	AUDIO_DSP *postOp;
} AUDIO_SEQUENCE;

extern const AUDIO_SEQUENCE AudioSequence[ ];
extern const int AUDIO_LENGTH;

void ExecuteAudio( AUDIO_SEQUENCE seq );
void AudioPayloadThread( void );
#pragma endregion
