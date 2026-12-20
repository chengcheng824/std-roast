#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <map>
#include <ctime>
#include <iomanip>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
void set_color(WORD c) { SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), c); }
void set_color_stderr(WORD c) { SetConsoleTextAttribute(GetStdHandle(STD_ERROR_HANDLE), c); }
void reset_color() {
    WORD d = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), d);
    SetConsoleTextAttribute(GetStdHandle(STD_ERROR_HANDLE), d);
}
#define COLOR_RED    (FOREGROUND_RED | FOREGROUND_INTENSITY)
#define COLOR_YELLOW (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY)
#define COLOR_CYAN   (FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY)
#define COLOR_GREEN  (FOREGROUND_GREEN | FOREGROUND_INTENSITY)
#else
void set_color(int) {} void set_color_stderr(int) {} void reset_color() {}
#define COLOR_RED 0
#define COLOR_YELLOW 0
#define COLOR_CYAN 0
#define COLOR_GREEN 0
#endif

namespace fs = std::filesystem;
const std::string LOG_FILE = ".shame_log.json";
#ifdef _WIN32
const std::string HOOK_BIN_NAME = "roast-bin.exe";
#else
const std::string HOOK_BIN_NAME = "roast-bin";
#endif

std::string now_str(const char* fmt) {
    auto t = std::time(nullptr);
    std::tm tb;
#ifdef _WIN32
    localtime_s(&tb, &t);
#else
    localtime_r(&t, &tb);
#endif
    std::ostringstream o;
    o << std::put_time(&tb, fmt);
    return o.str();
}

std::string fix_path(const std::string& p) {
    if (p.size() >= 3 && p[0] == '/' && std::isalpha((unsigned char)p[1]) && p[2] == '/') {
        std::string r = p;
        r[0] = (char)std::toupper((unsigned char)p[1]);
        r[1] = ':';
        return r;
    }
    return p;
}

void record_shame(const std::string& msg, const std::string& reason) {
    std::ofstream log(LOG_FILE, std::ios::app);
    if (log.is_open()) log << "[" << now_str("%Y-%m-%d %H:%M:%S") << "] | " << msg << " | " << reason << "\n";
}

void print_roast(const std::string& msg, const std::string& reason, const std::string& orig) {
    set_color_stderr(COLOR_RED);
    std::cerr << "[!] std::roast says: ";
    set_color_stderr(COLOR_YELLOW);
    std::cerr << msg;
    reset_color();
    std::cerr << "\n";
    record_shame(orig, reason);
}

void daily_roast() {
    std::string today = now_str("%Y-%m-%d");
    std::ifstream log(LOG_FILE);
    int count = 0;
    std::map<std::string, int> words;
    if (log.is_open()) {
        std::string line;
        while (std::getline(log, line)) {
            if (line.find("[" + today) == 0) {
                count++;
                size_t p1 = line.find('|'), p2 = line.find('|', p1 + 1);
                if (p1 != std::string::npos && p2 != std::string::npos)
                    words[line.substr(p1 + 2, p2 - p1 - 3)]++;
            }
        }
    }
    std::cerr << "\n";
    if (count > 0 && !words.empty()) {
        set_color_stderr(COLOR_RED);
        std::cerr << "[!] Daily Roast: Lazy " << count << " time(s) today.\n";
        reset_color();
        std::string top = words.begin()->first;
        int mx = 0;
        for (auto& p : words) if (p.second > mx) { mx = p.second; top = p.first; }
        std::cerr << "Top excuse: \"" << top << "\" (" << mx << "x).\n";
    } else {
        set_color_stderr(COLOR_GREEN);
        std::cerr << "[+] Daily Roast: Clean today. But I'm watching.\n";
        reset_color();
    }
    std::cerr << "----------------------------------------\n";
}

