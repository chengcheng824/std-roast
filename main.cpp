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
#define COLOR_RED 0 #define COLOR_YELLOW 0 #define COLOR_CYAN 0 #define COLOR_GREEN 0
#endif

namespace fs = std::filesystem;

const std::string LOG_FILE = ".shame_log.json";
#ifdef _WIN32
const std::string HOOK_BIN_NAME = "roast-bin.exe";
#else
const std::string HOOK_BIN_NAME = "roast-bin";
#endif

std::string get_current_time() {
    auto now = std::time(nullptr);
    std::tm tb;
#ifdef _WIN32
    localtime_s(&tb, &now);
#else
    localtime_r(&now, &tb);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tb, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string get_today_date() {
    auto now = std::time(nullptr);
    std::tm tb;
#ifdef _WIN32
    localtime_s(&tb, &now);
#else
    localtime_r(&now, &tb);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tb, "%Y-%m-%d");
    return oss.str();
}

void record_shame(const std::string& msg, const std::string& reason) {
    std::ofstream log(LOG_FILE, std::ios::app);
    if (log.is_open())
        log << "[" << get_current_time() << "] | " << msg << " | " << reason << "\n";
}

void print_roast(const std::string& msg, const std::string& reason, const std::string& original) {
    set_color_stderr(COLOR_RED);
    std::cerr << "[!] std::roast says: ";
    set_color_stderr(COLOR_YELLOW);
    std::cerr << msg;
    reset_color();
    std::cerr << "\n";
    record_shame(original, reason);
}

void print_help() {
    set_color(COLOR_CYAN);
    std::cout << "std::roast v1.2.0 (Final Stable)\n";
    reset_color();
    std::cout << "Usage:\n";
    std::cout << "  std-roast init       Install hooks\n";
    std::cout << "  std-roast uninstall  Remove hooks\n";
    std::cout << "  std-roast stats      View shame report\n";
}

// 关键修复：去掉 fs::permissions，用相对路径调用
bool write_script(const fs::path& path, const std::string& content) {
    std::ofstream out(path, std::ios::binary);
    if (!out.is_open()) {
        std::cerr << "Failed to create " << path << "\n";
        return false;
    }
    out << content;
    out.close();
    // 在 Windows 下不需要 fs::permissions，去掉它
    return true;
}

bool install_hook(const std::string& exe_arg) {
    if (!fs::exists(".git/hooks")) {
        std::cerr << "Error: Not a git repository.\n";
        return false;
    }

    std::string exe_path;
    try { exe_path = fs::canonical(exe_arg).string(); }
    catch (...) { std::cerr << "Path error.\n"; return false; }

    fs::path hook_bin_path = fs::path(".git/hooks") / HOOK_BIN_NAME;
    try {
        fs::copy_file(exe_path, hook_bin_path, fs::copy_options::overwrite_existing);
    } catch (...) { std::cerr << "Copy error.\n"; return false; }

    // 关键：用相对路径调用，$(dirname "$0") 会解析成 .git/hooks/
    if (!write_script(".git/hooks/commit-msg", "#!/bin/sh\nexec \"$(dirname \"$0\")/roast-bin.exe\" \"$1\"\n")) return false;
    if (!write_script(".git/hooks/post-commit", "#!/bin/sh\nexec \"$(dirname \"$0\")/roast-bin.exe\" daily-roast\n")) return false;

    set_color(COLOR_GREEN);
    std::cout << "[+] Hooks installed! Auto-roast is watching.\n";
    reset_color();
    return true;
}

bool uninstall_hook() {
    fs::remove(".git/hooks/commit-msg");
    fs::remove(".git/hooks/post-commit");
    fs::remove(fs::path(".git/hooks") / HOOK_BIN_NAME);
    std::cout << "Removed.\n";
    return true;
}

void daily_roast() {
    std::string today = get_today_date();
    std::ifstream log(LOG_FILE);
    int count = 0;
    std::map<std::string, int> words;
    if (log.is_open()) {
        std::string line;
        while (std::getline(log, line)) {
            if (line.find("[" + today) == 0) {
                count++;
                size_t p1 = line.find('|');
                size_t p2 = line.find('|', p1 + 1);
                if (p1 != std::string::npos && p2 != std::string::npos) {
                    std::string w = line.substr(p1 + 2, p2 - p1 - 3);
                    words[w]++;
                }
            }
        }
    }
    std::cout << "\n";
    if (count > 0 && !words.empty()) {
        set_color(COLOR_RED);
        std::cout << "[!] Daily Roast: Lazy " << count << " time(s) today.\n";
        reset_color();
        std::string top = words.begin()->first;
        int max = 0;
        for (auto& p : words) if (p.second > max) { max = p.second; top = p.first; }
        std::cout << "Top excuse: \"" << top << "\" (" << max << "x).\n";
    } else {
        set_color(COLOR_GREEN);
        std::cout << "[+] Daily Roast: Clean today. But I'm watching.\n";
        reset_color();
    }
    std::cout << "----------------------------------------\n\n";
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
        size_t p1 = line.find('|');
        size_t p2 = line.find('|', p1 + 1);
        if (p1 != std::string::npos && p2 != std::string::npos) {
            std::string w = line.substr(p1 + 2, p2 - p1 - 3);
            freq[w]++;
        }
    }
    set_color(COLOR_CYAN);
    std::cout << "\n=== SHAME REPORT ===\nTotal: " << total << "\n";
    for (auto& p : freq) std::cout << "  " << p.first << ": " << p.second << "\n";
    std::cout << "====================\n\n";
    reset_color();
}

int check_commit_message(const std::string& raw_path) {
    std::ifstream file(raw_path);
    if (!file.is_open()) return 0;
    std::string msg((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    size_t s = msg.find_first_not_of(" \t\r\n");
    size_t e = msg.find_last_not_of(" \t\r\n");
    if (s == std::string::npos) msg = "";
    else msg = msg.substr(s, e - s + 1);
    if (msg.empty() || msg.find("Merge branch") == 0) return 0;

    std::string lower = msg;
    std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    if (lower == "fix" || lower == "update" || lower == "wip" || lower == "test" ||
        lower == "bug" || lower == "asdf" || lower == "123" || lower == "change") {
        print_roast("'" + msg + "'? Are you sleep-coding?", "Lazy Word", msg);
        return 1;
    }
    if (msg.length() < 10) {
        print_roast("Too short. Write at least 10 chars.", "Too Short", msg);
        return 1;
    }
    if (msg.find("TODO") != std::string::npos || msg.find("FIXME") != std::string::npos) {
        print_roast("Committing TODOs? Transferring problems.", "TODO", msg);
        return 1;
    }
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