#pragma once
#include <algorithm>
#include <cmath>
#include <optional>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace mirror {
enum class Mode { mirror, devices, doctor, help };
struct Options {
    Mode mode = Mode::mirror;
    std::wstring backend = L"iostream.exe", player = L"mpv.exe", replay;
    std::wstring output = L"benchmark.json";
    bool benchmark = false, software = false;
    int duration = 300;
};
inline Options parse(const std::vector<std::wstring>& args) {
    Options o;
    bool mode_seen = false, duration_seen = false, output_seen = false;
    auto mode = [&](Mode m) {
        if (mode_seen) throw std::invalid_argument("choose one of --devices, --doctor, --help");
        mode_seen = true; o.mode = m;
    };
    for (std::size_t i = 0; i < args.size(); ++i) {
        const auto& a = args[i];
        auto value = [&]() -> const std::wstring& {
            if (++i >= args.size() || args[i].empty() || args[i].starts_with(L"--"))
                throw std::invalid_argument("missing option value");
            return args[i];
        };
        if (a == L"--help" || a == L"-h") mode(Mode::help);
        else if (a == L"--devices") mode(Mode::devices);
        else if (a == L"--doctor") mode(Mode::doctor);
        else if (a == L"--backend") o.backend = value();
        else if (a == L"--player") o.player = value();
        else if (a == L"--replay") o.replay = value();
        else if (a == L"--output") { output_seen = true; o.output = value(); }
        else if (a == L"--benchmark") o.benchmark = true;
        else if (a == L"--software") o.software = true;
        else if (a == L"--duration") {
            duration_seen = true;
            const auto& v = value();
            if (v.size() > 4 || !std::all_of(v.begin(), v.end(), [](wchar_t c) { return c >= L'0' && c <= L'9'; }))
                throw std::invalid_argument("duration must be an integer from 1 to 3600");
            o.duration = std::stoi(v);
            if (o.duration < 1 || o.duration > 3600) throw std::invalid_argument("duration must be 1..3600 seconds");
        } else throw std::invalid_argument("unknown option (see --help)");
    }
    if (!o.benchmark && (duration_seen || output_seen)) throw std::invalid_argument("--duration/--output require --benchmark");
    if (o.mode != Mode::mirror && (!o.replay.empty() || o.benchmark || o.software))
        throw std::invalid_argument("playback options require mirror mode");
    return o;
}
// Microsoft C runtime command-line quoting, including trailing backslashes and embedded quotes.
inline std::wstring quote(std::wstring_view arg) {
    std::wstring out = L"\"";
    std::size_t slash = 0;
    for (wchar_t c : arg) {
        if (c == L'\\') { ++slash; continue; }
        if (c == L'"') { out.append(2 * slash + 1, L'\\'); out += c; }
        else { out.append(slash, L'\\'); out += c; }
        slash = 0;
    }
    out.append(2 * slash, L'\\'); out += L'"'; return out;
}
inline std::wstring command_line(const std::vector<std::wstring>& args) {
    std::wstring out;
    for (const auto& a : args) { if (!out.empty()) out += L' '; out += quote(a); }
    return out;
}
inline std::vector<std::wstring> player_args(const Options& o) {
    std::vector<std::wstring> v{o.player, L"--no-config", L"--vo=gpu", L"--gpu-context=d3d11",
        o.software ? L"--hwdec=no" : L"--hwdec=d3d11va", L"--no-audio", L"--input-terminal=no", L"--msg-level=all=warn,vd=info",
        L"--input-default-bindings=no", L"--input-vo-keyboard=no", L"--title=ios-usb-mirror"};
    if (o.replay.empty()) {
        // Avoid the profile's lavf +nobuffer, which can lose probe packets.
        v.insert(v.end(), {L"--cache=no", L"--untimed", L"--vd-lavc-threads=1",
            L"--demuxer-lavf-probe-info=nostreams", L"--stream-buffer-size=4k",
            L"--video-latency-hacks=yes", L"--demuxer-lavf-format=h264", L"--", L"-"});
    } else {
        v.insert(v.end(), {L"--loop-file=inf", L"--demuxer-lavf-format=h264", L"--", o.replay});
    }
    return v;
}
inline std::optional<double> percentage(double value) {
    if (!std::isfinite(value) || value < 0 || value > 100) return std::nullopt;
    return value;
}
inline std::optional<double> busiest(const std::map<std::wstring,double>& engines, std::wstring_view suffix) {
    std::optional<double> result;
    for (const auto& [key, value] : engines) {
        if (!key.ends_with(suffix)) continue;
        if (!percentage(value)) return std::nullopt;
        result = std::max(result.value_or(0.0), value);
    }
    return result;
}
struct Summary { double mean, p95, maximum; std::size_t count; };
inline std::optional<Summary> summarize(std::vector<double> data) {
    if (data.empty()) return std::nullopt;
    double sum = 0;
    for (double v : data) {
        if (!std::isfinite(v) || v < 0) throw std::invalid_argument("invalid sample");
        sum += v;
    }
    std::sort(data.begin(), data.end());
    const auto rank = static_cast<std::size_t>(std::ceil(0.95 * static_cast<double>(data.size())));
    return Summary{sum / static_cast<double>(data.size()), data[rank - 1], data.back(), data.size()};
}
} // namespace mirror
