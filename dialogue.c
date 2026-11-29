#include "dialogue.h"
#include "raylib.h"
#include <string.h>
#include <ctype.h>
#include "common.h"

// Everything in this file is private (static) except the public functions
// declared in dialogue.h: dialogueSetup, dialogueUpdate, dialogueDraw, dialogueUnload.

#define DIALOGUE_FONT_SIZE 20
#define DIALOGUE_WRAP_WIDTH 660

// ARR SIZES (backgrounds use BG_COUNT and characters use CHAR_COUNT from the enums below)
#define MUSIC_ARR 6

// Volumes (0.0 = silent, 1.0 = full). Change the music number and the
// sound effects automatically stay 20% quieter than it.
#define DIALOGUE_MUSIC_VOLUME 1.0f
#define DIALOGUE_SFX_VOLUME (DIALOGUE_MUSIC_VOLUME * 0.8f)

// The talking beeps are quieter than the story sound effects so they don't
// drown out the music. Raise or lower the 0.6 to taste.
#define DIALOGUE_BLIP_VOLUME (DIALOGUE_SFX_VOLUME * 0.6f)

// Folder that holds the sound effect files. If your folder is spelled
// differently, this is the only place to change it.
#define DIALOGUE_SFX_DIR "assets/SFX/"

// The beep that plays while a line is typing. One short sound file, pitched
// differently for each speaker (see dialogueGetSpeakerPitch).
#define DIALOGUE_BLIP_PATH DIALOGUE_SFX_DIR "BEEP.wav"
#define DIALOGUE_BLIP_EVERY 2 // play a beep on every 2nd typed letter

// Dialogue box layout. Everything is calculated from the box's top edge,
// so the whole block moves together if you change DIALOGUE_BOX_Y.
#define DIALOGUE_BOX_X 50
#define DIALOGUE_BOX_Y 520
#define DIALOGUE_BOX_W 700
#define DIALOGUE_BOX_H 120
#define DIALOGUE_NAME_W 200
#define DIALOGUE_NAME_H 35

// Character layout. Renye always stands on the LEFT, everyone else on the RIGHT.
// The character who is talking is full size and full brightness; the other one
// shrinks and darkens. Everyone is dimmed during narration.
#define DIALOGUE_CHAR_MARGIN 15.0f  // gap between a character and the screen edge
#define DIALOGUE_DIM_SCALE 0.88f    // size of a character who is NOT talking (1.0 = full size)
#define DIALOGUE_DIM_BRIGHTNESS 120 // brightness of a character who is NOT talking (0 to 255)
#define DIALOGUE_FOCUS_SPEED 8.0f   // how fast they grow/shrink and brighten/darken

typedef enum
{
    SPEAKER_NONE, // narration / SFX, no name box
    SPEAKER_RENYE,
    SPEAKER_YOUNG_RENYE,
    SPEAKER_GENE, // THE DOCTOR
    SPEAKER_MOTHER,
    SPEAKER_MOTHER_VOICE,
    SPEAKER_FATHER,
    SPEAKER_SISTER,
    SPEAKER_VOICE // the unknown whisper in Room 404
} DialogueSpeaker;

// BG_COUNT must stay LAST: it is the size of the background array.
// BLACK_OUT has no image on purpose: nothing is drawn, so the black clear
// color from main.c shows through.
typedef enum
{
    BG_NONE = -1,
    HOSPITAL_ROOM = 0,
    G1_1, // G1
    G1_2,
    G1_3,
    G2_1, // G2
    G2_2,
    G2_3,
    G2_4,
    G3_1, // G3
    G3_2,
    G3_3,
    G3_4,
    G3_5,
    GLASSES,
    BAG,
    JOURNAL,
    LAPTOP,
    NECKLACE,
    FIGHT, // FIGHT
    MEMORY,
    END_WAY,
    ALLEY_W_TRUCK, // ALLEY
    TRUCK,
    ALLEY_NO_TRUCK,
    END,
    BLACK_OUT,
    BG_COUNT
} bg_Texture;

// Every sprite a script line can show. CHAR_COUNT must stay LAST: it is the
// size of the character array.
//   LEFT SIDE  (always Renye):
//     CHAR_RENYE_BASE ........ RENYE.png: hospital scenes and calm Room 404 lines
//     CHAR_404_RENYE_* ....... Renye while he is INSIDE Room 404
//     CHAR_RENYE_* ........... Renye in the FLASHBACKS (the memories)
//   RIGHT SIDE (everyone else):
//     CHAR_MOTHER_GHOST ...... the ghost-like mother who appears inside Room 404
//     CHAR_MOTHER2_* ......... mother AFTER the accident (bloodied and bruised)
//     CHAR_MOTHER_* .......... mother BEFORE the accident (clean and healthy)
//     CHAR_GENE / CHAR_FATHER / CHAR_SISTER
typedef enum
{
    CHAR_NONE = -1, // nobody on this side
    CHAR_RENYE_BASE = 0,
    CHAR_404_RENYE_DETERMINED,
    CHAR_404_RENYE_CRYING,
    CHAR_404_RENYE_TEARY,
    CHAR_404_RENYE_TEARY_DETERMINED,
    CHAR_404_RENYE_SCARED,
    CHAR_404_RENYE_SHOCK,
    CHAR_404_RENYE_FROWN,
    CHAR_404_RENYE_CONFUSED,
    CHAR_RENYE_ANXIOUS,
    CHAR_RENYE_SHOUT,
    CHAR_RENYE_TEARY,
    CHAR_RENYE_LOOKING_DOWN,
    CHAR_MOTHER_GHOST,
    CHAR_MOTHER2_SAD,
    CHAR_MOTHER2_TEARY_SMILE,
    CHAR_MOTHER2_TALKING,
    CHAR_MOTHER_WORRIED,
    CHAR_MOTHER_SMILING,
    CHAR_MOTHER_DISSAPOINTED,
    CHAR_MOTHER_ANGRY,
    CHAR_GENE,
    CHAR_FATHER,
    CHAR_SISTER,
    CHAR_COUNT
} char_Texture;

// Only the songs that are loaded right now. Add the others (game music,
// resolution) here later, and bump MUSIC_ARR to match.
typedef enum
{
    MUSIC_NONE = -1, // nothing playing / "leave the current song alone"
    HOSPITAL_ROOM_MUSIC = 0,
    ROOM_404_MUSIC,
    FSCENE,
    ALLEY,
    MEMORY1,
    RESOLUTION
} MusicIndex;

// Sound effects. NONE must stay first (value 0): a script line that doesn't
// mention a sound automatically gets 0 = no sound.
// SFX_COUNT must stay LAST: it is the size of the sound array.
typedef enum
{
    NONE,
    WHISPER_SLOW_1,
    WHISPER_SLOW_2,
    WHISPER_FEMALE,
    RUMBLE,
    RING,
    FOOTSTEP,
    DOOR1,
    DOOR2,
    CREEPY_LAUGH,
    CLOCK,
    CAR_SCREECH,
    BIRDS,
    MONITOR,
    SIRENS,
    TRUCK_HORN,
    SLAM,
    SFX_COUNT
} sfxIndex;

typedef struct
{
    DialogueSpeaker speaker;
    const char *text;
    bg_Texture bgIndex;
    char_Texture leftChar;  // Renye (any version), or CHAR_NONE
    char_Texture rightChar; // everyone else, or CHAR_NONE
    float leftOffsetY;      // nudge Renye up (negative) or down (positive)
    float rightOffsetY;     // nudge the right character up (negative) or down (positive)
    sfxIndex SFX;           // optional: leave it off the end of a line for "no sound"
} DialogueLine;

// ---------------------------------------------------------------------------
// TEXTURES (loaded once, freed by dialogueUnload)
// ---------------------------------------------------------------------------
static Texture2D dialogueBackground[BG_COUNT];
static Texture2D dialogueCharacters[CHAR_COUNT];
static bool dialogueTexturesLoaded = false;

// Loads one image and logs an error if the file can't be found.
static Texture2D dialogueLoadTexture(const char *path)
{
    Texture2D tex = LoadTexture(path);

    if (tex.id == 0)
    {
        TraceLog(LOG_ERROR, "DIALOGUE: FAILED TO LOAD IMAGE: %s", path);
    }

    return tex;
}

