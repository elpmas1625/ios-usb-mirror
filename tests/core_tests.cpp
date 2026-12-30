#include "core.hpp"
#include <iostream>
#include <cstdlib>
using namespace mirror;
void check(bool ok, const char* msg) {
    if (!ok) { std::cerr << msg << '\n'; std::exit(1); }
}
int main() {
    auto o = parse({L"--benchmark",L"--duration",L"60",L"--output",L"my result.json"});
    check(o.benchmark && o.duration == 60 && o.output == L"my result.json", "benchmark options");
    for (auto bad : std::vector<std::vector<std::wstring>>{
        {L"--duration",L"0"},{L"--benchmark",L"--duration",L"3601"},{L"--benchmark",L"--duration",L"1ms"},
        {L"--player"},{L"--doctor",L"--devices"},{L"--doctor",L"--benchmark"},{L"--output",L"x"},
        {L"--unknown"},{L"--player",L"--doctor"}}) {
        bool thrown=false; try { (void)parse(bad); } catch (const std::invalid_argument&) { thrown=true; }
        check(thrown, "invalid options accepted");
    }
    check(quote(L"") == L"\"\"", "empty quote");
    check(quote(L"C:\\Program Files\\") == L"\"C:\\Program Files\\\\\"", "trailing slash");
    check(quote(L"a\"b") == L"\"a\\\"b\"", "embedded quote");
    check(command_line({L"a b", L"x&y"}) == L"\"a b\" \"x&y\"", "command line");
    auto args = player_args(o);
    check(std::find(args.begin(), args.end(), L"--hwdec=d3d11va") != args.end(), "hardware decode");
    check(std::find(args.begin(), args.end(), L"--untimed") != args.end(), "live timing");
    for (const auto& arg : args)
        check(!arg.starts_with(L"--profile") && arg.find(L"nobuffer")==std::wstring::npos, "preserve probe packets");
    check(args.back() == L"-", "pipe stdin");
    o.replay = L"hello.h264"; o.software = true;
    args = player_args(o);
    check(std::find(args.begin(), args.end(), L"--untimed") == args.end(), "replay paced");
    check(args.back() == o.replay, "replay file");
    check(!percentage(NAN) && !percentage(INFINITY) && !percentage(-1) && !percentage(101), "invalid percent");
    check(busiest({{L"a_3D",20},{L"b_3D",50},{L"a_Decode",-1}}, L"_3D")==50, "parallel engines");
    check(!busiest({{L"a_3D",0},{L"b_3D",101}}, L"_3D"), "partial engine");
    check(busiest({{L"a_3D",0}}, L"_3D")==0, "measured zero");
    auto s = summarize({1,2,3,4,5});
    check(s && s->mean == 3 && s->p95 == 5 && s->maximum == 5 && s->count == 5, "summary");
    check(!summarize({}), "missing metrics null");
    std::cout << "All core tests passed\n";
}
