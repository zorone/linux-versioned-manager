#include <locale.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include "common.h"
#include "ui.h"

typedef struct sigaction sigaction_t;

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

    const nstr variantSelectorTitle = createNstr("kernel varients"); 
    const nstr versionSelectorTitle = createNstr("kernel versions"); 
    
    win_t windows[] = {
        {.winName="mainScreen"},
        {.winName="variantSelectorWin", .winTitle=variantSelectorTitle},
        {.winName="variantSelectorInfo"},
        {.winName="versionSelectorWin", .winTitle=versionSelectorTitle},
        {.winName="versionSelectorInfo"}
    };

    nstrArray_t* nstrArrayPtr = NULL;
    
    setlocale(LC_ALL, "");
    initscr(); cbreak(); noecho();
    keypad(stdscr, TRUE);

    windows[0].win = newwin(LINES, COLS, 0, 0);
    windows[0].startPos = (pos_t){0, 0};
    windows[0].endPos   = (pos_t){LINES, COLS};
    windows[0].prevEndPos = windows[0].endPos;
    nodelay(windows[0].win, TRUE);

    windows[1].win = subwin(windows[0].win, LINES, 24, 0, 0);
    windows[1].startPos   = (pos_t){0, 0};
    windows[1].endPos     = (pos_t){LINES, 24};
    windows[1].prevEndPos = windows[1].endPos;

    windows[2].win = subwin(windows[1].win, LINES-4, 20, 2, 2);
    windows[2].startPos   = (pos_t){0, 0};
    windows[2].endPos     = (pos_t){LINES-4, 20};
    windows[2].prevEndPos = windows[2].endPos;

    windows[3].win = subwin(windows[0].win, LINES, COLS-24, 0, 24);
    windows[3].startPos   = (pos_t){0, 0};
    windows[3].endPos     = (pos_t){LINES, COLS-24};
    windows[3].prevEndPos = windows[3].endPos;

    windows[4].win = subwin(windows[3].win, LINES-4, COLS-28, 2, 26);
    windows[4].startPos   = (pos_t){0, 0};
    windows[4].endPos     = (pos_t){LINES-4, COLS-28};
    windows[4].prevEndPos = windows[4].endPos;
    
    customBorder(windows[1].win, &windows[1].winTitle, &windows[1]);
    customBorder(windows[3].win, &windows[3].winTitle, &windows[3]);
    refresh();
    wsyncup(windows[1].win);
    wsyncup(windows[3].win);
    wrefresh(windows[0].win);

    while(getch() != 'q') {
        if(refreshFlag) resizeScreen(windows);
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
    // return (nstrArray_t){count, dataTmp};
    return (nstrArray_t){0};
}

int customBorder(WINDOW* win, const nstr* title, win_t* winInfo) {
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

int resizeScreen(win_t windows[]) {
    endwin();
    refresh();
    clear();
    windows[0].endPos = (pos_t){LINES, COLS};
    windows[1].endPos  = (pos_t){LINES, 24};
    windows[2].endPos = (pos_t){LINES-4, 20};
    windows[3].endPos  = (pos_t){LINES, COLS-24};
    windows[4].endPos = (pos_t){LINES-4, COLS-28};
    delwin(windows[2].win);
    delwin(windows[4].win);
    delwin(windows[3].win);
    windows[2].win = subwin(windows[1].win, LINES-4, 20, 2, 2);
    windows[3].win  = subwin(windows[0].win, LINES, COLS-24, 0, 24);
    windows[4].win = subwin(windows[3].win, LINES-4, COLS-28, 2, 26);
    wsyncup(windows[2].win);
    wsyncup(windows[4].win);
    customBorder(windows[1].win, &windows[1].winTitle, &windows[1]);
    customBorder(windows[3].win, &windows[3].winTitle, &windows[3]);
    refresh();
    wrefresh(windows[1].win);
    wrefresh(windows[3].win);

    refreshFlag = 0;
    return 0;
}