static void dialogueLoadTextures(void)
{
    if (dialogueTexturesLoaded)
        return;

    dialogueBackground[G1_1] = dialogueLoadTexture("assets/bg/G1/G1 SHOT1.png"); // G1
    dialogueBackground[G1_2] = dialogueLoadTexture("assets/bg/G1/G1 SHOT2.png");
    dialogueBackground[G1_3] = dialogueLoadTexture("assets/bg/G1/G1 SHOT3.png");
    dialogueBackground[HOSPITAL_ROOM] = dialogueLoadTexture("assets/bg/G1/HOSPITAL_ROOM.png");

    dialogueBackground[G2_1] = dialogueLoadTexture("assets/bg/G2/G2 SHOT1.png"); // G2
    dialogueBackground[G2_2] = dialogueLoadTexture("assets/bg/G2/G2 SHOT2.png");
    dialogueBackground[G2_3] = dialogueLoadTexture("assets/bg/G2/G2 SHOT3.png");
    dialogueBackground[G2_4] = dialogueLoadTexture("assets/bg/G2/G2 SHOT4.png");

    dialogueBackground[G3_1] = dialogueLoadTexture("assets/bg/G3/G3 SHOT1.png"); // G3
    dialogueBackground[G3_2] = dialogueLoadTexture("assets/bg/G3/G3 SHOT2.png");
    dialogueBackground[G3_3] = dialogueLoadTexture("assets/bg/G3/G3 SHOT3.png");
    dialogueBackground[G3_4] = dialogueLoadTexture("assets/bg/G3/G3 SHOT4.png");
    dialogueBackground[G3_5] = dialogueLoadTexture("assets/bg/G3/G3 SHOT5.png");

    dialogueBackground[GLASSES] = dialogueLoadTexture("assets/bg/G3/GLASSES.png");
    dialogueBackground[BAG] = dialogueLoadTexture("assets/bg/G3/BAG.png");
    dialogueBackground[JOURNAL] = dialogueLoadTexture("assets/bg/G3/JOURNAL.png");
    dialogueBackground[LAPTOP] = dialogueLoadTexture("assets/bg/G3/LAPTOP.png");
    dialogueBackground[NECKLACE] = dialogueLoadTexture("assets/bg/G3/NECKLACE.png");

    dialogueBackground[FIGHT] = dialogueLoadTexture("assets/bg/FIGHT/FIGHT SHOT1.png"); // FIGHT

    dialogueBackground[ALLEY_W_TRUCK] = dialogueLoadTexture("assets/bg/ALLEY/ALLEY W TRUCK.png"); // ALLEY
    dialogueBackground[TRUCK] = dialogueLoadTexture("assets/bg/ALLEY/TRUCK CLOSE.png");
    dialogueBackground[ALLEY_NO_TRUCK] = dialogueLoadTexture("assets/bg/ALLEY/ALLEY NO TRUCK.png");
    dialogueBackground[MEMORY] = dialogueLoadTexture("assets/bg/ALLEY/MEMORY.png");
    dialogueBackground[END_WAY] = dialogueLoadTexture("assets/bg/ALLEY/END WAY.png");

    dialogueBackground[END] = dialogueLoadTexture("assets/bg/END/HOSPITAL_ROOM - END.png"); // END

    // Renye
    dialogueCharacters[CHAR_RENYE_BASE] = dialogueLoadTexture("assets/characters/RENYE.png");
    dialogueCharacters[CHAR_404_RENYE_DETERMINED] = dialogueLoadTexture("assets/characters/RENYE404_DETERMINED.png");
    dialogueCharacters[CHAR_404_RENYE_CRYING] = dialogueLoadTexture("assets/characters/RENYE404_CRY.png");
    dialogueCharacters[CHAR_404_RENYE_TEARY] = dialogueLoadTexture("assets/characters/RENYE404_TEARY.png");
    dialogueCharacters[CHAR_404_RENYE_TEARY_DETERMINED] = dialogueLoadTexture("assets/characters/RENYE404_TEARY_DETERMINED.png");
    dialogueCharacters[CHAR_404_RENYE_SCARED] = dialogueLoadTexture("assets/characters/RENYE404_SCARED.png");
    dialogueCharacters[CHAR_404_RENYE_SHOCK] = dialogueLoadTexture("assets/characters/RENYE404_SHOCK.png");
    dialogueCharacters[CHAR_404_RENYE_FROWN] = dialogueLoadTexture("assets/characters/RENYE404_SAD.png");
    dialogueCharacters[CHAR_404_RENYE_CONFUSED] = dialogueLoadTexture("assets/characters/RENYE404_CONFUSED.png");

    dialogueCharacters[CHAR_RENYE_ANXIOUS] = dialogueLoadTexture("assets/characters/RENYE_ANXIOUS.png");
    dialogueCharacters[CHAR_RENYE_SHOUT] = dialogueLoadTexture("assets/characters/RENYE_TEARY_SHOUT.png");
    dialogueCharacters[CHAR_RENYE_TEARY] = dialogueLoadTexture("assets/characters/RENYE_TEARY.png");
    dialogueCharacters[CHAR_RENYE_LOOKING_DOWN] = dialogueLoadTexture("assets/characters/RENYE_TEARY_LOOKING).png");

    // Mother
    dialogueCharacters[CHAR_MOTHER_GHOST] = dialogueLoadTexture("assets/characters/MAMA_RENYE.png");
    dialogueCharacters[CHAR_MOTHER2_SAD] = dialogueLoadTexture("assets/characters/MAMA2_SAD.png");
    dialogueCharacters[CHAR_MOTHER2_TEARY_SMILE] = dialogueLoadTexture("assets/characters/MAMA2_TEARY_SMILE.png");
    dialogueCharacters[CHAR_MOTHER2_TALKING] = dialogueLoadTexture("assets/characters/MAMA2_TALKING.png");

    dialogueCharacters[CHAR_MOTHER_WORRIED] = dialogueLoadTexture("assets/characters/MAMA_WORRIED.png");
    dialogueCharacters[CHAR_MOTHER_SMILING] = dialogueLoadTexture("assets/characters/MAMA_SMILING.png");
    dialogueCharacters[CHAR_MOTHER_DISSAPOINTED] = dialogueLoadTexture("assets/characters/MAMA_DISSAPOINTED.png");
    dialogueCharacters[CHAR_MOTHER_ANGRY] = dialogueLoadTexture("assets/characters/MAMA_ANGRY.png");

    // Everyone else
    dialogueCharacters[CHAR_GENE] = dialogueLoadTexture("assets/characters/DOC_GENE.png");
    dialogueCharacters[CHAR_FATHER] = dialogueLoadTexture("assets/characters/PAPA_S.png");
    dialogueCharacters[CHAR_SISTER] = dialogueLoadTexture("assets/characters/BUNSO_S.png");

    dialogueTexturesLoaded = true;
}

static void dialogueUnloadTextures(void)
{
    if (!dialogueTexturesLoaded)
        return;

    for (int i = 0; i < BG_COUNT; i++)
    {
        if (dialogueBackground[i].id != 0)
        {
            UnloadTexture(dialogueBackground[i]);
            dialogueBackground[i] = (Texture2D){0};
        }
    }

    for (int i = 0; i < CHAR_COUNT; i++)
    {
        if (dialogueCharacters[i].id != 0)
        {
            UnloadTexture(dialogueCharacters[i]);
            dialogueCharacters[i] = (Texture2D){0};
        }
    }

    dialogueTexturesLoaded = false;
}

// ---------------------------------------------------------------------------
// MUSIC (loaded once, freed by dialogueUnload)
// main.c must call InitAudioDevice() before dialogueSetup(), and
// CloseAudioDevice() after dialogueUnload().
// ---------------------------------------------------------------------------
static Music dialogueMusic[MUSIC_ARR];
static bool dialogueMusicLoaded = false;
static MusicIndex currentMusic = MUSIC_NONE; // which song is playing right now

// Loads one song, sets its volume, and logs an error if the file can't be found.
static Music dialogueLoadMusicFile(const char *path)
{
    Music music = LoadMusicStream(path);

    if (music.stream.buffer == NULL)
    {
        TraceLog(LOG_ERROR, "DIALOGUE: FAILED TO LOAD MUSIC: %s", path);
    }
    else
    {
        SetMusicVolume(music, DIALOGUE_MUSIC_VOLUME);
    }

    return music;
}

static void dialogueLoadMusic(void)
{
    if (dialogueMusicLoaded)
        return;

    dialogueMusic[HOSPITAL_ROOM_MUSIC] = dialogueLoadMusicFile("assets/music/HOSPITAL.mp3");
    dialogueMusic[ROOM_404_MUSIC] = dialogueLoadMusicFile("assets/music/ROOM_404.mp3");
    dialogueMusic[FSCENE] = dialogueLoadMusicFile("assets/music/FIGHT.mp3");
    dialogueMusic[ALLEY] = dialogueLoadMusicFile("assets/music/ALLEY.mp3");
    dialogueMusic[MEMORY1] = dialogueLoadMusicFile("assets/music/DOORWAY.mp3");
    dialogueMusic[RESOLUTION] = dialogueLoadMusicFile("assets/music/RESOLUTION.mp3");

    dialogueMusicLoaded = true;
}

// Which song belongs to this background?
//   hospital backgrounds (HOSPITAL_ROOM, END) -> hospital song
//   black screen / no background              -> MUSIC_NONE, meaning "keep whatever is playing"
//                                                (so BLACK_OUT in the middle of a scene doesn't cut the music)
//   every other background (all of Room 404
//   and its memories)                         -> Room 404 song
static MusicIndex dialogueMusicForBackground(bg_Texture bg)
{
    switch (bg)
    {
    case HOSPITAL_ROOM:
        return HOSPITAL_ROOM_MUSIC;
    case BG_NONE:
    case BLACK_OUT:
        return MUSIC_NONE;
    case ALLEY_NO_TRUCK:
    case TRUCK:
    case ALLEY_W_TRUCK:
        return ALLEY;
    case FIGHT:
    case END_WAY:
        return MEMORY1;
    case END:
        return RESOLUTION;
    default:
        return ROOM_404_MUSIC;
    }
}

