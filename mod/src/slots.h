// slots.h -- the per-slot match model's names, for the match types' jobs (slots.c, lumberjack.c).
// New feature (Ultimate No Mercy) -- lumberjack, 2026-11-21 (the enums were slots.c's own, any32 2026-11-18).
#pragma once
enum { MS_EMPTY = 0, MS_COMPETITOR = 1, MS_EXTRA = 2 };          // a slot's role
enum { MS_LEGAL = 0, MS_WAITING = 1, MS_ELIMINATED = 2 };         // its state
// Extras' rules, the match type's choice: 0 ringside (a Lumberjack's: the referee never counts a pin on them, they never
// decide the match); 1 elimination (a pin of three on an extra puts him out; the match goes on).
enum { MS_RULE_RINGSIDE = 0, MS_RULE_ELIMINATION = 1 };
// What an extra does: the job is what he does, the role / side / state who he is in the match. MS_JOB_NONE: any32's free
// brawler (the computer's own choices); MS_JOB_LUMBERJACK: his post round the ring, the man out of the ring, never in it
// (lumberjack.c). MS_JOB_TEAM (survivor, 2026-11-26): not extras at all -- the men past two a side of an N-on-N tag match,
// COMPETITORS of the game's tag match, each on his team's side (teams.c; an id 0xFFFF asks for a slot kept empty).
enum { MS_JOB_NONE = 0, MS_JOB_LUMBERJACK = 1, MS_JOB_TEAM = 2 };
int match_slots_add(int n, const u16* ids, const u8* looks, int rule, int wait);
int match_slots_add_at(int base, int n, const u16* ids, const u8* looks, int rule, int wait, int job);
int match_slots_count(void);          // the slots in use this match (0: no extra slots)
int match_slots_competitors(void);    // the match type's own (slots 0 .. this - 1)
int match_slots_is_extra(int s);
int match_slots_steps(void);          // the match's steps so far (30 a second)
void lumberjack_setup(void); void lumberjack_cpu(s32 s); void lumberjack_step(void); void lumberjack_after(void);
void lumberjack_lead_in(void);        // (lumberjack2: every step of the match loop, the lead-in too -- the group walk-out)
void lumberjack_area_change(int ring); // (areaslots: the match moved to another area -- ring: a ring's world, 0-9)
int lumberjack_on_records(void);
// teams.c (survivor, 2026-11-26): N-on-N tag teams and the Survivor Series elimination over them
int teams_arm(int n, int elim, const u16* ids, const u8* looks); void teams_disarm(void); int teams_armed(void);
void teams_setup(int slots); void teams_area_change(void); void teams_cpu(s32 s); void teams_step(void); void teams_after(void);
void teams_cpu_pre(s32 s); int teams_live(void); int teams_on_records(void); int teams_hud(void);
void survivor_arm(int on); void survivor_menu_set(int size, int pick); int survivor_armed(void); int survivor_size(void);
int survivor_select_picks(void); void survivor_finalize_pre(void); void survivor_finalize_post(void); u32 survivor_caption(s32 id); int teams_elim_live(void); int teams_on_elim(s32 slot); int teams_qa_on(void); void teams_qa(u32 q);
