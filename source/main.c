/*
 *  Zdrojový soubor hry Šibenice se vstupní funkcí main()
 *
 *  Zajišťuje:
 *  - přepnutí pracovního adresáře do složky programu
 *  - zpracování argumentů příkazové řádky
 *  - měření doby běhu programu
 *  - nastavení velikosti okna emulátoru terminálu
 *  - obsluhu hlavního menu
 *  - akce vykonávané před ukončením programu
 *    (uvolnění dynamické paměti, uložení dat atd.)
 *
 */


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#if defined(_MSC_VER) || defined(__WATCOMC__)
  #include <direct.h>
#else
  #include <unistd.h>
#endif
#include "./globconf.h"  /* globální nastavení */
#include "./libs/ansi_fmt.h"  /* různé escape sekvence pro terminál */
#include "./menu/men_glob.h"  /* hlavní herní menu */
#include "./help/napoveda.h"  /* herní nápověda */
#include "./game/hra.h"  /* průběh hry */
#include "./game/game_tui/game_tui.h"  /* vykreslování elementů TUI */
#include "./tui/hlavicka.h"  /* vykreslování hlavičky s volitelnými texty */
#include "./stats/stats.h"  /* modul s herními statistikami */
#include "./libs/term_set.h"  /* nastavení titulku a rozměrů terminálu */


/* GLOBÁLNÍ PROMĚNNÉ */


#if TERM_SET == 1    /* logika nastavení v globconf.h */
  int term_set = 1;  /* zapne nastavení rozměrů a titulku terminálu */
#else
  int term_set = 0;
#endif
#if TERM_COLOR == 1
  int term_color_zap = 1;
#else
  int term_color_zap = 0;
#endif

#ifndef OS_DOS
  int nastaveni_tabskore = 0;  /* když 1, skóre se vykresluje do tabulky */
#else
  int nastaveni_tabskore = 1;  /* když 1, skóre se vykresluje do tabulky */
#endif


struct tm *p_tmcas = NULL;


/*********************/


/* hlavičky lokálních funkcí */

/* zpracuje argumenty předané
   z příkazové řádky */
static void zpracuj_argumenty(int argc, char *argv_orig[]);

/* přepne do adresáře se spustitelným souborem
   kvůli korekci relativních cest */
static void prepni_adresar(int argc, char *argv[]);

#if TERM_SET == 1
  /* rozmery okna emulatoru terminalu [x_sloupce, y_radky] */
  static int term_rozmery[2] = { TERM_SIRKA, TERM_VYSKA };
#endif


/* vstupní bod aplikace */