void print_stats() {
    std::ifstream log(LOG_FILE);
    if (!log.is_open()) { std::cout << "Clean.\n"; return; }
    std::map<std::string, int> freq;
    int total = 0;
    std::string line;
    while (std::getline(log, line)) {
        if (line.empty()) continue;
        total++;
        size_t p1 = line.find('|'), p2 = line.find('|', p1 + 1);
        if (p1 != std::string::npos && p2 != std::string::npos)
            freq[line.substr(p1 + 2, p2 - p1 - 3)]++;
    }
    set_color(COLOR_CYAN);
    std::cout << "\n=== SHAME REPORT ===\nTotal: " << total << "\n";
    for (auto& p : freq) std::cout << "  " << p.first << ": " << p.second << "\n";
    std::cout << "====================\n\n";
    reset_color();
}

void print_help() {
    set_color(COLOR_CYAN);
    std::cout << "std::roast v1.5.0\n";
    reset_color();
    std::cout << "  std-roast init / uninstall / stats\n";
}

bool install_hook(const std::string& exe_arg) {
    if (!fs::exists(".git/hooks")) { std::cerr << "Not a git repo.\n"; return false; }
    std::string exe_path;
    try { exe_path = fs::canonical(exe_arg).string(); } catch (...) { std::cerr << "Path error.\n"; return false; }
    fs::path bin = fs::path(".git/hooks") / HOOK_BIN_NAME;
    try { fs::copy_file(exe_path, bin, fs::copy_options::overwrite_existing); }
    catch (...) { std::cerr << "Copy error.\n"; return false; }

    // 纯 sh + dirname，二进制 LF 写入；sh 直接调 exe（20:57 已验证可行）
    std::ofstream out(".git/hooks/commit-msg", std::ios::binary);
    if (!out.is_open()) { std::cerr << "Cannot write hook.\n"; return false; }
    out << "#!/bin/sh\nexec \"$(dirname \"$0\")/" << HOOK_BIN_NAME << "\" \"$1\"\n";
    out.close();

    set_color(COLOR_GREEN);
    std::cout << "[+] Hook installed. Auto-report on every commit.\n";
    reset_color();
    return true;
}

bool uninstall_hook() {
    fs::remove(".git/hooks/commit-msg");
    fs::remove(".git/hooks/post-commit");
    fs::remove(".git/hooks/commit-msg.bat");
    fs::remove(".git/hooks/post-commit.bat");
    fs::remove(fs::path(".git/hooks") / HOOK_BIN_NAME);
    fs::remove(".githooks/commit-msg");
    fs::remove(".githooks/post-commit");
    fs::remove(".githooks/roast-bin.exe");
    std::cout << "Removed.\n";
    return true;
}

int check_commit_message(const std::string& raw) {
    std::ifstream file(fix_path(raw));
    if (!file.is_open()) return 0;
    std::string msg((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    size_t s = msg.find_first_not_of(" \t\r\n"), e = msg.find_last_not_of(" \t\r\n");
    msg = (s == std::string::npos) ? "" : msg.substr(s, e - s + 1);
    if (msg.empty() || msg.find("Merge branch") == 0) return 0;

    std::string low = msg;
    std::transform(low.begin(), low.end(), low.begin(), ::tolower);
    if (low == "fix" || low == "update" || low == "wip" || low == "test" ||
        low == "bug" || low == "asdf" || low == "123" || low == "change") {
        print_roast("'" + msg + "'? Are you sleep-coding?", "Lazy Word", msg);
        return 1;
    }
    if (msg.length() < 10) { print_roast("Too short. Write at least 10 chars.", "Too Short", msg); return 1; }
    if (msg.find("TODO") != std::string::npos || msg.find("FIXME") != std::string::npos) {
        print_roast("Committing TODOs? Transferring problems.", "TODO", msg);
        return 1;
    }
    daily_roast();
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc < 2) { print_help(); return 0; }
    std::string cmd = argv[1];
    if (cmd == "init") return install_hook(argv[0]) ? 0 : 1;
    if (cmd == "uninstall") return uninstall_hook() ? 0 : 1;
    if (cmd == "stats") { print_stats(); return 0; }
    if (cmd == "daily-roast") { daily_roast(); return 0; }
    if (cmd == "help") { print_help(); return 0; }
    if (argc == 2) return check_commit_message(cmd);
    std::cerr << "Unknown: " << cmd << "\n";
    return 1;
}