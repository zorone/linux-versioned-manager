#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include "common.h"
#include "ui.h"

typedef struct sigaction sigaction_t;

static nstr* variantSelectorTitlePtr = 0;
static nstr* versionSelectorTitlePtr = 0;
win_t mainScreen = {0};
win_t variantSelectorWin  = {0};
win_t variantSelectorInfo = {0};
win_t versionSelectorWin  = {0};
win_t versionSelectorInfo = {0};

static nstrArray_t* nstrArrayPtr = 0;

int refreshFlag = 0;

// https://stackoverflow.com/a/13707598
static void handler(int signum) {
    switch(signum) {
        case SIGWINCH:
            if (!refreshFlag) refreshFlag = 1;
            break;
        default:
    }
}

int main(int argc, char* argv[]) {
    sigaction_t sa = { .sa_handler=handler };
    sigaction(SIGWINCH, &sa, NULL);
    
    nstr variantSelectorTitle = createNstr("kernel varients"); 
    variantSelectorTitlePtr = &variantSelectorTitle;
    nstr versionSelectorTitle = createNstr("kernel versions"); 
    versionSelectorTitlePtr = &versionSelectorTitle;

    setlocale(LC_ALL, "");
    initscr(); cbreak(); noecho();
    keypad(stdscr, TRUE);

    mainScreen.win = newwin(LINES, COLS, 0, 0);
    mainScreen.startPos = (pos_t){0, 0};
    mainScreen.endPos   = (pos_t){LINES, COLS};
    mainScreen.prevEndPos = mainScreen.endPos;
    nodelay(mainScreen.win, TRUE);

    variantSelectorWin.win = subwin(mainScreen.win, LINES, 24, 0, 0);
    variantSelectorWin.startPos   = (pos_t){0, 0};
    variantSelectorWin.endPos     = (pos_t){LINES, 24};
    variantSelectorWin.prevEndPos = variantSelectorWin.endPos;

    variantSelectorInfo.win = subwin(variantSelectorWin.win, LINES-4, 20, 2, 2);
    variantSelectorInfo.startPos   = (pos_t){0, 0};
    variantSelectorInfo.endPos     = (pos_t){LINES-4, 20};
    variantSelectorInfo.prevEndPos = variantSelectorInfo.endPos;

    versionSelectorWin.win = subwin(mainScreen.win, LINES, COLS-24, 0, 24);
    versionSelectorWin.startPos   = (pos_t){0, 0};
    versionSelectorWin.endPos     = (pos_t){LINES, COLS-24};
    versionSelectorWin.prevEndPos = versionSelectorWin.endPos;

    versionSelectorInfo.win = subwin(versionSelectorWin.win, LINES-4, COLS-28, 2, 26);
    versionSelectorInfo.startPos   = (pos_t){0, 0};
    versionSelectorInfo.endPos     = (pos_t){LINES-4, COLS-28};
    versionSelectorInfo.prevEndPos = versionSelectorInfo.endPos;
    
    customBorder(variantSelectorWin.win, variantSelectorTitlePtr, &variantSelectorWin);
    customBorder(versionSelectorWin.win, versionSelectorTitlePtr, &versionSelectorWin);
    refresh();
    wsyncup(variantSelectorInfo.win);
    wsyncup(versionSelectorInfo.win);
    wrefresh(mainScreen.win);

    while(getch() != 'q') {
        if(refreshFlag) resizeScreen();
    };
    endwin();
    return 0;
}

// https://stackoverflow.com/a/65848356
// https://stackoverflow.com/a/73945800
nstr createNstr(char* str) {
    unsigned int len = strlen(str);
    return (nstr){ str, len };
}

nstrArray_t createNstrList(char** strList) {
    size_t count = 0;
    for( ; strList[count] != NULL; count++);
    nstr* dataTmp[4096];
    for(int i = 0; i < count; i++) {
        nstr tmp = createNstr(strList[i]);
        dataTmp[i] = &tmp;
    }
    return (nstrArray_t){count, (nstr*)dataTmp};
}

int customBorder(WINDOW* win, nstr* title, win_t* winInfo) {
    // Historical record
    // UNUSED: https://stackoverflow.com/a/69492307
    // UNUSED: https://stackoverflow.com/a/35712716
    cleanLingeringBorder(win, winInfo);
    winInfo->prevEndPos = winInfo->endPos;

    wmove(win, 0, 0);
    waddch(win, ACS_ULCORNER);
    if(title->len+8 <= winInfo->endPos.col) {
        waddch(win, ACS_HLINE);
        waddch(win, ACS_HLINE);
        waddch(win, ' ');
        waddnstr(win, title->str, title->len);
        waddch(win, ' ');
        whline(win, ACS_HLINE, winInfo->endPos.col-(6+title->len));
    }
    else whline(win, ACS_HLINE, winInfo->endPos.col-2);
    wmove(win, 0, winInfo->endPos.col-1);
    waddch(win, ACS_URCORNER);
    
    wmove(win, 1, 0);
    wvline(win, ACS_VLINE, winInfo->endPos.row-1);
    wmove(win, 1, winInfo->endPos.col-1);
    wvline(win, ACS_VLINE, winInfo->endPos.row-1);

    wmove(win, winInfo->endPos.row-1, 0);
    waddch(win, ACS_LLCORNER);
    whline(win, ACS_HLINE, winInfo->endPos.col-2);
    wmove(win, winInfo->endPos.row-1, winInfo->endPos.col-1);
    waddch(win, ACS_LRCORNER);

    return 0;
}

int cleanLingeringBorder(WINDOW* win, win_t* winInfo) {
    if(winInfo->prevEndPos.row < LINES) {
        wmove(win, winInfo->prevEndPos.row-1, 1);
        for(int i = 1; i < winInfo->prevEndPos.col; i++) waddch(win, ' ');
    }
    if(winInfo->prevEndPos.col < COLS) {
        for(int i = 1; i < winInfo->prevEndPos.row; i++) {
            wmove(win, i, winInfo->prevEndPos.col-1);
            waddch(win, ' ');
        }
    }

    return 0;
}

int resizeScreen() {
    endwin();
    refresh();
    clear();
    mainScreen.endPos = (pos_t){LINES, COLS};
    variantSelectorWin.endPos  = (pos_t){LINES, 24};
    variantSelectorInfo.endPos = (pos_t){LINES-4, 20};
    versionSelectorWin.endPos  = (pos_t){LINES, COLS-24};
    versionSelectorInfo.endPos = (pos_t){LINES-4, COLS-28};
    delwin(variantSelectorInfo.win);
    delwin(versionSelectorInfo.win);
    delwin(versionSelectorWin.win);
    variantSelectorInfo.win = subwin(variantSelectorWin.win, LINES-4, 20, 2, 2);
    versionSelectorWin.win  = subwin(mainScreen.win, LINES, COLS-24, 0, 24);
    versionSelectorInfo.win = subwin(versionSelectorWin.win, LINES-4, COLS-28, 2, 26);
    wsyncup(variantSelectorInfo.win);
    wsyncup(versionSelectorInfo.win);
    customBorder(variantSelectorWin.win, variantSelectorTitlePtr, &variantSelectorWin);
    customBorder(versionSelectorWin.win, versionSelectorTitlePtr, &versionSelectorWin);
    refresh();
    wrefresh(variantSelectorWin.win);
    wrefresh(versionSelectorWin.win);

    refreshFlag = 0;
    return 0;
}