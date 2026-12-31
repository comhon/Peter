// "Make a program": the program of the game as a separate EXE (Windows), APK (Android) or ELF (Linux) (new file of the port)
#ifndef PROGMAKE_H
#define PROGMAKE_H

// the command of the menu: asks for the target, makes the program
void ProgMakeOnMake();

// the text of the dialog and of the menu in the language of the editor (English or Czech); FALSE = the text is not one of these
BOOL ProgMakeText(int id, CText* text);

// the state of the program as a text file for the application around the editor (the lessons check the work of the learner with it, ProgDump.cpp)
void ProgDumpOnCommand();

// the application around the editor has added or removed program files: the list of programs is read again (when no program is open)
void ProgRefreshOnCommand();

#endif
