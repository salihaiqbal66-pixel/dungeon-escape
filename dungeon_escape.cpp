// ============================================================================
//  DUNGEON ESCAPE  -  A console roguelike built on hand-made data structures
//  DSA Lab Final Project (C++11)
//
//  Data structures (all implemented from scratch, no STL containers):
//    Stack<T>       -> DFS maze generation + "undo last move" history
//    Queue<T>       -> BFS (enemy chasing, shortest-path hints)
//    LinkedList<T>  -> player inventory + active enemy list
//    ScoreBST       -> leaderboard (reverse in-order = best score first)
//    2D grid/graph  -> the dungeon; every open cell is a node with 4 neighbours
//
//  Compile:  g++ -std=c++11 -O2 -o dungeon dungeon_escape.cpp
//  Run:      ./dungeon        (Windows: dungeon.exe)
// ============================================================================

#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <cstdlib>
#include <cctype>
#include <ctime>
using namespace std;

const int W = 31;          // map width  (must be odd)
const int H = 15;          // map height (must be odd)
const int MAX_LEVEL = 5;   // clear this many levels to win
const char* SCORE_FILE = "scores.txt";

struct Point { int x, y; };

// ---------------------------------------------------------------------------
//  Stack (linked implementation)
// ---------------------------------------------------------------------------
template <typename T>
class Stack {
    struct Node { T data; Node* next; };
    Node* topNode;
    int count;
public:
    Stack() : topNode(nullptr), count(0) {}
    ~Stack() { clear(); }
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const T& v) { topNode = new Node{v, topNode}; count++; }
    bool pop(T& out) {
        if (!topNode) return false;
        Node* t = topNode;
        out = t->data;
        topNode = t->next;
        delete t;
        count--;
        return true;
    }
    bool peek(T& out) const {
        if (!topNode) return false;
        out = topNode->data;
        return true;
    }
    bool empty() const { return topNode == nullptr; }
    int size() const { return count; }
    void clear() { T tmp{}; while (pop(tmp)) {} }
};

// ---------------------------------------------------------------------------
//  Queue (linked implementation)
// ---------------------------------------------------------------------------
template <typename T>
class Queue {
    struct Node { T data; Node* next; };
    Node* frontN;
    Node* rearN;
    int count;
public:
    Queue() : frontN(nullptr), rearN(nullptr), count(0) {}
    ~Queue() { T tmp{}; while (dequeue(tmp)) {} }
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void enqueue(const T& v) {
        Node* n = new Node{v, nullptr};
        if (rearN) rearN->next = n; else frontN = n;
        rearN = n;
        count++;
    }
    bool dequeue(T& out) {
        if (!frontN) return false;
        Node* t = frontN;
        out = t->data;
        frontN = t->next;
        if (!frontN) rearN = nullptr;
        delete t;
        count--;
        return true;
    }
    bool empty() const { return frontN == nullptr; }
    int size() const { return count; }
};

// ---------------------------------------------------------------------------
//  Singly linked list
// ---------------------------------------------------------------------------
template <typename T>
class LinkedList {
public:
    struct Node { T data; Node* next; };
private:
    Node* head;
    Node* tail;
    int count;
public:
    LinkedList() : head(nullptr), tail(nullptr), count(0) {}
    ~LinkedList() { clear(); }
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    void pushBack(const T& v) {
        Node* n = new Node{v, nullptr};
        if (tail) tail->next = n; else head = n;
        tail = n;
        count++;
    }
    Node* first() const { return head; }
    int size() const { return count; }

    Node* nodeAt(int index) const {
        if (index < 0) return nullptr;
        Node* c = head;
        while (c && index > 0) { c = c->next; index--; }
        return c;
    }
    bool removeNode(Node* target) {
        Node* prev = nullptr;
        Node* cur = head;
        while (cur && cur != target) { prev = cur; cur = cur->next; }
        if (!cur) return false;
        if (prev) prev->next = cur->next; else head = cur->next;
        if (cur == tail) tail = prev;
        delete cur;
        count--;
        return true;
    }
    void clear() {
        while (head) { Node* t = head; head = head->next; delete t; }
        tail = nullptr;
        count = 0;
    }
};

