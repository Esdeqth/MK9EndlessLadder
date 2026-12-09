#ifndef VISUAL_PLAN_H
#define VISUAL_PLAN_H
/* UI-only ten-cell window, actual fight numbers are zero-based here. */
#define VIEW_CELLS 10U
#define VIEW_CENTER 3U
#define VIEW_HISTORY 10U
static U32 view_pos(U32 wins){return wins<VIEW_CENTER?wins:VIEW_CENTER;}
static U32 view_start(U32 wins){return wins-view_pos(wins);}
static U32 live_slot(U32 wins){return wins<=6?wins:1+(wins-7)%6;}
static U32 boundary_wins(U32 wins){return wins+(6-live_slot(wins));}
/* 1 history, 2 live block, 3 prefetched block. No access to boss templates as rows. */
static U32 view_source(U32 wins,U32 fight,U32* index){
 if(fight<wins){*index=fight%VIEW_HISTORY;return 1;}
 U32 pos=live_slot(wins),tail=boundary_wins(wins);
 if(fight<=tail){*index=pos+fight-wins;return 2;}
 if(fight<=tail+6){*index=fight-tail-1;return 3;}
 return 0;
}
/* GetBackgroundImageName is called only for current and previous UI rows.
   The previous row is absent before the first fight. */
static int visual_arena_row(U32 wins,U32 index){
 U32 pos=view_pos(wins);
 return index==pos||(pos>0&&index==pos-1);
}
#endif
