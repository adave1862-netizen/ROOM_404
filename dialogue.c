#include "dialogue.h"
#include "raylib.h"
#include <string.h>
#include "common.h"

// Everything in this file is private (static) except the public functions
// declared in dialogue.h: dialogueSetup, dialogueUpdate, dialogueDraw, dialogueUnload.

#define DIALOGUE_FONT_SIZE 20
#define DIALOGUE_WRAP_WIDTH 660
#define BG_ARR 8
#define CHAR_ARR 5
#define MUSIC_ARR 2

// Volumes (0.0 = silent, 1.0 = full). Change the music number and the
// sound effects automatically stay 20% quieter than it.
#define DIALOGUE_MUSIC_VOLUME 1.0f
#define DIALOGUE_SFX_VOLUME (DIALOGUE_MUSIC_VOLUME * 0.8f)

// Folder that holds the sound effect files. If your folder is spelled
// differently, this is the only place to change it.
#define DIALOGUE_SFX_DIR "assets/SFX/"

// Dialogue box layout. Everything is calculated from the box's top edge,
// so the whole block moves together if you change DIALOGUE_BOX_Y.
#define DIALOGUE_BOX_X 50
#define DIALOGUE_BOX_Y 520
#define DIALOGUE_BOX_W 700
#define DIALOGUE_BOX_H 120
#define DIALOGUE_NAME_W 200
#define DIALOGUE_NAME_H 35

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

typedef enum
{
    BG_NONE = -1,
    HOSPITAL_ROOM = 0,
    ALLEY,
    SHOT1,
    SHOT2,
    SHOT3,
    SHOT4,
    SHOT5,
    BLACK_OUT
} bg_Texture;

typedef enum
{
    CHAR_NONE = -1, // narrator
    CHAR_RENYE = 0,
    CHAR_GENE,
    CHAR_MOTHER,
    CHAR_FATHER,
    CHAR_SISTER
} char_Texture;

typedef enum
{
    CHAR_LEFT_LOW = 0,
    CHAR_LEFT_CENTER
} CharLeftPos;

// Only the songs that are loaded right now. Add the others (game music,
// resolution) here later, and bump MUSIC_ARR to match.
typedef enum
{
    MUSIC_NONE = -1, // nothing playing / "leave the current song alone"
    HOSPITAL_ROOM_MUSIC = 0,
    ROOM_404_MUSIC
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
    char_Texture charIndex;
    CharLeftPos charPos;
    float charOffsetX;
    float charOffsetY;
    sfxIndex SFX; // optional: leave it off the end of a line for "no sound"
} DialogueLine;

// ---------------------------------------------------------------------------
// TEXTURES (loaded once, freed by dialogueUnload)
// ---------------------------------------------------------------------------
static Texture2D dialogueBackground[BG_ARR];
static Texture2D dialogueCharacters[CHAR_ARR];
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

    dialogueBackground[HOSPITAL_ROOM] = dialogueLoadTexture("assets/bg/HOSPITAL_ROOM.png");
    dialogueBackground[ALLEY] = dialogueLoadTexture("assets/bg/ALLEY.png");
    dialogueBackground[SHOT1] = dialogueLoadTexture("assets/bg/SHOT 1.png");
    dialogueBackground[SHOT2] = dialogueLoadTexture("assets/bg/SHOT 2.png");
    dialogueBackground[SHOT3] = dialogueLoadTexture("assets/bg/SHOT 3.png");
    dialogueBackground[SHOT4] = dialogueLoadTexture("assets/bg/SHOT 4.png");
    dialogueBackground[SHOT5] = dialogueLoadTexture("assets/bg/SHOT 5.png");
    dialogueBackground[BLACK_OUT] = dialogueLoadTexture("assets/bg/BLACK_OUT.png");

    dialogueCharacters[CHAR_RENYE] = dialogueLoadTexture("assets/characters/RENYE.png");
    dialogueCharacters[CHAR_GENE] = dialogueLoadTexture("assets/characters/DOC_GENE.png");
    dialogueCharacters[CHAR_MOTHER] = dialogueLoadTexture("assets/characters/MAMA_RENYE.png");
    dialogueCharacters[CHAR_FATHER] = dialogueLoadTexture("assets/characters/PAPA_S.png");
    dialogueCharacters[CHAR_SISTER] = dialogueLoadTexture("assets/characters/BUNSO_S.png");

    dialogueTexturesLoaded = true;
}

