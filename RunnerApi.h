#pragma once
// Optional ViceHook exports vary across runner packages.
inline int compat_worldGetAll(int kind, Entity* out, int cap) {
    static auto fn = reinterpret_cast<decltype(&::worldGetAll)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "worldGetAll"));
    if (fn) return fn(kind,out,cap);
    return -1;
}
#define worldGetAll compat_worldGetAll
inline float compat_getTextWidth(const char* utf8, float size) {
    static auto fn = reinterpret_cast<decltype(&::getTextWidth)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "getTextWidth"));
    if (fn) return fn(utf8,size);
    return utf8 ? float(lstrlenA(utf8))*size*0.52f : 0;
}
#define getTextWidth compat_getTextWidth
inline int compat_mapMarkerAdd(Vector3 pos, uint32_t style) {
    static auto fn = reinterpret_cast<decltype(&::mapMarkerAdd)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "mapMarkerAdd"));
    if (fn) return fn(pos,style);
    return 0;
}
#define mapMarkerAdd compat_mapMarkerAdd
inline BOOL compat_mapMarkerMove(int id, Vector3 pos) {
    static auto fn = reinterpret_cast<decltype(&::mapMarkerMove)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "mapMarkerMove"));
    if (fn) return fn(id,pos);
    return FALSE;
}
#define mapMarkerMove compat_mapMarkerMove
inline BOOL compat_mapMarkerRemove(int id) {
    static auto fn = reinterpret_cast<decltype(&::mapMarkerRemove)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "mapMarkerRemove"));
    if (fn) return fn(id);
    return FALSE;
}
#define mapMarkerRemove compat_mapMarkerRemove
inline void compat_drawLine(float x1, float y1, float x2, float y2, float width, uint32_t rgba) {
    static auto fn = reinterpret_cast<decltype(&::drawLine)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "drawLine"));
    if (fn) return fn(x1,y1,x2,y2,width,rgba);
    return ;
}
#define drawLine compat_drawLine
inline void compat_drawPoly(const float* xy, int n, uint32_t rgba) {
    static auto fn = reinterpret_cast<decltype(&::drawPoly)>(GetProcAddress(GetModuleHandleW(L"ViceHook.dll"), "drawPoly"));
    if (fn) return fn(xy,n,rgba);
    return ;
}
#define drawPoly compat_drawPoly