int main(int argc, char *argv[])
{
  /* čas začátku běhu programu */
  time_t cas_spusteni = time(NULL);
  VOLBY_MENU volba_menu = MENU_MENU;

  /* přepnutí do složky s programem */
  prepni_adresar(argc, argv);

  /* zpracování argumentů CLI */
  zpracuj_argumenty(argc, argv);

  #ifdef OS_WEB
    /* vypnutí bufferování pro okamžitý výstup (např. Emscripten) */
    setvbuf(stdout, NULL, _IONBF, 0);  /* stdout */
    setvbuf(stderr, NULL, _IONBF, 0);  /* stderr - pro jistotu */
  #endif

  #if TERM_SET == 1
    /* inicializace ConHost na Windows či uložení rozměrů UN*X terminálu */
    term_init();
  #endif

  /* nastavení terminálu (může změnit přepínač při spuštění) */
  #if TERM_SET == 1
    if (term_set == 1) {
      term_title(TERM_TITLE);
      term_size(term_rozmery[0], term_rozmery[1]);
      term_font(TERM_FONT, TERM_FONT_SZ, TERM_FONT_B);
    }
  #endif

  /* vymaže obrazovku */
  vymaz_obr();
  /* inicializace generátoru pseudonáhodných čísel */
  srand((unsigned) time(NULL));
  /* inicializace modulu statistik */
  stats_nastav();

  /* hlavní menu */

  while (volba_menu != MENU_KONEC)
  {
    switch (volba_menu = menu())
    {
      case MENU_HRA:
        /* nastaví parametry hry */
        hra_nastav(POCET_KOL, POCET_ZIVOTU);
        /* spustí hru */
        hra_vysledek(hra_start());
        break;

      case MENU_STATS:
        vymaz_obr();
        stats_vypis(false);
        break;

      case MENU_NAPOVEDA:
        /* zobrazí nápovědu */
        napoveda();
        break;

      /* provede se, když je volba neplatná */
      default:
        vymaz_obr();
        break;
    }
  }

  /* akce před ukončením programu */

  vymaz_obr();
  stats_uloz();
  konec();
  /* zobrazení doby běhu programu */
  p_tmcas = gmtime((cas_spusteni = time(NULL) - cas_spusteni, &cas_spusteni));
  fputs(ansi_format(ANSI_INVER)
        , stdout);
  printf(DOBA_INFO);
  fputs(ansi_format(ANSI_RESET)
        , stdout);
  puts("\n\n");
  fputs(PROMPT_ENTER_KONEC, stdout);
  cekej_enter();
  if (term_color_zap) {
    term_barvy_reset();
  }
  if (term_set == 1) {
    term_size_reset();
  }
  vymaz_obr();
  #ifdef OS_WEB  /* je třeba stisknout tlačítko na webu */
    printf("Stiskni tlacitko RESTART vpravo dole...");
    puts(" \xF0\x9F\x98\x89");  /* smajlík '😉' z Unicode */
  #endif

  return 0;
}  /* main() */


/* definice lokálních funkcí */


/* aktivuje přepínač [-m | --min] */
static void zapni_arg_min(void)
{
  nastaveni_tabskore = 1;  /* zobrazi mensi herni obrazovku pro 80x25 zn. */
  #if TERM_SET == 1
    if (term_set == 1) {
      term_rozmery[0]  = TERM_SIRKA_DOS;  /* rozmery okna jako v DOS */
      term_rozmery[1]  = TERM_VYSKA_DOS;
    }
  #endif
}

/* aktivuje přepínač [-b | --barvy] */
static void zapni_arg_barvy(void)
{
  #if TERM_SET == 1
    term_set = 0;
  #endif
}


