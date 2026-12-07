// Assigned member: Faith  |  Task: Audio - sound list, PUT YOUR SOUNDS HERE
#ifndef SOUND_LIST_H
#define SOUND_LIST_H

/* =====================================================================
   HOW TO ADD A SOUND
   1. Put your .mp3 file in the folder  assets/audio/
   2. Either name it exactly as written below,
      or change the name between the "quotes" to match your file.
   3. Run the game again. A missing file is simply silent (no crash).
   ===================================================================== */

/* ---- Background music (loops) -------------------------------------- */
#define SND_TITLE_MUSIC    "assets/audio/title_music.mp3"    /* title, character select, menu */
#define SND_GAME_MUSIC     "assets/audio/game_music.mp3"     /* carving and playing           */

/* ---- Sound effects ------------------------------------------------- */
#define SND_RUN            "assets/audio/run.mp3"            /* while the character is moving */
#define SND_LEVEL_COMPLETE "assets/audio/level_complete.mp3" /* exiting a level               */
#define SND_CAUGHT         "assets/audio/caught.mp3"         /* an orc catches you            */
#define SND_KEY            "assets/audio/key.mp3"            /* chest opens, key found        */
#define SND_DOOR           "assets/audio/door.mp3"           /* the exit door opens           */
#define SND_GAME_OVER      "assets/audio/game_over.mp3"      /* last heart lost               */

/* ---- Volume: 0.0 (silent) to 1.0 (full) ---------------------------- */
#define MUSIC_VOLUME 0.5f
#define SFX_VOLUME   0.8f

#endif
