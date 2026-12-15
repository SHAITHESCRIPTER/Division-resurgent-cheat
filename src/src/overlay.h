#pragma once
#include <windows.h>
bool ovInit(HINSTANCE hInst);
void ovShutdown();
void ovBegin();
void ovEnd();
void ovTrackGameWindow(HWND game);
void ovSetClickThrough(bool on);
extern HWND ovWnd;