/* parsuje přítomné argumenty CLI */
static void zpracuj_argumenty(int argc, char *argv_orig[])
{
  int i, j, buffer_pozice = 0;

  char buffer_argv[1000] = "";  /* pro zkopírování všech argumentů */
  char *argv[10];               /* pro ukazatele na začátky řetězců */

  /* převod na malá písmena a kopírování

     TODO:
     spíše odstranit a změnit fce. porovnávání řetězců (strcmp) u argumentů níže
     (i pro možnost přepínače s cestou k alternativnímu slovníku apod.) */

  if (argc > 1) {
    for (i = 0; i < argc; i++) {

      if (i >= arrlen(argv)) {  /* statické pole ukazatelů ! */
        #if TERM_SET == 1
          term_init();
          if (term_set == 1) {
            #ifdef OS_WIN
              term_title(TERM_TITLE);
              term_size(term_rozmery[0], term_rozmery[1]);
              term_font(TERM_FONT, TERM_FONT_SZ, TERM_FONT_B);
            #endif
          }
        #endif
        fprintf(stderr, "%s(): Prilis mnoho argumentu...\n", __func__);
        exit(1);
      }

      argv[i] = buffer_argv + buffer_pozice;
      for (j = 0; argv_orig[i][j] != '\0'; j++, buffer_pozice++) {
        if (buffer_pozice + 1 > arrlen(buffer_argv)) {
          /* při testech zjištěno, že je potřeba buffer o 2 bajty (znaky) větší
             než je délka nejdelšího argumentu (vč. +1 pro '\0') - neopraveno */
          #if TERM_SET == 1
            term_init();
            if (term_set == 1) {
              #ifdef OS_WIN
                term_title(TERM_TITLE);
                term_size(term_rozmery[0], term_rozmery[1]);
                term_font(TERM_FONT, TERM_FONT_SZ, TERM_FONT_B);
              #endif
            }
          #endif
          fprintf(stderr, "%s(): Nedostatecny buffer pro argumenty...\n", __func__);
          exit(1);
        }
        buffer_argv[buffer_pozice] = ((isupper(argv_orig[i][j]))
                                       ? tolower(argv_orig[i][j])
                                       : argv_orig[i][j]);
      }
      buffer_argv[buffer_pozice++] = '\0';
    }

    /* DEBUG - výpis pole argumentů */
      /*
      for (i = 0; i < argc; i++) {
        fprintf(stderr, "%d: \"%s\"\n", i, argv[i]);
      }
      */
    /* // DEBUG */
  }  /* // if (argc > 1) */


  /* implementace přepínačů */


  /* vypíše seznam dostupných přepínačů [-? | --help] */
  if (argc == 2 && (strcmp(ARG_SIGN_1 ARG_HLP_SIGN_1, argv[1]) == 0
                    || strcmp(ARG_SIGN_2 ARG_HLP_SIGN_2, argv[1]) == 0
                    || strcmp(ARG_SIGN_3 ARG_HLP_SIGN_1, argv[1]) == 0
                    || strcmp(ARG_SIGN_3 ARG_HLP_SIGN_2, argv[1]) == 0)) {

    #if TERM_SET == 1
      term_init();
      if (term_set == 1) {
        #ifdef OS_WIN
          term_title(TERM_TITLE);
          term_size(term_rozmery[0], term_rozmery[1]);
          term_font(TERM_FONT, TERM_FONT_SZ, TERM_FONT_B);
        #endif
      }
    #endif

    arg_hlp_text();
    putchar('\n');

    #if (defined(OS_WIN) && TERM_SET == 1)  /* čekání před zavřením okna */
      puts("\n");
      fputs(PROMPT_ENTER_KONEC, stdout);
      cekej_enter();
    #endif
    exit(0);
  }

  /* zobrazení hlavní nápovědy [-n | --navod] */
  if (argc == 2 && (strcmp(ARG_SIGN_1 ARG_MAN_SIGN_1, argv[1]) == 0
                    || strcmp(ARG_SIGN_2 ARG_MAN_SIGN_2, argv[1]) == 0
                    || strcmp(ARG_SIGN_3 ARG_MAN_SIGN_1, argv[1]) == 0
                    || strcmp(ARG_SIGN_3 ARG_MAN_SIGN_2, argv[1]) == 0)) {

    #if TERM_SET == 1
      term_init();
      if (term_set == 1) {
        term_title(TERM_TITLE);
        term_size(term_rozmery[0], term_rozmery[1]);
        term_font(TERM_FONT, TERM_FONT_SZ, TERM_FONT_B);
      }
    #endif

    napoveda();
    #ifdef OS_UNIX
      #if TERM_SET == 1
        if (term_set == 1) {
          term_size_reset();
          term_barvy_reset();
        }
      #endif
    #endif
    vymaz_obr();
    hlavicka_vykresli("Napoveda", TUI_HLAVICKA_TXT_P);
    putchar('\n');
    arg_hlp_text();
    putchar('\n');
    #if (defined(OS_WIN) && TERM_SET == 1)  /* čekání před zavřením okna */
      puts("");
      fputs(PROMPT_ENTER_KONEC, stdout);
      cekej_enter();
    #endif
    exit(0);
  }

  /* zobrazení herních statistik [-k | --kronika] */
  if (argc == 2 && (strcmp(ARG_SIGN_1 ARG_STA_SIGN_1, argv[1]) == 0
                    || strcmp(ARG_SIGN_2 ARG_STA_SIGN_2, argv[1]) == 0
                    || strcmp(ARG_SIGN_3 ARG_STA_SIGN_1, argv[1]) == 0
                    || strcmp(ARG_SIGN_3 ARG_STA_SIGN_2, argv[1]) == 0)) {
    /*
    #if TERM_SET == 1
      if (term_set == 1) {
        term_size(term_rozmery[0], term_rozmery[1]);
      }
    #endif
    */
    #if TERM_SET == 1
      term_init();
      if (term_set == 1) {
        #ifdef OS_WIN
          term_title(TERM_TITLE);
          term_size(term_rozmery[0], term_rozmery[1]);
          term_font(TERM_FONT, TERM_FONT_SZ, TERM_FONT_B);
        #endif
      }
    #endif

    if (stats_nastav()) {
      /* zjištění času poslední změny statistik */
      char s_cas[100] = "";
      time_t cas = time(NULL);
      p_tmcas = localtime(&cas);

      /*vymaz_obr();*/  /* nepraktické při přesměrování výstupu do soubor */
      sprintf(s_cas, "%02d.%02d.%d %02d:%02d"
                     , p_tmcas->tm_mday, p_tmcas->tm_mon + 1, p_tmcas->tm_year + 1900
                     , p_tmcas->tm_hour, p_tmcas->tm_min);
      hlavicka_vykresli("Statistiky", s_cas);
      putchar('\n');
      stats_vypis(true);
      stats_vycisti();
      putchar('\n');
    }
    else  puts(STATS_ZADNE_STATS "\n");

    #if (defined(OS_WIN) && TERM_SET == 1)  /* čekání před zavřením okna */
      puts("");
      fputs(PROMPT_ENTER_KONEC, stdout);
      cekej_enter();
    #endif
    exit(0);
  }

  /* vypíše informace o sestavení [-v | --version] */
  if (argc == 2 && (strcmp(ARG_SIGN_1 ARG_VER_SIGN_1, argv[1]) == 0
                    || strcmp(ARG_SIGN_2 ARG_VER_SIGN_2, argv[1]) == 0
                    || strcmp(ARG_SIGN_3 ARG_VER_SIGN_1, argv[1]) == 0
                    || strcmp(ARG_SIGN_3 ARG_VER_SIGN_2, argv[1]) == 0)) {

    #if TERM_SET == 1
      term_init();
      if (term_set == 1) {
        #ifdef OS_WIN
          term_title(TERM_TITLE);
          term_font(TERM_FONT, TERM_FONT_SZ, TERM_FONT_B);
        #endif
      }
    #endif
    printf(ARG_VER_TEXT);
    putchar('\n');

    #if (defined(OS_WIN) && TERM_SET == 1)  /* čekání před zavřením okna */
      puts("\n");
      fputs(PROMPT_ENTER_KONEC, stdout);
      cekej_enter();
    #endif
    exit(0);
  }

  /* vynutí spuštění v režimu malé herní obrazovky 80 x 25 zn. */
  /* [-m | --min] */
  if      (argc == 2 && (strcmp(ARG_SIGN_1 ARG_DOS_SIGN_1, argv[1]) == 0
                         || strcmp(ARG_SIGN_2 ARG_DOS_SIGN_2, argv[1]) == 0
                         || strcmp(ARG_SIGN_3 ARG_DOS_SIGN_1, argv[1]) == 0
                         || strcmp(ARG_SIGN_3 ARG_DOS_SIGN_2, argv[1]) == 0)) {

    zapni_arg_min();
  }

  /* vypne term_set: automatické nastavení velikosti okna, písma, barev */
  /* [-b | --barvy] */
  else if (argc == 2 && (strcmp(ARG_SIGN_1 ARG_TER_SIGN_1, argv[1]) == 0
                         || strcmp(ARG_SIGN_2 ARG_TER_SIGN_2, argv[1]) == 0
                         || strcmp(ARG_SIGN_3 ARG_TER_SIGN_1, argv[1]) == 0
                         || strcmp(ARG_SIGN_3 ARG_TER_SIGN_2, argv[1]) == 0)) {

    zapni_arg_barvy();
  }

  /* nastavi konkretni velikost okna terminalu */
  /* [-r | --rozmery] */
  else if (argc == 4 && (strcmp(ARG_SIGN_1 ARG_ROZ_SIGN_1, argv[1]) == 0
                         || strcmp(ARG_SIGN_2 ARG_ROZ_SIGN_2, argv[1]) == 0
                         || strcmp(ARG_SIGN_3 ARG_ROZ_SIGN_1, argv[1]) == 0
                         || strcmp(ARG_SIGN_3 ARG_ROZ_SIGN_2, argv[1]) == 0)) {

    /* byl zadán přepínač pro změnu chování term_set a zbývají dva argumenty,
       zjistíme tedy, zda se jedná o parsovatelné a správné hodnoty
       pro nastavení rozměrů okna */

    #if TERM_SET == 1

      term_set = 1;

      for (i = 0; i < 2; i++) {  /* načtení X y Y */
        /* argumenty jsou 4: "PATH [-r <X> <Y>]" */
        int argument = i + 2;
        if (sscanf(argv[argument], "%d", term_rozmery + i) != 1) {
          goto chybne_argumenty;
        }
        else if (term_rozmery[i] <= 0) {  /* přípustnost hodnot */
          goto chybne_argumenty;
        }
      }

    #endif
  }

  /* chybné argumenty */
  else if (argc > 1) {
    #if TERM_SET == 1
      term_init();
      if (term_set == 1) {
        #ifdef OS_WIN
          term_title(TERM_TITLE);
          term_size(term_rozmery[0], term_rozmery[1]);
          term_font(TERM_FONT, TERM_FONT_SZ, TERM_FONT_B);
        #endif
      }
    #endif
    chybne_argumenty:
    fputs(ERR_SIGN ERR_ARGUMENTY "\n", stderr);
    #ifdef OS_WIN
      puts("");  /* odřádkování */
      fputs(PROMPT_ENTER_KONEC, stdout);
      cekej_enter();
    #endif
    exit(1);
  }
}


