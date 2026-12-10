#pragma once
#include "Epinephrine.h"

#define QT_MAX_NODES 8192

typedef struct tagQT_NODE {
	int  x;
	int  y;
	int  w;
	int  h;
	int  depth;
	BOOL isLeaf;
} QT_NODE, *PQT_NODE;

int BuildQuadtree(
	const PIXEL32 *buf,
	int            width,
	int            height,
	int            minSize,
	int            maxDepth,
	int            threshold,
	QT_NODE *outNodes,
	int            maxNodes
);