// ---------------------------------------------------------------------------
//  Binary Search Tree for the leaderboard
//  (lower score -> left, equal or higher -> right)
// ---------------------------------------------------------------------------
struct ScoreNode {
    string name;
    int score;
    ScoreNode* left;
    ScoreNode* right;
};

class ScoreBST {
    ScoreNode* root;
    int count;

    ScoreNode* insertRec(ScoreNode* node, const string& name, int score) {
        if (!node) { count++; return new ScoreNode{name, score, nullptr, nullptr}; }
        if (score < node->score) node->left = insertRec(node->left, name, score);
        else                     node->right = insertRec(node->right, name, score);
        return node;
    }
    void destroy(ScoreNode* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
    // reverse in-order: right, node, left  => descending scores
    void showRec(ScoreNode* n, int& rank, int limit) const {
        if (!n || rank > limit) return;
        showRec(n->right, rank, limit);
        if (rank <= limit) {
            cout << setw(3) << rank << ".  " << left << setw(14) << n->name
                 << right << setw(6) << n->score << "\n";
            rank++;
        }
        showRec(n->left, rank, limit);
    }
    // pre-order save: re-inserting in this order rebuilds the same tree shape
    void saveRec(ScoreNode* n, ofstream& out) const {
        if (!n) return;
        out << n->name << " " << n->score << "\n";
        saveRec(n->left, out);
        saveRec(n->right, out);
    }
public:
    ScoreBST() : root(nullptr), count(0) {}
    ~ScoreBST() { destroy(root); }
    ScoreBST(const ScoreBST&) = delete;
    ScoreBST& operator=(const ScoreBST&) = delete;

    void insert(const string& name, int score) { root = insertRec(root, name, score); }
    int size() const { return count; }
    int highScore() const {
        ScoreNode* c = root;
        if (!c) return 0;
        while (c->right) c = c->right;
        return c->score;
    }
    void show(int limit) const {
        if (!root) { cout << "  (no scores yet - be the first!)\n"; return; }
        int rank = 1;
        showRec(root, rank, limit);
    }
    void save(const char* file) const {
        ofstream out(file);
        if (!out) return;
        saveRec(root, out);
    }
    void load(const char* file) {
        ifstream in(file);
        if (!in) return;
        string name;
        int score;
        while (in >> name >> score) insert(name, score);
    }
};

// ---------------------------------------------------------------------------
//  Game objects
// ---------------------------------------------------------------------------
enum ItemType { KEY, POTION, SWORD, BOMB };
struct Item { ItemType type; };

const char* itemName(ItemType t) {
    switch (t) {
        case KEY:    return "Key";
        case POTION: return "Potion";
        case SWORD:  return "Sword";
        default:     return "Bomb";
    }
}

struct Enemy { Point pos; int hp; int dmg; };
typedef LinkedList<Enemy>::Node EnemyNode;
typedef LinkedList<Item>::Node ItemNode;

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void waitEnter() {
    cout << "\nPress Enter to continue...";
    cin.clear();
    cin.ignore(10000, '\n');
    cin.get();
}

// ---------------------------------------------------------------------------
//  Game
// ---------------------------------------------------------------------------
class Game {
    char grid[H][W];
    bool pathMark[H][W];
    int dist[H][W];
    Point parent[H][W];

    Point player, exitPos, keyPos;
    int hp, maxHp, attack, score, moves, level, kills;
    int undoCharges, hintCharges;
    bool running, levelDone, won;
    string message;

    LinkedList<Item> inventory;   // linked list #1
    LinkedList<Enemy> enemies;    // linked list #2
    Stack<Point> history;         // undo stack

    const int DX[4] = {0, 0, -1, 1};
    const int DY[4] = {-1, 1, 0, 0};

    // ---------- helpers ----------
    bool inBounds(int x, int y) const { return x >= 0 && x < W && y >= 0 && y < H; }
    bool isOpen(int x, int y) const { return inBounds(x, y) && grid[y][x] != '#'; }