// Called whenever a new line becomes the current one.
// Only does something if the song needs to CHANGE, so a song that is already
// playing never restarts from the top.
static void dialogueSwitchMusicForLine(const DialogueLine *line)
{
    MusicIndex wanted = dialogueMusicForBackground(line->bgIndex);

    if (wanted == MUSIC_NONE || wanted == currentMusic)
        return;

    if (dialogueMusic[wanted].stream.buffer == NULL)
        return; // that file failed to load, so stay quiet instead of crashing

    if (currentMusic != MUSIC_NONE)
        StopMusicStream(dialogueMusic[currentMusic]);

    PlayMusicStream(dialogueMusic[wanted]);
    currentMusic = wanted;
}

static void dialogueStopMusic(void)
{
    if (currentMusic != MUSIC_NONE)
    {
        StopMusicStream(dialogueMusic[currentMusic]);
        currentMusic = MUSIC_NONE;
    }
}

static void dialogueUnloadMusic(void)
{
    if (!dialogueMusicLoaded)
        return;

    dialogueStopMusic();

    for (int i = 0; i < MUSIC_ARR; i++)
    {
        if (dialogueMusic[i].stream.buffer != NULL)
        {
            UnloadMusicStream(dialogueMusic[i]);
            dialogueMusic[i] = (Music){0};
        }
    }

    dialogueMusicLoaded = false;
}

// ---------------------------------------------------------------------------
// SOUND EFFECTS (loaded once, freed by dialogueUnload)
// A sound effect is tied to ONE script line (the SFX field at the end of the
// line). It plays once when that line appears, never loops, and is cut off
// the moment the next line appears.
// ---------------------------------------------------------------------------
static Sound dialogueSfx[SFX_COUNT]; // slot 0 (NONE) stays empty on purpose
static bool dialogueSfxLoaded = false;
static sfxIndex currentSfx = NONE; // which effect is playing right now

// Loads one sound, sets its volume, and logs an error if the file can't be found.
static Sound dialogueLoadSoundFile(const char *path, float volume)
{
    Sound sound = LoadSound(path);

    if (sound.frameCount == 0)
    {
        TraceLog(LOG_ERROR, "DIALOGUE: FAILED TO LOAD SOUND: %s", path);
    }
    else
    {
        SetSoundVolume(sound, volume);
    }

    return sound;
}

static void dialogueSfxLoad(void)
{
    if (dialogueSfxLoaded)
        return;

    dialogueSfx[WHISPER_SLOW_1] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "WHISPER SLOW 1.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[WHISPER_SLOW_2] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "WHISPER SLOW 2.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[WHISPER_FEMALE] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "FEMALE WHISPER (MANY).wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[RUMBLE] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "RUMBLE.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[RING] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "RING.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[FOOTSTEP] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "FOOTSTEP.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[DOOR1] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "DOOR 1.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[DOOR2] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "DOOR 2.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[CREEPY_LAUGH] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "CREEPY LAUGH.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[CLOCK] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "CLOCK TICKING.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[CAR_SCREECH] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "CAR SCREECH.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[BIRDS] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "BIRDS.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[MONITOR] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "MONITOR.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[TRUCK_HORN] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "TRUCK HORN.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[SIRENS] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "SIREN.wav", DIALOGUE_SFX_VOLUME);
    dialogueSfx[SLAM] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "SLAM.wav", DIALOGUE_SFX_VOLUME);

    dialogueSfxLoaded = true;
}

// Cuts off whatever effect is currently playing (if any).
static void dialogueStopSfx(void)
{
    if (currentSfx != NONE)
    {
        StopSound(dialogueSfx[currentSfx]);
        currentSfx = NONE;
    }
}

// Called whenever a new line becomes the current one (same two places as the
// music switch). First it cuts the previous line's effect, then it plays this
// line's effect once, if it has one.
static void dialoguePlaySfxForLine(const DialogueLine *line)
{
    dialogueStopSfx();

    if (line->SFX == NONE)
        return;

    if (dialogueSfx[line->SFX].frameCount == 0)
        return; // that file failed to load, so stay quiet instead of crashing

    PlaySound(dialogueSfx[line->SFX]); // plays once, does not loop
    currentSfx = line->SFX;
}

static void dialogueUnloadSfx(void)
{
    if (!dialogueSfxLoaded)
        return;

    dialogueStopSfx();

    for (int i = 0; i < SFX_COUNT; i++)
    {
        if (dialogueSfx[i].frameCount > 0)
        {
            UnloadSound(dialogueSfx[i]);
            dialogueSfx[i] = (Sound){0};
        }
    }

    dialogueSfxLoaded = false;
}

// ---------------------------------------------------------------------------
// TALKING BEEPS (loaded once, freed by dialogueUnload)
// While a line is typing, a short beep plays every few letters, pitched
// differently for each speaker. It stops the moment the player skips ahead
// (the line is shown instantly) or moves to the next line.
// Narration (SPEAKER_NONE) makes no beeps.
// ---------------------------------------------------------------------------
static Sound dialogueBlip;
static bool dialogueBlipLoaded = false;
static int dialogueBlipCounter = 0; // counts typed letters so we beep every Nth one

static void dialogueBlipLoad(void)
{
    if (dialogueBlipLoaded)
        return;

    dialogueBlip = dialogueLoadSoundFile(DIALOGUE_BLIP_PATH, DIALOGUE_BLIP_VOLUME);
    dialogueBlipLoaded = true;
}

// The pitch of each speaker's beep. 1.0 is the original sound, higher is
// squeakier, lower is deeper. 0.0 means "no beep" (narration).
static float dialogueGetSpeakerPitch(DialogueSpeaker s)
{
    switch (s)
    {
    case SPEAKER_RENYE:
        return 1.00f;
    case SPEAKER_YOUNG_RENYE:
        return 1.30f;
    case SPEAKER_GENE:
        return 0.80f;
    case SPEAKER_MOTHER:
        return 1.15f;
    case SPEAKER_MOTHER_VOICE:
        return 0.95f;
    case SPEAKER_FATHER:
        return 0.65f;
    case SPEAKER_SISTER:
        return 1.50f;
    case SPEAKER_VOICE:
        return 0.55f;
    default:
        return 0.0f;
    }
}

static void dialoguePlayBlip(DialogueSpeaker speaker)
{
    float pitch = dialogueGetSpeakerPitch(speaker);

    if (pitch <= 0.0f)
        return; // narration is silent

    if (dialogueBlip.frameCount == 0)
        return; // the file failed to load, so stay quiet instead of crashing

    SetSoundPitch(dialogueBlip, pitch);
    PlaySound(dialogueBlip);
}

static void dialogueStopBlip(void)
{
    if (dialogueBlipLoaded && dialogueBlip.frameCount > 0)
        StopSound(dialogueBlip);
}

static void dialogueUnloadBlip(void)
{
    if (!dialogueBlipLoaded)
        return;

    dialogueStopBlip();

    if (dialogueBlip.frameCount > 0)
    {
        UnloadSound(dialogueBlip);
        dialogueBlip = (Sound){0};
    }

    dialogueBlipLoaded = false;
}

// ---------------------------------------------------------------------------
// CHARACTERS (left = Renye, right = everyone else)
// "Focus" goes from 0.0 (dimmed: smaller and darker) to 1.0 (talking: full size
// and full brightness). It glides toward its target every frame so characters
// smoothly grow and shrink when the speaker changes.
// ---------------------------------------------------------------------------
typedef enum
{
    SIDE_NONE,
    SIDE_LEFT,
    SIDE_RIGHT
} DialogueSide;

static float dialogueLeftFocus = 0.0f;
static float dialogueRightFocus = 0.0f;

// Which side of the screen does this speaker stand on?
// Narration and the unknown whisper belong to nobody, so everyone dims.
static DialogueSide dialogueSpeakerSide(DialogueSpeaker s)
{
    switch (s)
    {
    case SPEAKER_RENYE:
    case SPEAKER_YOUNG_RENYE:
        return SIDE_LEFT;
    case SPEAKER_GENE:
    case SPEAKER_MOTHER:
    case SPEAKER_MOTHER_VOICE:
    case SPEAKER_FATHER:
    case SPEAKER_SISTER:
        return SIDE_RIGHT;
    default:
        return SIDE_NONE;
    }
}

// Moves cur toward target by at most step.
static float dialogueApproach(float cur, float target, float step)
{
    if (cur < target)
    {
        cur += step;
        return (cur > target) ? target : cur;
    }

    cur -= step;
    return (cur < target) ? target : cur;
}

// Works out who should be lit for the current line. With snap = true the
// values jump straight to their targets (used when a chunk starts).
static void dialogueUpdateFocus(const DialogueLine *line, float dt, bool snap)
{
    DialogueSide side = dialogueSpeakerSide(line->speaker);
    float targetLeft = (side == SIDE_LEFT) ? 1.0f : 0.0f;
    float targetRight = (side == SIDE_RIGHT) ? 1.0f : 0.0f;

    if (snap)
    {
        dialogueLeftFocus = targetLeft;
        dialogueRightFocus = targetRight;
        return;
    }

    float step = DIALOGUE_FOCUS_SPEED * dt;
    dialogueLeftFocus = dialogueApproach(dialogueLeftFocus, targetLeft, step);
    dialogueRightFocus = dialogueApproach(dialogueRightFocus, targetRight, step);
}

