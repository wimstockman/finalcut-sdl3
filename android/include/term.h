// term.h - Replacement for Android, which has no termcap library
//
// The SDL3 backend draws its own window and never uses termcap, so these
// functions only report "capability not available". Add this directory to
// the include path for Android builds only: -Iandroid/include

#ifndef FINALCUT_ANDROID_TERM_H
#define FINALCUT_ANDROID_TERM_H

inline int tgetent (char*, const char*) { return 0; }
inline int tgetflag (const char*) { return 0; }
inline int tgetnum (const char*) { return -1; }
inline char* tgetstr (const char*, char**) { return nullptr; }
inline char* tgoto (const char*, int, int) { return nullptr; }
inline int tputs (const char*, int, int (*)(int)) { return 0; }

template <typename... Args>
inline char* tparm (Args...) { return nullptr; }

#endif  // FINALCUT_ANDROID_TERM_H