    EnemyNode* enemyAt(int x, int y) const {
        for (EnemyNode* n = enemies.first(); n; n = n->next)
            if (n->data.pos.x == x && n->data.pos.y == y) return n;
        return nullptr;
    }
    ItemNode* findItem(ItemType t) const {
        for (ItemNode* n = inventory.first(); n; n = n->next)
            if (n->data.type == t) return n;
        return nullptr;
    }
    bool hasKey() const { return findItem(KEY) != nullptr; }
    void clearPath() {
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) pathMark[y][x] = false;
    }

    // ---------- maze generation: iterative DFS using our Stack ----------
    void generateMaze() {
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) grid[y][x] = '#';
        clearPath();

        const int sx[4] = {0, 0, -2, 2};
        const int sy[4] = {-2, 2, 0, 0};
        Stack<Point> st;
        grid[1][1] = '.';
        st.push(Point{1, 1});

        while (!st.empty()) {
            Point cur{0, 0};
            st.peek(cur);
            int options[4];
            int n = 0;
            for (int i = 0; i < 4; i++) {
                int nx = cur.x + sx[i], ny = cur.y + sy[i];
                if (nx >= 1 && nx <= W - 2 && ny >= 1 && ny <= H - 2 && grid[ny][nx] == '#')
                    options[n++] = i;
            }
            if (n == 0) {
                Point tmp{0, 0};
                st.pop(tmp);                       // dead end: backtrack
            } else {
                int i = options[rand() % n];
                grid[cur.y + sy[i] / 2][cur.x + sx[i] / 2] = '.';   // knock down wall
                grid[cur.y + sy[i]][cur.x + sx[i]] = '.';
                st.push(Point{cur.x + sx[i], cur.y + sy[i]});
            }
        }
        // open a few extra walls so the maze has loops (enemies can't just be dodged in one corridor)
        int extra = (W * H) / 25;
        for (int k = 0; k < extra; k++) {
            int x = 1 + rand() % (W - 2);
            int y = 1 + rand() % (H - 2);
            if ((x % 2) + (y % 2) == 1) grid[y][x] = '.';
        }
    }

    // ---------- BFS from a point: fills dist[][] and parent[][] ----------
    void bfs(Point from) {
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) dist[y][x] = -1;
        Queue<Point> q;
        dist[from.y][from.x] = 0;
        parent[from.y][from.x] = Point{-1, -1};
        q.enqueue(from);
        Point cur{0, 0};
        while (q.dequeue(cur)) {
            for (int i = 0; i < 4; i++) {
                int nx = cur.x + DX[i], ny = cur.y + DY[i];
                if (isOpen(nx, ny) && dist[ny][nx] == -1) {
                    dist[ny][nx] = dist[cur.y][cur.x] + 1;
                    parent[ny][nx] = cur;
                    q.enqueue(Point{nx, ny});
                }
            }
        }
    }

    // ---------- level setup ----------
    Point randomFloor(int minDist) const {
        for (int tries = 0; tries < 5000; tries++) {
            int x = rand() % W, y = rand() % H;
            if (grid[y][x] != '.') continue;
            if (enemyAt(x, y)) continue;
            if (abs(x - player.x) + abs(y - player.y) < minDist) continue;
            return Point{x, y};
        }
        return Point{1, 1};
    }
    void placeItems(char symbol, int amount) {
        for (int i = 0; i < amount; i++) {
            Point p = randomFloor(3);
            grid[p.y][p.x] = symbol;
        }
    }
    void startLevel() {
        enemies.clear();
        history.clear();
        generateMaze();
        player = Point{1, 1};

        // Put the exit at the farthest DEAD END (a cell with exactly one open neighbour).
        // A dead end can never be a pass-through cell, so the locked exit can't cut the
        // key off from the player. BFS from the start gives the distances.
        bfs(player);
        exitPos = Point{W - 2, H - 2};
        int best = -1;
        for (int y = 1; y < H - 1; y++) {
            for (int x = 1; x < W - 1; x++) {
                if (grid[y][x] != '.' || (x == 1 && y == 1) || dist[y][x] <= best) continue;
                int open = 0;
                for (int i = 0; i < 4; i++)
                    if (isOpen(x + DX[i], y + DY[i])) open++;
                if (open == 1) { best = dist[y][x]; exitPos = Point{x, y}; }
            }
        }
        grid[exitPos.y][exitPos.x] = 'X';
        keyPos = randomFloor(15);
        grid[keyPos.y][keyPos.x] = 'K';
        placeItems('p', 3);
        placeItems('s', 1);
        placeItems('b', 2);

        int count = 2 + level;
        if (count > 9) count = 9;
        for (int i = 0; i < count; i++) {
            Enemy e;
            e.pos = randomFloor(10);
            e.hp = 15 + 5 * level;
            e.dmg = 4 + level;
            enemies.pushBack(e);
        }
        undoCharges = 3;
        hintCharges = 3;
    }

    // ---------- drawing ----------
    void draw() const {
        clearScreen();
        cout << "=== DUNGEON ESCAPE ===   Level " << level << "/" << MAX_LEVEL
             << "   Score: " << score << "   Moves: " << moves << "\n";
        cout << "HP: " << hp << "/" << maxHp << "   Attack: " << attack
             << "   Undo: " << undoCharges << "   Hints: " << hintCharges
             << "   Enemies: " << enemies.size() << "\n";
        cout << "Inventory:";
        if (inventory.size() == 0) cout << " (empty)";
        int idx = 1;
        for (ItemNode* n = inventory.first(); n; n = n->next, idx++)
            cout << " [" << idx << "]" << itemName(n->data.type);
        cout << "\n\n";

        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {
                char c = grid[y][x];
                if (pathMark[y][x] && c == '.') c = '*';
                if (enemyAt(x, y)) c = 'M';
                if (player.x == x && player.y == y) c = '@';
                cout << c;
            }
            cout << "\n";
        }
        cout << "\n@ you   M monster   K key   X exit(needs key)   p potion   s sword   b bomb   * hint\n";
        cout << "Commands: w/a/s/d move | u undo | h hint | i inventory | q quit\n\n";
        if (!message.empty()) cout << ">> " << message << "\n";
    }

    // ---------- actions ----------
    void pickUp(char c) {
        if (c == 'K') {
            inventory.pushBack(Item{KEY});
            score += 20;
            message += " You found the KEY! The exit can now be opened.";
        } else if (c == 'p') {
            inventory.pushBack(Item{POTION});
            score += 10;
            message += " Picked up a Potion.";
        } else if (c == 's') {
            inventory.pushBack(Item{SWORD});
            score += 10;
            message += " Picked up a Sword.";
        } else if (c == 'b') {
            inventory.pushBack(Item{BOMB});
            score += 10;
            message += " Picked up a Bomb.";
        }
    }

    bool movePlayer(int dx, int dy) {
        message = "";
        int nx = player.x + dx, ny = player.y + dy;
        if (!isOpen(nx, ny)) { message = "A wall blocks the way."; return false; }

        EnemyNode* e = enemyAt(nx, ny);
        if (e) {                                    // bump = attack
            e->data.hp -= attack;
            if (e->data.hp <= 0) {
                enemies.removeNode(e);
                score += 50;
                kills++;
                message = "You slay the monster! +50";
            } else {
                message = "You hit the monster (" + to_string(e->data.hp) + " HP left).";
            }
            return true;
        }

        char c = grid[ny][nx];
        if (c == 'X') {
            if (hasKey()) { levelDone = true; return true; }
            message = "The exit is locked. Find the key (K) first!";
            return false;
        }

        history.push(player);                       // remember where we were
        player = Point{nx, ny};
        moves++;
        if (c != '.') {
            pickUp(c);
            grid[ny][nx] = '.';
        }
        return true;
    }

    bool undoMove() {
        if (undoCharges <= 0) { message = "No undo charges left."; return false; }
        Point prev{0, 0};
        if (!history.peek(prev)) { message = "Nothing to undo."; return false; }
        if (enemyAt(prev.x, prev.y)) { message = "A monster is standing there - can't step back!"; return false; }
        history.pop(prev);
        player = prev;
        undoCharges--;
        moves++;
        message = "You step back. (items you picked up stay picked up)";
        return true;
    }

    bool hint() {
        if (hintCharges <= 0) { message = "No hints left."; return false; }
        Point target = hasKey() ? exitPos : keyPos;
        bfs(player);
        if (dist[target.y][target.x] == -1) { message = "No path found."; return false; }
        Point p = target;
        while (!(p.x == player.x && p.y == player.y) && p.x != -1) {
            pathMark[p.y][p.x] = true;
            p = parent[p.y][p.x];
        }
        hintCharges--;
        message = hasKey() ? "Shortest path to the EXIT marked with *  (BFS)"
                           : "Shortest path to the KEY marked with *  (BFS)";
        return false;   // looking at the map costs no turn
    }

    bool useItem() {
        if (inventory.size() == 0) { message = "Your inventory is empty."; return false; }
        cout << "\nYour items:\n";
        int idx = 1;
        for (ItemNode* n = inventory.first(); n; n = n->next, idx++)
            cout << "  " << idx << ". " << itemName(n->data.type) << "\n";
        cout << "Use which item? (0 = cancel): ";
        string s;
        if (!(cin >> s)) return false;
        int choice = atoi(s.c_str());
        ItemNode* node = inventory.nodeAt(choice - 1);
        if (!node) { message = "Cancelled."; return false; }

        switch (node->data.type) {
            case KEY:
                message = "The key opens the exit automatically - just walk into X.";
                return false;
            case POTION:
                hp += 30;
                if (hp > maxHp) hp = maxHp;
                inventory.removeNode(node);
                message = "You drink the potion and heal 30 HP.";
                return true;
            case SWORD:
                attack += 5;
                inventory.removeNode(node);
                message = "You wield the sword: attack is now " + to_string(attack) + ".";
                return true;
            case BOMB: {
                inventory.removeNode(node);
                int hit = 0, killed = 0;
                EnemyNode* n = enemies.first();
                while (n) {
                    EnemyNode* nxt = n->next;
                    int d = abs(n->data.pos.x - player.x) + abs(n->data.pos.y - player.y);
                    if (d <= 3) {
                        hit++;
                        n->data.hp -= 30;
                        if (n->data.hp <= 0) { enemies.removeNode(n); killed++; score += 50; kills++; }
                    }
                    n = nxt;
                }
                message = "BOOM! " + to_string(hit) + " monster(s) hit, " + to_string(killed) + " destroyed.";
                return true;
            }
        }
        return false;
    }

    // ---------- enemy AI: BFS from the player, enemies walk downhill ----------
    void enemiesTurn() {
        bfs(player);
        for (EnemyNode* n = enemies.first(); n; n = n->next) {
            Enemy& e = n->data;
            int d = dist[e.pos.y][e.pos.x];
            if (d == 1) {
                hp -= e.dmg;
                message += " A monster hits you for " + to_string(e.dmg) + "!";
            } else if (d > 1 && d <= 12) {
                for (int i = 0; i < 4; i++) {
                    int nx = e.pos.x + DX[i], ny = e.pos.y + DY[i];
                    if (isOpen(nx, ny) && dist[ny][nx] == d - 1 && !enemyAt(nx, ny)) {
                        e.pos = Point{nx, ny};
                        break;
                    }
                }
            }
        }
    }

    void removeKey() {
        ItemNode* k = findItem(KEY);
        if (k) inventory.removeNode(k);
    }

    void advanceLevel() {
        levelDone = false;
        score += 100 * level;
        if (level >= MAX_LEVEL) { won = true; running = false; return; }
        int clearedLevel = level;
        level++;
        hp += 20;
        if (hp > maxHp) hp = maxHp;
        removeKey();
        startLevel();
        message = "Level " + to_string(clearedLevel) + " cleared! +" + to_string(100 * clearedLevel) +
                  " points, healed 20 HP. Welcome to level " + to_string(level) + ".";
    }

