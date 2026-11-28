// ============================================================================
//  Assassin's Creed - The Missing Pieces                 (iGraphics / OpenGL)
//
//  File map
//    1. constants, helpers
//    2. sprite tables                (file names only)
//    3. game state                   (enum Screen / Stage, Hero, Foe, ...)
//    4. enemy & boss data table      (FoeSpec - one row per enemy / boss)
//    5. audio                        (MCI: music + overlapping effects)
//    6. save game / high score / asset check
//    7. game logic                   (hero, foes, pickups, hazards, eagle)
//    8. drawing                      (one function per screen)
//    9. input                        (keyboard, mouse)
//   10. main
// ============================================================================
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>
#include "iGraphics.h"

#pragma comment(lib, "winmm.lib")

// ------------------------------------------------------------- 1. constants --
#define SCREEN_W          1200
#define SCREEN_H           700
#define BG_SLICES          200          // the scrolling background is 200 slices ...
#define BG_SLICE_W           6          // ... of 6 px  (= SCREEN_W)

#define GROUND_Y            99          // hero's baseline
#define JUMP_HEIGHT        200
#define PLAYER_MAX_DAMAGE    6          // health-bar frames 0..6, frame 6 = last life, next hit is fatal
#define HURT_COOLDOWN      0.9          // seconds a hazard hit makes the hero immune to hazards

#define PLAYER_SPEED     600.0          // px/s while the camera is not scrolling
#define SCROLL_SPEED     300.0          // px/s camera scroll
#define PLAYER_PIN_X     350.0f         // the hero stops here, the world scrolls instead
#define JUMP_DURATION     0.45          // seconds
#define RUN_FRAME_TIME   0.040
#define WALK_SPEED       100.0          // px/s foes walk toward the hero
#define SNAKE_SPEED      200.0
#define EAGLE_SPEED      500.0

#define FIRE_COOLDOWN     0.55          // seconds between two fire swings
#define ICE_COOLDOWN      0.75
#define HIT_FLASH_TIME    0.25
#define HIT_BLINK_TIME    0.60

#define ARRAY_COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static int clampIndex(int i, int n) { return i < 0 ? 0 : (i >= n ? n - 1 : i); }
// bounds-checked access to the sprite tables (a bad index can no longer feed garbage to the loader)
#define SAFE(a, i) (a[clampIndex((i), ARRAY_COUNT(a))])

