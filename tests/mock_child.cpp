// Windows CI fixture: byte-pipe/process lifecycle only; not H.264 or an iPhone.
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <cstdio>
#include <cstring>
#include <cwchar>
int wmain(int argc, wchar_t** argv) {
    const unsigned char payload[]{0,0,0,1,0x67,0x80,0xff,0x0a};
    if (argc>1 && std::wcscmp(argv[1],L"devices")==0) {
        std::puts("MOCK_DEVICE_ONLY"); return 0;
    }
    if (argc>1 && std::wcscmp(argv[1],L"stream")==0) {
        _setmode(_fileno(stdout),_O_BINARY);
        if (std::fwrite(payload,1,sizeof(payload),stdout)!=sizeof(payload)) return 11;
        std::fflush(stdout);
        Sleep(12000);return 0;
    }
    _setmode(_fileno(stdin),_O_BINARY);
    unsigned char got[sizeof(payload)]{};
    if(std::fread(got,1,sizeof(got),stdin)!=sizeof(got) || std::memcmp(got,payload,sizeof(got))) return 12;
    std::puts("MOCK_PIPE_OK");std::fflush(stdout);
    Sleep(12000);return 0;
}