static void prepni_adresar(int argc, char *argv[])
{
  #define CESTA_SIZE  1000

  char lomitko[2]        = "";    /* podoba lomítka v závislosti na OS */
  char cesta[CESTA_SIZE] = "";    /* buffer pro uložení path */
  char *p_char           = NULL;  /* pomocný ukazatel */

  /* nastavení podoby lomítka dle OS */
  #ifdef __DJGPP__
    lomitko[0] = '/';
  #elif defined(OS_DOS) || defined(OS_WIN)
    lomitko[0] = '\\';
  #else
    lomitko[0] = '/';
  #endif

  /* zjištění aktivní složky */
  (void) getcwd(cesta, sizeof(cesta));

  #if DEBUG == 1
    printf("--- %s(): ---\n", __func__);
    printf("Adresar 1: %s\n", cesta);
  #endif

  /* sestavení adresy dle specifik použitého OS */
  #if !defined(OS_WIN) && !defined(OS_DOS) && !defined(OS_MAC)
    strcat(cesta, lomitko);
    strcat(cesta, (argc > 0) ? argv[0] : "");
  #else
    strcpy(cesta, (argc > 0) ? argv[0] : "");
  #endif

  /* oříznutí konce adresy o název spustitelného souboru */
  p_char = strrchr(cesta, lomitko[0]);
  if (p_char != NULL)  *p_char = '\0';

  /* přepnutí adresáře */
  #if DEBUG == 1
    printf(
      "Adresar 2: %s\n"
      "-------------------------\n", cesta
    );
  #endif

  chdir(cesta);
}