public:
    Game() : hp(0), maxHp(0), attack(0), score(0), moves(0), level(1), kills(0),
             undoCharges(0), hintCharges(0), running(false), levelDone(false), won(false) {
        player = exitPos = keyPos = Point{0, 0};
    }

    int play() {
        hp = maxHp = 100;
        attack = 10;
        score = moves = kills = 0;
        level = 1;
        running = true;
        levelDone = false;
        won = false;
        inventory.clear();
        startLevel();
        message = "Find the key (K), then reach the exit (X). Walk into monsters to attack them.";

        while (running) {
            draw();
            string cmd;
            cout << "> ";
            if (!(cin >> cmd)) { running = false; break; }
            char c = (char)tolower((unsigned char)cmd[0]);
            clearPath();
            bool used = false;
            switch (c) {
                case 'w': used = movePlayer(0, -1); break;
                case 's': used = movePlayer(0, 1);  break;
                case 'a': used = movePlayer(-1, 0); break;
                case 'd': used = movePlayer(1, 0);  break;
                case 'u': used = undoMove();        break;
                case 'h': used = hint();            break;
                case 'i': used = useItem();         break;
                case 'q': running = false; message = "You gave up."; break;
                default:  message = "Unknown command.";
            }
            if (!running) break;
            if (levelDone) { advanceLevel(); continue; }
            if (used) {
                enemiesTurn();
                if (hp <= 0) running = false;
            }
        }

        draw();
        if (won)          cout << "\n*** YOU ESCAPED THE DUNGEON! ***\n";
        else if (hp <= 0) cout << "\n*** YOU DIED on level " << level << " ***\n";
        else              cout << "\nGame ended.\n";
        cout << "Final score: " << score << "   (monsters slain: " << kills << ", moves: " << moves << ")\n";
        return score;
    }
};

