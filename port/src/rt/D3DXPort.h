
// The DirectX drivers of the original (D3DX4.cpp ... D3DX8.cpp) use the Windows libraries and exist only in the Windows build
// (PET_WIN32_ORIGINAL).  Everywhere else the drivers are not available and the selection of the 3D interface goes on with the others.

#ifndef PET_WIN32_ORIGINAL

bool D3DX3Start(int type);
bool D3DX5Start(int type);
bool D3DX6Start(int type);
bool D3DX7Start(int type);
bool D3DX8Start(int type);

#endif
