#pragma once

#include <Windows.h>
#include <accctrl.h>
#include <aclapi.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#ifdef _MSC_VER
#pragma comment( lib, "user32.lib" )
#pragma comment( lib, "gdi32.lib" )
#pragma comment( lib, "winmm.lib" )
#endif

#include "color.h"
#include "math.h"
#include "quadtree.h"
#include "payloads.h"
#include "sub_payloads.h"
#include "destruction.h"
