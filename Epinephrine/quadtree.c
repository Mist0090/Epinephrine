#include "quadtree.h"

int BuildQuadtree( const PIXEL32 *buf, int width, int height, int minSize, int maxDepth, int threshold, QT_NODE *outNodes, int maxNodes )
{
	const int RANDOM_SPLIT_MASK = 3;
	const int CHILD_NODE_COUNT = 4;

	static QT_NODE stack[ QT_MAX_NODES ];

	int stack_top = 0;
	int leaf_count = 0;

	if( ( buf == NULL ) || ( outNodes == NULL ) || ( width <= 0 ) || ( height <= 0 ) || ( maxNodes <= 0 ) )
	{
		return 0;
	}

	stack[ stack_top ].x = 0;
	stack[ stack_top ].y = 0;
	stack[ stack_top ].w = width;
	stack[ stack_top ].h = height;
	stack[ stack_top ].depth = 0;
	stack[ stack_top ].isLeaf = FALSE;
	stack_top++;

	while( stack_top > 0 )
	{
		QT_NODE cur;
		int     can_split;

		stack_top--;
		cur = stack[ stack_top ];

		can_split = ( cur.w > minSize )
			&& ( cur.h > minSize )
			&& ( cur.depth < maxDepth )
			&& ( ( stack_top + CHILD_NODE_COUNT ) < QT_MAX_NODES );

		if( !can_split )
		{
			if( leaf_count < maxNodes )
			{
				cur.isLeaf = TRUE;
				outNodes[ leaf_count++ ] = cur;
			}
			continue;
		}

		int right_x = cur.x + cur.w - 1;
		int bottom_y = cur.y + cur.h - 1;

		PIXEL32 top_left = buf[ ( cur.y * width ) + cur.x ];
		PIXEL32 top_right = buf[ ( cur.y * width ) + right_x ];
		PIXEL32 bot_left = buf[ ( bottom_y * width ) + cur.x ];
		PIXEL32 bot_right = buf[ ( bottom_y * width ) + right_x ];

		int diff = abs( top_left.r - bot_right.r )
			+ abs( top_right.g - bot_left.g )
			+ abs( top_left.b - top_right.b );

		if( ( diff > threshold ) || ( ( Xorshift32( ) & RANDOM_SPLIT_MASK ) == 0 ) )
		{
			int half_w = cur.w / 2;
			int half_h = cur.h / 2;
			int rem_w = cur.w - half_w;
			int rem_h = cur.h - half_h;
			int next_depth = cur.depth + 1;

			stack[ stack_top ].x = cur.x;
			stack[ stack_top ].y = cur.y;
			stack[ stack_top ].w = half_w;
			stack[ stack_top ].h = half_h;
			stack[ stack_top ].depth = next_depth;
			stack[ stack_top ].isLeaf = FALSE;
			stack_top++;

			stack[ stack_top ].x = cur.x + half_w;
			stack[ stack_top ].y = cur.y;
			stack[ stack_top ].w = rem_w;
			stack[ stack_top ].h = half_h;
			stack[ stack_top ].depth = next_depth;
			stack[ stack_top ].isLeaf = FALSE;
			stack_top++;

			stack[ stack_top ].x = cur.x;
			stack[ stack_top ].y = cur.y + half_h;
			stack[ stack_top ].w = half_w;
			stack[ stack_top ].h = rem_h;
			stack[ stack_top ].depth = next_depth;
			stack[ stack_top ].isLeaf = FALSE;
			stack_top++;

			stack[ stack_top ].x = cur.x + half_w;
			stack[ stack_top ].y = cur.y + half_h;
			stack[ stack_top ].w = rem_w;
			stack[ stack_top ].h = rem_h;
			stack[ stack_top ].depth = next_depth;
			stack[ stack_top ].isLeaf = FALSE;
			stack_top++;
		}
		else
		{
			if( leaf_count < maxNodes )
			{
				cur.isLeaf = TRUE;
				outNodes[ leaf_count++ ] = cur;
			}
		}
	}

	return leaf_count;
}