static void dialogueUnloadTextures(void)
{
    if (!dialogueTexturesLoaded)
        return;

    for (int i = 0; i < BG_ARR; i++)
    {
        if (dialogueBackground[i].id != 0)
        {
            UnloadTexture(dialogueBackground[i]);
            dialogueBackground[i] = (Texture2D){0};
        }
    }

    for (int i = 0; i < CHAR_ARR; i++)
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

    dialogueMusicLoaded = true;
}

// Which song belongs to this background?
//   hospital background  -> hospital song
//   SHOT1..SHOT5         -> Room 404 song (every shot of Room 404)
//   anything else        -> MUSIC_NONE, meaning "keep whatever is playing"
//                           (so BLACK_OUT in the middle of a scene doesn't cut the music)
static MusicIndex dialogueMusicForBackground(bg_Texture bg)
{
    switch (bg)
    {
    case HOSPITAL_ROOM:
        return HOSPITAL_ROOM_MUSIC;
    case SHOT1:
    case SHOT2:
    case SHOT3:
    case SHOT4:
    case SHOT5:
        return ROOM_404_MUSIC;
    default:
        return MUSIC_NONE;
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
static Sound dialogueLoadSoundFile(const char *path)
{
    Sound sound = LoadSound(path);

    if (sound.frameCount == 0)
    {
        TraceLog(LOG_ERROR, "DIALOGUE: FAILED TO LOAD SOUND: %s", path);
    }
    else
    {
        SetSoundVolume(sound, DIALOGUE_SFX_VOLUME);
    }

    return sound;
}

static void dialogueSfxLoad(void)
{
    if (dialogueSfxLoaded)
        return;

    dialogueSfx[WHISPER_SLOW_1] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "WHISPER SLOW 1.wav");
    dialogueSfx[WHISPER_SLOW_2] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "WHISPER SLOW 2.wav");
    dialogueSfx[WHISPER_FEMALE] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "FEMALE WHISPER (MANY).wav");
    dialogueSfx[RUMBLE] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "RUMBLE.wav");
    dialogueSfx[RING] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "RING.wav");
    dialogueSfx[FOOTSTEP] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "FOOTSTEP.wav");
    dialogueSfx[DOOR1] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "DOOR 1.wav");
    dialogueSfx[DOOR2] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "DOOR 2.wav");
    dialogueSfx[CREEPY_LAUGH] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "CREEPY LAUGH.wav");
    dialogueSfx[CLOCK] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "CLOCK TICKING.wav");
    dialogueSfx[CAR_SCREECH] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "CAR SCREECH.wav");
    dialogueSfx[BIRDS] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "BIRDS.wav");
    dialogueSfx[MONITOR] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "MONITOR.wav");
    dialogueSfx[TRUCK_HORN] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "TRUCK HORN.wav");
    dialogueSfx[SIRENS] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "SIREN.wav");
    dialogueSfx[SLAM] = dialogueLoadSoundFile(DIALOGUE_SFX_DIR "SLAM.wav");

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

