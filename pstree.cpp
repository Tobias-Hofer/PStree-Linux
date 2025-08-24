#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <dirent.h>
#include <unistd.h>
#include <cstring>
#include <algorithm>

// Directory only numeric?
bool isNumeric(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), ::isdigit);
}

// Get PID, Name and PPID
bool parseStatus(const std::string& pidStr, int& pid, int& ppid, std::string& name) {
    std::ifstream statusFile("/proc/" + pidStr + "/status");
    if (!statusFile.is_open()) return false;

    std::string line;
    bool hasPid = false, hasPpid = false, hasName = false;

    while (std::getline(statusFile, line)) {
        std::istringstream iss(line);
        std::string key;
        iss >> key;
        if (key == "Pid:") {
            iss >> pid;
            hasPid = true;
        } else if (key == "PPid:") {
            iss >> ppid;
            hasPpid = true;
        } else if (key == "Name:") {
            iss >> name;
            hasName = true;
        }
        if (hasPid && hasPpid && hasName) break;
    }

    return hasPid && hasPpid && hasName;
}

// Recursive Function for output in JSON format
void printProcessTree(int pid,
                      const std::map<int, std::string>& pidToName,
                      const std::map<int, std::vector<int>>& parentToChildren,
                      std::ostream& out) {
    out << "{\"pid\":" << pid
        << ",\"name\":\"" << pidToName.at(pid) << "\",\"children\":[";

    auto it = parentToChildren.find(pid);
    if (it != parentToChildren.end()) {
        const auto& children = it->second;
        for (size_t i = 0; i < children.size(); ++i) {
            printProcessTree(children[i], pidToName, parentToChildren, out);
            if (i + 1 < children.size()) out << ",";
        }
    }

    out << "]}";
}

int main() {
    std::map<int, std::string> pidToName;
    std::map<int, std::vector<int>> parentToChildren;

    DIR* proc = opendir("/proc");
    if (!proc) {
        std::cerr << "Failed to open /proc\n";
        return 1;
    }

    dirent* entry;
    while ((entry = readdir(proc)) != nullptr) {
        std::string pidStr(entry->d_name);
        if (!isNumeric(pidStr)) continue;

        int pid, ppid;
        std::string name;
        if (parseStatus(pidStr, pid, ppid, name)) {
            pidToName[pid] = name;
            parentToChildren[ppid].push_back(pid);
        }
    }
    closedir(proc);

    // JSON Output
    std::cout << "[";
    bool first = true;
    for (int rootPid : parentToChildren[0]) { // Start with PPID 0
        if (!first) std::cout << ",";
        printProcessTree(rootPid, pidToName, parentToChildren, std::cout);
        first = false;
    }
    std::cout << "]\n";

    return 0;
}

