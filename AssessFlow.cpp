/*
 ============================================================
   AssessFlow — Assessment Management System
   C++ Console Application  |  Visual Studio Compatible
   DSA Structures:
     - Max-Heap       (Priority Queue / Urgency)
     - BST / std::map (Date Index / Range Query)
     - Doubly Linked List (Chronological Order)
     - Hash Map / unordered_map (Subject Lookup)
     - Graph + Topological Sort (Study Order)
     - Stack (Undo Operations)
   Actors: Coordinator · Teacher · Student
 ============================================================
*/

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <queue>
#include <stack>
#include <algorithm>
#include <iomanip>
#include <functional>
#include <sstream>
#include <limits>

using namespace std;

// ════════════════════════════════════════════════
//  CONSOLE HELPERS
// ════════════════════════════════════════════════
void cls() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pause() {
    cout << "\n  Press Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void printLine(char c = '-', int w = 60) {
    cout << "  " << string(w, c) << "\n";
}

void printHeader(const string& title) {
    cout << "\n";
    printLine('=');
    cout << "  " << title << "\n";
    printLine('=');
}

void printSubHeader(const string& title) {
    cout << "\n  -- " << title << " --\n\n";
}

string center(const string& s, int w) {
    int pad = (w - (int)s.size()) / 2;
    if (pad < 0) pad = 0;
    return string(pad, ' ') + s;
}

// ════════════════════════════════════════════════
//  ENUMS & STRUCTS
// ════════════════════════════════════════════════
enum class Role { COORDINATOR, TEACHER, STUDENT };
enum class AssType { QUIZ, ASSIGNMENT, LAB, MIDTERM, FINAL, PROJECT };

string roleStr(Role r) {
    switch (r) {
    case Role::COORDINATOR: return "Coordinator";
    case Role::TEACHER:     return "Teacher";
    case Role::STUDENT:     return "Student";
    }
    return "";
}

string typeStr(AssType t) {
    switch (t) {
    case AssType::QUIZ:       return "Quiz";
    case AssType::ASSIGNMENT: return "Assignment";
    case AssType::LAB:        return "Lab";
    case AssType::MIDTERM:    return "Midterm";
    case AssType::FINAL:      return "Final";
    case AssType::PROJECT:    return "Project";
    }
    return "";
}

AssType typeFromInt(int n) {
    switch (n) {
    case 1: return AssType::QUIZ;
    case 2: return AssType::ASSIGNMENT;
    case 3: return AssType::LAB;
    case 4: return AssType::MIDTERM;
    case 5: return AssType::FINAL;
    case 6: return AssType::PROJECT;
    default: return AssType::ASSIGNMENT;
    }
}

// ── User ──────────────────────────────────────
struct User {
    string id;
    string name;
    string email;
    string password;
    Role   role;
    string dept;
};

// ── Assessment ─────────────────────────────────
struct Assessment {
    int         id = 0;
    string      title;
    string      subject;
    AssType     type = AssType::ASSIGNMENT;
    string      dueDate;    // "YYYY-MM-DD"
    int         weight = 10;
    int         estHours = 2;
    bool        completed = false;
    string      notes;
    string      postedBy;   // User id

    // urgency score: higher weight + sooner date = higher priority
    int urgency() const {
        if (completed) return -9999;
        // Parse date YYYY-MM-DD to a simple comparable int YYYYMMDD
        string d = dueDate;
        d.erase(remove(d.begin(), d.end(), '-'), d.end());
        int dateVal = stoi(d);
        return weight * 100 - dateVal % 10000;
    }

    bool operator<(const Assessment& o) const {
        return urgency() < o.urgency();
    }
};

// ════════════════════════════════════════════════
//  DSA: DOUBLY LINKED LIST
// ════════════════════════════════════════════════
struct DLLNode {
    Assessment data;
    DLLNode* prev = nullptr;
    DLLNode* next = nullptr;
    DLLNode(Assessment a) : data(a) {}
};

class DoublyLinkedList {
public:
    DLLNode* head = nullptr;
    DLLNode* tail = nullptr;
    int size = 0;

    // Insert sorted by dueDate
    void insert(Assessment a) {
        DLLNode* node = new DLLNode(a);
        if (!head || a.dueDate <= head->data.dueDate) {
            node->next = head;
            if (head) head->prev = node;
            head = node;
            if (!tail) tail = node;
        }
        else {
            DLLNode* cur = head;
            while (cur->next && cur->next->data.dueDate < a.dueDate)
                cur = cur->next;
            node->next = cur->next;
            node->prev = cur;
            if (cur->next) cur->next->prev = node;
            else tail = node;
            cur->next = node;
        }
        size++;
    }

    bool remove(int id) {
        DLLNode* cur = head;
        while (cur) {
            if (cur->data.id == id) {
                if (cur->prev) cur->prev->next = cur->next;
                else head = cur->next;
                if (cur->next) cur->next->prev = cur->prev;
                else tail = cur->prev;
                delete cur;
                size--;
                return true;
            }
            cur = cur->next;
        }
        return false;
    }

    // Update existing node
    bool update(int id, Assessment newA) {
        DLLNode* cur = head;
        while (cur) {
            if (cur->data.id == id) {
                cur->data = newA;
                return true;
            }
            cur = cur->next;
        }
        return false;
    }