// ---------------------------------------------------------------------------
//  Menu
// ---------------------------------------------------------------------------
void showHelp() {
    clearScreen();
    cout << "=== HOW TO PLAY ===\n\n"
         << "Goal: find the key (K), then walk into the exit (X). Clear " << MAX_LEVEL << " levels to win.\n\n"
         << "  w/a/s/d  move (type the letter, press Enter)\n"
         << "  walk into a monster (M) to attack it; adjacent monsters hit you every turn\n"
         << "  u        undo your last move (3 per level, uses a Stack)\n"
         << "  h        show the shortest path to your next goal (3 per level, uses BFS/Queue)\n"
         << "  i        open the inventory and use an item (Linked List)\n"
         << "  q        quit and save your score\n\n"
         << "Items:  p Potion (+30 HP)   s Sword (+5 attack)   b Bomb (30 dmg to monsters within 3 cells)\n"
         << "Scoring: pickups +10, key +20, kills +50, level clear +100 x level.\n"
         << "Scores are kept in a Binary Search Tree and saved to " << SCORE_FILE << ".\n";
    waitEnter();
}

void showLeaderboard(const ScoreBST& board) {
    clearScreen();
    cout << "=== LEADERBOARD (Top 10) ===\n\n";
    board.show(10);
    waitEnter();
}

int main() {
    srand((unsigned)time(nullptr));
    ScoreBST board;
    board.load(SCORE_FILE);

    while (true) {
        clearScreen();
        cout << "==============================\n"
             << "       DUNGEON ESCAPE\n"
             << "==============================\n"
             << " High score: " << board.highScore() << "\n\n"
             << " 1. Play\n"
             << " 2. Leaderboard\n"
             << " 3. How to play\n"
             << " 4. Exit\n\n"
             << "Choice: ";
        string s;
        if (!(cin >> s)) break;
        int choice = atoi(s.c_str());

        if (choice == 1) {
            Game game;
            int score = game.play();
            cout << "\nEnter your name (one word): ";
            string name;
            if (cin >> name) {
                if (name.size() > 12) name = name.substr(0, 12);
                board.insert(name, score);
                board.save(SCORE_FILE);
                cout << "Score saved!\n";
            }
            waitEnter();
        } else if (choice == 2) {
            showLeaderboard(board);
        } else if (choice == 3) {
            showHelp();
        } else if (choice == 4) {
            cout << "Thanks for playing!\n";
            break;
        }
    }
    return 0;
}
