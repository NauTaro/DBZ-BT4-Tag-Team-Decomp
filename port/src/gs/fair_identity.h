#pragma once
#include <cwchar>
// Local compatibility check only. Never authorize account action from labels.
static inline bool fair644(const wchar_t* name, unsigned ms, unsigned ls){
    return name && ms==0x00060004u && ls==0x00040000u &&
        (!std::wcscmp(name,L"Defensa BT4") ||
         !std::wcscmp(name,L"Defensa BT4 Interna") ||
         !std::wcscmp(name,L"Defensa BT4 6.4.4") ||
         !std::wcscmp(name,L"Defensa BT4 Interna 6.4.4"));
}
