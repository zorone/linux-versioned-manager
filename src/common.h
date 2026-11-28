#ifndef __LINUX_VER_MAN_COMMON
    #define __LINUX_VER_MAN_COMMON

    #include <stdio.h>

    // https://stackoverflow.com/a/30960382
    // #define _XOPEN_SOURCE_EXTENDED

    #ifdef __MINGW32__
        #include <ncurses/ncurses.h>
    #else
        #include <curses.h>
    #endif

    typedef struct {
        const char* str;
        const unsigned int len;
    } nstr;

    typedef struct {
        const size_t count; 
        nstr list[4096];
    } nstrArray_t;

    typedef struct {
        union {
            int row;
            int y;
        };
        union {
            int col;
            int x;
        };
    } pos_t;

    typedef struct {
        WINDOW* win;
        const char* winName;
        const nstr winTitle;
        pos_t startPos;
        pos_t endPos;
        pos_t prevEndPos;
    } win_t;

    typedef struct {
        nstr* title;
        size_t count;
        nstr* contents[4096];
    } tabData_t;

    typedef struct {
        size_t count;
        tabData_t tabs[16];
    } tabsList_t;

    nstr createNstr(char* str);
    nstrArray_t createNstrList(char** strList);
    tabData_t* createTabDataList(nstrArray_t* tabNamesList, size_t tabsCount);
#endif