    vector<Assessment> toVector() const {
        vector<Assessment> v;
        DLLNode* cur = head;
        while (cur) { v.push_back(cur->data); cur = cur->next; }
        return v;
    }

    ~DoublyLinkedList() {
        DLLNode* cur = head;
        while (cur) {
            DLLNode* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
    }
};

// ════════════════════════════════════════════════
//  DSA: GRAPH + TOPOLOGICAL SORT (Study Order)
// ════════════════════════════════════════════════
class PrereqGraph {
    unordered_map<int, vector<int>> adj;
public:
    void addEdge(int prereq, int dependent) {
        adj[prereq].push_back(dependent);
    }

    vector<int> topoSort(const vector<int>& ids) {
        unordered_map<int, bool> visited;
        stack<int> stk;

        function<void(int)> dfs = [&](int id) {
            visited[id] = true;
            for (int dep : adj[id])
                if (!visited[dep]) dfs(dep);
            stk.push(id);
        };

        for (int id : ids)
            if (!visited[id]) dfs(id);

        vector<int> order;
        while (!stk.empty()) {
            order.push_back(stk.top());
            stk.pop();
        }
        return order;
    }
};

// ════════════════════════════════════════════════
//  ASSESSMENT MANAGER (All DSA combined)
// ════════════════════════════════════════════════
class AssessmentManager {
    int nextId = 1;

    // DLL — chronological order
    DoublyLinkedList dll;

    // BST (std::map) — date → list of ids
    map<string, vector<int>> dateIndex;

    // Hash Map — id → Assessment*
    unordered_map<int, Assessment*> idMap;

    // Hash Map — subject → ids
    unordered_map<string, vector<int>> subjMap;

    // Max-Heap — urgency priority queue
    priority_queue<Assessment> urgHeap;

    // Graph — prerequisites
    PrereqGraph prereqGraph;

    // Stack — undo
    stack<pair<string, Assessment>> undoStack;

    // Update node data in DLL
    void syncDLL(const Assessment& a) {
        DLLNode* cur = dll.head;
        while (cur) {
            if (cur->data.id == a.id) { cur->data = a; break; }
            cur = cur->next;
        }
    }

public:
    int add(Assessment a) {
        a.id = nextId++;
        a.completed = false;
        dll.insert(a);
        dateIndex[a.dueDate].push_back(a.id);
        subjMap[a.subject].push_back(a.id);
        urgHeap.push(a);

        // Store pointer from DLL
        DLLNode* cur = dll.head;
        while (cur) {
            if (cur->data.id == a.id) { idMap[a.id] = &cur->data; break; }
            cur = cur->next;
        }

        undoStack.push({ "ADD", a });
        return a.id;
    }

    bool remove(int id) {
        if (!idMap.count(id)) return false;
        Assessment a = *idMap[id];
        undoStack.push({ "REMOVE", a });

        auto& dv = dateIndex[a.dueDate];
        dv.erase(remove(dv.begin(), dv.end(), id), dv.end());
        auto& sv = subjMap[a.subject];
        sv.erase(remove(sv.begin(), sv.end(), id), sv.end());

        idMap.erase(id);
        dll.remove(id);
        return true;
    }

    bool edit(int id, Assessment newA) {
        if (!idMap.count(id)) return false;
        Assessment old = *idMap[id];
        undoStack.push({ "EDIT", old });

        // Remove old date index
        auto& dv = dateIndex[old.dueDate];
        dv.erase(remove(dv.begin(), dv.end(), id), dv.end());
        auto& sv = subjMap[old.subject];
        sv.erase(remove(sv.begin(), sv.end(), id), sv.end());

        newA.id = id;
        *idMap[id] = newA;
        syncDLL(newA);

        dateIndex[newA.dueDate].push_back(id);
        subjMap[newA.subject].push_back(id);
        urgHeap.push(newA);

        return true;
    }

    bool markComplete(int id) {
        if (!idMap.count(id)) return false;
        undoStack.push({ "UNCOMPLETE", *idMap[id] });
        idMap[id]->completed = !idMap[id]->completed;
        syncDLL(*idMap[id]);
        return true;
    }

    bool undo() {
        if (undoStack.empty()) return false;
        auto [op, a] = undoStack.top();
        undoStack.pop();
        if (op == "ADD") {
            // undo add = remove (without pushing to undo again)
            auto& dv = dateIndex[a.dueDate];
            dv.erase(remove(dv.begin(), dv.end(), a.id), dv.end());
            auto& sv = subjMap[a.subject];
            sv.erase(remove(sv.begin(), sv.end(), a.id), sv.end());
            idMap.erase(a.id);
            dll.remove(a.id);
        }
        else if (op == "REMOVE" || op == "EDIT") {
            // Restore
            dll.insert(a);
            dateIndex[a.dueDate].push_back(a.id);
            subjMap[a.subject].push_back(a.id);
            urgHeap.push(a);
            DLLNode* cur = dll.head;
            while (cur) {
                if (cur->data.id == a.id) { idMap[a.id] = &cur->data; break; }
                cur = cur->next;
            }
        }
        else if (op == "UNCOMPLETE") {
            if (idMap.count(a.id)) {
                idMap[a.id]->completed = a.completed;
                syncDLL(*idMap[a.id]);
            }
        }
        cout << "  [Undo] Reversed: " << op << " \"" << a.title << "\"\n";
        return true;
    }

