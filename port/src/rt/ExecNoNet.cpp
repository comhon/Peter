// Features of the original runtime that the portable runtime does not offer: network play (DirectPlay), UDP, the serial port,
// the sound mixer and the CD player.  The commands exist (programs that use them still run), they do nothing and the queries
// give empty values.
#include "Main.h"

CString DirectPlayConnects;				// the list of connections
CString DirectPlayConnectsAkt;			// the active connection
CString DirectPlayGames;				// the list of games
CString DirectPlayGamesAkt;				// the active game

double GetMixCtrlVal() { return 0; }
void SetMixCtrlVal(double val) { }

void ComSend(BYTE data) { }
BYTE ComReceive() { return 0; }

void DirectSendData(BYTE* data, int n) { }
void DirectSend(int id) { }
void DirectReceiveData(BYTE* data, int n) { MemFill(data, n, 0); }
int DirectReceive() { return -1; }
void SetPlayerAct(CString txt) { }
void SetPlayerMax(int n) { }
void SetGameN(int n, int i) { }
void SetGameL(bool n, int i) { }
void SetGameAct(CString txt) { }
bool DirectPlayEnumGames() { return false; }
void SetConnectAct(CString txt) { }
bool DirectPlayConInit() { return false; }

void SendUDP(const void* data, int len) { }