// thin wrappers: iGraphics wants non-const char*
static void bmp(int x, int y, const char *file, int ignore = 0)     { iShowBMP2(x, y, (char *)file, ignore); }
static void bmpFlip(int x, int y, const char *file, int ignore = 0) { iShowBMP2Flip(x, y, (char *)file, ignore); }
static void img(int x, int y, int w, int h, const char *file)       { iShowImage(x, y, w, h, iLoadImage((char *)file)); }
static void text(int x, int y, const char *s, void *font = GLUT_BITMAP_HELVETICA_18)
{
	char buf[256];
	strncpy(buf, s, sizeof(buf) - 1);
	buf[sizeof(buf) - 1] = 0;
	iText(x, y, buf, font);
}
static bool inRect(int mx, int my, int x, int y, int w, int h)
{
	return mx >= x && mx <= x + w && my >= y && my <= y + h;
}
static double nowSec()
{
	static LARGE_INTEGER freq;
	static bool init = false;
	if (!init) { QueryPerformanceFrequency(&freq); init = true; }
	LARGE_INTEGER t;
	QueryPerformanceCounter(&t);
	return (double)t.QuadPart / (double)freq.QuadPart;
}
static bool fileExists(const char *path)
{
	DWORD a = GetFileAttributesA(path);
	return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

// ------------------------------------------------------- 2. sprite tables --
// ============================================================================
//  Sprite / image tables (file names only - nothing else lives here)
// ============================================================================

static char RUN[9][20] = {
	"RUNRUN\\11.bmp", "RUNRUN\\2.bmp", "RUNRUN\\3.bmp", "RUNRUN\\4.bmp", "RUNRUN\\5.bmp", "RUNRUN\\6.bmp",
	"RUNRUN\\7.bmp", "RUNRUN\\8.bmp", "RUNRUN\\9.bmp"
};

static char RUNREV[9][20] = {
	"RUNRUN\\10.bmp", "RUNRUN\\111.bmp", "RUNRUN\\12.bmp", "RUNRUN\\13.bmp", "RUNRUN\\14.bmp", "RUNRUN\\15.bmp",
	"RUNRUN\\16.bmp", "RUNRUN\\17.bmp", "RUNRUN\\18.bmp"
};

static char STAND[5][20] = {
	"STND\\stand1.bmp", "STND\\stand2.bmp", "STND\\stand3.bmp", "STND\\stand4.bmp", "STND\\stand5.bmp"
};

static char STAND_LEFT[5][20] = {
	"STND\\stand6.bmp", "STND\\stand7.bmp", "STND\\stand8.bmp", "STND\\stand9.bmp", "STND\\stand10.bmp"
};

static char FIRE[6][20] = {
	"FIRE ATTACK\\1.bmp", "FIRE ATTACK\\2.bmp", "FIRE ATTACK\\3.bmp", "FIRE ATTACK\\4.bmp", "FIRE ATTACK\\5.bmp", "FIRE ATTACK\\6.bmp"
};

static char AJ[2][20] = {
	"JUMP\\1.bmp", "JUMP\\2.bmp"
};

static char AJREV[2][20] = {
	"JUMP\\5.bmp", "JUMP\\6.bmp"
};

static char realattack[4][20] = {
	"Hero Attack\\7.bmp", "Hero Attack\\8.bmp", "Hero Attack\\3.bmp", "Hero Attack\\5.bmp"
};

static char iceattack[5][20] = {
	"ICE ATTACK\\1.bmp", "ICE ATTACK\\2.bmp", "ICE ATTACK\\9.bmp", "ICE ATTACK\\4.bmp", "ICE ATTACK\\5.bmp"
};

static char soldier[24][40] = {
	"solder walking\\1.bmp", "solder walking\\2.bmp", "solder walking\\3.bmp", "solder walking\\4.bmp", "solder walking\\5.bmp", "solder walking\\6.bmp",
	"solder walking\\7.bmp", "solder walking\\8.bmp", "solder walking\\9.bmp", "solder walking\\10.bmp", "SoldierA\\15.bmp", "SoldierA\\16.bmp",
	"SoldierA\\17.bmp", "SoldierA\\18.bmp", "SoldierA\\19.bmp", "SoldierA\\20.bmp", "SoldierA\\20.bmp", "SoldierA\\21.bmp",
	"soldier dying\\1.bmp", "soldier dying\\2.bmp", "soldier dying\\3.bmp", "soldier dying\\4.bmp", "soldier dying\\5.bmp", "soldier dying\\6.bmp"
};

static char soldier2[18][40] = {
	"skeleton reverse\\1.bmp", "skeleton reverse\\2.bmp", "skeleton reverse\\3.bmp", "skeleton reverse\\4.bmp", "skeleton reverse\\5.bmp", "skeleton reverse\\6.bmp",
	"skeleton reverse\\7.bmp", "skeleton reverse\\8.bmp", "skeleton reverse\\9.bmp", "skeleton reverse\\1.bmp", "skeleton reverse\\1.bmp", "skeleton reverse\\20.bmp",
	"skeleton reverse\\21.bmp", "skeleton reverse\\22.bmp", "skeleton reverse\\23.bmp", "skeleton reverse\\24.bmp", "skeleton reverse\\1.bmp", "skeleton reverse\\1.bmp"
};

static char soldier3[22][40] = {
	"tiger\\6.bmp", "tiger\\6.bmp", "tiger\\5.bmp", "tiger\\5.bmp", "tiger\\4.bmp", "tiger\\4.bmp",
	"tiger\\3.bmp", "tiger\\3.bmp", "tiger\\2.bmp", "tiger\\2.bmp", "tiger\\1.bmp", "tiger\\1.bmp",
	"tiger\\7.bmp", "tiger\\8.bmp", "tiger\\9.bmp", "tiger\\9.bmp", "tiger\\10.bmp", "tiger\\10.bmp",
	"tiger\\11.bmp", "tiger\\11.bmp", "tiger\\12.bmp", "tiger\\12.bmp"
};

static char soldier4[16][30] = {
	"UGABUGAWALK\\1.bmp", "UGABUGAWALK\\2.bmp", "UGABUGAWALK\\3.bmp", "UGABUGAWALK\\4.bmp", "UGABUGAWALK\\5.bmp", "UGABUGAWALK\\6.bmp",
	"UGABUGAWALK\\7.bmp", "UGABUGAWALK\\8.bmp", "UGABUGAATTACK\\1.bmp", "UGABUGAATTACK\\2.bmp", "UGABUGAATTACK\\3.bmp", "UGABUGAATTACK\\4.bmp",
	"UGABUGAATTACK\\4.bmp", "UGABUGAATTACK\\4.bmp", "UGABUGAATTACK\\5.bmp", "UGABUGAATTACK\\6.bmp"
};

static char boss1[16][30] = {
	"UGABUGAWALK\\1.bmp", "UGABUGAWALK\\2.bmp", "UGABUGAWALK\\3.bmp", "UGABUGAWALK\\4.bmp", "UGABUGAWALK\\5.bmp", "UGABUGAWALK\\6.bmp",
	"UGABUGAWALK\\7.bmp", "UGABUGAWALK\\8.bmp", "UGABUGAATTACK\\1.bmp", "UGABUGAATTACK\\2.bmp", "UGABUGAATTACK\\3.bmp", "UGABUGAATTACK\\4.bmp",
	"UGABUGAATTACK\\4.bmp", "UGABUGAATTACK\\4.bmp", "UGABUGAATTACK\\5.bmp", "UGABUGAATTACK\\6.bmp"
};

static char boss2[16][30] = {
	"S2W\\1.bmp", "S2W\\2.bmp", "S2W\\3.bmp", "S2W\\4.bmp", "S2W\\5.bmp", "S2W\\6.bmp",
	"S2W\\7.bmp", "S2W\\8.bmp", "S2A\\1.bmp", "S2A\\2.bmp", "S2A\\3.bmp", "S2A\\4.bmp",
	"S2A\\4.bmp", "S2A\\5.bmp", "S2A\\6.bmp", "S2A\\7.bmp"
};

static char boss3[23][40] = {
	"lion\\1.bmp", "lion\\1.bmp", "lion\\2.bmp", "lion\\2.bmp", "lion\\3.bmp", "lion\\3.bmp",
	"lion\\4.bmp", "lion\\4.bmp", "lion\\5.bmp", "lion\\5.bmp", "lion\\6.bmp", "lion\\6.bmp",
	"lion\\7.bmp", "lion\\7.bmp", "lion\\8.bmp", "lion\\9.bmp", "lion\\9.bmp", "lion\\9.bmp",
	"lion\\10.bmp", "lion\\10.bmp", "lion\\10.bmp", "lion\\11.bmp", "lion\\11.bmp"
};

static char boss4[21][40] = {
	"medusa\\st1.bmp", "medusa\\st2.bmp", "medusa\\st3.bmp", "medusa\\st4.bmp", "medusa\\st5.bmp", "medusa\\st6.bmp",
	"medusa\\st7.bmp", "medusa\\st8.bmp", "medusa\\st9.bmp", "medusa\\s1.bmp", "medusa\\s2.bmp", "medusa\\s3.bmp",
	"medusa\\s4.bmp", "medusa\\s5.bmp", "medusa\\s6.bmp", "medusa\\s7.bmp", "medusa\\s8.bmp", "medusa\\s9.bmp",
	"medusa\\s10.bmp", "medusa\\s11.bmp", "medusa\\s12.bmp"
};

static char image[200][40] = {
	"new1\\1.bmp", "new1\\2.bmp", "new1\\3.bmp", "new1\\4.bmp", "new1\\5.bmp", "new1\\6.bmp",
	"new1\\7.bmp", "new1\\8.bmp", "new1\\9.bmp", "new1\\10.bmp", "new1\\11.bmp", "new1\\12.bmp",
	"new1\\13.bmp", "new1\\14.bmp", "new1\\15.bmp", "new1\\16.bmp", "new1\\17.bmp", "new1\\18.bmp",
	"new1\\19.bmp", "new1\\20.bmp", "new1\\21.bmp", "new1\\22.bmp", "new1\\23.bmp", "new1\\24.bmp",
	"new1\\25.bmp", "new1\\26.bmp", "new1\\27.bmp", "new1\\28.bmp", "new1\\29.bmp", "new1\\30.bmp",
	"new1\\31.bmp", "new1\\32.bmp", "new1\\33.bmp", "new1\\34.bmp", "new1\\35.bmp", "new1\\36.bmp",
	"new1\\37.bmp", "new1\\38.bmp", "new1\\39.bmp", "new1\\40.bmp", "new1\\41.bmp", "new1\\42.bmp",
	"new1\\43.bmp", "new1\\44.bmp", "new1\\45.bmp", "new1\\46.bmp", "new1\\47.bmp", "new1\\48.bmp",
	"new1\\49.bmp", "new1\\50.bmp", "new1\\51.bmp", "new1\\52.bmp", "new1\\53.bmp", "new1\\54.bmp",
	"new1\\55.bmp", "new1\\56.bmp", "new1\\57.bmp", "new1\\58.bmp", "new1\\59.bmp", "new1\\60.bmp",
	"new1\\61.bmp", "new1\\62.bmp", "new1\\63.bmp", "new1\\64.bmp", "new1\\65.bmp", "new1\\66.bmp",
	"new1\\67.bmp", "new1\\68.bmp", "new1\\69.bmp", "new1\\70.bmp", "new1\\71.bmp", "new1\\72.bmp",
	"new1\\73.bmp", "new1\\74.bmp", "new1\\75.bmp", "new1\\76.bmp", "new1\\77.bmp", "new1\\78.bmp",
	"new1\\79.bmp", "new1\\80.bmp", "new1\\81.bmp", "new1\\82.bmp", "new1\\83.bmp", "new1\\84.bmp",
	"new1\\85.bmp", "new1\\86.bmp", "new1\\87.bmp", "new1\\88.bmp", "new1\\89.bmp", "new1\\90.bmp",
	"new1\\91.bmp", "new1\\92.bmp", "new1\\93.bmp", "new1\\94.bmp", "new1\\95.bmp", "new1\\96.bmp",
	"new1\\97.bmp", "new1\\98.bmp", "new1\\99.bmp", "new1\\100.bmp", "new1\\101.bmp", "new1\\102.bmp",
	"new1\\103.bmp", "new1\\104.bmp", "new1\\105.bmp", "new1\\106.bmp", "new1\\107.bmp", "new1\\108.bmp",
	"new1\\109.bmp", "new1\\110.bmp", "new1\\111.bmp", "new1\\112.bmp", "new1\\113.bmp", "new1\\114.bmp",
	"new1\\115.bmp", "new1\\116.bmp", "new1\\117.bmp", "new1\\118.bmp", "new1\\119.bmp", "new1\\120.bmp",
	"new1\\121.bmp", "new1\\122.bmp", "new1\\123.bmp", "new1\\124.bmp", "new1\\125.bmp", "new1\\126.bmp",
	"new1\\127.bmp", "new1\\128.bmp", "new1\\129.bmp", "new1\\130.bmp", "new1\\131.bmp", "new1\\132.bmp",
	"new1\\133.bmp", "new1\\134.bmp", "new1\\135.bmp", "new1\\136.bmp", "new1\\137.bmp", "new1\\138.bmp",
	"new1\\139.bmp", "new1\\140.bmp", "new1\\141.bmp", "new1\\142.bmp", "new1\\143.bmp", "new1\\144.bmp",
	"new1\\145.bmp", "new1\\146.bmp", "new1\\147.bmp", "new1\\148.bmp", "new1\\149.bmp", "new1\\150.bmp",
	"new1\\151.bmp", "new1\\152.bmp", "new1\\153.bmp", "new1\\154.bmp", "new1\\155.bmp", "new1\\156.bmp",
	"new1\\157.bmp", "new1\\158.bmp", "new1\\159.bmp", "new1\\160.bmp", "new1\\161.bmp", "new1\\162.bmp",
	"new1\\163.bmp", "new1\\164.bmp", "new1\\165.bmp", "new1\\166.bmp", "new1\\167.bmp", "new1\\168.bmp",
	"new1\\169.bmp", "new1\\170.bmp", "new1\\171.bmp", "new1\\172.bmp", "new1\\173.bmp", "new1\\174.bmp",
	"new1\\175.bmp", "new1\\176.bmp", "new1\\177.bmp", "new1\\178.bmp", "new1\\179.bmp", "new1\\180.bmp",
	"new1\\181.bmp", "new1\\182.bmp", "new1\\183.bmp", "new1\\184.bmp", "new1\\185.bmp", "new1\\186.bmp",
	"new1\\187.bmp", "new1\\188.bmp", "new1\\189.bmp", "new1\\190.bmp", "new1\\191.bmp", "new1\\192.bmp",
	"new1\\193.bmp", "new1\\194.bmp", "new1\\195.bmp", "new1\\196.bmp", "new1\\197.bmp", "new1\\198.bmp",
	"new1\\199.bmp", "new1\\200.bmp"
};

static char image2[200][40] = {
	"new2\\14_1200x700_01_01_result.bmp", "new2\\14_1200x700_01_02_result.bmp", "new2\\14_1200x700_01_03_result.bmp", "new2\\14_1200x700_01_04_result.bmp", "new2\\14_1200x700_01_05_result.bmp", "new2\\14_1200x700_01_06_result.bmp",
	"new2\\14_1200x700_01_07_result.bmp", "new2\\14_1200x700_01_08_result.bmp", "new2\\14_1200x700_01_09_result.bmp", "new2\\14_1200x700_01_10_result.bmp", "new2\\14_1200x700_01_11_result.bmp", "new2\\14_1200x700_01_12_result.bmp",
	"new2\\14_1200x700_01_13_result.bmp", "new2\\14_1200x700_01_14_result.bmp", "new2\\14_1200x700_01_15_result.bmp", "new2\\14_1200x700_01_16_result.bmp", "new2\\14_1200x700_01_17_result.bmp", "new2\\14_1200x700_01_18_result.bmp",
	"new2\\14_1200x700_01_19_result.bmp", "new2\\14_1200x700_01_20_result.bmp", "new2\\14_1200x700_01_21_result.bmp", "new2\\14_1200x700_01_22_result.bmp", "new2\\14_1200x700_01_23_result.bmp", "new2\\14_1200x700_01_24_result.bmp",
	"new2\\14_1200x700_01_25_result.bmp", "new2\\14_1200x700_01_26_result.bmp", "new2\\14_1200x700_01_27_result.bmp", "new2\\14_1200x700_01_28_result.bmp", "new2\\14_1200x700_01_29_result.bmp", "new2\\14_1200x700_01_30_result.bmp",
	"new2\\14_1200x700_01_31_result.bmp", "new2\\14_1200x700_01_32_result.bmp", "new2\\14_1200x700_01_33_result.bmp", "new2\\14_1200x700_01_34_result.bmp", "new2\\14_1200x700_01_35_result.bmp", "new2\\14_1200x700_01_36_result.bmp",
	"new2\\14_1200x700_01_37_result.bmp", "new2\\14_1200x700_01_38_result.bmp", "new2\\14_1200x700_01_39_result.bmp", "new2\\14_1200x700_01_40_result.bmp", "new2\\14_1200x700_01_41_result.bmp", "new2\\14_1200x700_01_42_result.bmp",
	"new2\\14_1200x700_01_43_result.bmp", "new2\\14_1200x700_01_44_result.bmp", "new2\\14_1200x700_01_45_result.bmp", "new2\\14_1200x700_01_46_result.bmp", "new2\\14_1200x700_01_47_result.bmp", "new2\\14_1200x700_01_48_result.bmp",
	"new2\\14_1200x700_01_49_result.bmp", "new2\\14_1200x700_01_50_result.bmp", "new2\\2_01_result.bmp", "new2\\2_02_result.bmp", "new2\\2_03_result.bmp", "new2\\2_04_result.bmp",
	"new2\\2_05_result.bmp", "new2\\2_06_result.bmp", "new2\\2_07_result.bmp", "new2\\2_08_result.bmp", "new2\\2_09_result.bmp", "new2\\2_10_result.bmp",
	"new2\\2_11_result.bmp", "new2\\2_12_result.bmp", "new2\\2_13_result.bmp", "new2\\2_14_result.bmp", "new2\\2_15_result.bmp", "new2\\2_16_result.bmp",
	"new2\\2_17_result.bmp", "new2\\2_18_result.bmp", "new2\\2_19_result.bmp", "new2\\2_20_result.bmp", "new2\\2_21_result.bmp", "new2\\2_22_result.bmp",
	"new2\\2_23_result.bmp", "new2\\2_24_result.bmp", "new2\\2_25_result.bmp", "new2\\2_26_result.bmp", "new2\\2_27_result.bmp", "new2\\2_28_result.bmp",
	"new2\\2_29_result.bmp", "new2\\2_30_result.bmp", "new2\\2_31_result.bmp", "new2\\2_32_result.bmp", "new2\\2_33_result.bmp", "new2\\2_34_result.bmp",
	"new2\\2_35_result.bmp", "new2\\2_36_result.bmp", "new2\\2_37_result.bmp", "new2\\2_38_result.bmp", "new2\\2_39_result.bmp", "new2\\2_40_result.bmp",
	"new2\\2_41_result.bmp", "new2\\2_42_result.bmp", "new2\\2_43_result.bmp", "new2\\2_44_result.bmp", "new2\\2_45_result.bmp", "new2\\2_46_result.bmp",
	"new2\\2_47_result.bmp", "new2\\2_48_result.bmp", "new2\\2_49_result.bmp", "new2\\2_50_result.bmp", "new2\\3_01_result.bmp", "new2\\3_02_result.bmp",
	"new2\\3_03_result.bmp", "new2\\3_04_result.bmp", "new2\\3_05_result.bmp", "new2\\3_06_result.bmp", "new2\\3_07_result.bmp", "new2\\3_08_result.bmp",
	"new2\\3_09_result.bmp", "new2\\3_10_result.bmp", "new2\\3_11_result.bmp", "new2\\3_12_result.bmp", "new2\\3_13_result.bmp", "new2\\3_14_result.bmp",
	"new2\\3_15_result.bmp", "new2\\3_16_result.bmp", "new2\\3_17_result.bmp", "new2\\3_18_result.bmp", "new2\\3_19_result.bmp", "new2\\3_20_result.bmp",
	"new2\\3_21_result.bmp", "new2\\3_22_result.bmp", "new2\\3_23_result.bmp", "new2\\3_24_result.bmp", "new2\\3_25_result.bmp", "new2\\3_26_result.bmp",
	"new2\\3_27_result.bmp", "new2\\3_28_result.bmp", "new2\\3_29_result.bmp", "new2\\3_30_result.bmp", "new2\\3_31_result.bmp", "new2\\3_32_result.bmp",
	"new2\\3_33_result.bmp", "new2\\3_34_result.bmp", "new2\\3_35_result.bmp", "new2\\3_36_result.bmp", "new2\\3_37_result.bmp", "new2\\3_38_result.bmp",
	"new2\\3_39_result.bmp", "new2\\3_40_result.bmp", "new2\\3_41_result.bmp", "new2\\3_42_result.bmp", "new2\\3_43_result.bmp", "new2\\3_44_result.bmp",
	"new2\\3_45_result.bmp", "new2\\3_46_result.bmp", "new2\\3_47_result.bmp", "new2\\3_48_result.bmp", "new2\\3_49_result.bmp", "new2\\3_50_result.bmp",
	"new2\\4_01_result.bmp", "new2\\4_02_result.bmp", "new2\\4_03_result.bmp", "new2\\4_04_result.bmp", "new2\\4_05_result.bmp", "new2\\4_06_result.bmp",
	"new2\\4_07_result.bmp", "new2\\4_08_result.bmp", "new2\\4_09_result.bmp", "new2\\4_10_result.bmp", "new2\\4_11_result.bmp", "new2\\4_12_result.bmp",
	"new2\\4_13_result.bmp", "new2\\4_14_result.bmp", "new2\\4_15_result.bmp", "new2\\4_16_result.bmp", "new2\\4_17_result.bmp", "new2\\4_18_result.bmp",
	"new2\\4_19_result.bmp", "new2\\4_20_result.bmp", "new2\\4_21_result.bmp", "new2\\4_22_result.bmp", "new2\\4_23_result.bmp", "new2\\4_24_result.bmp",
	"new2\\4_25_result.bmp", "new2\\4_26_result.bmp", "new2\\4_27_result.bmp", "new2\\4_28_result.bmp", "new2\\4_29_result.bmp", "new2\\4_30_result.bmp",
	"new2\\4_31_result.bmp", "new2\\4_32_result.bmp", "new2\\4_33_result.bmp", "new2\\4_34_result.bmp", "new2\\4_35_result.bmp", "new2\\4_36_result.bmp",
	"new2\\4_37_result.bmp", "new2\\4_38_result.bmp", "new2\\4_39_result.bmp", "new2\\4_40_result.bmp", "new2\\4_41_result.bmp", "new2\\4_42_result.bmp",
	"new2\\4_43_result.bmp", "new2\\4_44_result.bmp", "new2\\4_45_result.bmp", "new2\\4_46_result.bmp", "new2\\4_47_result.bmp", "new2\\4_48_result.bmp",
	"new2\\4_49_result.bmp", "new2\\4_50_result.bmp"
};

static char image3[200][40] = {
	"jungle\\jungle_1_01_result.bmp", "jungle\\jungle_1_02_result.bmp", "jungle\\jungle_1_03_result.bmp", "jungle\\jungle_1_04_result.bmp", "jungle\\jungle_1_05_result.bmp", "jungle\\jungle_1_06_result.bmp",
	"jungle\\jungle_1_07_result.bmp", "jungle\\jungle_1_08_result.bmp", "jungle\\jungle_1_09_result.bmp", "jungle\\jungle_1_10_result.bmp", "jungle\\jungle_1_11_result.bmp", "jungle\\jungle_1_12_result.bmp",
	"jungle\\jungle_1_13_result.bmp", "jungle\\jungle_1_14_result.bmp", "jungle\\jungle_1_15_result.bmp", "jungle\\jungle_1_16_result.bmp", "jungle\\jungle_1_17_result.bmp", "jungle\\jungle_1_18_result.bmp",
	"jungle\\jungle_1_19_result.bmp", "jungle\\jungle_1_20_result.bmp", "jungle\\jungle_1_21_result.bmp", "jungle\\jungle_1_22_result.bmp", "jungle\\jungle_1_23_result.bmp", "jungle\\jungle_1_24_result.bmp",
	"jungle\\jungle_1_25_result.bmp", "jungle\\jungle_1_26_result.bmp", "jungle\\jungle_1_27_result.bmp", "jungle\\jungle_1_28_result.bmp", "jungle\\jungle_1_29_result.bmp", "jungle\\jungle_1_30_result.bmp",
	"jungle\\jungle_1_31_result.bmp", "jungle\\jungle_1_32_result.bmp", "jungle\\jungle_1_33_result.bmp", "jungle\\jungle_1_34_result.bmp", "jungle\\jungle_1_35_result.bmp", "jungle\\jungle_1_36_result.bmp",
	"jungle\\jungle_1_37_result.bmp", "jungle\\jungle_1_38_result.bmp", "jungle\\jungle_1_39_result.bmp", "jungle\\jungle_1_40_result.bmp", "jungle\\jungle_1_41_result.bmp", "jungle\\jungle_1_42_result.bmp",
	"jungle\\jungle_1_43_result.bmp", "jungle\\jungle_1_44_result.bmp", "jungle\\jungle_1_45_result.bmp", "jungle\\jungle_1_46_result.bmp", "jungle\\jungle_1_47_result.bmp", "jungle\\jungle_1_48_result.bmp",
	"jungle\\jungle_1_49_result.bmp", "jungle\\jungle_1_50_result.bmp", "jungle\\jungle_2_01_result.bmp", "jungle\\jungle_2_02_result.bmp", "jungle\\jungle_2_03_result.bmp", "jungle\\jungle_2_04_result.bmp",
	"jungle\\jungle_2_05_result.bmp", "jungle\\jungle_2_06_result.bmp", "jungle\\jungle_2_07_result.bmp", "jungle\\jungle_2_08_result.bmp", "jungle\\jungle_2_09_result.bmp", "jungle\\jungle_2_10_result.bmp",
	"jungle\\jungle_2_11_result.bmp", "jungle\\jungle_2_12_result.bmp", "jungle\\jungle_2_13_result.bmp", "jungle\\jungle_2_14_result.bmp", "jungle\\jungle_2_15_result.bmp", "jungle\\jungle_2_16_result.bmp",
	"jungle\\jungle_2_17_result.bmp", "jungle\\jungle_2_18_result.bmp", "jungle\\jungle_2_19_result.bmp", "jungle\\jungle_2_20_result.bmp", "jungle\\jungle_2_21_result.bmp", "jungle\\jungle_2_22_result.bmp",
	"jungle\\jungle_2_23_result.bmp", "jungle\\jungle_2_24_result.bmp", "jungle\\jungle_2_25_result.bmp", "jungle\\jungle_2_26_result.bmp", "jungle\\jungle_2_27_result.bmp", "jungle\\jungle_2_28_result.bmp",
	"jungle\\jungle_2_29_result.bmp", "jungle\\jungle_2_30_result.bmp", "jungle\\jungle_2_31_result.bmp", "jungle\\jungle_2_32_result.bmp", "jungle\\jungle_2_33_result.bmp", "jungle\\jungle_2_34_result.bmp",
	"jungle\\jungle_2_35_result.bmp", "jungle\\jungle_2_36_result.bmp", "jungle\\jungle_2_37_result.bmp", "jungle\\jungle_2_38_result.bmp", "jungle\\jungle_2_39_result.bmp", "jungle\\jungle_2_40_result.bmp",
	"jungle\\jungle_2_41_result.bmp", "jungle\\jungle_2_42_result.bmp", "jungle\\jungle_2_43_result.bmp", "jungle\\jungle_2_44_result.bmp", "jungle\\jungle_2_45_result.bmp", "jungle\\jungle_2_46_result.bmp",
	"jungle\\jungle_2_47_result.bmp", "jungle\\jungle_2_48_result.bmp", "jungle\\jungle_2_49_result.bmp", "jungle\\jungle_2_50_result.bmp", "jungle\\jungle_3_01_result.bmp", "jungle\\jungle_3_02_result.bmp",
	"jungle\\jungle_3_03_result.bmp", "jungle\\jungle_3_04_result.bmp", "jungle\\jungle_3_05_result.bmp", "jungle\\jungle_3_06_result.bmp", "jungle\\jungle_3_07_result.bmp", "jungle\\jungle_3_08_result.bmp",
	"jungle\\jungle_3_09_result.bmp", "jungle\\jungle_3_10_result.bmp", "jungle\\jungle_3_11_result.bmp", "jungle\\jungle_3_12_result.bmp", "jungle\\jungle_3_13_result.bmp", "jungle\\jungle_3_14_result.bmp",
	"jungle\\jungle_3_15_result.bmp", "jungle\\jungle_3_16_result.bmp", "jungle\\jungle_3_17_result.bmp", "jungle\\jungle_3_18_result.bmp", "jungle\\jungle_3_19_result.bmp", "jungle\\jungle_3_20_result.bmp",
	"jungle\\jungle_3_21_result.bmp", "jungle\\jungle_3_22_result.bmp", "jungle\\jungle_3_23_result.bmp", "jungle\\jungle_3_24_result.bmp", "jungle\\jungle_3_25_result.bmp", "jungle\\jungle_3_26_result.bmp",
	"jungle\\jungle_3_27_result.bmp", "jungle\\jungle_3_28_result.bmp", "jungle\\jungle_3_29_result.bmp", "jungle\\jungle_3_30_result.bmp", "jungle\\jungle_3_31_result.bmp", "jungle\\jungle_3_32_result.bmp",
	"jungle\\jungle_3_33_result.bmp", "jungle\\jungle_3_34_result.bmp", "jungle\\jungle_3_35_result.bmp", "jungle\\jungle_3_36_result.bmp", "jungle\\jungle_3_37_result.bmp", "jungle\\jungle_3_38_result.bmp",
	"jungle\\jungle_3_39_result.bmp", "jungle\\jungle_3_40_result.bmp", "jungle\\jungle_3_41_result.bmp", "jungle\\jungle_3_42_result.bmp", "jungle\\jungle_3_43_result.bmp", "jungle\\jungle_3_44_result.bmp",
	"jungle\\jungle_3_45_result.bmp", "jungle\\jungle_3_46_result.bmp", "jungle\\jungle_3_47_result.bmp", "jungle\\jungle_3_48_result.bmp", "jungle\\jungle_3_49_result.bmp", "jungle\\jungle_3_50_result.bmp",
	"jungle\\jungle_4_01_result.bmp", "jungle\\jungle_4_02_result.bmp", "jungle\\jungle_4_03_result.bmp", "jungle\\jungle_4_04_result.bmp", "jungle\\jungle_4_05_result.bmp", "jungle\\jungle_4_06_result.bmp",
	"jungle\\jungle_4_07_result.bmp", "jungle\\jungle_4_08_result.bmp", "jungle\\jungle_4_09_result.bmp", "jungle\\jungle_4_10_result.bmp", "jungle\\jungle_4_11_result.bmp", "jungle\\jungle_4_12_result.bmp",
	"jungle\\jungle_4_13_result.bmp", "jungle\\jungle_4_14_result.bmp", "jungle\\jungle_4_15_result.bmp", "jungle\\jungle_4_16_result.bmp", "jungle\\jungle_4_17_result.bmp", "jungle\\jungle_4_18_result.bmp",
	"jungle\\jungle_4_19_result.bmp", "jungle\\jungle_4_20_result.bmp", "jungle\\jungle_4_21_result.bmp", "jungle\\jungle_4_22_result.bmp", "jungle\\jungle_4_23_result.bmp", "jungle\\jungle_4_24_result.bmp",
	"jungle\\jungle_4_25_result.bmp", "jungle\\jungle_4_26_result.bmp", "jungle\\jungle_4_27_result.bmp", "jungle\\jungle_4_28_result.bmp", "jungle\\jungle_4_29_result.bmp", "jungle\\jungle_4_30_result.bmp",
	"jungle\\jungle_4_31_result.bmp", "jungle\\jungle_4_32_result.bmp", "jungle\\jungle_4_33_result.bmp", "jungle\\jungle_4_34_result.bmp", "jungle\\jungle_4_35_result.bmp", "jungle\\jungle_4_36_result.bmp",
	"jungle\\jungle_4_37_result.bmp", "jungle\\jungle_4_38_result.bmp", "jungle\\jungle_4_39_result.bmp", "jungle\\jungle_4_40_result.bmp", "jungle\\jungle_4_41_result.bmp", "jungle\\jungle_4_42_result.bmp",
	"jungle\\jungle_4_43_result.bmp", "jungle\\jungle_4_44_result.bmp", "jungle\\jungle_4_45_result.bmp", "jungle\\jungle_4_46_result.bmp", "jungle\\jungle_4_47_result.bmp", "jungle\\jungle_4_48_result.bmp",
	"jungle\\jungle_4_49_result.bmp", "jungle\\jungle_4_50_result.bmp"
};

static char image4[200][40] = {
	"cave\\1_01_result.bmp", "cave\\1_02_result.bmp", "cave\\1_03_result.bmp", "cave\\1_04_result.bmp", "cave\\1_05_result.bmp", "cave\\1_06_result.bmp",
	"cave\\1_07_result.bmp", "cave\\1_08_result.bmp", "cave\\1_09_result.bmp", "cave\\1_10_result.bmp", "cave\\1_11_result.bmp", "cave\\1_12_result.bmp",
	"cave\\1_13_result.bmp", "cave\\1_14_result.bmp", "cave\\1_15_result.bmp", "cave\\1_16_result.bmp", "cave\\1_17_result.bmp", "cave\\1_18_result.bmp",
	"cave\\1_19_result.bmp", "cave\\1_20_result.bmp", "cave\\1_21_result.bmp", "cave\\1_22_result.bmp", "cave\\1_23_result.bmp", "cave\\1_24_result.bmp",
	"cave\\1_25_result.bmp", "cave\\1_26_result.bmp", "cave\\1_27_result.bmp", "cave\\1_28_result.bmp", "cave\\1_29_result.bmp", "cave\\1_30_result.bmp",
	"cave\\1_31_result.bmp", "cave\\1_32_result.bmp", "cave\\1_33_result.bmp", "cave\\1_34_result.bmp", "cave\\1_35_result.bmp", "cave\\1_36_result.bmp",
	"cave\\1_37_result.bmp", "cave\\1_38_result.bmp", "cave\\1_39_result.bmp", "cave\\1_40_result.bmp", "cave\\1_41_result.bmp", "cave\\1_42_result.bmp",
	"cave\\1_43_result.bmp", "cave\\1_44_result.bmp", "cave\\1_45_result.bmp", "cave\\1_46_result.bmp", "cave\\1_47_result.bmp", "cave\\1_48_result.bmp",
	"cave\\1_49_result.bmp", "cave\\1_50_result.bmp", "cave\\2_01_result.bmp", "cave\\2_02_result.bmp", "cave\\2_03_result.bmp", "cave\\2_04_result.bmp",
	"cave\\2_05_result.bmp", "cave\\2_06_result.bmp", "cave\\2_07_result.bmp", "cave\\2_08_result.bmp", "cave\\2_09_result.bmp", "cave\\2_10_result.bmp",
	"cave\\2_11_result.bmp", "cave\\2_12_result.bmp", "cave\\2_13_result.bmp", "cave\\2_14_result.bmp", "cave\\2_15_result.bmp", "cave\\2_16_result.bmp",
	"cave\\2_17_result.bmp", "cave\\2_18_result.bmp", "cave\\2_19_result.bmp", "cave\\2_20_result.bmp", "cave\\2_21_result.bmp", "cave\\2_22_result.bmp",
	"cave\\2_23_result.bmp", "cave\\2_24_result.bmp", "cave\\2_25_result.bmp", "cave\\2_26_result.bmp", "cave\\2_27_result.bmp", "cave\\2_28_result.bmp",
	"cave\\2_29_result.bmp", "cave\\2_30_result.bmp", "cave\\2_31_result.bmp", "cave\\2_32_result.bmp", "cave\\2_33_result.bmp", "cave\\2_34_result.bmp",
	"cave\\2_35_result.bmp", "cave\\2_36_result.bmp", "cave\\2_37_result.bmp", "cave\\2_38_result.bmp", "cave\\2_39_result.bmp", "cave\\2_40_result.bmp",
	"cave\\2_41_result.bmp", "cave\\2_42_result.bmp", "cave\\2_43_result.bmp", "cave\\2_44_result.bmp", "cave\\2_45_result.bmp", "cave\\2_46_result.bmp",
	"cave\\2_47_result.bmp", "cave\\2_48_result.bmp", "cave\\2_49_result.bmp", "cave\\2_50_result.bmp", "cave\\3_01_result.bmp", "cave\\3_02_result.bmp",
	"cave\\3_03_result.bmp", "cave\\3_04_result.bmp", "cave\\3_05_result.bmp", "cave\\3_06_result.bmp", "cave\\3_07_result.bmp", "cave\\3_08_result.bmp",
	"cave\\3_09_result.bmp", "cave\\3_10_result.bmp", "cave\\3_11_result.bmp", "cave\\3_12_result.bmp", "cave\\3_13_result.bmp", "cave\\3_14_result.bmp",
	"cave\\3_15_result.bmp", "cave\\3_16_result.bmp", "cave\\3_17_result.bmp", "cave\\3_18_result.bmp", "cave\\3_19_result.bmp", "cave\\3_20_result.bmp",
	"cave\\3_21_result.bmp", "cave\\3_22_result.bmp", "cave\\3_23_result.bmp", "cave\\3_24_result.bmp", "cave\\3_25_result.bmp", "cave\\3_26_result.bmp",
	"cave\\3_27_result.bmp", "cave\\3_28_result.bmp", "cave\\3_29_result.bmp", "cave\\3_30_result.bmp", "cave\\3_31_result.bmp", "cave\\3_32_result.bmp",
	"cave\\3_33_result.bmp", "cave\\3_34_result.bmp", "cave\\3_35_result.bmp", "cave\\3_36_result.bmp", "cave\\3_37_result.bmp", "cave\\3_38_result.bmp",
	"cave\\3_39_result.bmp", "cave\\3_40_result.bmp", "cave\\3_41_result.bmp", "cave\\3_42_result.bmp", "cave\\3_43_result.bmp", "cave\\3_44_result.bmp",
	"cave\\3_45_result.bmp", "cave\\3_46_result.bmp", "cave\\3_47_result.bmp", "cave\\3_48_result.bmp", "cave\\3_49_result.bmp", "cave\\3_50_result.bmp",
	"cave\\4_01_result.bmp", "cave\\4_02_result.bmp", "cave\\4_03_result.bmp", "cave\\4_04_result.bmp", "cave\\4_05_result.bmp", "cave\\4_06_result.bmp",
	"cave\\4_07_result.bmp", "cave\\4_08_result.bmp", "cave\\4_09_result.bmp", "cave\\4_10_result.bmp", "cave\\4_11_result.bmp", "cave\\4_12_result.bmp",
	"cave\\4_13_result.bmp", "cave\\4_14_result.bmp", "cave\\4_15_result.bmp", "cave\\4_16_result.bmp", "cave\\4_17_result.bmp", "cave\\4_18_result.bmp",
	"cave\\4_19_result.bmp", "cave\\4_20_result.bmp", "cave\\4_21_result.bmp", "cave\\4_22_result.bmp", "cave\\4_23_result.bmp", "cave\\4_24_result.bmp",
	"cave\\4_25_result.bmp", "cave\\4_26_result.bmp", "cave\\4_27_result.bmp", "cave\\4_28_result.bmp", "cave\\4_29_result.bmp", "cave\\4_30_result.bmp",
	"cave\\4_31_result.bmp", "cave\\4_32_result.bmp", "cave\\4_33_result.bmp", "cave\\4_34_result.bmp", "cave\\4_35_result.bmp", "cave\\4_36_result.bmp",
	"cave\\4_37_result.bmp", "cave\\4_38_result.bmp", "cave\\4_39_result.bmp", "cave\\4_40_result.bmp", "cave\\4_41_result.bmp", "cave\\4_42_result.bmp",
	"cave\\4_43_result.bmp", "cave\\4_44_result.bmp", "cave\\4_45_result.bmp", "cave\\4_46_result.bmp", "cave\\4_47_result.bmp", "cave\\4_48_result.bmp",
	"cave\\4_49_result.bmp", "cave\\4_50_result.bmp"
};

static char menu[8][40] = {
	"New folder\\continue.bmp", "New folder\\newgame.bmp", "New folder\\story.bmp", "New folder\\sound.bmp", "New folder\\help.bmp", "New folder\\credits.bmp",
	"New folder\\exit.bmp", "New folder\\sound off.bmp"
};

static char health[7][20] = {
	"health bar\\2.bmp", "health bar\\3.bmp", "health bar\\4.bmp", "health bar\\5.bmp", "health bar\\6.bmp", "health bar\\1.bmp",
	"health bar\\7.bmp"
};

static char coin[8][20] = {
	"coin\\1.bmp", "coin\\2.bmp", "coin\\3.bmp", "coin\\4.bmp", "coin\\5.bmp", "coin\\6.bmp",
	"coin\\7.bmp", "coin\\8.bmp"
};

static char ASD[52][30] = {
	"numbers\\51.bmp", "numbers\\1.bmp", "numbers\\2.bmp", "numbers\\3.bmp", "numbers\\4.bmp", "numbers\\5.bmp",
	"numbers\\6.bmp", "numbers\\7.bmp", "numbers\\8.bmp", "numbers\\9.bmp", "numbers\\10.bmp", "numbers\\11.bmp",
	"numbers\\12.bmp", "numbers\\13.bmp", "numbers\\14.bmp", "numbers\\15.bmp", "numbers\\16.bmp", "numbers\\17.bmp",
	"numbers\\18.bmp", "numbers\\19.bmp", "numbers\\20.bmp", "numbers\\21.bmp", "numbers\\22.bmp", "numbers\\23.bmp",
	"numbers\\24.bmp", "numbers\\25.bmp", "numbers\\26.bmp", "numbers\\27.bmp", "numbers\\28.bmp", "numbers\\29.bmp",
	"numbers\\30.bmp", "numbers\\31.bmp", "numbers\\32.bmp", "numbers\\33.bmp", "numbers\\34.bmp", "numbers\\35.bmp",
	"numbers\\36.bmp", "numbers\\37.bmp", "numbers\\38.bmp", "numbers\\39.bmp", "numbers\\40.bmp", "numbers\\41.bmp",
	"numbers\\42.bmp", "numbers\\43.bmp", "numbers\\44.bmp", "numbers\\45.bmp", "numbers\\46.bmp", "numbers\\47.bmp",
	"numbers\\48.bmp", "numbers\\49.bmp", "numbers\\45.bmp", "numbers\\50.bmp"
};

static char bosshealthone[4][50] = {
	"health bar 3\\10.bmp", "health bar 3\\14.bmp", "health bar 3\\16.bmp", "health bar 3\\19.bmp"
};

static char B1H[8][30] = {
	"health bar 3\\10.bmp", "health bar 3\\11.bmp", "health bar 3\\12.bmp", "health bar 3\\13.bmp", "health bar 3\\14.bmp", "health bar 3\\15.bmp",
	"health bar 3\\16.bmp", "health bar 3\\17.bmp"
};

static char B3H[12][30] = {
	"health bar 3\\10.bmp", "health bar 3\\10.bmp", "health bar 3\\12.bmp", "health bar 3\\12.bmp", "health bar 3\\13.bmp", "health bar 3\\14.bmp",
	"health bar 3\\15.bmp", "health bar 3\\16.bmp", "health bar 3\\16.bmp", "health bar 3\\17.bmp", "health bar 3\\18.bmp", "health bar 3\\19.bmp"
};

static char B4H[12][30] = {
	"health bar 3\\10.bmp", "health bar 3\\10.bmp", "health bar 3\\12.bmp", "health bar 3\\12.bmp", "health bar 3\\13.bmp", "health bar 3\\14.bmp",
	"health bar 3\\15.bmp", "health bar 3\\16.bmp", "health bar 3\\16.bmp", "health bar 3\\17.bmp", "health bar 3\\18.bmp", "health bar 3\\19.bmp"
};

static char snake[10][40] = {
	"snake\\S_01-removebg-preview.png", "snake\\S_02-removebg-preview.png", "snake\\S_03-removebg-preview.png", "snake\\S_04-removebg-preview.png", "snake\\S_05-removebg-preview.png", "snake\\s1_01-removebg-preview.png",
	"snake\\s1_02-removebg-preview.png", "snake\\s1_03-removebg-preview.png", "snake\\s1_04-removebg-preview.png", "snake\\s1_05-removebg-preview.png"
};

static char treasure[7][39] = {
	"treasure box\\1.bmp", "treasure box\\2.bmp", "treasure box\\3.bmp", "treasure box\\4.bmp", "treasure box\\5.bmp", "treasure box\\6.bmp",
	"treasure box\\7.bmp"
};

static char blust[12][40] = {
	"bomb\\Untitled-removebg-preview.png", "bomb\\Untitled-removebg-preview.png", "bomb\\Untitled-removebg-preview.png", "bomb\\Untitled-removebg-preview.png", "bomb\\Untitled-removebg-preview.png", "bomb\\Untitled-removebg-preview.png",
	"bomb\\3_01-removebg-preview.png", "bomb\\3_02-removebg-preview.png", "bomb\\3_04-removebg-preview.png", "bomb\\3_06-removebg-preview.png", "bomb\\3_08-removebg-preview.png", "bomb\\3_09-removebg-preview.png"
};

// --------------------------------------------------------- 3. game state ----
enum Screen { SCR_TITLE, SCR_MENU, SCR_STORY, SCR_HELP, SCR_CREDITS, SCR_PLAY, SCR_PUZZLE };
enum Stage  { STAGE_ENEMY, STAGE_BOSS, STAGE_TREASURE };       // what the current level is showing
enum Attack { ATK_NONE, ATK_FIRE, ATK_SLASH, ATK_ICE };

static Screen screen    = SCR_TITLE;
static int    level     = 1;                  // 1..4 (also tells the puzzle screen which puzzle)
static Stage  stage     = STAGE_ENEMY;
static int    helpPage  = 0;
static bool   paused    = false;
static bool   savePrompt = false;             // "do you want to save?" box (shown from the pause menu)
static bool   gameover  = false;
static bool   soundOn   = true;               // sound effects
static bool   musicOn   = true;               // background music (separate toggle: M)

struct Hero
{
	float  x, y;
	int    jumpY;                             // current height above the ground
	bool   jumping, rising;
	double jumpTime;
	bool   facingLeft, running;
	int    runFrame, idleFrame;
	Attack attack;
	int    attackFrame;
	bool   swingSpent;                        // each swing is resolved by exactly one foe tick
	int    combo;                             // sword taps (two are needed for a hit)
	double lastSlashPress;
	double fireReady, iceReady;               // cooldowns (time stamps)
	int    damage;                            // THE health value: 0 = full ... PLAYER_MAX_DAMAGE = last life
	int    coins;                             // coins collected on this level
	double hurtTimer;                         // >0: hazards are ignored
	double blink, flash;                      // hit feedback
};
static Hero hero;
static int  bankedCoins = 0;                  // coins of finished levels
static int  bestScore   = 0;

struct Foe { int x, y, frame, hits; };        // the one enemy/boss of the current stage
static Foe  foe;
static bool walkBlocked = false;              // foe is parked in front of the hero

struct Pickup { int x; int wait; };           // x <= 0 means "off screen, waiting to come back"
static Pickup coinPickup[2];
static Pickup plusPickup;
static int    coinFrame = 0;
static int    foeWait = 0;                    // running ticks until a wandering foe re-enters

enum HazardKind { HZ_NONE, HZ_CACTUS, HZ_THORN, HZ_SNAKE };
struct Hazard { HazardKind kind; int x, y, frame, wait; };
static Hazard hazard;

struct Eagle { bool called, dropped, bomb; int x, y, bombX, bombY, bombDy, bombFrame; };
static Eagle eagle;                           // "call the eagle" bomb, boss fights of levels 2 and 3

static double bgScroll = 0.0;
static int    treasureFrame = 0;
static double levelTime = 0.0;

// puzzle screen
static bool puzzleHeld = false, puzzleSolved = false;
static int  puzzlePx = 100, puzzlePy = 400;

// menu / pause hover state
static int  menuHover = -1;                   // 0..6
static int  pauseHover = -1;                  // 0..2
static int  saveHover = -1;                   // 0 = yes, 1 = no
static bool gameHasSave = false;

// ------------------------------------------------ 4. enemy / boss data table --
typedef char *(*FrameFn)(int);
static char *frSoldier1(int i) { return SAFE(soldier,  i); }
static char *frSoldier2(int i) { return SAFE(soldier2, i); }
static char *frSoldier3(int i) { return SAFE(soldier3, i); }
static char *frSoldier4(int i) { return SAFE(soldier4, i); }
static char *frBoss1(int i)    { return SAFE(boss1, i); }
static char *frBoss2(int i)    { return SAFE(boss2, i); }
static char *frBoss3(int i)    { return SAFE(boss3, i); }
static char *frBoss4(int i)    { return SAFE(boss4, i); }
static char *barBoss1(int i)   { return SAFE(bosshealthone, i); }
static char *barBoss2(int i)   { return SAFE(B1H, i); }
static char *barBoss3(int i)   { return SAFE(B3H, i); }
static char *barBoss4(int i)   { return SAFE(B4H, i); }

struct FoeSpec
{
	FrameFn frame;            // sprite for an animation frame
	FrameFn hpBar;            // boss health bar for a hit count (NULL for enemies)
	bool    boss;
	int     startY;           // y when it spawns
	int     drawDY;           // sprite is drawn at y + drawDY
	int     yReach;           // a blow connects only while y + yReach >= hero.y + jumpY (jumping dodges)
	int     reach;            // ... and only while the foe is within [hero.x, hero.x + reach]
	int     farDist;          // beyond hero.x + farDist (or before hero.x - 50) it only walks
	int     walkEnd;          // walk cycle: frames 0 .. walkEnd-1
	int     attackStart;      // attack cycle: attackStart .. attackEnd-1
	int     attackEnd;
	int     strikeFrame;      // the animation frame on which the blow lands ...
	int     strikeDamage;     // ... for this much damage
	int     hp;               // blows needed to defeat it (enemies fall to one)
	int     fireCost, iceCost;// health the hero pays for finishing an enemy with a power
	int     respawnX;         // where it re-enters after wandering off screen
	int     respawnWait;      // running ticks it waits first (0 = immediately)
	int     scrollPct;        // how fast it slides with the world scroll (0 = does not)
	bool    stationary;       // Medusa: stops at STOP_X and fights from there
};

//                         frame      bar       boss   y   dY   yR   rch  far wlk  aS  aE  stk dmg hp  fC iC  respX wait scr  still
static const FoeSpec ENEMY_SPEC[4] = {
	{ frSoldier1, NULL,      false,  80,  36, 100, 150, 150, 10, 10, 17, 16, 1,  1, 1, 1, 1400, 80, 100, false },
	{ frSoldier2, NULL,      false, 255,  36, 100, 150, 150, 10, 10, 17, 16, 1,  1, 1, 0, 1400, 80, 100, false },
	{ frSoldier3, NULL,      false, 255,  36, 100, 150, 150, 13, 13, 21, 17, 1,  1, 0, 0, 1400, 80, 120, false },
	{ frSoldier4, NULL,      false, 255,  36, 100, 150, 150,  8,  8, 16, 12, 1,  1, 0, 0, 1600,  0, 120, false },
};
static const FoeSpec BOSS_SPEC[4] = {
	{ frBoss1,    barBoss1,  true,    0, 112, 100, 140, 141,  7,  8, 15, 12, 2,  3, 0, 0, 1500,  0, 100, false },
	{ frBoss2,    barBoss2,  true,  -23, 112, 130, 140, 141,  7,  8, 15, 12, 2,  8, 0, 0, 1500,  0, 100, false },
	{ frBoss3,    barBoss3,  true,    8, 112, 130, 140, 141,  7,  7, 15,  9, 2, 12, 0, 0, 1500,  0, 120, false },
	{ frBoss4,    barBoss4,  true,    0, 112, 130, 140, 141,  8,  9, 20, 15, 1, 12, 0, 0, 1500,  0,   0, true  },
};
#define MEDUSA_STOP_X     800           // she stops here ...
#define MEDUSA_RANGE      100           // ... and fights anything within this distance

static const FoeSpec &activeSpec()
{
	return (stage == STAGE_BOSS ? BOSS_SPEC : ENEMY_SPEC)[clampIndex(level - 1, 4)];
}

// ------------------------------------------------------------ puzzles --------
struct PuzzleDef { const char *base, *piece, *solved; int tx, ty, tw, th; };
static const PuzzleDef PUZZLES[4] = {
	{ "puzzle\\330387022_2348029662046569_8555532466156205350_n.jpg", "puzzle\\IMG_5109_01-removebg-preview.png",
	  "puzzle\\329948236_1163658354340471_3818849513456494359_n.jpg", 625, 200,  95, 100 },
	{ "puzzle\\329948236_1163658354340471_3818849513456494359_n.jpg", "puzzle\\IMG_5109_02-removebg-preview.png",
	  "puzzle\\330314770_1281664912417483_2147475942210750013_n.jpg", 750, 200, 125, 100 },
	{ "puzzle\\330314770_1281664912417483_2147475942210750013_n.jpg", "puzzle\\IMG_5107-removebg-preview.png",
	  "puzzle\\330284975_3472154486339171_2135037695627635892_n.jpg", 625,  70,  95, 120 },
	{ "puzzle\\330284975_3472154486339171_2135037695627635892_n.jpg", "puzzle\\IMG_5108-removebg-preview.png",
	  "puzzle\\329246938_551261173437096_1501005587369751379_n.jpg", 750, 100, 125,  80 },
};

// ---------------------------------------------------------------- 5. audio ---
//  PlaySound() can only play one sound at a time, so every sound effect used to
//  cut the music off.  MCI gives each sound its own alias, so music and effects
//  overlap, and effects overlap each other.
//
//  Effects live in Sound\ (or next to the exe), music in music\ (or next to the exe).
//  Music: music\menu.wav in menus, music\r.wav in the game.  A missing file is
//  skipped silently.
#define SFX_JUMP       "jumps-65494 (mp3cut.net).wav"
#define SFX_SLASH      "mixkit-sword-slash-swoosh-1476 (mp3cut.net).wav"
#define SFX_COIN       "coin-2-47744.wav"
#define SFX_DEATH      "Player-Death-Scream-Sound-Effect-Third-Variation.wav"
#define SFX_SWORD      "Sword Draw Sound Effect.wav"
#define SFX_FANFARE    "success-fanfare-trumpets-6185.wav"
#define MUSIC_MENU     "menu.wav"
#define MUSIC_GAME     "r.wav"

static void mci(const char *cmd) { mciSendStringA(cmd, NULL, 0, NULL); }

struct SfxSlot { char name[96]; bool ok; };
static SfxSlot sfxSlots[16];
static int     sfxCount = 0;

static bool findAudio(const char *folder, const char *name, char *out, size_t cap)
{
	_snprintf(out, cap, "%s\\%s", folder, name);
	out[cap - 1] = 0;
	if (fileExists(out)) return true;
	_snprintf(out, cap, "%s", name);
	out[cap - 1] = 0;
	return fileExists(out);
}

static void sfxPlay(const char *name)
{
	if (!soundOn) return;
	int slot = -1;
	for (int i = 0; i < sfxCount; i++)
		if (strcmp(sfxSlots[i].name, name) == 0) { slot = i; break; }

	if (slot < 0)
	{
		if (sfxCount >= ARRAY_COUNT(sfxSlots)) return;
		slot = sfxCount++;
		strncpy(sfxSlots[slot].name, name, sizeof(sfxSlots[slot].name) - 1);
		sfxSlots[slot].name[sizeof(sfxSlots[slot].name) - 1] = 0;
		sfxSlots[slot].ok = false;

		char path[300], cmd[400];
		if (findAudio("Sound", name, path, sizeof(path)))
		{
			_snprintf(cmd, sizeof(cmd), "open \"%s\" type waveaudio alias sfx%d", path, slot);
			if (mciSendStringA(cmd, NULL, 0, NULL) != 0)
			{
				_snprintf(cmd, sizeof(cmd), "open \"%s\" type mpegvideo alias sfx%d", path, slot);
				sfxSlots[slot].ok = (mciSendStringA(cmd, NULL, 0, NULL) == 0);
			}
			else
				sfxSlots[slot].ok = true;
		}
	}
	if (!sfxSlots[slot].ok) return;

	char cmd[64];
	_snprintf(cmd, sizeof(cmd), "seek sfx%d to start", slot);
	mci(cmd);
	_snprintf(cmd, sizeof(cmd), "play sfx%d", slot);
	mci(cmd);
}

static char musicCurrent[64] = "";     // file name wanted right now ("" = none)
static bool musicOpen = false;

static void musicSelect(const char *name)
{
	if (strcmp(name, musicCurrent) == 0) return;
	if (musicOpen) { mci("stop music"); mci("close music"); musicOpen = false; }
	strncpy(musicCurrent, name, sizeof(musicCurrent) - 1);
	musicCurrent[sizeof(musicCurrent) - 1] = 0;
	if (!name[0]) return;

	char path[300], cmd[400];
	if (!findAudio("music", name, path, sizeof(path))) return;
	_snprintf(cmd, sizeof(cmd), "open \"%s\" type mpegvideo alias music", path);
	if (mciSendStringA(cmd, NULL, 0, NULL) != 0)
	{
		_snprintf(cmd, sizeof(cmd), "open \"%s\" type waveaudio alias music", path);
		if (mciSendStringA(cmd, NULL, 0, NULL) != 0) return;
	}
	musicOpen = true;
	mci("play music");
}

// called once per frame: picks the track and loops it (not every MCI device supports "repeat")
static void musicUpdate()
{
	const char *want = "";
	if (musicOn)
		want = (screen == SCR_PLAY || screen == SCR_PUZZLE) ? MUSIC_GAME : MUSIC_MENU;
	musicSelect(want);

	static double lastPoll = 0.0;
	double t = nowSec();
	if (musicOpen && t - lastPoll > 0.5)
	{
		lastPoll = t;
		char mode[32] = "";
		mciSendStringA("status music mode", mode, sizeof(mode), NULL);
		if (strcmp(mode, "stopped") == 0)
		{
			mci("seek music to start");
			mci("play music");
		}
	}
}

// ---------------------------------------------------- 6. save / high score ----
//  gamesave.txt:   first line "ASSASSIN_SAVE <version>", then "name value" pairs.
//  Adding a field later no longer shifts everything else, and unknown names are
//  ignored.  (The old format was 77 bare numbers; those files are not read.)
#define SAVE_FILE      "gamesave.txt"
#define SAVE_MAGIC     "ASSASSIN_SAVE"
#define SAVE_VERSION   2
#define SCORE_FILE     "highscore.txt"

struct SaveData { int level, stage, heroX, damage, coins, banked, foeHits; };

static bool readSave(SaveData &d)
{
	FILE *f = fopen(SAVE_FILE, "r");
	if (!f) return false;
	char magic[32] = "", key[48];
	int version = 0, v = 0;
	if (fscanf(f, "%31s %d", magic, &version) != 2 || strcmp(magic, SAVE_MAGIC) != 0 || version != SAVE_VERSION)
	{
		fclose(f);
		return false;
	}
	d.level = 1; d.stage = 0; d.heroX = 80; d.damage = 0; d.coins = 0; d.banked = 0; d.foeHits = 0;
	while (fscanf(f, "%47s %d", key, &v) == 2)
	{
		if      (!strcmp(key, "level"))    d.level = v;
		else if (!strcmp(key, "stage"))    d.stage = v;
		else if (!strcmp(key, "heroX"))    d.heroX = v;
		else if (!strcmp(key, "damage"))   d.damage = v;
		else if (!strcmp(key, "coins"))    d.coins = v;
		else if (!strcmp(key, "banked"))   d.banked = v;
		else if (!strcmp(key, "foeHits"))  d.foeHits = v;
	}
	fclose(f);
	if (d.level < 1 || d.level > 4) return false;
	if (d.stage < 0 || d.stage > 2) d.stage = 0;
	if (d.damage < 0) d.damage = 0;
	if (d.damage > PLAYER_MAX_DAMAGE) d.damage = PLAYER_MAX_DAMAGE;
	if (d.heroX < 0) d.heroX = 0;
	if (d.heroX > SCREEN_W - 150) d.heroX = SCREEN_W - 150;
	if (d.coins < 0) d.coins = 0;
	if (d.banked < 0) d.banked = 0;
	if (d.foeHits < 0) d.foeHits = 0;
	return true;
}

static void writeSave()
{
	FILE *f = fopen(SAVE_FILE, "w");
	if (!f) return;
	fprintf(f, "%s %d\n", SAVE_MAGIC, SAVE_VERSION);
	fprintf(f, "level %d\nstage %d\nheroX %d\ndamage %d\ncoins %d\nbanked %d\nfoeHits %d\n",
		level, (int)stage, (int)hero.x, hero.damage, hero.coins, bankedCoins, foe.hits);
	fclose(f);
}

static void loadBestScore()
{
	FILE *f = fopen(SCORE_FILE, "r");
	if (!f) return;
	if (fscanf(f, "%d", &bestScore) != 1) bestScore = 0;
	fclose(f);
}

static int  runScore() { return bankedCoins + hero.coins; }
static void commitScore()
{
	if (runScore() <= bestScore) return;
	bestScore = runScore();
	FILE *f = fopen(SCORE_FILE, "w");
	if (!f) return;
	fprintf(f, "%d\n", bestScore);
	fclose(f);
}

// --------------------------------------------------------- asset check -------
//  One pop-up at start-up listing missing files, instead of invisible sprites.
static void checkTable(std::vector<std::string> &missing, const char *base, size_t rowSize, int rows)
{
	for (int i = 0; i < rows; i++)
	{
		const char *p = base + i * rowSize;
		if (p[0] && !fileExists(p)) missing.push_back(p);
	}
}
#define CHECK_TABLE(t) checkTable(missing, &(t)[0][0], sizeof((t)[0]), ARRAY_COUNT(t))

static void checkAssets()
{
	std::vector<std::string> missing;
	CHECK_TABLE(RUN); CHECK_TABLE(RUNREV); CHECK_TABLE(STAND); CHECK_TABLE(STAND_LEFT);
	CHECK_TABLE(FIRE); CHECK_TABLE(AJ); CHECK_TABLE(AJREV); CHECK_TABLE(realattack); CHECK_TABLE(iceattack);
	CHECK_TABLE(soldier); CHECK_TABLE(soldier2); CHECK_TABLE(soldier3); CHECK_TABLE(soldier4);
	CHECK_TABLE(boss1); CHECK_TABLE(boss2); CHECK_TABLE(boss3); CHECK_TABLE(boss4);
	CHECK_TABLE(image); CHECK_TABLE(image2); CHECK_TABLE(image3); CHECK_TABLE(image4);
	CHECK_TABLE(menu); CHECK_TABLE(health); CHECK_TABLE(coin); CHECK_TABLE(ASD);
	CHECK_TABLE(bosshealthone); CHECK_TABLE(B1H); CHECK_TABLE(B3H); CHECK_TABLE(B4H);
	CHECK_TABLE(snake); CHECK_TABLE(treasure); CHECK_TABLE(blust);
	static const char *single[] = {
		"New folder\\start.jpg", "New folder\\menu2.bmp", "New folder\\mainmenu.bmp", "New folder\\option.bmp",
		"menu\\st.jpg", "menu\\h1.jpg", "menu\\h2.jpg", "menu\\cr.jpg", "menu\\back1.bmp", "menu\\next1.bmp", "menu\\next2.bmp",
		"BC\\gameOver.bmp", "plus.bmp", "cactus.bmp", "thorn.bmp", "eagle\\eagle 2.bmp", "bomb\\images-removebg-preview.png",
		"pause\\pause__1_-removebg-preview.png", "puzzle\\images.jpg" };
	for (int i = 0; i < ARRAY_COUNT(single); i++)
		if (!fileExists(single[i])) missing.push_back(single[i]);
	for (int i = 0; i < 4; i++)
	{
		if (!fileExists(PUZZLES[i].base))   missing.push_back(PUZZLES[i].base);
		if (!fileExists(PUZZLES[i].piece))  missing.push_back(PUZZLES[i].piece);
		if (!fileExists(PUZZLES[i].solved)) missing.push_back(PUZZLES[i].solved);
	}
	if (missing.empty()) return;

	std::string msg = "These game files were not found (the game starts anyway,\nbut they will not be drawn):\n\n";
	for (size_t i = 0; i < missing.size() && i < 12; i++) msg += "  " + missing[i] + "\n";
	if (missing.size() > 12)
	{
		char more[64];
		sprintf(more, "  ... and %d more\n", (int)missing.size() - 12);
		msg += more;
	}
	msg += "\nRun the game from the folder that contains the asset folders.";
	MessageBoxA(NULL, msg.c_str(), "Missing files", MB_OK | MB_ICONWARNING);
}

// ----------------------------------------------------------- 7. game logic ---
static bool gameplayActive()  { return screen == SCR_PLAY && !gameover; }
static bool keyIsDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
static bool coinsVisible()    { return stage != STAGE_TREASURE; }

static void resetEagle()
{
	eagle.called = eagle.dropped = eagle.bomb = false;
	eagle.x = SCREEN_W;  eagle.y = 550;
	eagle.bombX = 350;   eagle.bombY = 550;
	eagle.bombDy = 89;   eagle.bombFrame = 0;
}

static void resetFoe()
{
	foe.x = 0;                       // 0 = "off screen, waiting to come in" (see meleeStep)
	foe.y = activeSpec().startY;
	foe.frame = 0;
	foe.hits = 0;
	foeWait = 0;
	walkBlocked = false;
}

// ---- health: ONE value, hero.damage (0 = full .. PLAYER_MAX_DAMAGE = last life) ----
static void healPlayer(int n)
{
	hero.damage -= n;
	if (hero.damage < 0) hero.damage = 0;
}
static void drainHealth(int n)         // the price of a power: hurts, but never kills
{
	hero.damage += n;
	if (hero.damage > PLAYER_MAX_DAMAGE) hero.damage = PLAYER_MAX_DAMAGE;
}
static void killPlayer()
{
	sfxPlay(SFX_DEATH);
	hero.running = false;
	hero.damage = 0;
	gameover = true;
	paused = savePrompt = false;
	commitScore();
}
static void damagePlayer(int n)
{
	if (gameover) return;
	hero.damage += n;
	hero.flash = HIT_FLASH_TIME;
	hero.blink = HIT_BLINK_TIME;
	if (hero.damage > PLAYER_MAX_DAMAGE) killPlayer();
}

// ---- level flow --------------------------------------------------------------
static void startLevel(int lvl)
{
	level = lvl;
	screen = SCR_PLAY;
	stage = STAGE_ENEMY;
	paused = savePrompt = gameover = false;

	memset(&hero, 0, sizeof(hero));
	hero.x = 80;
	hero.y = GROUND_Y;
	hero.swingSpent = true;

	bgScroll = 0.0;
	treasureFrame = 0;
	levelTime = 0.0;
	resetFoe();

	coinPickup[0].x = (lvl == 1) ? 1250 : 500;
	coinPickup[1].x = (lvl == 1) ? 1260 : 510;
	coinPickup[0].wait = coinPickup[1].wait = 0;
	plusPickup.x = (lvl == 1) ? SCREEN_W + 100 + rand() % 100 : -1;
	plusPickup.wait = 0;

	hazard.kind  = (lvl == 2) ? HZ_CACTUS : (lvl == 3) ? HZ_THORN : (lvl == 4) ? HZ_SNAKE : HZ_NONE;
	hazard.x     = SCREEN_W + 100 + rand() % 100;
	hazard.y     = 125;
	hazard.frame = 0;
	hazard.wait  = 0;
	resetEagle();
}

static void newGame()
{
	bankedCoins = 0;
	startLevel(1);
}

static void nextLevel()
{
	bankedCoins += hero.coins;
	if (level < 4) startLevel(level + 1);
}

static bool loadGame()
{
	SaveData d;
	if (!readSave(d)) return false;
	bankedCoins = d.banked;
	startLevel(d.level);
	stage = (Stage)d.stage;
	hero.x = (float)d.heroX;
	hero.damage = d.damage;
	hero.coins = d.coins;
	if (stage != STAGE_ENEMY) resetFoe();
	if (stage == STAGE_BOSS)
	{
		const FoeSpec &s = activeSpec();
		foe.hits = d.foeHits < s.hp ? d.foeHits : s.hp - 1;
	}
	return true;
}

static void goMenu()
{
	commitScore();
	screen = SCR_MENU;
	paused = savePrompt = gameover = false;
	{ SaveData probe; gameHasSave = readSave(probe); }
}

// ---- foes -------------------------------------------------------------------
static void foeDefeated()
{
	if (stage == STAGE_ENEMY)
	{
		stage = STAGE_BOSS;
		resetFoe();
	}
	else
	{
		stage = STAGE_TREASURE;
		treasureFrame = 0;
		foe.x = 0;
		sfxPlay(SFX_FANFARE);
	}
}

static void foeHit(int n)
{
	foe.hits += n;
	if (foe.hits >= activeSpec().hp) foeDefeated();
}

struct Swing { bool fire, ice, slash; };
static Swing takeSwing()               // a swing is handed to exactly one foe tick
{
	Swing s = { false, false, false };
	if (!hero.swingSpent && hero.attack != ATK_NONE)
	{
		s.fire  = (hero.attack == ATK_FIRE);
		s.ice   = (hero.attack == ATK_ICE);
		s.slash = (hero.attack == ATK_SLASH);
		hero.swingSpent = true;
	}
	return s;
}

// fire and ice always land; the sword needs two taps (the second one is the hit)
static bool swingLands(const Swing &sw)
{
	if (sw.fire || sw.ice) return true;
	if (sw.slash && hero.combo >= 2) { hero.combo = 0; return true; }
	return false;
}

static void meleeStep(const FoeSpec &s, const Swing &sw)
{
	if (foe.x <= 0)                                   // waiting off screen
	{
		if (s.respawnWait == 0)
			foe.x = s.respawnX + rand() % 100;
		else
		{
			foe.x += 6;
			if (foeWait >= s.respawnWait) { foe.x = s.respawnX + rand() % 100; foeWait = 0; }
		}
	}

	foe.frame++;
	if (foe.frame == s.strikeFrame) damagePlayer(s.strikeDamage);

	bool awayFromHero = foe.x > hero.x + s.farDist || foe.x < hero.x - 50;   // (not named 'far': windows.h #defines it)
	if (awayFromHero)
	{
		if (foe.frame >= s.walkEnd) foe.frame = 0;
	}
	else if (foe.frame >= s.attackEnd)
	{
		foe.frame = s.attackStart;
		if (!gameover) sfxPlay(SFX_SWORD);
	}

	// the hero can hit it (and it blocks the hero's walk) inside this window
	if (foe.x <= hero.x + s.reach && foe.x >= hero.x && foe.x >= 0 && foe.y + s.yReach >= hero.y + hero.jumpY)
	{
		walkBlocked = true;
		if (swingLands(sw))
		{
			if (sw.fire) drainHealth(s.fireCost);
			if (sw.ice)  drainHealth(s.iceCost);
			foeHit(1);
		}
	}
}

static void medusaStep(const FoeSpec &s, const Swing &sw)   // stationary boss
{
	if (foe.x <= 0) foe.x = s.respawnX + rand() % 100;
	foe.frame++;
	if (foe.x >= MEDUSA_STOP_X)
	{
		if (foe.frame >= s.walkEnd) foe.frame = 0;
	}
	else
	{
		walkBlocked = true;                           // she stops walking and fights from here
		if (foe.frame >= s.attackEnd) foe.frame = s.attackStart;
	}
	if (hero.x >= foe.x - MEDUSA_RANGE && hero.x <= foe.x + MEDUSA_RANGE)
	{
		if (foe.frame == s.strikeFrame) damagePlayer(s.strikeDamage);
		if (swingLands(sw)) foeHit(1);
	}
}

static void foeStep()                                // 60 ms
{
	walkBlocked = false;
	Swing sw = takeSwing();
	if (!gameplayActive() || paused || stage == STAGE_TREASURE) return;
	const FoeSpec &s = activeSpec();
	if (s.stationary) medusaStep(s, sw);
	else              meleeStep(s, sw);
}

// ---- pickups and hazards (30 ms) -------------------------------------------------
static void pickupStep()
{
	coinFrame = (coinFrame + 1) % 7;
	if (stage == STAGE_TREASURE) return;

	for (int k = 0; k < 2; k++)
	{
		Pickup &c = coinPickup[k];
		if (c.x <= 0)
		{
			if (c.wait >= 80) { c.x = SCREEN_W + rand() % 100; c.wait = 0; }
			continue;
		}
		bool inReach = hero.x > c.x - 150 && hero.x < c.x + 150;
		bool got  = (k == 0) ? (inReach && hero.y < 175 && hero.y + hero.jumpY < 175)   // walk into the low coin
		                     : (inReach && hero.y + hero.jumpY >= 190);                  // jump for the high coin
		if (got)
		{
			c.x = -1000;
			c.wait = 0;
			hero.coins++;
			sfxPlay(SFX_COIN);
		}
	}

	if (plusPickup.x <= 0)
	{
		if (plusPickup.wait >= 120) { plusPickup.x = 3000 + rand() % 100; plusPickup.wait = 0; }
	}
	else if (hero.x > plusPickup.x - 100 && hero.x < plusPickup.x + 100 && hero.y + hero.jumpY >= 230)
	{
		plusPickup.x = -1000;
		plusPickup.wait = 0;
		healPlayer(1);
	}

	switch (hazard.kind)
	{
	case HZ_CACTUS:
		if (hazard.x < 0)
		{
			hazard.x -= 5;
			if (hazard.wait >= 120) { hazard.x = SCREEN_W + rand() % 100; hazard.wait = 0; }
		}
		break;
	case HZ_THORN:
		if (hazard.x < 0) hazard.x = SCREEN_W + rand() % 100;
		break;
	case HZ_SNAKE:
		if (hazard.x <= 0) hazard.x = SCREEN_W + rand() % 100;
		hazard.frame = (hazard.frame + 1) % 9;
		break;
	default:
		break;
	}
	if (hazard.kind != HZ_NONE && hero.hurtTimer <= 0.0 &&
		hero.x > hazard.x - 12 && hero.x < hazard.x + 11 && hero.y < 130 && hero.y + hero.jumpY < 130)
	{
		hero.hurtTimer = HURT_COOLDOWN;
		damagePlayer(1);
	}
}

// ---- eagle bomb (200 ms) ---------------------------------------------------------
static void bombStep()
{
	if (!eagle.bomb) return;
	eagle.bombY -= eagle.bombDy;
	eagle.bombFrame++;
	if (eagle.bombFrame > 4)  eagle.bombDy = 0;
	if (eagle.bombFrame > 11) eagle.bomb = false;
	if (stage == STAGE_BOSS && foe.x >= 350 && foe.x <= 500) foeHit(2);
}

// ---- smooth movement (every frame) -------------------------------------------------
static void scrollWorld(double dt)
{
	static double acc100 = 0.0, acc120 = 0.0, acc90 = 0.0;
	acc100 += SCROLL_SPEED * dt;
	acc120 += SCROLL_SPEED * 1.2 * dt;
	acc90  += SCROLL_SPEED * 0.9 * dt;
	int d100 = (int)acc100; acc100 -= d100;
	int d120 = (int)acc120; acc120 -= d120;
	int d90  = (int)acc90;  acc90  -= d90;

	coinPickup[0].x -= d100;
	coinPickup[1].x -= d100;
	plusPickup.x    -= d100;
	const FoeSpec &s = activeSpec();
	foe.x -= (s.scrollPct == 120) ? d120 : (s.scrollPct == 100 ? d100 : 0);
	if (hazard.kind == HZ_CACTUS || hazard.kind == HZ_THORN) hazard.x -= d90;
	else if (hazard.kind == HZ_SNAKE)                        hazard.x -= d100;
	bgScroll += SCROLL_SPEED * dt;
}

static void moveCharacters(double dt)
{
	static double walkAcc = 0.0, snakeAcc = 0.0, eagleAcc = 0.0;
	if (stage != STAGE_TREASURE)
	{
		if (walkBlocked) walkAcc = 0.0;
		else
		{
			walkAcc += WALK_SPEED * dt;
			int d = (int)walkAcc; walkAcc -= d;
			foe.x -= d;
		}
		if (hazard.kind == HZ_SNAKE)
		{
			snakeAcc += SNAKE_SPEED * dt;
			int d = (int)snakeAcc; snakeAcc -= d;
			hazard.x -= d;
		}
	}
	if (eagle.called && eagle.x > -400)
	{
		eagleAcc += EAGLE_SPEED * dt;
		int d = (int)eagleAcc; eagleAcc -= d;
		eagle.x -= d;
		if (!eagle.dropped && eagle.x <= 400) { eagle.dropped = true; eagle.bomb = true; }
	}
}

// ---- hero -------------------------------------------------------------------------
static void heroUpdate(double dt)
{
	static double runTimer = 0.0, stepTimer = 0.0;
	double now = nowSec();
	if (hero.hurtTimer > 0.0) hero.hurtTimer -= dt;
	if (hero.blink > 0.0)     hero.blink -= dt;
	if (hero.flash > 0.0)     hero.flash -= dt;
	if (hero.combo > 0 && now - hero.lastSlashPress > 1.2) hero.combo = 0;   // a half-finished combo expires

	moveCharacters(dt);

	bool focused   = (GetActiveWindow() != NULL);
	bool wantLeft  = focused && (keyIsDown(VK_LEFT)  || keyIsDown('A'));
	bool wantRight = focused && (keyIsDown(VK_RIGHT) || keyIsDown('D'));
	if (wantLeft && wantRight) wantLeft = wantRight = false;
	if (hero.attack != ATK_NONE) wantLeft = wantRight = false;      // a swing roots the hero briefly

	if (hero.jumping)                                               // parabolic arc, apex = JUMP_HEIGHT
	{
		hero.jumpTime += dt;
		double s = hero.jumpTime / JUMP_DURATION;
		if (s >= 1.0) { hero.jumping = false; hero.rising = false; hero.jumpY = 0; }
		else { hero.jumpY = (int)(4.0 * JUMP_HEIGHT * s * (1.0 - s)); hero.rising = (s < 0.5); }
	}

	bool pinnable = (stage != STAGE_TREASURE);                      // (the hero runs free to the chest)
	if (wantRight)
	{
		hero.facingLeft = false;
		if (pinnable)
		{
			if (hero.x < PLAYER_PIN_X)
			{
				hero.x += (float)(PLAYER_SPEED * dt);
				if (hero.x > PLAYER_PIN_X) hero.x = PLAYER_PIN_X;
			}
			else if (level == 4 && stage == STAGE_BOSS)
				hero.x += (float)(120.0 * dt);                      // may creep toward Medusa
			else
			{
				hero.x -= (float)(240.0 * dt);                      // e.g. after loading a save
				if (hero.x < PLAYER_PIN_X) hero.x = PLAYER_PIN_X;
			}
		}
		else
			hero.x += (float)(PLAYER_SPEED * dt);
		if (hero.x > (float)(SCREEN_W - 80)) hero.x = (float)(SCREEN_W - 80);
		if (pinnable && hero.x >= 300.0f) scrollWorld(dt);

		// respawn timers count "steps while running right" at ~30 per second
		stepTimer += dt * 30.0;
		while (stepTimer >= 1.0)
		{
			stepTimer -= 1.0;
			coinPickup[0].wait++; coinPickup[1].wait++;
			plusPickup.wait++;    hazard.wait++;    foeWait++;
		}
	}
	else if (wantLeft)
	{
		hero.facingLeft = true;
		hero.x -= (float)(PLAYER_SPEED * dt);
		if (hero.x < 0.0f) hero.x = 0.0f;
	}
	hero.running = (wantLeft || wantRight);

	if (hero.running)                                               // run-cycle animation
	{
		runTimer += dt;
		while (runTimer >= RUN_FRAME_TIME)
		{
			runTimer -= RUN_FRAME_TIME;
			hero.runFrame = (hero.runFrame + 1) % 8;
		}
	}
	else runTimer = 0.0;
}

static void swingStep()                                             // 40 ms: attack and chest animation
{
	if (hero.attack != ATK_NONE)
	{
		int last = (hero.attack == ATK_FIRE) ? 5 : (hero.attack == ATK_SLASH) ? 3 : 4;
		hero.attackFrame++;
		if (hero.attackFrame >= last) { hero.attack = ATK_NONE; hero.attackFrame = 0; }
	}
	static int chestTick = 0;
	if (stage == STAGE_TREASURE && treasureFrame < 6)
	{
		if (++chestTick >= 2) { chestTick = 0; treasureFrame++; }
	}
}

// ---- the one game timer ---------------------------------------------------------------
//  Everything above runs from real elapsed time (dt), not from "once per timer
//  event": the logic is stepped at fixed rates with accumulators, so speeds no
//  longer depend on how precisely Windows fires the timer.
static void gameTick()
{
	static double last = 0.0;
	static double accIdle = 0.0, accSwing = 0.0, accFoe = 0.0, accPickup = 0.0, accBomb = 0.0;
	double now = nowSec();
	double dt = now - last;
	last = now;
	if (dt <= 0.0) return;
	if (dt > 0.05) dt = 0.05;                        // don't teleport after a hitch / window drag
	if (!gameplayActive() || paused) return;

	levelTime += dt;
	heroUpdate(dt);

	accIdle   += dt; while (accIdle   >= 0.100) { accIdle   -= 0.100; hero.idleFrame = (hero.idleFrame + 1) % 4; }
	accSwing  += dt; while (accSwing  >= 0.040) { accSwing  -= 0.040; swingStep(); }
	accFoe    += dt; while (accFoe    >= 0.060) { accFoe    -= 0.060; foeStep(); }
	accPickup += dt; while (accPickup >= 0.030) { accPickup -= 0.030; pickupStep(); }
	accBomb   += dt; while (accBomb   >= 0.200) { accBomb   -= 0.200; bombStep(); }
}

// ---- one-shot actions ---------------------------------------------------------------------
static void tryJump()
{
	if (!gameplayActive() || paused || hero.jumping) return;
	hero.jumping = true;
	hero.rising = true;
	hero.jumpTime = 0.0;
	sfxPlay(SFX_JUMP);
}

static void tryAttack(Attack kind)
{
	if (!gameplayActive() || paused || hero.attack != ATK_NONE) return;
	double now = nowSec();
	if (kind == ATK_FIRE)
	{
		if (level == 1 || now < hero.fireReady) return;        // the powers unlock on level 2
		hero.fireReady = now + FIRE_COOLDOWN;
	}
	else if (kind == ATK_ICE)
	{
		if (level == 1 || now < hero.iceReady) return;
		hero.iceReady = now + ICE_COOLDOWN;
	}
	hero.attack = kind;
	hero.attackFrame = 0;
	hero.swingSpent = false;
	sfxPlay(SFX_SLASH);
}

static void togglePause()
{
	if (!paused)
	{
		if (!gameplayActive()) return;
		paused = true;
		savePrompt = false;
		pauseHover = saveHover = -1;
	}
	else
	{
		paused = false;
		savePrompt = false;
	}
}

// ------------------------------------------------------------- 8. drawing ----
static void drawBackground(char names[][40])
{
	const int total = BG_SLICES * BG_SLICE_W;
	int off = ((int)bgScroll) % total;
	if (off < 0) off += total;
	for (int k = 0; k < BG_SLICES; k++)
	{
		int px = k * BG_SLICE_W - off;
		if (px < 0) px += total;
		iShowBMP(px, 0, names[k]);
		if (px > total - BG_SLICE_W) iShowBMP(px - total, 0, names[k]);   // slice straddles the seam
	}
}

static void drawHeroStand(int px, int py)
{
	if (hero.facingLeft)
	{
		char *leftFrame = SAFE(STAND_LEFT, hero.idleFrame);
		if (iFileExists(leftFrame)) { iShowBMP2(px, py, leftFrame, 0); return; }
		iShowBMP2Flip(px, py, SAFE(STAND, hero.idleFrame), 0);           // no left art: mirror the right-facing one
		return;
	}
	iShowBMP2(px, py, SAFE(STAND, hero.idleFrame), 0);
}

static void drawHero()
{
	if (hero.blink > 0.0 && ((int)(nowSec() * 14.0) & 1)) return;        // blink while hurt
	int x = (int)hero.x, y = (int)hero.y;
	if (hero.jumping)
	{
		int f = hero.rising ? 0 : 1;
		iShowBMP2(x, y + hero.jumpY, hero.facingLeft ? AJREV[f] : AJ[f], 0);
	}
	else if (hero.running)
	{
		if (hero.facingLeft) iShowBMP2(x, y + 7, SAFE(RUNREV, hero.runFrame), 0);
		else                 iShowBMP2(x, y,     SAFE(RUN,    hero.runFrame), 0);
	}
	else if (hero.attack == ATK_FIRE)  iShowBMP2(x + 20, y,      SAFE(FIRE,       hero.attackFrame), 0);
	else if (hero.attack == ATK_SLASH) iShowBMP2(x,      y,      SAFE(realattack, hero.attackFrame), 0);
	else if (hero.attack == ATK_ICE)   iShowBMP2(x,      y - 15, SAFE(iceattack,  hero.attackFrame), 0);
	else                               drawHeroStand(x, y);
}

static void drawHazard()
{
	if (stage == STAGE_TREASURE) return;
	switch (hazard.kind)
	{
	case HZ_CACTUS: bmp(hazard.x, hazard.y, "cactus.bmp"); break;
	case HZ_THORN:  bmp(hazard.x, hazard.y, "thorn.bmp");  break;
	case HZ_SNAKE:  img(hazard.x, hazard.y, 120, 58, SAFE(snake, hazard.frame)); break;
	default: break;
	}
}

static void drawFoeOrChest()
{
	if (stage == STAGE_TREASURE)
	{
		bmp(1000, 120, SAFE(treasure, treasureFrame));
		bmp(1000, 600, "menu\\next1.bmp");          // -> puzzle
		bmp(940,  600, "menu\\next2.bmp");          // -> main menu
		return;
	}
	const FoeSpec &s = activeSpec();
	iShowBMP2(foe.x - 100, foe.y + s.drawDY, s.frame(foe.frame), 0);
}

static void drawHud()
{
	bmp(535, 570, SAFE(ASD, hero.coins));                          // coins on this level
	bmp(50, 610, SAFE(health, hero.damage));                       // health bar
	if (stage == STAGE_BOSS) bmp(880, 640, activeSpec().hpBar(foe.hits));

	char buf[64];
	sprintf(buf, "Score %d   Best %d", runScore(), bestScore);
	iSetColor(255, 240, 150);
	text(960, 20, buf, GLUT_BITMAP_HELVETICA_12);

	if (hero.flash > 0.0)                                          // red frame flash when the hero is hit
	{
		iSetColor(220, 0, 0);
		iFilledRectangle(0, 0, SCREEN_W, 10);
		iFilledRectangle(0, SCREEN_H - 10, SCREEN_W, 10);
		iFilledRectangle(0, 0, 10, SCREEN_H);
		iFilledRectangle(SCREEN_W - 10, 0, 10, SCREEN_H);
	}
}

static const char *CONTROLS_HINT =
	"Move: arrows / A D    Jump: Space or Up    Sword: N, N    Fire: T    Ice: I    Pause: P or F1    Music: M";

static void drawEagle()
{
	if (stage == STAGE_BOSS && (level == 2 || level == 3))
		img(750, 620, 100, 100, "bomb\\images-removebg-preview.png");   // click it to call the eagle
	if (eagle.called) bmp(eagle.x, eagle.y, "eagle\\eagle 2.bmp");
	if (eagle.bomb)   img(eagle.bombX, eagle.bombY, 200, 200, SAFE(blust, eagle.bombFrame));
}

static void drawPause()
{
	if (!savePrompt)
	{
		img(300, 90, 700, 600, "pause\\pause__1_-removebg-preview.png");
		img(470, 340, 300, 100, "pause\\pause-(12)_01.jpg");            // resume
		img(440, 240, 300, 100, "pause\\pause_02.jpg");                 // sound
		bmp(745, 260, soundOn ? "pause\\Untitledo.bmp" : "pause\\off.bmp");
		img(470, 140, 300, 100, "pause\\pause_03.jpg");                 // quit to menu (asks to save)
		if (pauseHover == 0) img(470, 340, 300, 100, "pause\\pause-(11)_01.jpg");
		if (pauseHover == 1) img(440, 240, 300, 100, "pause\\pause-(10)_02.jpg");
		if (pauseHover == 2) img(470, 140, 300, 100, "pause\\pause-(10)_03.jpg");
		iSetColor(255, 240, 150);
		text(320, 105, musicOn ? "Music: ON  (M)" : "Music: OFF (M)", GLUT_BITMAP_HELVETICA_12);
	}
	else
	{
		img(400, 200, 400, 300, "pause\\Do_you_want_to_save_the_game-removebg-preview.png");
		img(465, 300, 130, 60, "pause\\Do-you-want-to-save-the-game-_2__01-removebg-preview.png");
		img(615, 300, 130, 60, "pause\\Do-you-want-to-save-the-game-_2__02-removebg-preview.png");
		if (saveHover == 0) img(465, 300, 130, 60, "pause\\Do-you-want-to-save-the-game-_3__01-removebg-preview.png");
		if (saveHover == 1) img(615, 300, 130, 60, "pause\\Do-you-want-to-save-the-game-_3__02-removebg-preview.png");
	}
	iSetColor(255, 240, 150);
	text(60, 40, CONTROLS_HINT, GLUT_BITMAP_HELVETICA_12);
}

static void drawGameOver()
{
	iShowBMP(0, 0, (char *)"BC\\gameOver.bmp");
	bmp(70, 600, "New folder\\option.bmp");
	char buf[64];
	sprintf(buf, "Score %d   Best %d", runScore(), bestScore);
	iSetColor(255, 255, 255);
	text(500, 60, buf);
}

static void drawPlay()
{
	char (*bg)[40] = (level == 1) ? image : (level == 2) ? image2 : (level == 3) ? image3 : image4;
	drawBackground(bg);

	if (stage != STAGE_TREASURE && plusPickup.x > -100) bmp(plusPickup.x - 20, 325, "plus.bmp");
	drawHero();
	drawHazard();
	if (coinsVisible())
	{
		if (coinPickup[0].x > -100) bmp(coinPickup[0].x - 100, 116, SAFE(coin, coinFrame));
		if (coinPickup[1].x > -100) bmp(coinPickup[1].x - (level == 1 ? 10 : 30), 245, SAFE(coin, coinFrame));
	}
	drawFoeOrChest();
	drawHud();
	drawEagle();

	if (level == 1 && levelTime < 8.0 && !paused)                  // controls reminder at the very start
	{
		iSetColor(255, 240, 150);
		text(60, 40, CONTROLS_HINT, GLUT_BITMAP_HELVETICA_12);
	}
	if (paused)   drawPause();
	if (gameover) drawGameOver();
}

static void drawTitle()
{
	static double lastChange = 0.0;
	static int cr = 255, cg = 255, cb = 255;
	double t = nowSec();
	if (t - lastChange > 0.05) { lastChange = t; cr = rand() % 255; cg = rand() % 255; cb = rand() % 255; }
	img(0, 0, SCREEN_W, SCREEN_H, "New folder\\start.jpg");
	iSetColor(cr, cg, cb);
	text(500, 70, "Press S Key", GLUT_BITMAP_TIMES_ROMAN_24);
}

// main menu: 7 buttons stacked from y = 540 down, 60 px apart
#define MENU_X 100
#define MENU_W 200
#define MENU_H  60
static int menuButtonY(int i) { return 540 - 60 * i; }

static void drawMenu()
{
	static const char *hoverImg[7] = {
		"New folder\\red-menu_01.jpg", "New folder\\red-menu_02.jpg", "New folder\\red-menu_03.jpg",
		"New folder\\red-menu_04.jpg", "New folder\\red-menu_05.jpg", "New folder\\red-menu_06.jpg",
		"New folder\\red-menu_07.jpg" };
	img(0, 0, SCREEN_W, SCREEN_H, "New folder\\menu2.bmp");
	img(MENU_X, 600, MENU_W, MENU_H, "New folder\\mainmenu.bmp");
	for (int i = 0; i < 7; i++)
	{
		const char *f = menu[i];
		if (i == 3 && !soundOn) f = menu[7];                        // "sound off" art
		img(MENU_X, menuButtonY(i), MENU_W, MENU_H, f);
	}
	if (menuHover >= 0)
	{
		const char *f = hoverImg[menuHover];
		if (menuHover == 3 && !soundOn) f = "New folder\\red sound off.bmp";
		img(MENU_X, menuButtonY(menuHover), MENU_W, MENU_H, f);
	}
	char buf[64];
	sprintf(buf, "Best score: %d", bestScore);
	iSetColor(255, 240, 150);
	text(MENU_X, 140, buf);
	text(MENU_X, 115, musicOn ? "Music: ON  (press M)" : "Music: OFF (press M)", GLUT_BITMAP_HELVETICA_12);
}

static void drawSubScreen()
{
	if (screen == SCR_STORY)
		img(0, 0, SCREEN_W, SCREEN_H, "menu\\st.jpg");
	else if (screen == SCR_CREDITS)
		img(0, 0, SCREEN_W, SCREEN_H, "menu\\cr.jpg");
	else // SCR_HELP
	{
		img(0, 0, SCREEN_W, SCREEN_H, helpPage == 1 ? "menu\\h2.jpg" : "menu\\h1.jpg");
		if (helpPage == 1) bmp(50, 350, "menu\\next2.bmp");
		else               bmp(1050, 350, "menu\\next1.bmp");
	}
	bmp(40, 50, "menu\\back1.bmp");
}

static void drawPuzzle()
{
	const PuzzleDef &p = PUZZLES[clampIndex(level - 1, 4)];
	img(0, 0, SCREEN_W, SCREEN_H, "puzzle\\images.jpg");
	if (!puzzleSolved)
	{
		img(500, 70, 500, 500, p.base);
		if (puzzleHeld) img(puzzlePx, puzzlePy, 250, 200, p.piece);   // dragged with the mouse
		else            img(99, 399, 250, 200, p.piece);              // waiting in its tray
	}
	else
	{
		img(500, 70, 500, 500, p.solved);
		bmp(100, 600, "menu\\next2.bmp");                              // back to the menu
		if (level < 4) bmp(1050, 600, "menu\\next1.bmp");              // next level
		else
		{
			iSetColor(255, 240, 150);
			text(430, 40, "All the missing pieces are restored!", GLUT_BITMAP_TIMES_ROMAN_24);
		}
	}
}

void iDraw()
{
	iClear();
	musicUpdate();
	switch (screen)
	{
	case SCR_TITLE:   drawTitle();     break;
	case SCR_MENU:    drawMenu();      break;
	case SCR_STORY:
	case SCR_HELP:
	case SCR_CREDITS: drawSubScreen(); break;
	case SCR_PLAY:    drawPlay();      break;
	case SCR_PUZZLE:  drawPuzzle();    break;
	}
}

// -------------------------------------------------------------- 9. input -----
//  Left/right are read from the real key state in heroUpdate(); only one-shot
//  keys are handled here.
void iKeyboard(unsigned char key)
{
	if (key == 'm' || key == 'M') { musicOn = !musicOn; return; }

	if (screen == SCR_TITLE)
	{
		if (key == 's' || key == 'S') screen = SCR_MENU;
		return;
	}
	switch (key)
	{
	case ' ': tryJump(); break;
	case 't': case 'T': tryAttack(ATK_FIRE); break;
	case 'n': case 'N':
		if (gameplayActive() && !paused) { hero.combo++; hero.lastSlashPress = nowSec(); }
		tryAttack(ATK_SLASH);
		break;
	case 'i': case 'I': tryAttack(ATK_ICE); break;
	case 'p': case 'P': togglePause(); break;
	}
}

void iSpecialKeyboard(unsigned char key)
{
	if (key == GLUT_KEY_F1) togglePause();
	else if (key == GLUT_KEY_UP) tryJump();
}

// puzzle piece: dragged with the mouse, dropped on the marked spot of the picture
static bool pieceOnTarget(int mx, int my)
{
	const PuzzleDef &p = PUZZLES[clampIndex(level - 1, 4)];
	return inRect(mx, my, p.tx, p.ty, p.tw, p.th) &&
		puzzlePx >= 500 && puzzlePx <= 1000 && puzzlePy >= 70 && puzzlePy <= 570;
}

void iMouseMove(int mx, int my)                       // mouse moved with a button held
{
	if (screen == SCR_PUZZLE && puzzleHeld && !puzzleSolved)
	{
		puzzlePx = mx - 60;
		puzzlePy = my - 60;
	}
}

static void finishGameToMenu()                        // after the last puzzle
{
	bankedCoins += hero.coins;
	hero.coins = 0;
	goMenu();
}

static void clickMenu(int mx, int my)
{
	for (int i = 0; i < 7; i++)
	{
		if (!inRect(mx, my, MENU_X, menuButtonY(i), MENU_W, MENU_H)) continue;
		switch (i)
		{
		case 0: if (gameHasSave) loadGame(); break;               // continue
		case 1: newGame(); break;
		case 2: screen = SCR_STORY; break;
		case 3: soundOn = !soundOn; musicOn = soundOn; break;     // master switch; M changes music alone afterwards
		case 4: screen = SCR_HELP; helpPage = 0; break;
		case 5: screen = SCR_CREDITS; break;
		case 6: exit(0);
		}
		return;
	}
}

static void clickPlay(int mx, int my)
{
	if (gameover)
	{
		if (inRect(mx, my, 70, 600, 70, 48)) goMenu();
		return;
	}
	if (paused)
	{
		if (savePrompt)
		{
			if (inRect(mx, my, 465, 300, 130, 60))      { writeSave(); goMenu(); }   // yes
			else if (inRect(mx, my, 615, 300, 130, 60)) { goMenu(); }                // no: keep any older save as it is
			return;
		}
		if (inRect(mx, my, 470, 340, 300, 100))      togglePause();                  // resume
		else if (inRect(mx, my, 440, 240, 375, 100)) { soundOn = !soundOn; musicOn = soundOn; }
		else if (inRect(mx, my, 470, 140, 300, 100)) savePrompt = true;
		return;
	}
	if (stage == STAGE_BOSS && (level == 2 || level == 3) && inRect(mx, my, 750, 620, 100, 100))
		eagle.called = true;
	if (stage == STAGE_TREASURE)
	{
		if (inRect(mx, my, 1000, 600, 50, 53))                                       // -> puzzle
		{
			screen = SCR_PUZZLE;
			puzzleHeld = puzzleSolved = false;
			puzzlePx = 100; puzzlePy = 400;
		}
		else if (inRect(mx, my, 940, 600, 50, 53)) { bankedCoins += hero.coins; hero.coins = 0; goMenu(); }
	}
}

static void clickPuzzle(int mx, int my)
{
	if (!puzzleSolved)
	{
		if (!puzzleHeld)
		{
			if (inRect(mx, my, 100, 400, 250, 200))                                  // pick the piece up
			{
				puzzleHeld = true;
				puzzlePx = mx - 60; puzzlePy = my - 60;
			}
		}
		else if (pieceOnTarget(mx, my)) { puzzleSolved = true; puzzleHeld = false; }
		return;
	}
	if (level < 4 && inRect(mx, my, 1050, 600, 50, 53))      nextLevel();
	else if (inRect(mx, my, 100, 600, 50, 53))
	{
		if (level >= 4) finishGameToMenu();
		else { bankedCoins += hero.coins; hero.coins = 0; goMenu(); }
	}
}

void iMouse(int button, int state, int mx, int my)
{
	if (button != GLUT_LEFT_BUTTON) return;

	if (state == GLUT_UP)                                // dropping the dragged piece
	{
		if (screen == SCR_PUZZLE && puzzleHeld && !puzzleSolved && pieceOnTarget(mx, my))
		{
			puzzleSolved = true;
			puzzleHeld = false;
		}
		return;
	}
	if (state != GLUT_DOWN) return;

	switch (screen)
	{
	case SCR_MENU:    clickMenu(mx, my);   break;
	case SCR_STORY:
	case SCR_CREDITS:
		if (inRect(mx, my, 40, 50, 100, 60)) screen = SCR_MENU;
		break;
	case SCR_HELP:
		if (inRect(mx, my, 40, 50, 100, 60)) screen = SCR_MENU;
		else if (helpPage == 0 && inRect(mx, my, 1050, 350, 50, 53)) helpPage = 1;
		else if (helpPage == 1 && inRect(mx, my,   50, 350, 50, 53)) helpPage = 0;
		break;
	case SCR_PLAY:    clickPlay(mx, my);   break;
	case SCR_PUZZLE:  clickPuzzle(mx, my); break;
	default: break;
	}
}

void iPassiveMouseMove(int mx, int my)                // hover highlights
{
	menuHover = -1;
	if (screen == SCR_MENU)
	{
		for (int i = 0; i < 7; i++)
			if (inRect(mx, my, MENU_X, menuButtonY(i), MENU_W, MENU_H))
			{
				if (i != 0 || gameHasSave) menuHover = i;
				break;
			}
	}
	pauseHover = saveHover = -1;
	if (screen == SCR_PLAY && paused)
	{
		if (!savePrompt)
		{
			if (inRect(mx, my, 470, 340, 300, 100))      pauseHover = 0;
			else if (inRect(mx, my, 470, 240, 300, 100)) pauseHover = 1;
			else if (inRect(mx, my, 470, 140, 300, 100)) pauseHover = 2;
		}
		else
		{
			if (inRect(mx, my, 465, 300, 130, 60))      saveHover = 0;
			else if (inRect(mx, my, 615, 300, 130, 60)) saveHover = 1;
		}
	}
}

// ---------------------------------------------------------------- 10. main ---
int main()
{
	srand((unsigned)time(NULL));
	checkAssets();
	loadBestScore();
	SaveData probe;
	gameHasSave = readSave(probe);

	iSetTimer(16, gameTick);          // the only game timer: everything is stepped from real elapsed time
	iInitialize(SCREEN_W, SCREEN_H, (char *)"Assassin's Creed-The Missing Pieces");
	iStart();
	return 0;
}