    // BST range query
    vector<Assessment> getByDateRange(const string& from, const string& to) {
        vector<Assessment> result;
        auto it = dateIndex.lower_bound(from);
        while (it != dateIndex.end() && it->first <= to) {
            for (int id : it->second)
                if (idMap.count(id)) result.push_back(*idMap[id]);
            ++it;
        }
        return result;
    }

    // Hash map lookup
    vector<Assessment> getBySubject(const string& subj) {
        vector<Assessment> result;
        if (!subjMap.count(subj)) return result;
        for (int id : subjMap[subj])
            if (idMap.count(id)) result.push_back(*idMap[id]);
        return result;
    }

    // Max-Heap top
    Assessment getMostUrgent() {
        // Rebuild heap from current state
        priority_queue<Assessment> tmp;
        for (auto& [id, ptr] : idMap)
            if (!ptr->completed) tmp.push(*ptr);
        if (tmp.empty()) throw runtime_error("No pending assessments");
        return tmp.top();
    }

    vector<Assessment> getTopUrgent(int n = 5) {
        priority_queue<Assessment> tmp;
        for (auto& [id, ptr] : idMap)
            if (!ptr->completed) tmp.push(*ptr);
        vector<Assessment> result;
        while (!tmp.empty() && (int)result.size() < n) {
            result.push_back(tmp.top());
            tmp.pop();
        }
        return result;
    }

    vector<int> getStudyOrder() {
        auto all = dll.toVector();
        vector<int> ids;
        for (auto& a : all) ids.push_back(a.id);
        return prereqGraph.topoSort(ids);
    }

    void addPrereq(int prereq, int dependent) {
        prereqGraph.addEdge(prereq, dependent);
    }

    Assessment* getById(int id) {
        if (idMap.count(id)) return idMap[id];
        return nullptr;
    }

    vector<Assessment> getAll() { return dll.toVector(); }
    vector<string> getSubjects() {
        vector<string> v;
        for (auto& [s, _] : subjMap)
            if (!_.empty()) v.push_back(s);
        sort(v.begin(), v.end());
        return v;
    }

    int totalCount() { return dll.size; }
    bool hasUndo() { return !undoStack.empty(); }
};

// ════════════════════════════════════════════════
//  USER MANAGER
// ════════════════════════════════════════════════
class UserManager {
    vector<User> users;
    int nextId = 1;
public:
    UserManager() {
        // Default demo accounts
        users.push_back({ "u1", "Dr. Ayesha Khan",  "coord@uni.edu",   "coord123", Role::COORDINATOR, "Computer Science" });
        users.push_back({ "u2", "Prof. Bilal Ahmed", "teacher@uni.edu", "teach123", Role::TEACHER,     "CS Department" });
        users.push_back({ "u3", "Ali Hassan",        "student@uni.edu", "stud123",  Role::STUDENT,     "BSCS-3A" });
        nextId = 4;
    }

    User* login(const string& email, const string& pass) {
        for (auto& u : users)
            if (u.email == email && u.password == pass) return &u;
        return nullptr;
    }

    bool registerUser(const string& name, const string& email,
        const string& pass, Role role, const string& dept) {
        for (auto& u : users)
            if (u.email == email) return false;
        users.push_back({ "u" + to_string(nextId++), name, email, pass, role, dept });
        return true;
    }

    vector<User>& getAll() { return users; }