// Draws one character. The feet stay on the bottom edge of the screen, so
// shrinking a character makes them shrink toward the floor, not float away.
static void dialogueDrawCharacter(char_Texture which, bool rightSide, float focus, float offsetY, int screenW, int screenH)
{
    if (which == CHAR_NONE || dialogueCharacters[which].id == 0)
        return;

    Texture2D tex = dialogueCharacters[which];

    float scale = DIALOGUE_DIM_SCALE + (1.0f - DIALOGUE_DIM_SCALE) * focus;
    unsigned char shade = (unsigned char)(DIALOGUE_DIM_BRIGHTNESS + (255 - DIALOGUE_DIM_BRIGHTNESS) * focus);
    Color tint = {shade, shade, shade, 255};

    float drawW = (float)tex.width * scale;
    float drawH = (float)tex.height * scale;
    float x = rightSide ? ((float)screenW - DIALOGUE_CHAR_MARGIN - drawW) : DIALOGUE_CHAR_MARGIN;
    float y = (float)screenH - drawH + offsetY;

    Rectangle src = {0.0f, 0.0f, (float)tex.width, (float)tex.height};

    Rectangle dst = {x, y, drawW, drawH};

    DrawTexturePro(tex, src, dst, (Vector2){0.0f, 0.0f}, 0.0f, tint);
}

// Turns a speaker enum into the text shown in the name box
static const char *dialogueGetSpeakerName(DialogueSpeaker s)
{
    switch (s)
    {
    case SPEAKER_RENYE:
        return "Renye";
    case SPEAKER_YOUNG_RENYE:
        return "Young Renye";
    case SPEAKER_GENE:
        return "Doctor Gene";
    case SPEAKER_MOTHER:
        return "Mother";
    case SPEAKER_MOTHER_VOICE:
        return "Mother's Voice";
    case SPEAKER_FATHER:
        return "Father";
    case SPEAKER_SISTER:
        return "Sister";
    case SPEAKER_VOICE:
        return "Voice";
    default:
        return "";
    }
}

