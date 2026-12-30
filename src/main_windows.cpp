// Windows-only process supervisor. No USB protocol code or bundled third-party binaries.
#include "core.hpp"
#include <windows.h>
#include <psapi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <map>
#include <sstream>
#include <system_error>
#include <utility>
using namespace std::chrono;
namespace {
using mirror::Options;
using mirror::Mode;
using clock_type = steady_clock;
class Handle {
    HANDLE h_{};
public:
    Handle() = default;
    explicit Handle(HANDLE h) : h_(h == INVALID_HANDLE_VALUE ? nullptr : h) {}
    ~Handle() { reset(); }
    Handle(Handle&& a) noexcept : h_(std::exchange(a.h_, nullptr)) {}
    Handle& operator=(Handle&& a) noexcept { if (this != &a) {reset(); h_ = std::exchange(a.h_, nullptr);} return *this; }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    void reset() { if (h_) CloseHandle(std::exchange(h_, nullptr)); }
    HANDLE get() const { return h_; }
    explicit operator bool() const { return h_ != nullptr; }
};
[[noreturn]] void win_fail(const char* what) { throw std::system_error(static_cast<int>(GetLastError()), std::system_category(), what); }
Handle null_device() {
    Handle h(CreateFileW(L"NUL", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!h) win_fail("open NUL");
    return h;
}
Handle inheritable(HANDLE h) {
    HANDLE copy = nullptr;
    if (!DuplicateHandle(GetCurrentProcess(), h, GetCurrentProcess(), &copy, 0, TRUE, DUPLICATE_SAME_ACCESS)) win_fail("DuplicateHandle");
    return Handle(copy);
}
HANDLE console_or(HANDLE fallback, DWORD kind) {
    HANDLE h = GetStdHandle(kind);
    return (!h || h == INVALID_HANDLE_VALUE) ? fallback : h;
}
std::wstring resolve_exe(const std::wstring& name) {
    // Explicit absolute paths recommended. For a bare executable, use normal Windows search.
    std::vector<wchar_t> buf(32768);
    DWORD n = SearchPathW(nullptr, name.c_str(), L".exe", static_cast<DWORD>(buf.size()), buf.data(), nullptr);
    if (!n || n >= buf.size()) throw std::runtime_error("executable not found; specify its full path with --backend or --player");
    return {buf.data(), n};
}
class Job {
    Handle h_;
public:
    Job() : h_(CreateJobObjectW(nullptr, nullptr)) {
        if (!h_) win_fail("CreateJobObject");
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        if (!SetInformationJobObject(h_.get(), JobObjectExtendedLimitInformation, &limits, sizeof(limits))) win_fail("SetInformationJobObject");
    }
    HANDLE get() const { return h_.get(); }
};
struct Process {
    Handle handle;
    DWORD pid{};
    bool exited() const { return WaitForSingleObject(handle.get(), 0) == WAIT_OBJECT_0; }
    DWORD code() const { DWORD n = 1; if (!GetExitCodeProcess(handle.get(), &n)) return 1; return n; }
};
class AttrList {
    std::vector<std::byte> data_;
    LPPROC_THREAD_ATTRIBUTE_LIST ptr_{};
public:
    AttrList() {
        SIZE_T bytes = 0;
        InitializeProcThreadAttributeList(nullptr, 2, 0, &bytes);
        if (!bytes) win_fail("attribute list size");
        data_.resize(bytes);
        auto p = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(data_.data());
        if (!InitializeProcThreadAttributeList(p, 2, 0, &bytes)) win_fail("attribute list");
        ptr_ = p;
    }
    ~AttrList() { if (ptr_) DeleteProcThreadAttributeList(ptr_); }
    LPPROC_THREAD_ATTRIBUTE_LIST get() const { return ptr_; }
};
Process launch(const Job& job, const std::vector<std::wstring>& args, HANDLE in, HANDLE out, HANDLE err) {
    auto input = inheritable(in), output = inheritable(out), error = inheritable(err);
    HANDLE inherited[] = {input.get(), output.get(), error.get()};
    // Attach atomically so even launcher death during startup cannot orphan a child.
    HANDLE owner = job.get();
    AttrList attr;
    if (!UpdateProcThreadAttribute(attr.get(), 0, PROC_THREAD_ATTRIBUTE_JOB_LIST, &owner, sizeof(owner), nullptr, nullptr))
        win_fail("job-list");
    if (!UpdateProcThreadAttribute(attr.get(), 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherited, sizeof(inherited), nullptr, nullptr))
        win_fail("handle-list");
    STARTUPINFOEXW startup{};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = inherited[0];
    startup.StartupInfo.hStdOutput = inherited[1];
    startup.StartupInfo.hStdError = inherited[2];
    startup.lpAttributeList = attr.get();
    auto cmd = mirror::command_line(args);
    PROCESS_INFORMATION p{};
    if (!CreateProcessW(args.front().c_str(), cmd.data(), nullptr, nullptr, TRUE,
        EXTENDED_STARTUPINFO_PRESENT | CREATE_NEW_PROCESS_GROUP,
        nullptr, nullptr, &startup.StartupInfo, &p)) win_fail("CreateProcessW");
    Process process{Handle(p.hProcess), p.dwProcessId};
    Handle thread(p.hThread);
    return process;
}
volatile LONG stop_requested = 0;
BOOL WINAPI ctrl(DWORD kind) {
    if (kind == CTRL_C_EVENT || kind == CTRL_BREAK_EVENT) { InterlockedExchange(&stop_requested, 1); return TRUE; }
    return FALSE;
}
bool stopped() { return InterlockedCompareExchange(&stop_requested, 0, 0) != 0; }
// GUI mpv may have no console. Only close windows belonging to our replay PID.
BOOL CALLBACK close_player(HWND window, LPARAM pid) {
    DWORD owner{};
    GetWindowThreadProcessId(window, &owner);
    if (owner == static_cast<DWORD>(pid) && IsWindowVisible(window))
        PostMessageW(window, WM_CLOSE, 0, 0);
    return TRUE;
}
bool stop(const Process& p, bool replay = false) {
    if (p.exited()) return true;
    // Best effort for Go's Ctrl-Break handling; force only after a bounded grace period.
    if (replay) {
        EnumWindows(close_player, static_cast<LPARAM>(p.pid));
        if (WaitForSingleObject(p.handle.get(), 1500) == WAIT_OBJECT_0) return p.code()==0;
    }
    if (!GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, p.pid))
        std::cerr << "Cannot signal child group; waiting for exit.\n";
    if (WaitForSingleObject(p.handle.get(), 2500) != WAIT_OBJECT_0) {
        std::cerr << "Child did not stop gracefully; terminating. If USB mode persists, follow recovery instructions.\n";
        TerminateProcess(p.handle.get(), 1); WaitForSingleObject(p.handle.get(), 1000);
        return false;
    }
    return true;
}
double time_ms(FILETIME t) {
    ULARGE_INTEGER u{}; u.LowPart=t.dwLowDateTime; u.HighPart=t.dwHighDateTime;
    return static_cast<double>(u.QuadPart) / 10000.0;
}
class Pdh {
    PDH_HQUERY q_{};
    PDH_HCOUNTER engine_{}, dedicated_{}, shared_{};
    static PDH_HCOUNTER add(PDH_HQUERY q, const wchar_t* path) {
        PDH_HCOUNTER h{};
        if (PdhAddEnglishCounterW(q, path, 0, &h) != ERROR_SUCCESS) return nullptr;
        return h;
    }
    struct Value { std::wstring instance; double value; };
    static std::vector<Value> values(PDH_HCOUNTER h) {
        if (!h) return {};
        for (int tries = 0; tries < 3; ++tries) {
            DWORD size=0, count=0;
            if (PdhGetFormattedCounterArrayW(h, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, &size, &count, nullptr) != PDH_MORE_DATA || !size) return {};
            std::vector<std::byte> buf(size);
            auto a = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buf.data());
            auto status = PdhGetFormattedCounterArrayW(h, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100, &size, &count, a);
            if (status == PDH_MORE_DATA) continue;
            if (status != ERROR_SUCCESS) return {};
            std::vector<Value> v;
            for (DWORD i = 0; i < count; ++i) {
                auto s = a[i].FmtValue.CStatus;
                if (!a[i].szName) continue;
                // Preserve invalid instances until after PID filtering.
                double n = (s == PDH_CSTATUS_VALID_DATA || s == PDH_CSTATUS_NEW_DATA)
                    ? a[i].FmtValue.doubleValue : -1;
                v.push_back({a[i].szName, std::isfinite(n) && n >= 0 ? n : -1});
            }
            return v;
        }
        return {};
    }
    static std::optional<std::wstring> suffix(const std::wstring& name, const std::vector<DWORD>& pids) {
        for (DWORD pid : pids) {
            std::wstring prefix = L"pid_" + std::to_wstring(pid) + L"_";
            if (name.starts_with(prefix)) return name.substr(prefix.size());
        }
        return std::nullopt;
    }
    static std::optional<double> memory(PDH_HCOUNTER h, const std::vector<DWORD>& pids) {
        double sum=0; bool found=false;
        for (const auto& v : values(h)) if (suffix(v.instance, pids)) {
            if (v.value < 0) return std::nullopt;
            sum += v.value;
            found=true;
        }
        if (!found || !std::isfinite(sum)) return std::nullopt;
        return sum / (1024.0 * 1024.0);
    }
public:
    Pdh() {
        if (PdhOpenQueryW(nullptr, 0, &q_) != ERROR_SUCCESS) { q_=nullptr; return; }
        engine_ = add(q_, L"\\GPU Engine(*)\\Utilization Percentage");
        dedicated_ = add(q_, L"\\GPU Process Memory(*)\\Dedicated Usage");
        shared_ = add(q_, L"\\GPU Process Memory(*)\\Shared Usage");
        PdhCollectQueryData(q_);
    }
    ~Pdh() { if (q_) PdhCloseQuery(q_); }
    struct Sample { std::optional<double> decode, three_d, dedicated, shared; };
    Sample sample(const std::vector<DWORD>& pids) {
        Sample s;
        if (!q_ || PdhCollectQueryData(q_) != ERROR_SUCCESS) return s;
        std::map<std::wstring,double> engines;
        for (const auto& v : values(engine_)) if (auto key = suffix(v.instance, pids)) {
            auto& total = engines[*key];
            if (total >= 0) total = v.value < 0 ? -1 : total + v.value;
        }
        // Max matching physical engine. Engines are parallel; percentages must not be blindly added.
        s.decode = mirror::busiest(engines, L"_engtype_VideoDecode");
        s.three_d = mirror::busiest(engines, L"_engtype_3D");
        s.dedicated = memory(dedicated_, pids);
        s.shared = memory(shared_, pids);
        return s;
    }
};
struct Ref { HANDLE h; DWORD pid; };
class Bench {
    std::vector<Ref> refs_;
    std::vector<double> cpu_, ram_, private_, decode_, three_d_, dedicated_, shared_;
    std::optional<double> prev_cpu_;
    clock_type::time_point last_{clock_type::now()};
    DWORD cores_{std::max<DWORD>(1, GetActiveProcessorCount(ALL_PROCESSOR_GROUPS))};
    Pdh pdh_;
    static void add(std::vector<double>& v, std::optional<double> n) { if(n) v.push_back(*n); }
    void metric(std::ostream& os, const char* key, const std::vector<double>& v, bool comma = true) {
        os << "    \"" << key << "\": ";
        if (auto s = mirror::summarize(v)) os << "{\"mean\": " << s->mean << ", \"p95\": " << s->p95 << ", \"max\": " << s->maximum << ", \"samples\": " << s->count << "}";
        else os << "null";
        os << (comma ? ",\n" : "\n");
    }
public:
    explicit Bench(std::vector<Ref> refs) : refs_(std::move(refs)) { sample(false); }
    void sample(bool record = true) {
        auto now = clock_type::now();
        double dt = duration<double,std::milli>(now-last_).count(), cpu=0, ram=0, priv=0;
        bool cpu_ok=true, mem_ok=true;
        std::vector<DWORD> pids;
        for (const auto& r : refs_) {
            pids.push_back(r.pid);
            FILETIME c{}, e{}, k{}, u{};
            if (GetProcessTimes(r.h, &c, &e, &k, &u)) cpu += time_ms(k)+time_ms(u);
            else cpu_ok=false;
            PROCESS_MEMORY_COUNTERS_EX m{}; m.cb=sizeof(m);
            if (GetProcessMemoryInfo(r.h, reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m), sizeof(m))) {
                ram += static_cast<double>(m.WorkingSetSize)/(1024.0*1024.0);
                priv += static_cast<double>(m.PrivateUsage)/(1024.0*1024.0);
            } else mem_ok=false;
        }
        if (record) {
            if (cpu_ok && prev_cpu_ && dt > 0 && cpu >= *prev_cpu_) add(cpu_, mirror::percentage((cpu-*prev_cpu_)/dt/cores_*100.0));
            if (mem_ok) {ram_.push_back(ram); private_.push_back(priv);}
            auto g=pdh_.sample(pids);
            add(decode_,g.decode); add(three_d_,g.three_d); add(dedicated_,g.dedicated); add(shared_,g.shared);
        }
        if (cpu_ok) prev_cpu_=cpu; else prev_cpu_.reset();
        last_=now;
    }
    void write(const Options& o, double elapsed, bool completed) {
        // Do not write over a prior report (or an input file). C++20 lacks noreplace.
        Handle file(CreateFileW(o.output.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr));
        if (!file) win_fail("create benchmark output (use a new path)");
        std::ostringstream f;
        f.imbue(std::locale::classic()); f << std::fixed << std::setprecision(3);
        f << "{\n  \"schema\": 1,\n  \"version\": \"0.1.0-alpha\",\n  \"source\": \"" << (o.replay.empty()?"usb":"replay")
          << "\",\n  \"hardware_decode_requested\": " << (o.software?"false":"true") << ",\n  \"logical_cpu_count\": " << cores_
          << ",\n  \"duration_requested_s\": " << o.duration << ",\n  \"elapsed_s\": " << elapsed << ",\n  \"completed\": " << (completed?"true":"false")
          << ",\n  \"metrics\": {\n";
        metric(f,"cpu_pct_total",cpu_); metric(f,"working_set_mib_sum",ram_); metric(f,"private_commit_mib_sum",private_);
        metric(f,"gpu_video_decode_pct_max_engine",decode_); metric(f,"gpu_3d_pct_max_engine",three_d_);
        metric(f,"gpu_dedicated_mib_sum",dedicated_); metric(f,"gpu_shared_mib_sum",shared_,false);
        f << "  }\n}\n";
        auto body = f.str(); DWORD wrote=0;
        if (!WriteFile(file.get(),body.data(),static_cast<DWORD>(body.size()),&wrote,nullptr) || wrote != body.size()) win_fail("write benchmark output");
        std::wcout << L"Benchmark saved: " << o.output << L"\n";
    }
};
void help() {
    std::cout << "ios-usb-mirror 0.1.0-alpha (Windows x64)\n"
        "  [--backend PATH] [--player PATH] [--software]\n"
        "  --devices    list iostream USB devices\n"
        "  --doctor     check executable paths (not a USB test)\n"
        "  --replay FILE.h264   locally paced baseline (no USB)\n"
        "  --benchmark [--duration 1..3600] [--output NEW.json]\n"
        "  Ctrl+C or close the video window to exit. No driver installation is automatic.\n";
}
int run(Options o) {
    if (o.mode == Mode::help) {help(); return 0;}
    if (o.replay.empty()) o.backend = resolve_exe(o.backend);
    if (o.mode != Mode::devices) o.player = resolve_exe(o.player);
    if (o.mode == Mode::doctor) {
        std::wcout << L"Capture: " << o.backend << L"\nPlayer: " << o.player << L"\nPaths found. USB and GPU support not tested.\n";
        return 0;
    }
    if (!o.replay.empty()) {
        auto path = std::filesystem::absolute(o.replay);
        if (!std::filesystem::is_regular_file(path)) throw std::invalid_argument("replay must be a regular H.264 file");
        o.replay=path.wstring();
    }
    if (o.benchmark && std::filesystem::exists(o.output)) throw std::invalid_argument("benchmark output already exists; choose a new path");
    if (!SetConsoleCtrlHandler(ctrl, TRUE)) win_fail("SetConsoleCtrlHandler");
    auto nul = null_device();
    HANDLE out = console_or(nul.get(), STD_OUTPUT_HANDLE), err = console_or(nul.get(), STD_ERROR_HANDLE);
    Job job;
    if (o.mode == Mode::devices) {
        auto p = launch(job, {o.backend,L"devices"}, nul.get(),out,err);
        while (!p.exited() && !stopped()) Sleep(100);
        if (stopped()) {stop(p);return 130;}
        return static_cast<int>(p.code());
    }
    Handle read, write;
    if (o.replay.empty()) {
        HANDLE r{},w{};
        if (!CreatePipe(&r,&w,nullptr,16*1024)) win_fail("CreatePipe");
        read=Handle(r); write=Handle(w);
    }
    auto player = launch(job,mirror::player_args(o),read?read.get():nul.get(),out,err);
    read.reset(); // Parent never reads or copies video bytes.
    std::optional<Process> capture;
    if (write && !stopped()) {
        capture.emplace(launch(job,{o.backend,L"stream"},nul.get(),write.get(),err));
    }
    write.reset();
    std::vector<Ref> refs{{GetCurrentProcess(),GetCurrentProcessId()},{player.handle.get(),player.pid}};
    if (capture) refs.push_back({capture->handle.get(),capture->pid});
    std::optional<Bench> benchmark;
    if (o.benchmark) benchmark.emplace(refs);
    auto start = clock_type::now(), next = start+seconds(1);
    bool completed=false;
    while (!stopped()) {
        if (player.exited() || (capture && capture->exited())) break;
        auto now = clock_type::now();
        if (benchmark && now >= next) {benchmark->sample();next+=seconds(1); if (next <= now) next=now+seconds(1);}
        if (benchmark && now-start >= seconds(o.duration)) {
            completed = !stopped() && !player.exited() && (!capture || !capture->exited());
            break;
        }
        Sleep(25);
    }
    const double elapsed = duration<double>(clock_type::now()-start).count();
    const bool captureEnded = capture && capture->exited();
    bool failed = captureEnded && capture->code()!=0;
    if (capture && !captureEnded && !stop(*capture)) failed = true;

    // Let the reader consume the tail and observe EOF before sending any signal.
    // A stuck reader (or inherited writer in a grandchild) must not block exit.
    if (capture && WaitForSingleObject(player.handle.get(), 1500) != WAIT_OBJECT_0) {
        std::cerr << "Player did not exit after pipe closure.\n";
        failed = true;
    }
    if (player.exited()) failed |= player.code()!=0;
    else if (!stop(player, !o.replay.empty())) failed = true;

    const bool interrupted = stopped();
    completed = completed && !failed && !interrupted && !captureEnded;
    if (benchmark) benchmark->write(o,elapsed,completed);
    if (interrupted) return 130;
    if (failed) {std::cerr << "Pipeline failed. Check dependency output and USB recovery steps.\n";return 1;}
    if (captureEnded) std::cerr << "Stream ended. Reconnect and restart for a fresh session.\n";
    if (benchmark && !completed) {std::cerr << "Benchmark ended before requested duration.\n";return 2;}
    return 0;
}
} // namespace
int wmain(int argc, wchar_t** argv) {
    try {return run(mirror::parse(std::vector<std::wstring>(argv+1,argv+argc)));}
    catch (const std::exception& e) {std::cerr<<"Error: "<<e.what()<<'\n';return 1;}
}
