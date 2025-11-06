#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <regex>
#include <system_error>
#include <cctype>

namespace fs = std::filesystem;

// ----------- small utilities -----------
static inline std::string trim(const std::string &s) {
    size_t a = s.find_first_not_of(" \t\n\r");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\n\r");
    return s.substr(a, b - a + 1);
}

static std::vector<std::string> split(const std::string &line) {
    std::vector<std::string> out; std::string cur; bool inq = false;
    for (char c : line) {
        if (c == '"') { inq = !inq; continue; }
        if (!inq && std::isspace(static_cast<unsigned char>(c))) {
            if (!cur.empty()) { out.push_back(cur); cur.clear(); }
        } else cur.push_back(c);
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

static std::string human_size(std::uintmax_t n) {
    const char* units[] = {"B","KB","MB","GB","TB"};
    int i = 0; double d = static_cast<double>(n);
    while (d >= 1024.0 && i < 4) { d /= 1024.0; ++i; }
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(d < 10 && i>0 ? 1 : 0) << d << ' ' << units[i];
    return oss.str();
}

static void print_help() {
    std::cout << "\nCommands:\n"
              << "  ls [path]           - List directory contents\n"
              << "  cd <path>           - Change directory\n"
              << "  pwd                 - Show current directory\n"
              << "  mkdir <dir>         - Create a directory\n"
              << "  rmdir <dir>         - Remove empty directory\n"
              << "  touch <file>        - Create empty file\n"
              << "  rm [-r] <path>      - Delete file or directory\n"
              << "  cp [-r] <src> <dst> - Copy file or directory\n"
              << "  mv <src> <dst>      - Move or rename\n"
              << "  find <regex> [path] - Search file names\n"
              << "  chmod <mode> <path> - Change permissions (e.g. 755)\n"
              << "  help                - Show help\n"
              << "  exit / quit         - Exit program\n\n";
}

// ----------- command functions -----------

static void cmd_ls(const fs::path &p) {
    std::error_code ec;
    fs::path path = p.empty() ? fs::current_path(ec) : p;
    if (ec) { std::cout << "Error: " << ec.message() << "\n"; return; }
    if (!fs::exists(path)) { std::cout << "Path does not exist.\n"; return; }

    if (fs::is_regular_file(path)) {
        auto size = fs::file_size(path, ec); if (ec) size = 0;
        std::cout << std::left << std::setw(40) << path.filename().string()
                  << std::right << std::setw(10) << human_size(size) << "  FILE\n";
        return;
    }

    std::cout << "Listing: " << fs::absolute(path).string() << "\n";
    std::cout << std::left << std::setw(40) << "NAME"
              << std::right << std::setw(10) << "SIZE" << "  TYPE\n";
    std::cout << std::string(57, '-') << "\n";
    for (auto &e : fs::directory_iterator(path)) {
        std::string name = e.path().filename().string();
        std::string type = e.is_directory() ? "DIR" : (e.is_symlink() ? "LINK" : "FILE");
        std::uintmax_t size = 0;
        if (e.is_regular_file()) size = fs::file_size(e.path(), ec);
        std::cout << std::left << std::setw(40) << name
                  << std::right << std::setw(10) << human_size(size) << "  " << type << "\n";
    }
}

static void cmd_cd(const fs::path &p) {
    if (p.empty()) { std::cout << "Usage: cd <path>\n"; return; }
    std::error_code ec; fs::current_path(p, ec);
    if (ec) std::cout << "cd: " << ec.message() << "\n";
}

static void cmd_pwd() {
    std::error_code ec;
    auto cur = fs::current_path(ec);
    if (ec) std::cout << "Error: " << ec.message() << "\n";
    else std::cout << cur.string() << "\n";
}

static void cmd_mkdir(const fs::path &p) {
    if (p.empty()) { std::cout << "Usage: mkdir <dir>\n"; return; }
    std::error_code ec;
    if (!fs::create_directory(p, ec))
        std::cout << "mkdir: " << ec.message() << "\n";
}

static void cmd_touch(const fs::path &p) {
    if (p.empty()) { std::cout << "Usage: touch <file>\n"; return; }
    std::ofstream ofs(p.string(), std::ios::app);
}

static void recursive_copy(const fs::path &src, const fs::path &dst) {
    std::error_code ec;
    if (fs::is_directory(src)) {
        fs::create_directories(dst, ec);
        for (auto &entry : fs::directory_iterator(src))
            recursive_copy(entry.path(), dst / entry.path().filename());
    } else {
        fs::create_directories(dst.parent_path(), ec);
        fs::copy_file(src, dst, fs::copy_options::overwrite_existing, ec);
        if (ec) std::cout << "cp: " << ec.message() << "\n";
    }
}

static void cmd_cp(const std::vector<std::string>& args) {
    bool rec = false; size_t i = 1;
    if (args.size() >= 2 && args[1] == "-r") { rec = true; i = 2; }
    if (args.size() - i < 2) { std::cout << "Usage: cp [-r] <src> <dst>\n"; return; }
    fs::path src = args[i], dst = args[i+1];
    if (!fs::exists(src)) { std::cout << "Source not found.\n"; return; }
    if (rec) recursive_copy(src, dst);
    else {
        std::error_code ec;
        fs::copy_file(src, dst, fs::copy_options::overwrite_existing, ec);
        if (ec) std::cout << "cp: " << ec.message() << "\n";
    }
}

static void cmd_mv(const fs::path &src, const fs::path &dst) {
    if (src.empty() || dst.empty()) { std::cout << "Usage: mv <src> <dst>\n"; return; }
    std::error_code ec; fs::rename(src, dst, ec);
    if (ec) std::cout << "mv: " << ec.message() << "\n";
}

static void cmd_rm(const std::vector<std::string>& args) {
    bool rec = false; size_t i = 1;
    if (args.size() >= 2 && args[1] == "-r") { rec = true; i = 2; }
    if (args.size() <= i) { std::cout << "Usage: rm [-r] <path>\n"; return; }
    fs::path p = args[i]; std::error_code ec;
    if (!fs::exists(p)) { std::cout << "No such file or directory.\n"; return; }
    if (rec) fs::remove_all(p, ec);
    else fs::remove(p, ec);
    if (ec) std::cout << "rm: " << ec.message() << "\n";
}

static void cmd_find(const std::string &pattern, const fs::path &root) {
    if (pattern.empty()) { std::cout << "Usage: find <pattern> [path]\n"; return; }
    std::regex rx(pattern);
    std::error_code ec;
    fs::path start = root.empty() ? fs::current_path(ec) : root;
    if (ec) { std::cout << "find: " << ec.message() << "\n"; return; }
    for (auto &it : fs::recursive_directory_iterator(start, ec))
        if (std::regex_search(it.path().filename().string(), rx))
            std::cout << it.path().string() << "\n";
}

static void cmd_chmod(const std::string &mode, const fs::path &p) {
    if (mode.size()!=3 || p.empty()) { std::cout << "Usage: chmod <mode> <path>\n"; return; }
    int o=mode[0]-'0', g=mode[1]-'0', t=mode[2]-'0';
    fs::perms perm = fs::perms::none;
    if (o&4) perm|=fs::perms::owner_read; if (o&2) perm|=fs::perms::owner_write; if (o&1) perm|=fs::perms::owner_exec;
    if (g&4) perm|=fs::perms::group_read; if (g&2) perm|=fs::perms::group_write; if (g&1) perm|=fs::perms::group_exec;
    if (t&4) perm|=fs::perms::others_read; if (t&2) perm|=fs::perms::others_write; if (t&1) perm|=fs::perms::others_exec;
    std::error_code ec; fs::permissions(p, perm, ec);
    if (ec) std::cout << "chmod: " << ec.message() << "\n";
}

// ----------- main loop -----------
int main() {
    std::cout << "Simple File Explorer (Wipro Project)\n";
    std::cout << "Type 'help' for commands.\n\n";

    std::string line;
    while (true) {
        std::error_code ec;
        auto cwd = fs::current_path(ec);
        std::cout << "[" << (ec ? "?" : cwd.string()) << "]$ ";
        if (!std::getline(std::cin, line)) break;
        line = trim(line);
        if (line.empty()) continue;

        auto args = split(line);
        std::string cmd = args[0];

        if (cmd=="exit"||cmd=="quit") break;
        else if (cmd=="help") print_help();
        else if (cmd=="ls") cmd_ls(args.size()>1? fs::path(args[1]) : fs::path{});
        else if (cmd=="cd") cmd_cd(args.size()>1? fs::path(args[1]) : fs::path{});
        else if (cmd=="pwd") cmd_pwd();
        else if (cmd=="mkdir") cmd_mkdir(args.size()>1? fs::path(args[1]) : fs::path{});
        else if (cmd=="touch") cmd_touch(args.size()>1? fs::path(args[1]) : fs::path{});
        else if (cmd=="cp") cmd_cp(args);
        else if (cmd=="mv") cmd_mv(args.size()>1? fs::path(args[1]) : fs::path{}, args.size()>2? fs::path(args[2]) : fs::path{});
        else if (cmd=="rm") cmd_rm(args);
        else if (cmd=="find") cmd_find(args.size()>1? args[1] : "", args.size()>2? fs::path(args[2]) : fs::path{});
        else if (cmd=="chmod") cmd_chmod(args.size()>1? args[1] : "", args.size()>2? fs::path(args[2]) : fs::path{});
        else std::cout << "Unknown command. Type 'help'.\n";
    }

    std::cout << "Goodbye!\n";
    return 0;
}