// ---------------------------------------------------------------------------
// SCRIPTS
// Each line:
//   {speaker, text, background, leftChar, rightChar, leftOffsetY, rightOffsetY}
// To play a sound effect on a line, add its name as one more item at the end:
//   {..., CHAR_NONE, CHAR_NONE, 0.0f, 0.0f, CAR_SCREECH},
// Lines without it play no sound.
// A comment at the end of a line (// G1 SHOT2) marks where a NEW background
// starts; the lines after it keep that background until the next comment.
// Renye is always on the left; everyone else is on the right.
// Raylib's default font only has plain ASCII, so em dashes are "--"
// and ellipses are "...".
// ---------------------------------------------------------------------------
static const DialogueLine dialogueScript1[] = {
    {SPEAKER_NONE, "A faint heart monitor. Distant, muffled voices.", HOSPITAL_ROOM, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f, MONITOR}, // HOSPITAL
    {SPEAKER_RENYE, "Urgh... w-where... am I?", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f, MONITOR},
    {SPEAKER_RENYE, "...Wait. Who am I?", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f, MONITOR},
    {SPEAKER_NONE, "He slowly opens his eyes. The fluorescent lights above him blur together.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "A hospital...? Why am I in a hospital?", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "Sudden ringing in his ears.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f, RING},
    {SPEAKER_RENYE, "Ah! My head...!", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, -12.0f, 0.0f},
    {SPEAKER_NONE, "Renye clutches his head as fragments of unfamiliar sounds echo in his mind. A distant horn. Screeching tires. A blinding flash of white.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f, TRUCK_HORN},
    {SPEAKER_RENYE, "Stop...! What was that...?", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, -8.0f, 0.0f, SIRENS},
    {SPEAKER_NONE, "The sounds abruptly disappear.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Mom...?", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Why was that the first thing that came to mind?", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I... I have a mom, don't I?", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "A door opens. Footsteps approach his bedside.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f, DOOR2},
    {SPEAKER_GENE, "Ah, you're finally awake. Please, take it easy. Don't try to move around just yet.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_GENE, 0.0f, 0.0f},
    {SPEAKER_GENE, "My name is Doctor Gene. You've been through a rather serious incident, and I'm sure you have plenty of questions.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_GENE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "An incident? What happened to me? Who am I?!", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_GENE, 0.0f, 0.0f},
    {SPEAKER_GENE, "Your name is Renye Gray. You're eighteen years old, and you've been experiencing amnesia following the incident.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_GENE, 0.0f, 0.0f},
    {SPEAKER_GENE, "I understand that this is frightening. Right now, your memories may be confused, incomplete, or difficult to access. We need to give you time to recover.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_GENE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Renye... Gray...", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_GENE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...That doesn't sound familiar at all.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_GENE, 0.0f, 0.0f},
    {SPEAKER_GENE, "Please don't force yourself to remember everything at once. Rest for now. Your father and sister will be visiting you later.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_GENE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "My... father? My sister?", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_GENE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...I have a family?", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_GENE, 0.0f, 0.0f},
    {SPEAKER_GENE, "Yes, Renye. And they are worried about you.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_GENE, 0.0f, 0.0f},
    {SPEAKER_NONE, "Doctor Gene gives him a reassuring nod before leaving the room.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_GENE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "A family...", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Then why can't I remember any of them?", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Mom. Why is it only you that comes to mind?", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "A few minutes later.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "Heart monitor fading into a low, distorted ringing.", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f, MONITOR},
    {SPEAKER_RENYE, "I should probably get some sleep...", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Everything feels so heavy...", HOSPITAL_ROOM, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "His eyes slowly close.", BLACK_OUT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "A distant truck horn. Tires screeching against the road.", BLACK_OUT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f, CAR_SCREECH},
    {SPEAKER_RENYE, "Huh...?", BLACK_OUT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f, RING},
    {SPEAKER_NONE, "All goes to black", BLACK_OUT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "WHAT--?!", BLACK_OUT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "Silence.", BLACK_OUT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...", BLACK_OUT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "That... wasn't a normal dream.", BLACK_OUT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "Renye opens his eyes. The hospital bed is gone. He is now standing in a dimly lit room, surrounded by unfamiliar furniture and walls that seem to stretch into darkness.", G1_1, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f}, // G1 SHOT1
    {SPEAKER_RENYE, "Wait... where am I?!", G1_1, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f, WHISPER_SLOW_1},
    {SPEAKER_RENYE, "This isn't my hospital room!", G1_1, CHAR_404_RENYE_SCARED, CHAR_NONE, 0.0f, 0.0f, CREEPY_LAUGH},
    {SPEAKER_RENYE, "Hello?! Is anybody there?!", G1_1, CHAR_404_RENYE_SCARED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "His voice echoes unnaturally through the empty room.", G1_1, CHAR_404_RENYE_SCARED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Okay... okay. Calm down, Renye. Panicking isn't going to help.", G1_1, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Although, I don't even know if that name belongs to me.", G1_1, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "A faint, distorted whisper from somewhere in the room.", G1_1, CHAR_404_RENYE_SCARED, CHAR_NONE, 0.0f, 0.0f, WHISPER_SLOW_2},
    {SPEAKER_VOICE, "...Renye...", G1_1, CHAR_404_RENYE_SCARED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Who's there?! Wh-what? A table...", G1_2, CHAR_404_RENYE_SCARED, CHAR_NONE, 0.0f, 0.0f}, // G1 SHOT2
    {SPEAKER_NONE, "Silence. He notices a torn photograph lying on a nearby table.", G1_2, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Hm? What's this?", G1_2, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "A torn photograph...?", G1_3, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f}, // G1 SHOT3
    {SPEAKER_NONE, "He picks it up. some of the image shows a younger Renye standing beside a woman, both smiling at the camera. A computer is visible in the background.", G1_3, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Is that me?", G1_3, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And this woman... is she my mom?", G1_3, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He stares at the torn photograph for a moment.", G1_3, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Unless... something happened between us?", G1_3, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Why does hearing those words hurt so much?", G1_3, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks toward a locked door at the end of the room.", G1_3, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Whatever this place is, that photograph must mean something.", G1_3, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And if I want answers, I guess I'll have to start here.", G1_3, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Looks like I need to fix this whole image to see it fully...", G1_3, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Right. One step at a time.", G1_3, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    // end of chunk -> main.c launches: Transition to GAME 1 -- BROKEN MEMORY.
};

static const DialogueLine dialogueScript1AfterGame1[] = {
    {SPEAKER_NONE, "The photograph has been restored. The image becomes clearer, revealing Renye proudly holding a small computer project beside his mother.", G2_1, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f}, // G2 SHOT1
    {SPEAKER_RENYE, "So... that's really me.", G2_1, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And I'm holding some kind of computer?", G2_1, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Heh. Was I some sort of tech geek?", G2_1, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He studies his younger self. His smile slowly fades as another faint memory surfaces.", G2_1, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_MOTHER_VOICE, "You're capable of so much more, Renye. Why settle for this?", G2_1, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Huh?", G2_1, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Why does that sound familiar?", G2_1, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "A low rumble passes through the room.", G2_1, CHAR_404_RENYE_SCARED, CHAR_NONE, 0.0f, 0.0f, RUMBLE},
    {SPEAKER_RENYE, "Okay. I'm officially starting to hate this place.", G2_1, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "A door opens...", G2_2, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f, DOOR1},                      // G2 SHOT2
    {SPEAKER_NONE, "A long hallway is seen outside of the door.", G2_3, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f}, // G2 SHOT3
    {SPEAKER_RENYE, "Now I really really hate this place!", G2_3, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I guess theres only one way forward.", G2_3, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "woah...", G2_4, CHAR_404_RENYE_SHOCK, CHAR_NONE, 0.0f, 0.0f}, // G2 SHOT 4
    {SPEAKER_RENYE, "First a broken photograph, then weird torn painting now a giant one!?", G2_4, CHAR_404_RENYE_SHOCK, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "What is this place, some kind of creepy art gallery?", G2_4, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He cautiously approaches the painting.", G2_4, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Wait.", G2_4, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Wait this looks familiar...", G2_4, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Looks like I'll have to find hidden items in this painting...", G2_4, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Alright then, lets do this. This place is starting to make me feel weird.", G2_4, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    // end of chunk -> main.c launches: Transition to GAME 2 -- FRAGMENTS OF A FORGOTTEN LIFE.
};

static const DialogueLine dialogueScript2[] = {
    {SPEAKER_NONE, "The painting shifts, revealing a hidden section of the room containing several personal belongings.", G3_1, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f}, // G3 SHOT1
    {SPEAKER_RENYE, "Whoa... there's a whole bunch of stuff back here.", G3_2, CHAR_404_RENYE_SHOCK, CHAR_NONE, 0.0f, 0.0f},                                             // G3 SHOT2
    {SPEAKER_NONE, "He approaches a familiar-looking bag.", G3_2, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "This bag...", BAG, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f}, // BAG
    {SPEAKER_RENYE, "I know this bag.", BAG, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I used to carry my laptop and my Arduino kits in here, didn't I?", BAG, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks to the side and finds a worn journal.", JOURNAL, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f}, // JOURNAL
    {SPEAKER_RENYE, "And this journal... I used to write down my projects and the things I wanted to build.", JOURNAL, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He flips through the pages. Most of the writing is blurred, but sketches of circuits and code remain visible.", JOURNAL, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Heh. Even my handwriting looks familiar.", JOURNAL, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Although, judging by these diagrams, I must've spent way too much time staring at code.", JOURNAL, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He finds an old laptop.", LAPTOP, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f}, // LAPTOP
    {SPEAKER_RENYE, "Oh, there's my laptop!", LAPTOP, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks at the screen. The screen flickers, displaying lines of corrupted code.", LAPTOP, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Ugh... error messages.", LAPTOP, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Somehow, even without remembering my life, looking at those makes me want to fix them.", LAPTOP, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "That's... strange.", LAPTOP, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He notices a pair of glasses on the floor.", GLASSES, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f}, // GLASSES
    {SPEAKER_RENYE, "And these are mine, too?", GLASSES, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Why do I recognize all this stuff, but not the life I lived with it?", GLASSES, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "Finally, he notices a small necklace with a flower-shaped pendant.", NECKLACE, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f}, // NECKLACE
    {SPEAKER_RENYE, "Hm? What's this?", NECKLACE, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "A flower pendant...", NECKLACE, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He holds it in his palm. For a brief moment, he hears a soft, indistinct laugh.", NECKLACE, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f, CREEPY_LAUGH},
    {SPEAKER_RENYE, "...Someone was wearing this.", NECKLACE, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I think...", NECKLACE, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "The sound vanishes.", NECKLACE, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Wait. Why can I remember these little things?", NECKLACE, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I can't even remember my own family, yet I recognize a bag, a journal, and a bunch of old gadgets.", NECKLACE, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "It's almost like my memories are... corrupted data.", NECKLACE, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He pauses, looking at the necklace.", NECKLACE, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But why does this one feel different?", NECKLACE, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Everything else reminds me of who I might've been.", NECKLACE, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "This... feels like someone I'm missing.", NECKLACE, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "A brick from the wall suddenly shifts.", G3_3, CHAR_404_RENYE_SHOCK, CHAR_NONE, 0.0f, 0.0f}, // G3 SHOT3
    {SPEAKER_RENYE, "Huh? Whats that?", G3_3, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He examines the wall and discovers a weird brick in the wall. Removing it reveals a hidden room containing four picture frames and an empty space.", G3_4, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f}, // G3 SHOT4
    {SPEAKER_RENYE, "Seriously? is this another hidden room?", G3_4, CHAR_404_RENYE_FROWN, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He enters the room, where 4 paintings lies.", G3_5, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f}, // G3 SHOT5
    {SPEAKER_RENYE, "Okay, this place is definitely trying to tell me something.", G3_5, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He examines the four pictures. Their contents are too faded to make out clearly.", G3_5, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Four pictures... OH! like the 4 pics one word game!", G3_5, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "So looks like I have to determine the word these 4 pictures are telling me.", G3_5, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    // end of chunk -> main.c launches: Transition to GAME 3 -- THE LAST CONVERSATION.
};

static const DialogueLine dialogueScript3[] = {
    {SPEAKER_NONE, "The four pictures become fragments of a memory. The surroundings slowly transform into a familiar family home.", BLACK_OUT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f}, // BLACK
    {SPEAKER_NONE, "A clock ticking. Distant household sounds.", BLACK_OUT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f, CLOCK},
    {SPEAKER_RENYE, "What's happening...?", FIGHT, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f}, // FIGHT SHOT1
    {SPEAKER_RENYE, "This place...", FIGHT, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I've seen it before, haven't I?", FIGHT, CHAR_404_RENYE_CONFUSED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "Renye appears, standing across from his mother in the living room. The scene plays like a memory he is watching from outside his own body.", FIGHT, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_SMILING, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Mom... can we talk for a minute?", FIGHT, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_SMILING, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Of course, sweetheart. Is something wrong?", FIGHT, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "...It's about the competitions. And the projects. And everything you've been asking me to do.", FIGHT, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "What about them? You know how important these opportunities are for your future.", FIGHT, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "I know, Mom. I know you're proud of me, and I appreciate everything you've done.", FIGHT, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "But lately, it feels like nothing I do is ever enough.", FIGHT, CHAR_RENYE_LOOKING_DOWN, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "What do you mean? You've accomplished so much already!", FIGHT, CHAR_RENYE_LOOKING_DOWN, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Exactly! And every time I accomplish something, you immediately start talking about the next competition, the next project, the next achievement!", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "I can't even enjoy what I've done before you start expecting something greater from me!", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Renye, I'm only pushing you because I know what you're capable of. You have a gift that not everyone gets.", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "But it's MY gift, Mom!", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_DISSAPOINTED, -10.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Programming used to be something I loved doing. I used to build things because I wanted to see if I could make them work!", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Now, every time I sit in front of my computer, all I can think about is whether you're going to be disappointed in me if I fail!", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "That's not fair. Everything I've done has been for your future!", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "And what about my present?!", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_DISSAPOINTED, -10.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "What about what I want NOW?!", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_DISSAPOINTED, -12.0f, 0.0f},
    {SPEAKER_NONE, "His mother falls silent for a moment, visibly struggling to respond.", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Do you have any idea how much I've sacrificed to give you these opportunities?", FIGHT, CHAR_RENYE_LOOKING_DOWN, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "I never asked you to turn my entire life into a competition!", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "I just want to enjoy what I love without feeling like I owe you something every single time I succeed!", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "So all those opportunities I've given you mean nothing?", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_ANGRY, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "That's not what I'm saying!", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_ANGRY, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Then what ARE you saying, Renye?!", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_ANGRY, 0.0f, -10.0f},
    {SPEAKER_YOUNG_RENYE, "I'm saying that I'm tired!", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_ANGRY, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "I'm tired of having to prove that I'm good enough for you!", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_ANGRY, 0.0f, 0.0f},
    {SPEAKER_NONE, "Silence. His mother stares at him, hurt and anger building in her expression.", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_ANGRY, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "...After everything I've done for you, this is what you think of me?", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Mom, please. That's not what I--", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Maybe I've been wrong about you.", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_NONE, "A pause. Her voice grows colder.", FIGHT, CHAR_RENYE_LOOKING_DOWN, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Maybe I've expected too much from someone who doesn't even appreciate what he has.", FIGHT, CHAR_RENYE_LOOKING_DOWN, CHAR_MOTHER_ANGRY, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "...", FIGHT, CHAR_RENYE_LOOKING_DOWN, CHAR_MOTHER_ANGRY, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "I thought you were different, Renye. I thought you understood what it meant to have a future.", FIGHT, CHAR_RENYE_LOOKING_DOWN, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Please stop...", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Sometimes, I wonder if you even want to become anything at all!", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_ANGRY, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Mom...", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_ANGRY, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "I WISH YOU WERE A DIFFERENT SON!", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_ANGRY, 0.0f, -14.0f},
    {SPEAKER_NONE, "Silence.", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_ANGRY, 0.0f, 0.0f},
    {SPEAKER_NONE, "The words hang in the air. His mother immediately realizes what she has said.", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "...Renye, I...", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "I didn't mean--", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "...You know what?", FIGHT, CHAR_RENYE_LOOKING_DOWN, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "I can't do this anymore.", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Renye, wait. Please, let me explain--", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "No!", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_WORRIED, -10.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "You've said enough!", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_WORRIED, -10.0f, 0.0f},
    {SPEAKER_NONE, "He turns toward the door, tears forming in his eyes.", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Renye! Don't leave like this!", FIGHT, CHAR_RENYE_TEARY, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Just leave me alone!", FIGHT, CHAR_RENYE_SHOUT, CHAR_MOTHER_WORRIED, -10.0f, 0.0f},
    {SPEAKER_NONE, "He storms out. The front door slams shut.", FIGHT, CHAR_NONE, CHAR_MOTHER_WORRIED, 0.0f, 0.0f, SLAM},
    {SPEAKER_NONE, "His mother stands motionless, staring at the door.", FIGHT, CHAR_NONE, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "...Oh, Renye.", FIGHT, CHAR_NONE, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "What have I done?", FIGHT, CHAR_NONE, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_NONE, "She reaches for her flower pendant, her hands trembling.", FIGHT, CHAR_NONE, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "I didn't mean any of that...", FIGHT, CHAR_NONE, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_NONE, "She looks toward the door, then rushes after him.", FIGHT, CHAR_NONE, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_NONE, "The memory begins to distort. The ticking clock becomes louder, faster, almost unbearable.", FIGHT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "No...", G3_5, CHAR_404_RENYE_SCARED, CHAR_NONE, 0.0f, 0.0f}, // G3 SHOT5
    {SPEAKER_RENYE, "Wait. I remember this...", G3_5, CHAR_404_RENYE_SHOCK, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I was angry. I was so angry that I didn't even look where I was going...", BLACK_OUT, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f}, // BLACK
    {SPEAKER_NONE, "Footsteps running. Traffic grows louder.", BLACK_OUT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "That road...", ALLEY_W_TRUCK, CHAR_404_RENYE_SCARED, CHAR_NONE, 0.0f, 0.0f}, // ALLEY W TRUCK
    {SPEAKER_RENYE, "THE TRUCK!", ALLEY_W_TRUCK, CHAR_404_RENYE_SHOCK, CHAR_NONE, -14.0f, 0.0f},
    {SPEAKER_NONE, "A blinding white flash consumes the screen.", ALLEY_W_TRUCK, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "Silence.", BLACK_OUT, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f}, // BLACK
};

static const DialogueLine dialogueScript4[] = {
    {SPEAKER_NONE, "Renye stands in darkness. The reconstructed memory is frozen at the moment he steps into the road.", BLACK_OUT, CHAR_404_RENYE_SHOCK, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...No.", BLACK_OUT, CHAR_404_RENYE_SHOCK, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "No, no, no...", BLACK_OUT, CHAR_404_RENYE_SCARED, CHAR_NONE, 0.0f, 0.0f},                                     // BLACK
    {SPEAKER_RENYE, "I remember now. I ran away from home, and I...", ALLEY_W_TRUCK, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f}, // ALLEY W TRUCK
    {SPEAKER_NONE, "He clutches his head. Fragments of the accident begin playing around him.", ALLEY_W_TRUCK, CHAR_404_RENYE_SCARED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "A truck horn. Screeching tires. A desperate shout.", ALLEY_W_TRUCK, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f, TRUCK_HORN},
    {SPEAKER_MOTHER_VOICE, "RENYE!", TRUCK, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f, CAR_SCREECH}, // TRUCK
    {SPEAKER_RENYE, "...Mom?", TRUCK, CHAR_404_RENYE_SHOCK, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "The memory continues. His mother, who had chased after him, sees the truck approaching and rushes toward him.", TRUCK, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_NONE, "Running footsteps. A sudden impact.", TRUCK, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f, FOOTSTEP},
    {SPEAKER_NONE, "The scene slows as she pushes Renye out of the truck's path.", TRUCK, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_WORRIED, 0.0f, 0.0f, TRUCK_HORN},
    {SPEAKER_NONE, "Renye falls onto the roadside. His mother collapses nearby.", TRUCK, CHAR_RENYE_LOOKING_DOWN, CHAR_MOTHER2_SAD, 0.0f, 8.0f},
    {SPEAKER_YOUNG_RENYE, "M-Mom...?", ALLEY_NO_TRUCK, CHAR_RENYE_ANXIOUS, CHAR_MOTHER2_SAD, 0.0f, 0.0f}, // ALLEY NO TRUCK
    {SPEAKER_NONE, "He crawls toward her, terrified and confused.", ALLEY_NO_TRUCK, CHAR_RENYE_ANXIOUS, CHAR_MOTHER2_SAD, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Mom! Mom, please!", ALLEY_NO_TRUCK, CHAR_RENYE_SHOUT, CHAR_MOTHER2_SAD, -10.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Get up! Please, get up!", ALLEY_NO_TRUCK, CHAR_RENYE_SHOUT, CHAR_MOTHER2_SAD, -10.0f, 0.0f},
    {SPEAKER_NONE, "His mother struggles to open her eyes. She reaches weakly toward him.", ALLEY_NO_TRUCK, CHAR_RENYE_TEARY, CHAR_MOTHER2_SAD, 0.0f, 6.0f},
    {SPEAKER_MOTHER, "...Renye...", ALLEY_NO_TRUCK, CHAR_RENYE_TEARY, CHAR_MOTHER2_TALKING, 0.0f, 6.0f},
    {SPEAKER_YOUNG_RENYE, "I'm here! I'm right here!", ALLEY_NO_TRUCK, CHAR_RENYE_TEARY, CHAR_MOTHER2_TALKING, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Please, someone help her! PLEASE!", ALLEY_NO_TRUCK, CHAR_RENYE_SHOUT, CHAR_MOTHER2_SAD, -12.0f, 0.0f},
    {SPEAKER_NONE, "Her hand touches his cheek.", ALLEY_NO_TRUCK, CHAR_RENYE_TEARY, CHAR_MOTHER2_SAD, 0.0f, 6.0f},
    {SPEAKER_MOTHER, "...My boy...", ALLEY_NO_TRUCK, CHAR_RENYE_TEARY, CHAR_MOTHER2_TEARY_SMILE, 0.0f, 6.0f},
    {SPEAKER_NONE, "She struggles to speak, her voice barely audible.", ALLEY_NO_TRUCK, CHAR_RENYE_TEARY, CHAR_MOTHER2_SAD, 0.0f, 8.0f},
    {SPEAKER_MOTHER, "I'm... so sorry...", ALLEY_NO_TRUCK, CHAR_RENYE_TEARY, CHAR_MOTHER2_TALKING, 0.0f, 8.0f},
    {SPEAKER_MOTHER, "I should've listened...", ALLEY_NO_TRUCK, CHAR_RENYE_TEARY, CHAR_MOTHER2_TALKING, 0.0f, 8.0f},
    {SPEAKER_YOUNG_RENYE, "Mom...? What are you talking about?", ALLEY_NO_TRUCK, CHAR_RENYE_ANXIOUS, CHAR_MOTHER2_SAD, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Please, don't leave me...", ALLEY_NO_TRUCK, CHAR_RENYE_TEARY, CHAR_MOTHER2_SAD, 0.0f, 0.0f},
    {SPEAKER_NONE, "She looks at him one last time.", ALLEY_NO_TRUCK, CHAR_RENYE_TEARY, CHAR_MOTHER2_TEARY_SMILE, 0.0f, 8.0f},
    {SPEAKER_MOTHER, "I love you, Renye...", ALLEY_NO_TRUCK, CHAR_RENYE_TEARY, CHAR_MOTHER2_TEARY_SMILE, 0.0f, 8.0f},
    {SPEAKER_NONE, "Her hand falls still.", ALLEY_NO_TRUCK, CHAR_RENYE_LOOKING_DOWN, CHAR_MOTHER2_SAD, 0.0f, 10.0f, SIRENS},
    {SPEAKER_NONE, "The world fades into a muffled ringing. Emergency sirens approach in the distance.", ALLEY_NO_TRUCK, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f, RING},
    {SPEAKER_NONE, "The memory shatters.", ALLEY_NO_TRUCK, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "Renye falls to his knees in Room 404.", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 10.0f, 0.0f}, // G3 SHOT5
    {SPEAKER_RENYE, "...No...", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 10.0f, 0.0f},
    {SPEAKER_RENYE, "...No, that can't be true.", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 10.0f, 0.0f},
    {SPEAKER_RENYE, "She... she saved me?", G3_5, CHAR_404_RENYE_SHOCK, CHAR_NONE, 10.0f, 0.0f},
    {SPEAKER_NONE, "He stares at his trembling hands.", G3_5, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "All this time, I thought I was looking for her...", G3_5, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And she was...", G3_5, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "His voice breaks.", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "She died saving me.", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "Silence.", G3_5, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Because I ran away.", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Because I was angry.", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Because I couldn't even stay long enough to hear her out...", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He covers his face as tears begin to fall.", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "If I hadn't left...", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "If I had just stayed...", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Maybe she would still be here.", G3_5, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "The room trembles. The walls begin to crack, and the pictures fall from their frames.", G3_5, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "WHY?!", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, -14.0f, 0.0f},
    {SPEAKER_RENYE, "Why did you have to follow me?!", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, -10.0f, 0.0f},
    {SPEAKER_RENYE, "You didn't have to do that!", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, -10.0f, 0.0f},
    {SPEAKER_NONE, "He slams his fist against the floor.", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 6.0f, 0.0f},
    {SPEAKER_RENYE, "You were the one who kept pushing me! You were the one who made me feel like I was never enough!", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And now...", G3_5, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "His voice fades.", G3_5, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Now I can't even tell you how much I hated those words.", G3_5, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks up, tears streaming down his face.", G3_5, CHAR_404_RENYE_TEARY, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But I never wanted you to die...", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I never wanted this to be the last thing between us.", G3_5, CHAR_404_RENYE_CRYING, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "A faint light appears in the darkness. His mother's voice echoes softly.", G3_5, CHAR_404_RENYE_TEARY, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_MOTHER_VOICE, "Renye...", G3_5, CHAR_404_RENYE_TEARY, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks around.", G3_5, CHAR_404_RENYE_TEARY, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Mom?", G3_5, CHAR_404_RENYE_TEARY, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_NONE, "A final memory appears: his mother sitting beside him as a child, helping him with a small programming project. She smiles as he excitedly shows her what he has created.", MEMORY, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_SMILING, 0.0f, 0.0f}, // MEMORY
    {SPEAKER_MOTHER, "Look at you! You made all of this yourself?", MEMORY, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_SMILING, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Yep! I wanted to see if I could make it work!", MEMORY, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_SMILING, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "That's wonderful, sweetheart.", MEMORY, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_SMILING, 0.0f, 0.0f},
    {SPEAKER_NONE, "The memory shifts. Her smile fades as she looks at the project.", MEMORY, CHAR_RENYE_ANXIOUS, CHAR_MOTHER_WORRIED, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Imagine what else you could accomplish if you worked even harder.", MEMORY, CHAR_RENYE_LOOKING_DOWN, CHAR_MOTHER_DISSAPOINTED, 0.0f, 0.0f},
    {SPEAKER_NONE, "The memory dissolves.", G3_5, CHAR_404_RENYE_TEARY, CHAR_MOTHER_GHOST, 0.0f, 0.0f}, // G3 SHOT5
    {SPEAKER_RENYE, "...Even back then.", G3_5, CHAR_404_RENYE_TEARY, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_RENYE, "You were proud of me...", G3_5, CHAR_404_RENYE_TEARY, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But somewhere along the way, being proud of me turned into expecting more from me.", G3_5, CHAR_404_RENYE_FROWN, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_NONE, "He takes a shaky breath.", G3_5, CHAR_404_RENYE_TEARY, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I wish you had listened to me, Mom.", G3_5, CHAR_404_RENYE_TEARY, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I wish I had stayed long enough to tell you that I still loved you...", G3_5, CHAR_404_RENYE_TEARY, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_NONE, "He lowers his head.", G3_5, CHAR_404_RENYE_TEARY, CHAR_MOTHER_GHOST, 6.0f, 0.0f},
    {SPEAKER_RENYE, "...I don't know if I can ever stop hurting.", G3_5, CHAR_404_RENYE_TEARY, CHAR_MOTHER_GHOST, 6.0f, 0.0f},
    {SPEAKER_RENYE, "But I don't want my last memory of you to be that argument.", G3_5, CHAR_404_RENYE_TEARY_DETERMINED, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_NONE, "The flower pendant glows softly in his palm.", G3_5, CHAR_404_RENYE_TEARY_DETERMINED, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_RENYE, "You made mistakes, Mom.", G3_5, CHAR_404_RENYE_TEARY_DETERMINED, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And so did I.", G3_5, CHAR_404_RENYE_TEARY_DETERMINED, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But I know you loved me.", G3_5, CHAR_404_RENYE_TEARY_DETERMINED, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...And I loved you, too.", G3_5, CHAR_404_RENYE_TEARY_DETERMINED, CHAR_MOTHER_GHOST, 0.0f, 0.0f},
    {SPEAKER_NONE, "The room grows quiet. The cracks in the walls begin to close, and a doorway appears at the far end.", END_WAY, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f}, // END WAY
    {SPEAKER_RENYE, "...I think I understand now.", END_WAY, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He stands and walks toward the doorway.", END_WAY, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I can't change what happened.", END_WAY, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But I can remember you for more than the things we said when we were angry.", END_WAY, CHAR_404_RENYE_DETERMINED, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He steps through the doorway.", END_WAY, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
};

static const DialogueLine dialogueScript5[] = {
    {SPEAKER_NONE, "A steady heart monitor. Morning birds outside the window.", END, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f}, // HOSPITAL END
    {SPEAKER_NONE, "Renye slowly opens his eyes. He is back in the hospital bed.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Where...", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks around. The familiar hospital room comes into focus.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...I'm back.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He touches his face, realizing that his cheeks are wet.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Was that all a dream?", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks at his hand. The flower pendant rests in his palm.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...No.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "It was real.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "The door opens. His father and sister rush to his bedside.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_SISTER, "Renye?!", END, CHAR_RENYE_BASE, CHAR_SISTER, 0.0f, -8.0f},
    {SPEAKER_SISTER, "Oh my God, you're awake!", END, CHAR_RENYE_BASE, CHAR_SISTER, 0.0f, -8.0f},
    {SPEAKER_NONE, "She hugs him carefully, trying not to disturb his injuries.", END, CHAR_RENYE_BASE, CHAR_SISTER, 0.0f, 0.0f},
    {SPEAKER_FATHER, "Son...", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_NONE, "His father pauses, struggling to find the right words.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_FATHER, "We were so worried about you.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Dad.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_NONE, "His father freezes at the familiar word.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_FATHER, "You... you remember me?", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Some things are still blurry.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But I remember you. And I remember my sister.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_NONE, "His sister wipes her tears.", END, CHAR_RENYE_BASE, CHAR_SISTER, 0.0f, 0.0f},
    {SPEAKER_SISTER, "We wanted to tell you everything, Renye. We just didn't know how.", END, CHAR_RENYE_BASE, CHAR_SISTER, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...I know.", END, CHAR_RENYE_BASE, CHAR_SISTER, 0.0f, 0.0f},
    {SPEAKER_NONE, "A long silence settles over the room.", END, CHAR_RENYE_BASE, CHAR_SISTER, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I remember Mom, too.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_NONE, "His father lowers his gaze. His sister grips the edge of the bed, unable to hide her grief.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 4.0f},
    {SPEAKER_FATHER, "...Then you know what happened?", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 4.0f},
    {SPEAKER_RENYE, "Yeah.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks down at the pendant.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I remember everything.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_NONE, "His sister begins to cry. Renye reaches out and takes her hand.", END, CHAR_RENYE_BASE, CHAR_SISTER, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I'm sorry...", END, CHAR_RENYE_BASE, CHAR_SISTER, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I know we all lost her.", END, CHAR_RENYE_BASE, CHAR_SISTER, 0.0f, 0.0f},
    {SPEAKER_NONE, "His father places a hand on Renye's shoulder.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_FATHER, "You don't have to carry this alone, son.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...I know, Dad.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks toward the window. Sunlight filters into the room.", END, CHAR_RENYE_BASE, CHAR_FATHER, 0.0f, 0.0f},
    {SPEAKER_NONE, "Several days later. Renye sits beside the hospital window, holding his journal. His family has left him to rest.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "For the longest time, I thought the only way to make Mom proud was to keep achieving more.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Another competition. Another project. Another accomplishment.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And every time I succeeded, I thought I had to do even better just to prove that I was worth being proud of.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He opens his journal to a page containing an old programming sketch.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But that's not why I started programming in the first place.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I started because I was curious.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Because I wanted to create something that didn't exist before.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Because I loved the feeling of making something work after countless attempts.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He smiles faintly.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I don't want to lose that part of myself again.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He gently closes the journal and holds the flower pendant.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Mom... I wish we had more time.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I wish we could've talked one last time without hurting each other.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But I can't change the past.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And I can't spend the rest of my life trying to repay you for saving mine.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He takes a deep breath.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "So I'll keep going.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Not because I have to prove something to you.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Not because I'm afraid of disappointing you.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But because this is something I love.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And maybe, someday, I'll become someone I'm proud of, too.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "He places the pendant carefully beside his journal.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I'll remember you, Mom.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Not just for how we ended...", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But for all the moments that came before it.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "The camera slowly moves toward the hospital window as sunlight fills the room.", END, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Thank you for loving me.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I'll take it from here.", END, CHAR_RENYE_BASE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "END -- ROOM 404", END, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
    {SPEAKER_NONE, "Some memories are lost. Others are buried for a reason. But healing begins when we finally find the courage to remember.", END, CHAR_NONE, CHAR_NONE, 0.0f, 0.0f},
};

// Lets dialogueSetup pick a script by its dialogueChunk value.
// IMPORTANT: the order here must match the order of the dialogueChunk enum in dialogue.h.
typedef struct
{
    const DialogueLine *lines;
    int count;
} DialogueChunkData;

#define DIALOGUE_ARRAY_COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static const DialogueChunkData dialogueChunks[] = {
    {dialogueScript1, DIALOGUE_ARRAY_COUNT(dialogueScript1)},
    {dialogueScript1AfterGame1, DIALOGUE_ARRAY_COUNT(dialogueScript1AfterGame1)},
    {dialogueScript2, DIALOGUE_ARRAY_COUNT(dialogueScript2)},
    {dialogueScript3, DIALOGUE_ARRAY_COUNT(dialogueScript3)},
    {dialogueScript4, DIALOGUE_ARRAY_COUNT(dialogueScript4)},
    {dialogueScript5, DIALOGUE_ARRAY_COUNT(dialogueScript5)},
};

// Copies src into dst and swaps spaces for '\n' so each line fits maxWidth pixels.
// Wrapping the WHOLE line up front (instead of the partly-typed text) stops words
// from jumping to the next row mid-typewriter.
static void dialogueWrapText(const char *src, char *dst, int maxWidth, int fontSize)
{
    strcpy(dst, src);
    int lineStart = 0;
    int lastSpace = -1;

    for (int i = 0; dst[i] != '\0'; i++)
    {
        if (dst[i] == ' ')
            lastSpace = i;

        char saved = dst[i + 1];
        dst[i + 1] = '\0';
        int width = MeasureText(dst + lineStart, fontSize);
        dst[i + 1] = saved;

        if (width > maxWidth && lastSpace > lineStart)
        {
            dst[lastSpace] = '\n';
            lineStart = lastSpace + 1;
            lastSpace = -1;
        }
    }
}

// ---------------------------------------------------------------------------
// State (file-level so setup / update / draw can all see it).
// Everything in this block is reset by dialogueSetup().
// ---------------------------------------------------------------------------
static const DialogueLine *dialogueLines = NULL; // script of the chunk currently playing
static int dialogueLineCount = 0;
static int dialogueLineIndex = 0;

static char dialogueWrappedText[500]; // current line, already wrapped
static char dialogueCurrentText[500]; // the part of it revealed so far
static float dialogueTextTimer = 0.0f;
static int dialogueLetterCount = 0;
static int dialogueTotalLetters = 0;

static bool dialogueIgnoreInput = false; // skips input on the first frame (see dialogueSetup)

static const float dialogueTextSpeed = 0.03f; // seconds per letter; never changes, so no reset needed

// Loads dialogueLines[dialogueLineIndex] into the typewriter: resets the reveal and re-wraps the text.
// Used by dialogueSetup (for line 0) and dialogueUpdate (for every following line).
static void dialogueLoadLine(void)
{
    dialogueLetterCount = 0;
    dialogueTextTimer = 0.0f;
    dialogueBlipCounter = 0;
    dialogueCurrentText[0] = '\0';
    dialogueWrapText(dialogueLines[dialogueLineIndex].text, dialogueWrappedText, DIALOGUE_WRAP_WIDTH, DIALOGUE_FONT_SIZE);
    dialogueTotalLetters = (int)strlen(dialogueWrappedText);
}

// PUBLIC: call once each time main.c ENTERS a dialogue state. Pass the chunk to play.
// Needs the window AND the audio device to already exist.
void dialogueSetup(dialogueChunk chunk)
{
    dialogueLoadTextures(); // only does real work the first time
    dialogueLoadMusic();    // only does real work the first time
    dialogueSfxLoad();      // only does real work the first time
    dialogueBlipLoad();     // only does real work the first time

    dialogueLines = dialogueChunks[chunk].lines;
    dialogueLineCount = dialogueChunks[chunk].count;
    dialogueLineIndex = 0;

    // The click that ended the previous mini-game could still be "pressed" on this
    // frame and would instantly skip line 0, so dialogueUpdate ignores input once.
    dialogueIgnoreInput = true;

    dialogueStopBlip();
    dialogueLoadLine();
    dialogueUpdateFocus(&dialogueLines[dialogueLineIndex], 0.0f, true); // no sliding on the first line
    dialogueSwitchMusicForLine(&dialogueLines[dialogueLineIndex]);
    dialoguePlaySfxForLine(&dialogueLines[dialogueLineIndex]);
}

// PUBLIC: call every frame while in a dialogue state.
// Returns G_RUNNING while the chunk is playing, G_FINISHED once the player
// clicks past the last line.
int dialogueUpdate(void)
{
    // Keep the current song fed to the speakers. Must run EVERY frame,
    // or the music stutters and dies. (Sound effects don't need this.)
    if (currentMusic != MUSIC_NONE)
        UpdateMusicStream(dialogueMusic[currentMusic]);

    // Slide the characters toward their new size/brightness.
    dialogueUpdateFocus(&dialogueLines[dialogueLineIndex], GetFrameTime(), false);

    // Typewriter tick
    if (dialogueLetterCount < dialogueTotalLetters)
    {
        dialogueTextTimer += GetFrameTime();

        if (dialogueTextTimer >= dialogueTextSpeed)
        {
            dialogueLetterCount++;
            strncpy(dialogueCurrentText, dialogueWrappedText, dialogueLetterCount);
            dialogueCurrentText[dialogueLetterCount] = '\0';
            dialogueTextTimer = 0.0f;

            // Beep on every Nth real letter (spaces and punctuation stay silent).
            char typed = dialogueWrappedText[dialogueLetterCount - 1];
            if (isalnum((unsigned char)typed))
            {
                dialogueBlipCounter++;

                if (dialogueBlipCounter % DIALOGUE_BLIP_EVERY == 0)
                    dialoguePlayBlip(dialogueLines[dialogueLineIndex].speaker);
            }
        }
    }

    // First frame after setup: swallow the input (see dialogueSetup)
    if (dialogueIgnoreInput)
    {
        dialogueIgnoreInput = false;
        return G_RUNNING;
    }

    // Click / space: finish the line first, then advance
    if (IsKeyPressed(KEY_SPACE) || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (dialogueLetterCount < dialogueTotalLetters)
        {
            // Skipping the typing: show the whole line and cut the beeps.
            dialogueLetterCount = dialogueTotalLetters;
            strcpy(dialogueCurrentText, dialogueWrappedText);
            dialogueStopBlip();
        }
        else
        {
            // Last line already fully shown: the chunk is over. dialogueLineIndex is
            // deliberately NOT incremented past the end, so dialogueDraw (which may
            // still run this frame) never reads outside the array.
            if (dialogueLineIndex + 1 >= dialogueLineCount)
            {
                // Nothing feeds the music stream outside of dialogue, so stop it here.
                // (Game music will take over later.) Same for any sound effect and beep.
                dialogueStopMusic();
                dialogueStopSfx();
                dialogueStopBlip();
                return G_FINISHED;
            }

            dialogueLineIndex++;
            dialogueStopBlip();
            dialogueLoadLine();
            dialogueSwitchMusicForLine(&dialogueLines[dialogueLineIndex]);
            dialoguePlaySfxForLine(&dialogueLines[dialogueLineIndex]);
        }
    }

    return G_RUNNING;
}

// PUBLIC: call every frame, between main.c's BeginDrawing/EndDrawing.
// Only reads state and paints; never changes it.
void dialogueDraw(void)
{
    if (dialogueLines == NULL)
        return; // dialogueSetup hasn't run yet

    const DialogueLine *line = &dialogueLines[dialogueLineIndex];
    int screenW = GetScreenWidth();
    int screenH = GetScreenHeight();

    // 1) Background (BG_NONE = -1 means "no background", so never use it as an index.
    //    BLACK_OUT has no image, so nothing is drawn and the black clear color shows.)
    if (line->bgIndex != BG_NONE && dialogueBackground[line->bgIndex].id != 0)
    {
        Texture2D bg = dialogueBackground[line->bgIndex];
        Rectangle src = {0.0f, 0.0f, (float)bg.width, (float)bg.height};
        Rectangle dst = {0.0f, 0.0f, (float)screenW, (float)screenH};
        DrawTexturePro(bg, src, dst, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
    }

    // 2) Characters: everyone else on the right, Renye on the left.
    //    The one who is talking is full size and bright, the other is smaller and darker.
    dialogueDrawCharacter(line->rightChar, true, dialogueRightFocus, line->rightOffsetY, screenW, screenH);
    dialogueDrawCharacter(line->leftChar, false, dialogueLeftFocus, line->leftOffsetY, screenW, screenH);

    // 3) Dialogue box (drawn after the art so it sits on top)
    DrawRectangle(DIALOGUE_BOX_X, DIALOGUE_BOX_Y, DIALOGUE_BOX_W, DIALOGUE_BOX_H, DARKGRAY);
    DrawRectangleLines(DIALOGUE_BOX_X, DIALOGUE_BOX_Y, DIALOGUE_BOX_W, DIALOGUE_BOX_H, WHITE);

    // 4) Name box, attached to the top of the dialogue box (only if someone is speaking)
    if (line->speaker != SPEAKER_NONE)
    {
        int nameY = DIALOGUE_BOX_Y - DIALOGUE_NAME_H;

        DrawRectangle(DIALOGUE_BOX_X, nameY, DIALOGUE_NAME_W, DIALOGUE_NAME_H, GRAY);
        DrawRectangleLines(DIALOGUE_BOX_X, nameY, DIALOGUE_NAME_W, DIALOGUE_NAME_H, WHITE);
        DrawText(dialogueGetSpeakerName(line->speaker), DIALOGUE_BOX_X + 12, nameY + 7, DIALOGUE_FONT_SIZE, WHITE);
    }

    // 5) The typed text
    DrawText(dialogueCurrentText, DIALOGUE_BOX_X + 20, DIALOGUE_BOX_Y + 12, DIALOGUE_FONT_SIZE, WHITE);
}

// PUBLIC: call once before CloseAudioDevice() / CloseWindow() to free every image, song and sound.
void dialogueUnload(void)
{
    dialogueUnloadBlip();
    dialogueUnloadMusic();
    dialogueUnloadSfx();
    dialogueUnloadTextures();
}