// Works out where to draw a character for the current line.
static Vector2 dialogueGetCharLeftPos(const DialogueLine *line, Texture2D tex, int screenHeight)
{
    const float baseLeftX = 15.0f;
    float x = baseLeftX + line->charOffsetX;
    float y = 0.0f;

    if (line->charPos == CHAR_LEFT_CENTER)
    {
        y = ((float)screenHeight - (float)tex.height) * 0.5f + line->charOffsetY;
    }
    else
    {
        y = (float)screenHeight - (float)tex.height - 0.0f + line->charOffsetY;
    }

    return (Vector2){x, y};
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
// Each line: {speaker, text, background, character, position, offsetX, offsetY}
// To play a sound effect on a line, add its name as one more item at the end:
//   {..., CHAR_LEFT_LOW, 0.0f, 0.0f, CAR_SCREECH},
// Lines without it play no sound.
// Raylib's default font only has plain ASCII, so em dashes are "--"
// and ellipses are "...".
// ---------------------------------------------------------------------------
static const DialogueLine dialogueScript1[] = {
    {SPEAKER_NONE, "A faint heart monitor. Distant, muffled voices.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, MONITOR},
    {SPEAKER_RENYE, "Urgh... w-where... am I?", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f, MONITOR},
    {SPEAKER_RENYE, "...Wait. Who am I?", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f, MONITOR},
    {SPEAKER_NONE, "He slowly opens his eyes. The fluorescent lights above him blur together.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "A hospital...? Why am I in a hospital?", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Sudden ringing in his ears.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, RING},
    {SPEAKER_RENYE, "Ah! My head...!", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -12.0f},
    {SPEAKER_NONE,
     "Renye clutches his head as fragments of unfamiliar sounds echo in his mind. A distant horn. Screeching tires. A blinding flash of white.",
     HOSPITAL_ROOM,
     CHAR_NONE,
     CHAR_LEFT_LOW,
     0.0f,
     0.0f, TRUCK_HORN},
    {SPEAKER_RENYE, "Stop...! What was that...?", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -8.0f, SIRENS},
    {SPEAKER_NONE, "The sounds abruptly disappear.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Mom...?", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Why was that the first thing that came to mind?", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I... I have a mom, don't I?", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A door opens. Footsteps approach his bedside.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, DOOR1},
    {SPEAKER_GENE, "Ah, you're finally awake. Please, take it easy. Don't try to move around just yet.", HOSPITAL_ROOM, CHAR_GENE, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_GENE, "My name is Doctor Gene. You've been through a rather serious incident, and I'm sure you have plenty of questions.", HOSPITAL_ROOM, CHAR_GENE, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_RENYE, "An incident? What happened to me? Who am I?!", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_GENE, "Your name is Renye Gray. You're eighteen years old, and you've been experiencing amnesia following the incident.", HOSPITAL_ROOM, CHAR_GENE, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_GENE, "I understand that this is frightening. Right now, your memories may be confused, incomplete, or difficult to access. We need to give you time to recover.", HOSPITAL_ROOM, CHAR_GENE, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_RENYE, "Renye... Gray...", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...That doesn't sound familiar at all.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_GENE, "Please don't force yourself to remember everything at once. Rest for now. Your father and sister will be visiting you later.", HOSPITAL_ROOM, CHAR_GENE, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_RENYE, "My... father? My sister?", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...I have a family?", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_GENE, "Yes, Renye. And they are worried about you.", HOSPITAL_ROOM, CHAR_GENE, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_NONE, "Doctor Gene gives him a reassuring nod before leaving the room.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "A family...", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Then why can't I remember any of them?", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Mom. Why is it only you that comes to mind?", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A few minutes later.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Heart monitor fading into a low, distorted ringing.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, MONITOR},
    {SPEAKER_RENYE, "I should probably get some sleep...", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Everything feels so heavy...", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "His eyes slowly close.", BLACK_OUT, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A distant truck horn. Tires screeching against the road.", BLACK_OUT, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, TRUCK_HORN},
    {SPEAKER_RENYE, "Huh...?", BLACK_OUT, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A blinding flash fills the screen.", BLACK_OUT, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "WHAT--?!", BLACK_OUT, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, -14.0f},
    {SPEAKER_NONE, "Silence.", BLACK_OUT, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...", BLACK_OUT, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "That... wasn't a normal dream.", BLACK_OUT, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Renye opens his eyes. The hospital bed is gone. He is now standing in a dimly lit room, surrounded by unfamiliar furniture and walls that seem to stretch into darkness.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Wait... where am I?!", SHOT1, CHAR_RENYE, CHAR_LEFT_CENTER, 0.0f, 0.0f, WHISPER_SLOW_1},
    {SPEAKER_RENYE, "This isn't my hospital room!", SHOT1, CHAR_RENYE, CHAR_LEFT_CENTER, 0.0f, 0.0f, CREEPY_LAUGH},
    {SPEAKER_RENYE, "Hello?! Is anybody there?!", SHOT1, CHAR_RENYE, CHAR_LEFT_CENTER, 0.0f, 0.0f},
    {SPEAKER_NONE, "His voice echoes unnaturally through the empty room.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Okay... okay. Calm down, Renye. Panicking isn't going to help.", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Although, I don't even know if that name belongs to me.", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A faint, distorted whisper from somewhere in the room.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, WHISPER_SLOW_2},
    {SPEAKER_VOICE, "...Renye...", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Who's there?!", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Silence. He notices a torn photograph lying on a nearby table.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Hm? What's this?", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "A photograph...?", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He picks it up. The image shows a younger Renye standing beside a woman, both smiling at the camera. A computer is visible in the background.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Is that me?", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And this woman... is she my mom?", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He stares at the photograph for a moment.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Why does this feel so familiar...?", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A sudden burst of static. A woman's angry voice cuts through the silence.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER_VOICE, "I WISH YOU WERE A DIFFERENT SON!", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "AH--!", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He drops the photograph.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "W-what was that?!", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -10.0f},
    {SPEAKER_RENYE, "...That voice...", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "No. No way. A mother wouldn't say something like that to her own son...", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He slowly picks the photograph back up.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Unless... something happened between us?", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Why does hearing those words hurt so much?", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks toward a locked door at the end of the room.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Whatever this place is, that photograph must mean something.", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And if I want answers, I guess I'll have to start here.", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The door clicks open.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, DOOR2},
    {SPEAKER_RENYE, "...Right. One step at a time.", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    // end of chunk -> main.c launches: Transition to GAME 1 -- BROKEN MEMORY.
};

static const DialogueLine dialogueScript1AfterGame1[] = {
    {SPEAKER_NONE, "The photograph has been restored. The image becomes clearer, revealing Renye proudly holding a small computer project beside his mother.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "So... that's really me.", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And I'm holding some kind of computer project?", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Heh. Was I some sort of tech geek?", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He studies his younger self. His smile slowly fades as another faint memory surfaces.", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER_VOICE, "You're capable of so much more, Renye. Why settle for this?", SHOT1, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Huh?", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Why does that sound familiar?", SHOT1, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A low rumble passes through the room.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, RUMBLE},
    {SPEAKER_RENYE, "Okay. I'm officially starting to hate this place.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He notices another doorway opening. Beyond it stands a large landscape painting, its scenery strangely familiar despite its distorted appearance.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "First a broken photograph, and now a giant painting?", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "What is this place, some kind of creepy art gallery?", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He cautiously approaches the painting.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Wait.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "There's something behind this, isn't there?", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    // end of chunk -> main.c launches: Transition to GAME 2 -- FRAGMENTS OF A FORGOTTEN LIFE.
};

static const DialogueLine dialogueScript2[] = {
    {SPEAKER_NONE, "The painting shifts, revealing a hidden section of the room containing several personal belongings.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Whoa... there's a whole bunch of stuff back here.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He approaches a familiar-looking bag.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "This bag...", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I know this bag.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I used to carry my laptop and my Arduino kits in here, didn't I?", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He opens it and finds a worn journal.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And this journal... I used to write down my projects and the things I wanted to build.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He flips through the pages. Most of the writing is blurred, but sketches of circuits and code remain visible.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Heh. Even my handwriting looks familiar.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Although, judging by these diagrams, I must've spent way too much time staring at code.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He finds an old laptop.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Oh, there's my laptop!", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He opens it. The screen flickers, displaying lines of corrupted code.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Ugh... error messages.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Somehow, even without remembering my life, looking at those makes me want to fix them.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "That's... strange.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He notices a pair of glasses beside the laptop.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And these are mine, too?", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Why do I recognize all this stuff, but not the life I lived with it?", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Finally, he notices a small necklace with a flower-shaped pendant.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Hm? What's this?", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "A flower pendant...", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He holds it in his palm. For a brief moment, he hears a soft, indistinct laugh.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, CREEPY_LAUGH},
    {SPEAKER_RENYE, "...Someone was wearing this.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I think...", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The sound vanishes.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Wait. Why can I remember these little things?", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I can't even remember my own family, yet I recognize a bag, a journal, and a bunch of old gadgets.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "It's almost like my memories are... corrupted data.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He pauses, looking at the necklace.", SHOT2, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But why does this one feel different?", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Everything else reminds me of who I might've been.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "This... feels like someone I'm missing.", SHOT2, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A faint creaking sound comes from a wall nearby.", SHOT3, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Huh? What was that?", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He examines the wall and discovers a weird brick in the wall. Pressing it reveals a hidden compartment containing four picture frames and an empty space.", SHOT3, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Seriously? Another hidden compartment?", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Okay, this place is definitely trying to tell me something.", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He examines the four pictures. Their contents are too faded to make out clearly.", SHOT3, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Four pictures... and one empty space.", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Why leave a space for something that's missing?", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He notices that the flower pendant fits into a small indentation beneath the frames.", SHOT3, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Wait a second.", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Is this necklace supposed to go here?", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A quiet click echoes through the room. The picture frames illuminate one by one.", SHOT3, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Okay... whatever happens next, I have a feeling I'm not going to like it.", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The room darkens. A familiar voice echoes from behind him.", SHOT3, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER_VOICE, "Renye, we need to talk.", SHOT3, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Renye freezes.", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER_VOICE, "...Mom?", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    // end of chunk -> main.c launches: Transition to GAME 3 -- THE LAST CONVERSATION.
};

static const DialogueLine dialogueScript3[] = {
    {SPEAKER_NONE, "The four pictures become fragments of a memory. The surroundings slowly transform into a familiar family home.", SHOT3, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A clock ticking. Distant household sounds.", SHOT3, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, CLOCK},
    {SPEAKER_RENYE, "What's happening...?", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "This place...", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I've seen it before, haven't I?", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A younger version of Renye appears, standing across from his mother in the living room. The scene plays like a memory he is watching from outside his own body.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Mom... can we talk for a minute?", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Of course, sweetheart. Is something wrong?", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "...It's about the competitions. And the projects. And everything you've been asking me to do.", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "What about them? You know how important these opportunities are for your future.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "I know, Mom. I know you're proud of me, and I appreciate everything you've done.", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "But lately, it feels like nothing I do is ever enough.", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "What do you mean? You've accomplished so much already!", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Exactly! And every time I accomplish something, you immediately start talking about the next competition, the next project, the next achievement!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "I can't even enjoy what I've done before you start expecting something greater from me!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Renye, I'm only pushing you because I know what you're capable of. You have a gift that not everyone gets.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "But it's MY gift, Mom!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -10.0f},
    {SPEAKER_YOUNG_RENYE, "Programming used to be something I loved doing. I used to build things because I wanted to see if I could make them work!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Now, every time I sit in front of my computer, all I can think about is whether you're going to be disappointed in me if I fail!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "That's not fair. Everything I've done has been for your future!", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "And what about my present?!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -10.0f},
    {SPEAKER_YOUNG_RENYE, "What about what I want NOW?!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -12.0f},
    {SPEAKER_NONE, "His mother falls silent for a moment, visibly struggling to respond.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Do you have any idea how much I've sacrificed to give you these opportunities?", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "I never asked you to turn my entire life into a competition!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "I just want to enjoy what I love without feeling like I owe you something every single time I succeed!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "So all those opportunities I've given you mean nothing?", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "That's not what I'm saying!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Then what ARE you saying, Renye?!", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, -10.0f},
    {SPEAKER_YOUNG_RENYE, "I'm saying that I'm tired!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "I'm tired of having to prove that I'm good enough for you!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Silence. His mother stares at him, hurt and anger building in her expression.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "...After everything I've done for you, this is what you think of me?", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Mom, please. That's not what I--", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Maybe I've been wrong about you.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A pause. Her voice grows colder.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Maybe I've expected too much from someone who doesn't even appreciate what he has.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "...", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "I thought you were different, Renye. I thought you understood what it meant to have a future.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Please stop...", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Sometimes, I wonder if you even want to become anything at all!", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Mom...", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "I WISH YOU WERE A DIFFERENT SON!", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, -14.0f},
    {SPEAKER_NONE, "Silence.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The words hang in the air. His mother immediately realizes what she has said.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "...Renye, I...", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "I didn't mean--", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "...You know what?", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "I can't do this anymore.", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Renye, wait. Please, let me explain--", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "No!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -10.0f},
    {SPEAKER_YOUNG_RENYE, "You've said enough!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -10.0f},
    {SPEAKER_NONE, "He turns toward the door, tears forming in his eyes.", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Renye! Don't leave like this!", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Just leave me alone!", SHOT3, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -10.0f},
    {SPEAKER_NONE, "He storms out. The front door slams shut.", SHOT3, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, SLAM},
    {SPEAKER_NONE, "His mother stands motionless, staring at the door.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "...Oh, Renye.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "What have I done?", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "She reaches for her flower pendant, her hands trembling.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "I didn't mean any of that...", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "She looks toward the door, then rushes after him.", SHOT3, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The memory begins to distort. The ticking clock becomes louder, faster, almost unbearable.", SHOT4, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "No...", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Wait. I remember this...", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I was angry. I was so angry that I didn't even look where I was going...", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Footsteps running. Traffic grows louder.", SHOT4, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "That road...", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "THE TRUCK!", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -14.0f},
    {SPEAKER_NONE, "A blinding white flash consumes the screen.", SHOT4, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Silence.", SHOT4, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
};

static const DialogueLine dialogueScript4[] = {
    {SPEAKER_NONE, "Renye stands in darkness. The reconstructed memory is frozen at the moment he steps into the road.", SHOT4, CHAR_RENYE, CHAR_LEFT_CENTER, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...No.", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "No, no, no...", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I remember now. I ran away from home, and I...", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He clutches his head. Fragments of the accident begin playing around him.", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A truck horn. Screeching tires. A desperate shout.", SHOT4, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, TRUCK_HORN},
    {SPEAKER_MOTHER_VOICE, "RENYE!", SHOT4, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, CAR_SCREECH},
    {SPEAKER_RENYE, "...Mom?", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The memory continues. His mother, who had chased after him, sees the truck approaching and rushes toward him.", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Running footsteps. A sudden impact.", SHOT4, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, FOOTSTEP},
    {SPEAKER_NONE, "The scene slows as she pushes Renye out of the truck's path.", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f, TRUCK_HORN},
    {SPEAKER_NONE, "Renye falls onto the roadside. His mother collapses nearby.", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 8.0f},
    {SPEAKER_YOUNG_RENYE, "M-Mom...?", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He crawls toward her, terrified and confused.", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Mom! Mom, please!", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -10.0f},
    {SPEAKER_YOUNG_RENYE, "Get up! Please, get up!", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -10.0f},
    {SPEAKER_NONE, "His mother struggles to open her eyes. She reaches weakly toward him.", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 6.0f},
    {SPEAKER_MOTHER, "...Renye...", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 6.0f},
    {SPEAKER_YOUNG_RENYE, "I'm here! I'm right here!", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Please, someone help her! PLEASE!", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -12.0f},
    {SPEAKER_NONE, "Her hand touches his cheek.", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 6.0f},
    {SPEAKER_MOTHER, "...My boy...", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 6.0f},
    {SPEAKER_NONE, "She struggles to speak, her voice barely audible.", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 8.0f},
    {SPEAKER_MOTHER, "I'm... so sorry...", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 8.0f},
    {SPEAKER_MOTHER, "I should've listened...", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 8.0f},
    {SPEAKER_YOUNG_RENYE, "Mom...? What are you talking about?", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Please, don't leave me...", SHOT4, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "She looks at him one last time.", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 8.0f},
    {SPEAKER_MOTHER, "I love you, Renye...", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 8.0f},
    {SPEAKER_NONE, "Her hand falls still.", SHOT4, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 10.0f, SIRENS},
    {SPEAKER_NONE, "The world fades into a muffled ringing. Emergency sirens approach in the distance.", SHOT4, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f, RING},
    {SPEAKER_NONE, "The memory shatters.", SHOT5, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Renye falls to his knees in Room 404.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 10.0f},
    {SPEAKER_RENYE, "...No...", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 10.0f},
    {SPEAKER_RENYE, "...No, that can't be true.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 10.0f},
    {SPEAKER_RENYE, "She... she saved me?", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 10.0f},
    {SPEAKER_NONE, "He stares at his trembling hands.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "All this time, I thought I was looking for her...", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And she was...", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "His voice breaks.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "She died saving me.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Silence.", SHOT5, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Because I ran away.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Because I was angry.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Because I couldn't even stay long enough to hear her out...", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He covers his face as tears begin to fall.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "If I hadn't left...", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "If I had just stayed...", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Maybe she would still be here.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The room trembles. The walls begin to crack, and the pictures fall from their frames.", SHOT5, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "WHY?!", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -14.0f},
    {SPEAKER_RENYE, "Why did you have to follow me?!", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -10.0f},
    {SPEAKER_RENYE, "You didn't have to do that!", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, -10.0f},
    {SPEAKER_NONE, "He slams his fist against the floor.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 6.0f},
    {SPEAKER_RENYE, "You were the one who kept pushing me! You were the one who made me feel like I was never enough!", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And now...", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "His voice fades.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Now I can't even tell you how much I hated those words.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks up, tears streaming down his face.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But I never wanted you to die...", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I never wanted this to be the last thing between us.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A faint light appears in the darkness. His mother's voice echoes softly.", SHOT5, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER_VOICE, "Renye...", SHOT5, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks around.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Mom?", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A final memory appears: his mother sitting beside him as a child, helping him with a small programming project. She smiles as he excitedly shows her what he has created.", SHOT5, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Look at you! You made all of this yourself?", SHOT5, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_YOUNG_RENYE, "Yep! I wanted to see if I could make it work!", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "That's wonderful, sweetheart.", SHOT5, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The memory shifts. Her smile fades as she looks at the project.", SHOT5, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_MOTHER, "Imagine what else you could accomplish if you worked even harder.", SHOT5, CHAR_MOTHER, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The memory dissolves.", SHOT5, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Even back then.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "You were proud of me...", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But somewhere along the way, being proud of me turned into expecting more from me.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He takes a shaky breath.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I wish you had listened to me, Mom.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I wish I had stayed long enough to tell you that I still loved you...", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He lowers his head.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 6.0f},
    {SPEAKER_RENYE, "...I don't know if I can ever stop hurting.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 6.0f},
    {SPEAKER_RENYE, "But I don't want my last memory of you to be that argument.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The flower pendant glows softly in his palm.", SHOT5, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "You made mistakes, Mom.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And so did I.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But I know you loved me.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...And I loved you, too.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The room grows quiet. The cracks in the walls begin to close, and a doorway appears at the far end.", SHOT5, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...I think I understand now.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He stands and walks toward the doorway.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I can't change what happened.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But I can remember you for more than the things we said when we were angry.", SHOT5, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He steps through the doorway.", SHOT5, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Fade to white.", SHOT5, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
};

static const DialogueLine dialogueScript5[] = {
    {SPEAKER_NONE, "A steady heart monitor. Morning birds outside the window.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Renye slowly opens his eyes. He is back in the hospital bed.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Where...", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks around. The familiar hospital room comes into focus.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...I'm back.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He touches his face, realizing that his cheeks are wet.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Was that all a dream?", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks at his hand. The flower pendant rests in his palm.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...No.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "It was real.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The door opens. His father and sister rush to his bedside.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_SISTER, "Renye?!", HOSPITAL_ROOM, CHAR_SISTER, CHAR_LEFT_LOW, 12.0f, -8.0f},
    {SPEAKER_SISTER, "Oh my God, you're awake!", HOSPITAL_ROOM, CHAR_SISTER, CHAR_LEFT_LOW, 12.0f, -8.0f},
    {SPEAKER_NONE, "She hugs him carefully, trying not to disturb his injuries.", HOSPITAL_ROOM, CHAR_SISTER, CHAR_LEFT_LOW, 12.0f, 0.0f},
    {SPEAKER_FATHER, "Son...", HOSPITAL_ROOM, CHAR_FATHER, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_NONE, "His father pauses, struggling to find the right words.", HOSPITAL_ROOM, CHAR_FATHER, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_FATHER, "We were so worried about you.", HOSPITAL_ROOM, CHAR_FATHER, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_RENYE, "...Dad.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "His father freezes at the familiar word.", HOSPITAL_ROOM, CHAR_FATHER, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_FATHER, "You... you remember me?", HOSPITAL_ROOM, CHAR_FATHER, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_RENYE, "Some things are still blurry.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But I remember you. And I remember my sister.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "His sister wipes her tears.", HOSPITAL_ROOM, CHAR_SISTER, CHAR_LEFT_LOW, 12.0f, 0.0f},
    {SPEAKER_SISTER, "We wanted to tell you everything, Renye. We just didn't know how.", HOSPITAL_ROOM, CHAR_SISTER, CHAR_LEFT_LOW, 12.0f, 0.0f},
    {SPEAKER_RENYE, "...I know.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "A long silence settles over the room.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I remember Mom, too.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "His father lowers his gaze. His sister grips the edge of the bed, unable to hide her grief.", HOSPITAL_ROOM, CHAR_FATHER, CHAR_LEFT_LOW, 16.0f, 4.0f},
    {SPEAKER_FATHER, "...Then you know what happened?", HOSPITAL_ROOM, CHAR_FATHER, CHAR_LEFT_LOW, 16.0f, 4.0f},
    {SPEAKER_RENYE, "Yeah.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks down at the pendant.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I remember everything.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "His sister begins to cry. Renye reaches out and takes her hand.", HOSPITAL_ROOM, CHAR_SISTER, CHAR_LEFT_LOW, 12.0f, 0.0f},
    {SPEAKER_RENYE, "I'm sorry...", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I know we all lost her.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "His father places a hand on Renye's shoulder.", HOSPITAL_ROOM, CHAR_FATHER, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_FATHER, "You don't have to carry this alone, son.", HOSPITAL_ROOM, CHAR_FATHER, CHAR_LEFT_LOW, 16.0f, 0.0f},
    {SPEAKER_RENYE, "...I know, Dad.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He looks toward the window. Sunlight filters into the room.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Several days later. Renye sits beside the hospital window, holding his journal. His family has left him to rest.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "For the longest time, I thought the only way to make Mom proud was to keep achieving more.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Another competition. Another project. Another accomplishment.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And every time I succeeded, I thought I had to do even better just to prove that I was worth being proud of.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He opens his journal to a page containing an old programming sketch.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But that's not why I started programming in the first place.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I started because I was curious.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Because I wanted to create something that didn't exist before.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Because I loved the feeling of making something work after countless attempts.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He smiles faintly.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I don't want to lose that part of myself again.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He gently closes the journal and holds the flower pendant.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Mom... I wish we had more time.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I wish we could've talked one last time without hurting each other.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But I can't change the past.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And I can't spend the rest of my life trying to repay you for saving mine.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He takes a deep breath.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "So I'll keep going.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Not because I have to prove something to you.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Not because I'm afraid of disappointing you.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But because this is something I love.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "And maybe, someday, I'll become someone I'm proud of, too.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "He places the pendant carefully beside his journal.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I'll remember you, Mom.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "Not just for how we ended...", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "But for all the moments that came before it.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "The camera slowly moves toward the hospital window as sunlight fills the room.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "...Thank you for loving me.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_RENYE, "I'll take it from here.", HOSPITAL_ROOM, CHAR_RENYE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Fade to black.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "END -- ROOM 404", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
    {SPEAKER_NONE, "Some memories are lost. Others are buried for a reason. But healing begins when we finally find the courage to remember.", HOSPITAL_ROOM, CHAR_NONE, CHAR_LEFT_LOW, 0.0f, 0.0f},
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

    dialogueLines = dialogueChunks[chunk].lines;
    dialogueLineCount = dialogueChunks[chunk].count;
    dialogueLineIndex = 0;

    // The click that ended the previous mini-game could still be "pressed" on this
    // frame and would instantly skip line 0, so dialogueUpdate ignores input once.
    dialogueIgnoreInput = true;

    dialogueLoadLine();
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
            dialogueLetterCount = dialogueTotalLetters;
            strcpy(dialogueCurrentText, dialogueWrappedText);
        }
        else
        {
            // Last line already fully shown: the chunk is over. dialogueLineIndex is
            // deliberately NOT incremented past the end, so dialogueDraw (which may
            // still run this frame) never reads outside the array.
            if (dialogueLineIndex + 1 >= dialogueLineCount)
            {
                // Nothing feeds the music stream outside of dialogue, so stop it here.
                // (Game music will take over later.) Same for any sound effect.
                dialogueStopMusic();
                dialogueStopSfx();
                return G_FINISHED;
            }

            dialogueLineIndex++;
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

    // 1) Background (BG_NONE = -1 means "no background", so never use it as an index)
    if (line->bgIndex != BG_NONE && dialogueBackground[line->bgIndex].id != 0)
    {
        Texture2D bg = dialogueBackground[line->bgIndex];
        Rectangle src = {0.0f, 0.0f, (float)bg.width, (float)bg.height};
        Rectangle dst = {0.0f, 0.0f, (float)screenW, (float)screenH};
        DrawTexturePro(bg, src, dst, (Vector2){0.0f, 0.0f}, 0.0f, WHITE);
    }

    // 2) Character (CHAR_NONE = -1 means "nobody on screen")
    if (line->charIndex != CHAR_NONE && dialogueCharacters[line->charIndex].id != 0)
    {
        Texture2D tex = dialogueCharacters[line->charIndex];
        Vector2 pos = dialogueGetCharLeftPos(line, tex, screenH);
        DrawTextureV(tex, pos, WHITE);
    }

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
    dialogueUnloadMusic();
    dialogueUnloadSfx();
    dialogueUnloadTextures();
}