    bool removeUser(const string& id) {
        auto it = find_if(users.begin(), users.end(),
            [&](const User& u) { return u.id == id; });
        if (it == users.end()) return false;
        users.erase(it);
        return true;
    }
};

// ════════════════════════════════════════════════
//  DISPLAY UTILITIES
// ════════════════════════════════════════════════
void printAssRow(const Assessment& a, const string& posterName = "") {
    cout << "  [" << setw(3) << a.id << "] "
        << (a.completed ? "[DONE] " : "       ")
        << left << setw(28) << a.title.substr(0, 27)
        << setw(8)  << a.subject.substr(0, 7)
        << setw(12) << typeStr(a.type)
        << setw(12) << a.dueDate
        << setw(5)  << (to_string(a.weight) + "%");
    if (!posterName.empty())
        cout << "  " << posterName;
    cout << "\n";
}

void printAssHeader() {
    cout << "  " << left
        << setw(6)  << "ID"
        << setw(7)  << "Status"
        << setw(28) << "Title"
        << setw(8)  << "Subject"
        << setw(12) << "Type"
        << setw(12) << "Due Date"
        << setw(5)  << "Wt"
        << "\n";
    printLine('-');
}

void printAssDetail(const Assessment& a, const string& posterName = "") {
    printLine();
    cout << "  Title      : " << a.title << "\n";
    cout << "  Subject    : " << a.subject << "\n";
    cout << "  Type       : " << typeStr(a.type) << "\n";
    cout << "  Due Date   : " << a.dueDate << "\n";
    cout << "  Weight     : " << a.weight << "%\n";
    cout << "  Est. Hours : " << a.estHours << "h\n";
    cout << "  Status     : " << (a.completed ? "Completed" : "Pending") << "\n";
    if (!posterName.empty())
        cout << "  Posted By  : " << posterName << "\n";
    if (!a.notes.empty())
        cout << "  Notes      : " << a.notes << "\n";
    printLine();
}

// ════════════════════════════════════════════════
//  INPUT HELPERS
// ════════════════════════════════════════════════
int getInt(const string& prompt, int min = INT_MIN, int max = INT_MAX) {
    int v;
    while (true) {
        cout << prompt;
        if (cin >> v && v >= min && v <= max) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return v;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "  Invalid input. Try again.\n";
    }
}

string getLine(const string& prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return s;
}

string getDate(const string& prompt) {
    while (true) {
        string d = getLine(prompt + " (YYYY-MM-DD): ");
        if (d.size() == 10 && d[4] == '-' && d[7] == '-')
            return d;
        cout << "  Invalid format. Use YYYY-MM-DD.\n";
    }
}

// ════════════════════════════════════════════════
//  BUILD ASSESSMENT FROM INPUT
// ════════════════════════════════════════════════
Assessment buildAssessment(const string& userId) {
    Assessment a;
    a.postedBy = userId;
    cout << "\n";
    a.title   = getLine("  Title     : ");
    a.subject = getLine("  Subject   : ");
    cout << "  Type      :\n";
    cout << "    1. Quiz    2. Assignment   3. Lab\n";
    cout << "    4. Midterm 5. Final        6. Project\n";
    a.type = typeFromInt(getInt("  Choice    : ", 1, 6));
    a.dueDate = getDate("  Due Date  ");
    a.weight  = getInt("  Weight (%) : ", 1, 100);
    a.estHours = getInt("  Est. Hours : ", 1, 200);
    a.notes   = getLine("  Notes     : ");
    return a;
}

// ════════════════════════════════════════════════
//  MENUS — COORDINATOR
// ════════════════════════════════════════════════
void coordMenu(AssessmentManager& am, UserManager& um, User* cu) {
    while (true) {
        cls();
        printHeader("COORDINATOR MENU — " + cu->name);
        cout << "  [1] View All Assessments\n";
        cout << "  [2] Add Assessment\n";
        cout << "  [3] Edit Assessment\n";
        cout << "  [4] Delete Assessment\n";
        cout << "  [5] View by Subject\n";
        cout << "  [6] Search by Date Range (BST Query)\n";
        cout << "  [7] Urgency Queue (Max-Heap Top 5)\n";
        cout << "  [8] Study Order (Topological Sort)\n";
        cout << "  [9] Add Prerequisite Link\n";
        cout << " [10] Undo Last Action\n";
        cout << " [11] Manage Users\n";
        cout << " [12] View Reports\n";
        cout << "  [0] Logout\n\n";

        int ch = getInt("  Choice: ", 0, 12);

        if (ch == 0) break;

        else if (ch == 1) {
            cls();
            printHeader("ALL ASSESSMENTS");
            auto all = am.getAll();
            if (all.empty()) { cout << "  No assessments.\n"; pause(); continue; }
            printAssHeader();
            for (auto& a : all) {
                auto& users = um.getAll();
                string pname;
                for (auto& u : users) if (u.id == a.postedBy) { pname = u.name; break; }
                printAssRow(a, pname);
            }
            cout << "\n  Total: " << all.size() << "\n";
            pause();
        }

        else if (ch == 2) {
            cls();
            printHeader("ADD ASSESSMENT");
            Assessment a = buildAssessment(cu->id);
            int id = am.add(a);
            cout << "\n  [+] Added: \"" << a.title << "\" (ID=" << id << ")\n";
            pause();
        }

        else if (ch == 3) {
            cls();
            printHeader("EDIT ASSESSMENT");
            int id = getInt("  Enter Assessment ID: ");
            Assessment* ptr = am.getById(id);
            if (!ptr) { cout << "  Not found.\n"; pause(); continue; }
            printAssDetail(*ptr);
            cout << "  Enter new details:\n";
            Assessment newA = buildAssessment(ptr->postedBy);
            newA.completed = ptr->completed;
            am.edit(id, newA);
            cout << "\n  [✓] Updated.\n";
            pause();
        }

        else if (ch == 4) {
            cls();
            printHeader("DELETE ASSESSMENT");
            int id = getInt("  Enter Assessment ID: ");
            Assessment* ptr = am.getById(id);
            if (!ptr) { cout << "  Not found.\n"; pause(); continue; }
            cout << "  Delete \"" << ptr->title << "\"? (1=Yes 0=No): ";
            if (getInt("", 0, 1) == 1) {
                am.remove(id);
                cout << "  Deleted.\n";
            }
            pause();
        }

        else if (ch == 5) {
            cls();
            printHeader("VIEW BY SUBJECT");
            auto subs = am.getSubjects();
            if (subs.empty()) { cout << "  No subjects.\n"; pause(); continue; }
            for (int i = 0; i < (int)subs.size(); i++)
                cout << "  [" << i + 1 << "] " << subs[i] << "\n";
            int idx = getInt("  Choose: ", 1, (int)subs.size()) - 1;
            auto items = am.getBySubject(subs[idx]);
            cout << "\n  Subject: " << subs[idx] << "\n";
            printAssHeader();
            for (auto& a : items) printAssRow(a);
            pause();
        }

        else if (ch == 6) {
            cls();
            printHeader("SEARCH BY DATE RANGE  [BST Query]");
            string from = getDate("  From ");
            string to   = getDate("  To   ");
            auto items = am.getByDateRange(from, to);
            cout << "\n  Results (" << items.size() << " found):\n";
            printAssHeader();
            for (auto& a : items) printAssRow(a);
            pause();
        }

        else if (ch == 7) {
            cls();
            printHeader("URGENCY QUEUE  [MAX-HEAP Top 5]");
            cout << "  Formula: weight*100 - date_offset\n\n";
            auto items = am.getTopUrgent(5);
            if (items.empty()) { cout << "  No pending assessments.\n"; pause(); continue; }
            int rank = 1;
            for (auto& a : items) {
                cout << "  #" << rank++ << " [Score:" << a.urgency() << "]\n";
                cout << "     " << a.title << " | " << a.subject
                    << " | Due:" << a.dueDate
                    << " | Weight:" << a.weight << "%\n\n";
            }
            pause();
        }

        else if (ch == 8) {
            cls();
            printHeader("STUDY ORDER  [Topological Sort / DAG]");
            auto order = am.getStudyOrder();
            if (order.empty()) { cout << "  No assessments.\n"; pause(); continue; }
            cout << "  Recommended study order:\n\n";
            int step = 1;
            for (int id : order) {
                Assessment* ptr = am.getById(id);
                if (!ptr) continue;
                cout << "  Step " << step++ << ": [ID:" << id << "] "
                    << ptr->title << "  (" << ptr->subject << ")\n";
            }
            pause();
        }

        else if (ch == 9) {
            cls();
            printHeader("ADD PREREQUISITE LINK");
            cout << "  (Must complete A before B)\n\n";
            int a = getInt("  Prerequisite ID (A): ");
            int b = getInt("  Dependent ID    (B): ");
            if (!am.getById(a) || !am.getById(b)) { cout << "  Invalid IDs.\n"; pause(); continue; }
            am.addPrereq(a, b);
            cout << "  Link added: [" << a << "] -> [" << b << "]\n";
            pause();
        }

        else if (ch == 10) {
            cls();
            printHeader("UNDO LAST ACTION");
            if (!am.hasUndo()) { cout << "  Nothing to undo.\n"; pause(); continue; }
            am.undo();
            pause();
        }

        else if (ch == 11) {
            // User management
            while (true) {
                cls();
                printHeader("USER MANAGEMENT");
                auto& users = um.getAll();
                cout << "  " << left << setw(6) << "ID" << setw(22) << "Name"
                    << setw(28) << "Email" << setw(14) << "Role" << "Dept\n";
                printLine('-');
                for (auto& u : users)
                    cout << "  " << left << setw(6) << u.id << setw(22) << u.name.substr(0, 21)
                    << setw(28) << u.email.substr(0, 27) << setw(14) << roleStr(u.role) << u.dept << "\n";
                cout << "\n  [1] Add User  [2] Remove User  [0] Back\n";
                int uch = getInt("  Choice: ", 0, 2);
                if (uch == 0) break;
                else if (uch == 1) {
                    cls();
                    printHeader("ADD USER");
                    string name = getLine("  Name       : ");
                    string email = getLine("  Email      : ");
                    string pass  = getLine("  Password   : ");
                    cout << "  Role: 1.Coordinator  2.Teacher  3.Student\n";
                    int rc = getInt("  Choice: ", 1, 3);
                    Role role = rc == 1 ? Role::COORDINATOR : rc == 2 ? Role::TEACHER : Role::STUDENT;
                    string dept = getLine("  Department : ");
                    if (um.registerUser(name, email, pass, role, dept))
                        cout << "  User added.\n";
                    else
                        cout << "  Email already exists.\n";
                    pause();
                }
                else if (uch == 2) {
                    string uid = getLine("  Enter User ID to remove: ");
                    if (uid == cu->id) { cout << "  Cannot remove yourself.\n"; pause(); continue; }
                    if (um.removeUser(uid)) cout << "  Removed.\n";
                    else cout << "  Not found.\n";
                    pause();
                }
            }
        }

        else if (ch == 12) {
            cls();
            printHeader("REPORTS");
            auto all = am.getAll();
            int total = (int)all.size();
            int done  = (int)count_if(all.begin(), all.end(), [](const Assessment& a) { return a.completed; });
            int pend  = total - done;
            int pct   = total ? done * 100 / total : 0;

            cout << "  Total Assessments : " << total << "\n";
            cout << "  Completed         : " << done  << "\n";
            cout << "  Pending           : " << pend  << "\n";
            cout << "  Completion        : " << pct   << "%\n\n";

            // By type
            map<string, int> byType;
            for (auto& a : all) byType[typeStr(a.type)]++;
            cout << "  By Type:\n";
            for (auto& [t, n] : byType)
                cout << "    " << left << setw(12) << t << ": " << n << "\n";

            // By subject
            cout << "\n  By Subject:\n";
            auto subs = am.getSubjects();
            for (auto& s : subs) {
                auto items = am.getBySubject(s);
                int sd = (int)count_if(items.begin(), items.end(), [](const Assessment& a){ return a.completed; });
                cout << "    " << left << setw(10) << s << ": " << sd << "/" << items.size() << " done\n";
            }
            pause();
        }
    }
}

// ════════════════════════════════════════════════
//  MENUS — TEACHER
// ════════════════════════════════════════════════
void teacherMenu(AssessmentManager& am, UserManager& um, User* cu) {
    while (true) {
        cls();
        printHeader("TEACHER MENU — " + cu->name);
        cout << "  [1] View All Assessments\n";
        cout << "  [2] View My Assessments\n";
        cout << "  [3] Add Assessment\n";
        cout << "  [4] Edit My Assessment\n";
        cout << "  [5] Delete My Assessment\n";
        cout << "  [6] Urgency Queue (Max-Heap)\n";
        cout << "  [7] Search by Date Range (BST)\n";
        cout << "  [8] Study Order (Topological Sort)\n";
        cout << "  [9] Undo Last Action\n";
        cout << " [10] View Report\n";
        cout << "  [0] Logout\n\n";

        int ch = getInt("  Choice: ", 0, 10);
        if (ch == 0) break;

        else if (ch == 1) {
            cls();
            printHeader("ALL ASSESSMENTS");
            auto all = am.getAll();
            if (all.empty()) { cout << "  No assessments.\n"; pause(); continue; }
            printAssHeader();
            for (auto& a : all) {
                auto& users = um.getAll();
                string pname;
                for (auto& u : users) if (u.id == a.postedBy) { pname = u.name; break; }
                printAssRow(a, pname);
            }
            pause();
        }

        else if (ch == 2) {
            cls();
            printHeader("MY ASSESSMENTS");
            auto all = am.getAll();
            bool found = false;
            printAssHeader();
            for (auto& a : all) {
                if (a.postedBy == cu->id) { printAssRow(a); found = true; }
            }
            if (!found) cout << "  You have not posted any assessments.\n";
            pause();
        }

        else if (ch == 3) {
            cls();
            printHeader("ADD ASSESSMENT");
            Assessment a = buildAssessment(cu->id);
            int id = am.add(a);
            cout << "\n  [+] Added: \"" << a.title << "\" (ID=" << id << ")\n";
            pause();
        }

        else if (ch == 4) {
            cls();
            printHeader("EDIT MY ASSESSMENT");
            int id = getInt("  Enter Assessment ID: ");
            Assessment* ptr = am.getById(id);
            if (!ptr || ptr->postedBy != cu->id) {
                cout << "  Not found or not yours.\n"; pause(); continue;
            }
            printAssDetail(*ptr);
            cout << "  New details:\n";
            Assessment newA = buildAssessment(cu->id);
            newA.completed = ptr->completed;
            am.edit(id, newA);
            cout << "  Updated.\n";
            pause();
        }

        else if (ch == 5) {
            cls();
            printHeader("DELETE MY ASSESSMENT");
            int id = getInt("  Enter Assessment ID: ");
            Assessment* ptr = am.getById(id);
            if (!ptr || ptr->postedBy != cu->id) {
                cout << "  Not found or not yours.\n"; pause(); continue;
            }
            cout << "  Delete \"" << ptr->title << "\"? (1=Yes 0=No): ";
            if (getInt("", 0, 1) == 1) { am.remove(id); cout << "  Deleted.\n"; }
            pause();
        }

        else if (ch == 6) {
            cls();
            printHeader("URGENCY QUEUE  [MAX-HEAP Top 5]");
            auto items = am.getTopUrgent(5);
            if (items.empty()) { cout << "  No pending assessments.\n"; pause(); continue; }
            int rank = 1;
            for (auto& a : items)
                cout << "  #" << rank++ << " Score:" << a.urgency()
                << "  " << a.title << " | Due:" << a.dueDate << " | " << a.weight << "%\n";
            pause();
        }

        else if (ch == 7) {
            cls();
            printHeader("SEARCH BY DATE RANGE  [BST]");
            string from = getDate("  From ");
            string to   = getDate("  To   ");
            auto items = am.getByDateRange(from, to);
            cout << "\n  " << items.size() << " found:\n";
            printAssHeader();
            for (auto& a : items) printAssRow(a);
            pause();
        }

        else if (ch == 8) {
            cls();
            printHeader("STUDY ORDER  [Topological Sort]");
            auto order = am.getStudyOrder();
            int step = 1;
            for (int id : order) {
                Assessment* ptr = am.getById(id);
                if (!ptr) continue;
                cout << "  " << step++ << ". [" << id << "] " << ptr->title << "  (" << ptr->subject << ")\n";
            }
            pause();
        }

        else if (ch == 9) {
            cls();
            printHeader("UNDO");
            if (!am.hasUndo()) { cout << "  Nothing to undo.\n"; }
            else am.undo();
            pause();
        }

        else if (ch == 10) {
            cls();
            printHeader("MY REPORT");
            auto all = am.getAll();
            auto mine = vector<Assessment>();
            for (auto& a : all) if (a.postedBy == cu->id) mine.push_back(a);
            int total = (int)mine.size();
            int done  = (int)count_if(mine.begin(), mine.end(), [](const Assessment& a) { return a.completed; });
            cout << "  My Assessments  : " << total << "\n";
            cout << "  Completed       : " << done  << "\n";
            cout << "  Pending         : " << (total - done) << "\n";
            cout << "  Total in System : " << am.totalCount() << "\n";
            pause();
        }
    }
}

// ════════════════════════════════════════════════
//  MENUS — STUDENT
// ════════════════════════════════════════════════
void studentMenu(AssessmentManager& am, UserManager& um, User* cu) {
    while (true) {
        cls();
        printHeader("STUDENT MENU — " + cu->name);
        cout << "  [1] View All Assessments\n";
        cout << "  [2] View by Subject\n";
        cout << "  [3] Mark Assessment Complete / Incomplete\n";
        cout << "  [4] View Upcoming (Next 7 Days)\n";
        cout << "  [5] Urgency Queue (Max-Heap)\n";
        cout << "  [6] Study Order (Topological Sort)\n";
        cout << "  [7] My Progress\n";
        cout << "  [0] Logout\n\n";

        int ch = getInt("  Choice: ", 0, 7);
        if (ch == 0) break;

        else if (ch == 1) {
            cls();
            printHeader("ALL ASSESSMENTS");
            auto all = am.getAll();
            if (all.empty()) { cout << "  No assessments.\n"; pause(); continue; }
            printAssHeader();
            for (auto& a : all) {
                string pname;
                for (auto& u : um.getAll()) if (u.id == a.postedBy) { pname = u.name; break; }
                printAssRow(a, pname);
            }
            pause();
        }

        else if (ch == 2) {
            cls();
            printHeader("VIEW BY SUBJECT");
            auto subs = am.getSubjects();
            if (subs.empty()) { cout << "  No subjects.\n"; pause(); continue; }
            for (int i = 0; i < (int)subs.size(); i++)
                cout << "  [" << i + 1 << "] " << subs[i] << "\n";
            int idx = getInt("  Choose: ", 1, (int)subs.size()) - 1;
            auto items = am.getBySubject(subs[idx]);
            printAssHeader();
            for (auto& a : items) printAssRow(a);
            pause();
        }

        else if (ch == 3) {
            cls();
            printHeader("MARK COMPLETE / INCOMPLETE");
            int id = getInt("  Assessment ID: ");
            Assessment* ptr = am.getById(id);
            if (!ptr) { cout << "  Not found.\n"; pause(); continue; }
            am.markComplete(id);
            cout << "  Status toggled: now "
                << (am.getById(id)->completed ? "Completed" : "Pending") << "\n";
            pause();
        }

        else if (ch == 4) {
            cls();
            printHeader("UPCOMING — NEXT 7 DAYS  [BST Query]");
            // Get today and +7 days
            // Use string dates for BST range
            // Simple: ask user for today's date
            string from = getDate("  Today's date ");
            // compute +7 days (simple string approach — just add 7 to day)
            // For proper demo, user enters both
            string to = getDate("  End date     ");
            auto items = am.getByDateRange(from, to);
            if (items.empty()) { cout << "  Nothing due.\n"; pause(); continue; }
            printAssHeader();
            for (auto& a : items)
                if (!a.completed) printAssRow(a);
            pause();
        }

        else if (ch == 5) {
            cls();
            printHeader("URGENCY QUEUE  [MAX-HEAP]");
            auto items = am.getTopUrgent(5);
            if (items.empty()) { cout << "  No pending assessments.\n"; pause(); continue; }
            int rank = 1;
            for (auto& a : items)
                cout << "  #" << rank++ << "  [Score " << a.urgency() << "]  "
                << a.title << "  Due:" << a.dueDate << "  " << a.weight << "%\n";
            pause();
        }

        else if (ch == 6) {
            cls();
            printHeader("STUDY ORDER  [Topological Sort]");
            auto order = am.getStudyOrder();
            int step = 1;
            for (int id : order) {
                Assessment* ptr = am.getById(id);
                if (!ptr) continue;
                cout << "  " << step++ << ". [" << id << "] "
                    << ptr->title << "  (" << ptr->subject << ")  "
                    << (ptr->completed ? "[DONE]" : "") << "\n";
            }
            pause();
        }

        else if (ch == 7) {
            cls();
            printHeader("MY PROGRESS");
            auto all = am.getAll();
            int total = (int)all.size();
            int done  = (int)count_if(all.begin(), all.end(), [](const Assessment& a) { return a.completed; });
            int pct   = total ? done * 100 / total : 0;

            cout << "  Completion: " << done << " / " << total << " (" << pct << "%)\n\n";

            // Progress bar
            cout << "  [";
            int bars = pct / 5;
            cout << string(bars, '#') << string(20 - bars, ' ') << "] " << pct << "%\n\n";

            // By subject
            auto subs = am.getSubjects();
            cout << "  Subject Breakdown:\n";
            for (auto& s : subs) {
                auto items = am.getBySubject(s);
                int sd = (int)count_if(items.begin(), items.end(), [](const Assessment& a) { return a.completed; });
                int sp = items.empty() ? 0 : sd * 100 / (int)items.size();
                cout << "    " << left << setw(10) << s << " ";
                int b2 = sp / 10;
                cout << "[" << string(b2, '#') << string(10 - b2, ' ') << "] " << sd << "/" << items.size() << "\n";
            }
            pause();
        }
    }
}

// ════════════════════════════════════════════════
//  SEED DATA
// ════════════════════════════════════════════════
void seedData(AssessmentManager& am, const string& teacherId, const string& coordId) {
    // Due dates relative — hard coded for demo
    vector<Assessment> samples = {
        {0,"Data Structures Quiz 1","CS301", AssType::QUIZ,       "2025-06-05",10,3, false,"Trees & Graphs",  teacherId},
        {0,"Calculus Midterm",      "MATH201",AssType::MIDTERM,   "2025-06-10",25,10,false,"Integrals ch4-7", teacherId},
        {0,"OOP Lab Report",        "CS201", AssType::LAB,        "2025-06-03",15,5, false,"UML diagrams",    teacherId},
        {0,"Physics Assignment 3",  "PHY101",AssType::ASSIGNMENT, "2025-06-07",20,6, false,"Kinematics",      coordId},
        {0,"OS Final Exam",         "CS401", AssType::FINAL,      "2025-06-20",40,20,false,"All chapters",    coordId},
        {0,"Database Project",      "CS302", AssType::PROJECT,    "2025-06-15",30,15,false,"ERD + SQL",       teacherId},
        {0,"English Essay",         "ENG101",AssType::ASSIGNMENT, "2025-06-08",15,4, false,"1500 words",      teacherId},
        {0,"Networks Quiz 2",       "CS402", AssType::QUIZ,       "2025-06-12",10,2, false,"TCP/IP routing",  coordId},
    };
    for (auto& a : samples) am.add(a);
    am.addPrereq(3, 5); // OOP Lab before OS Final
    am.addPrereq(1, 6); // DS Quiz before DB Project
}

// ════════════════════════════════════════════════
//  AUTH SCREEN
// ════════════════════════════════════════════════
User* authScreen(UserManager& um) {
    while (true) {
        cls();
        printHeader("AssessFlow  —  Assessment Management System");
        cout << "  DSA Project  |  Multi-Role Console App\n\n";
        printLine();
        cout << "  [1] Sign In\n";
        cout << "  [2] Register\n";
        cout << "  [0] Exit\n\n";
        cout << "  Demo accounts:\n";
        cout << "    coord@uni.edu   / coord123   (Coordinator)\n";
        cout << "    teacher@uni.edu / teach123   (Teacher)\n";
        cout << "    student@uni.edu / stud123    (Student)\n";
        printLine();

        int ch = getInt("  Choice: ", 0, 2);

        if (ch == 0) return nullptr;

        else if (ch == 1) {
            cls();
            printHeader("SIGN IN");
            string email = getLine("  Email    : ");
            string pass  = getLine("  Password : ");
            User* u = um.login(email, pass);
            if (!u) { cout << "\n  Invalid email or password.\n"; pause(); }
            else {
                cout << "\n  Welcome, " << u->name << "! (" << roleStr(u->role) << ")\n";
                pause();
                return u;
            }
        }

        else if (ch == 2) {
            cls();
            printHeader("REGISTER");
            string name  = getLine("  Full Name  : ");
            string email = getLine("  Email      : ");
            string pass  = getLine("  Password   : ");
            string pass2 = getLine("  Confirm Pw : ");
            if (pass != pass2) { cout << "  Passwords do not match.\n"; pause(); continue; }
            if (pass.size() < 6) { cout << "  Password too short (min 6).\n"; pause(); continue; }
            cout << "  Role: 1.Coordinator  2.Teacher  3.Student\n";
            int rc   = getInt("  Choice: ", 1, 3);
            Role role = rc == 1 ? Role::COORDINATOR : rc == 2 ? Role::TEACHER : Role::STUDENT;
            string dept = getLine("  Dept/Course: ");
            if (um.registerUser(name, email, pass, role, dept)) {
                cout << "\n  Account created! Please sign in.\n";
            }
            else {
                cout << "\n  Email already registered.\n";
            }
            pause();
        }
    }
}

// ════════════════════════════════════════════════
//  MAIN
// ════════════════════════════════════════════════
int main() {
    UserManager   um;
    AssessmentManager am;

    // Seed data
    auto& users = um.getAll();
    string tid, cid;
    for (auto& u : users) {
        if (u.role == Role::TEACHER)     tid = u.id;
        if (u.role == Role::COORDINATOR) cid = u.id;
    }
    seedData(am, tid, cid);

    while (true) {
        User* cu = authScreen(um);
        if (!cu) break;

        switch (cu->role) {
        case Role::COORDINATOR: coordMenu(am, um, cu); break;
        case Role::TEACHER:     teacherMenu(am, um, cu); break;
        case Role::STUDENT:     studentMenu(am, um, cu); break;
        }
    }

    cls();
    cout << "\n  Goodbye!\n\n";
    return 0;
}
