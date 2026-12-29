#pragma once
#include "Epinephrine.h"

#define PI             3.14159265f
#define TWO_PI         ( PI * 2.0f )

#define SIN_TABLE_SIZE 4096
#define SIN_TABLE_MASK ( SIN_TABLE_SIZE - 1 )
#define RAD_TO_INDEX   ( ( float )SIN_TABLE_SIZE / TWO_PI )

extern __declspec(thread) uint32_t xor_seed;
extern float    sinTable[SIN_TABLE_SIZE];

void FastDCT1D(int* data);
void FastIDCT1D(int* data);
void SeedXorshift32(uint32_t seed);
void InitFastSin(void);

static __inline uint8_t ClampByte(int val)
{
	if (val < 0)
	{
		return 0;
	}
	if (val > 255)
	{
		return 255;
	}
	return (uint8_t)val;
}

static __inline float ClampFloat(float val, float minVal, float maxVal)
{
	if (val < minVal)
	{
		return minVal;
	}
	if (val > maxVal)
	{
		return maxVal;
	}
	return val;
}

static __inline uint32_t Xorshift32(void)
{
	uint32_t x = xor_seed;
	if (x == 0) {
		x = (uint32_t)__rdtsc() ^ GetTickCount() ^ GetCurrentThreadId();
		if (x == 0) x = 0x9E3779B9u;
	}
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	xor_seed = x;
	return x;
}

static __inline int Xorshift32Range(int minVal, int maxVal)
{
	uint32_t span = (uint32_t)maxVal - (uint32_t)minVal + 1;
	return minVal + (int)(Xorshift32() % span);
}

static __inline float FastSin(float rad)
{
	uint32_t idx = (uint32_t)((int)(rad * RAD_TO_INDEX)) & SIN_TABLE_MASK;
	return sinTable[idx];
}

static __inline float FastCos(float rad)
{
	uint32_t idx = (uint32_t)((int)(rad * RAD_TO_INDEX) + (SIN_TABLE_SIZE / 4)) & SIN_TABLE_MASK;
	return sinTable[idx];
}

static __inline float SineWave(float t, float freq, float sampleRate)
{
	return FastSin((TWO_PI * freq * t) / sampleRate);
}

static __inline float SquareWave(float t, float freq, float sampleRate)
{
	return (FastSin((TWO_PI * freq * t) / sampleRate) >= 0.0f) ? 1.0f : -1.0f;
}

static __inline float SawtoothWave(float t, float freq, float sampleRate)
{
	float phase = (t * freq) / sampleRate;
	return (2.0f * (phase - (float)((int)phase))) - 1.0f;
}

static __inline float TriangleWave(float t, float freq, float sampleRate)
{
	float saw = SawtoothWave(t, freq, sampleRate);
	return (2.0f * fabsf(saw)) - 1.0f;
}
