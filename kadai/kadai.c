// ==================================================
// 【課題】キャラとテーマ曲を作ろう（このファイルがベース）
//
// 【これは何？】
//   星のドット絵と七夕をイメージしたテーマ曲を表示・再生する。
//
// 【動かし方】
//   cd kadai
//   gcc kadai.c -o kadai && ./kadai
//     → 曲が流れて、キャラが自動で動く（止めるときは control＋C）
//
// 【書き換えるところ】
//   ① テーマ曲：下の theme[] のMML
//   ② 色：#define の数字（dot/dot12.c で256色の見本が見られる）
//   ③ キャラ：配列 dot の中身（32×32、2枚）
//   ④ 動きの速さ：SPEED（1コマを表示する時間。マイクロ秒）
//
// 【自分で決めること】
//   ・何を紹介するキャラにする？（場所・人・もの・自分の好きなこと…なんでもOK）
//   ・そのキャラに合う曲は、どんな感じ？（速さ・音色・明るい／暗い）
// ==================================================
#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include "../mml/mml_lib.h"

#define FRAMES 2     // 絵の枚数
#define ICON_SIZE 32 // アイコンの縦横サイズ
#define LOOPS 120    // 1コマ0.125秒で約15秒表示
#define SPEED 125000 // 1コマの表示時間（マイクロ秒）
#define BEAT_STEPS 5 // 5コマごとに1拍（96 BPM）
#define ICON_FRAME_STEPS 3

#define _ 17
#define K 16
#define Y 220
#define H 226
#define S 51
// _ 背景（夜空）　K 星の輪郭　Y 星の本体　H 星の光　S きらめき

static const char dot[FRAMES][ICON_SIZE][ICON_SIZE + 1] = {
    {
        "................................",
        "...............#................",
        "...............#................",
        "..............#H#...............",
        "..............#H#...............",
        "..............#H#...............",
        "...S.........#HHY#..............",
        "..SSS........#HHY#..............",
        "...S........#HHHYY#.............",
        "............#HHHYY#.............",
        "........####HHHHYYY####.........",
        "..######HHHHHHHHYYYYYYY######...",
        "...##HHHHHHHHHHHYYYYYYYYYY##....",
        ".....#HHHHHHHHHHYYYYYYYYY#......",
        "......#HHHHHHHHHYYYYYYYY#.......",
        ".......#HH############Y#........",
        "........#YY#S#YYYY#S#Y#.........",
        ".........#YY#YYYYYY#Y#..........",
        ".........#YYYYYYYYYYY#..........",
        ".........#YYYYYYYYYYY#..........",
        ".........#YYYYYYYYYYY#..........",
        "........#YYYYYY#YYYYYY#.........",
        "........#YYYY##.##YYYY#.........",
        "........#YY##.....##YY#.....S...",
        "........#Y#.........#Y#....SSS..",
        ".......###...........###....S...",
        ".......#...............#........",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
    },
    {
        "................................",
        "...............#................",
        "...............#................",
        "..............#Y#...............",
        "..............#Y#...............",
        "..............#Y#...............",
        ".............#YYH#..........S...",
        ".............#YYH#.........SSS..",
        "............#YYYHH#.........S...",
        "............#YYYHH#.............",
        "........####YYYYHHH####.........",
        "..######YYYYYYYYHHHHHHH######...",
        "...##YYYYYYYYYYYHHHHHHHHHH##....",
        ".....#YYYYYYYYYYHHHHHHHHH#......",
        "......#YYYYYYYYYHHHHHHHH#.......",
        ".......#YY############H#........",
        "........#YY#S#YYYY#S#Y#.........",
        ".........#YY#YYYYYY#Y#..........",
        ".........#YYYYYYYYYYY#..........",
        ".........#YYYYYYYYYYY#..........",
        ".........#YYYYYYYYYYY#..........",
        "........#YYYYYY#YYYYYY#.........",
        "........#YYYY##.##YYYY#.........",
        "...S....#YY##.....##YY#.........",
        "..SSS...#Y#.........#Y#.........",
        "...S...###...........###........",
        ".......#...............#........",
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
    },
};

static const char *vertical_text[] = {
    "お", "前", "に", "は", "で", "き", "る", "か", "も", "し", "れ",
    "な", "い", "が", "、", "俺", "は", "で", "き", "る", "ぜ"};

int main(void)
{
  // ① 七夕の星空をイメージしたオリジナル曲
  char theme[] =
      "T96 @4 Q6 V6 O5 L8"
      "G4. B8 D8 G8"
      "A4. G8 E8 D8"
      "B4. D8 >G8 F+8"
      "<D4. E8 G8 D8"
      "G4. B8 D8 G8"
      "A4. G8 E8 D8"
      "B4. D8 >G8 F+8"
      "<D4. E8 G8 D8";
  mml_to_wav(theme, "theme.wav");

  pid_t player = fork();
  if (player == -1)
  {
    perror("fork");
    return 1;
  }
  if (player == 0)
  {
    execlp("afplay", "afplay", "-v", "0.25", "theme.wav", (char *)NULL);
    perror("afplay");
    _exit(127);
  }

  // ② キャラのアニメを表示する
  static char buf[1 << 15];
  setvbuf(stdout, buf, _IOFBF, sizeof(buf));

  const int text_length = sizeof(vertical_text) / sizeof(vertical_text[0]);
  const int text_start = (ICON_SIZE - text_length) / 2;
  for (int k = 0; k < LOOPS; k++)
  {
    int visible_chars = k / BEAT_STEPS + 1;
    if (visible_chars > text_length)
      visible_chars = text_length;

    printf("\e[H\e[J\e[?7l"); // 画面消去
    for (int y = 0; y < ICON_SIZE; y++)
    {
      for (int x = 0; x < ICON_SIZE; x++)
      {
        char pixel = dot[(k / ICON_FRAME_STEPS) % FRAMES][y][x];
        int color = pixel == '#'   ? K
                    : pixel == 'Y' ? Y
                    : pixel == 'H' ? H
                    : pixel == 'S' ? S
                                   : _;
        printf("\e[48;5;%dm  \e[0m", color);
      }
      printf("  ");
      for (int i = 0; i < visible_chars; i++)
      {
        int text_row = text_start + i;
        if (y == text_row)
        {
          printf("%s", vertical_text[i]);
          break;
        }
      }
      printf("\n");
    }
    fflush(stdout);
    usleep(SPEED); // 少し待ってから次のコマへ
  }
  return 0;
}
