// Synthetic binary transport only. No codec or USB.
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <cstdio>
#include <cstring>
#include <cwchar>

int wmain(int argc, wchar_t** argv) {
    wchar_t mode[32]{};
    GetEnvironmentVariableW(L"MIRROR_FIXTURE",mode,32);
    const unsigned char payload[]{0,0,0,1,0x67,0x80,0xff,0x0a,0x0d,0x1a};
    if (argc>1 && std::wcscmp(argv[1],L"devices")==0) {
        std::puts("MOCK_DEVICE_ONLY"); return 0;
    }
    if (argc>1 && std::wcscmp(argv[1],L"stream")==0) {
        _setmode(_fileno(stdout),_O_BINARY);
        if (std::fwrite(payload,1,sizeof(payload),stdout)!=sizeof(payload)) return 11;
        std::fflush(stdout);
        if (!std::wcscmp(mode,L"disconnect")) return 17;
        if (!std::wcscmp(mode,L"eof")) return 0;
        // Also exit naturally on headless runners without console signals.
        Sleep(3000); return 0;
    }
    if (!std::wcscmp(mode,L"replay")) {
        // A GUI player with no console cannot receive CTRL_BREAK.
        FreeConsole();
        HWND window = CreateWindowW(L"STATIC", L"Synthetic replay", WS_POPUP | WS_VISIBLE,
            0, 0, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        if (!window) return 19;
        MSG msg{};
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            if (msg.hwnd == window && msg.message == WM_CLOSE) return 0;
            DispatchMessageW(&msg);
        }
        return 20;
    }
    _setmode(_fileno(stdin),_O_BINARY);
    unsigned char got[sizeof(payload)]{};
    if(std::fread(got,1,sizeof(got),stdin)!=sizeof(got) || std::memcmp(got,payload,sizeof(got))) return 12;
    if (!std::wcscmp(mode,L"player")) return 18;
    std::puts("MOCK_READY"); std::fflush(stdout);
    if (std::getc(stdin)!=EOF || !std::feof(stdin)) return 13;
    std::puts("MOCK_PIPE_OK");
    return 0;
}
