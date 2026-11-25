// CityMap.cpp - map loader, adjacency matrix and adjacency list.
#include "CityMap.h"
#include "TextUtils.h"
#include <fstream>
#include <cstring>

const int MAX_LINE = 1024;   // longest line we accept
const int MAX_WORDS = 40;    // most words we look at on one line

// True if the file can be opened for reading.
static bool fileExists(const char* path) {
    std::ifstream file(path);
    return (bool)file;
}

// Try the likely locations of the map file in order.
std::string findMapFile(const char* firstChoice) {
    if (firstChoice != 0 && fileExists(firstChoice)) {
        return firstChoice;
    }
    const char* candidates[] = {"data/lahore_map.txt", "../data/lahore_map.txt", "../../data/lahore_map.txt"};
    for (int i = 0; i < 3; i++) {
        if (fileExists(candidates[i])) {
            return candidates[i];
        }
    }
#ifdef LAHORE_MAP_FILE
    if (fileExists(LAHORE_MAP_FILE)) {
        return LAHORE_MAP_FILE;
    }
#endif
    return "";
}

// Empty map, nothing allocated yet.
CityMap::CityMap() {
    matrix = 0;
    adjList = 0;
    n = 0;
    loaded = false;
}

// Release the matrix and the lists.
CityMap::~CityMap() {
    freeMemory();
}

// Delete each matrix row, the row array and the list array.
void CityMap::freeMemory() {
    if (matrix != 0) {
        for (int i = 0; i < n; i++) {
            delete[] matrix[i];
        }
        delete[] matrix;
        matrix = 0;
    }
    delete[] adjList;
    adjList = 0;
    places.clear();
    n = 0;
    loaded = false;
}

// Make a size x size matrix filled with -1 (meaning "not read yet").
void CityMap::allocateMatrix(int size) {
    n = size;
    matrix = new double*[n];
    for (int i = 0; i < n; i++) {
        matrix[i] = new double[n];
        for (int j = 0; j < n; j++) {
            matrix[i][j] = -1.0;
        }
    }
}

// PLACE <name> <category> <lat> <lon>
bool CityMap::readPlaceLine(char* words[], int wordCount, int lineNo, std::ostream& log) {
    if (wordCount != 5) {
        log << "Error on line " << lineNo << ": PLACE needs 4 values (name category lat lon)\n";
        return false;
    }
    if (places.size() >= EXPECTED_PLACES) {
        log << "Error on line " << lineNo << ": more than " << EXPECTED_PLACES << " PLACE lines\n";
        return false;
    }
    Place p;
    p.name = underscoresToSpaces(words[1]);
    p.category = categoryFromText(words[2]);
    if (indexOf(p.name) != -1) {
        log << "Error on line " << lineNo << ": place '" << p.name << "' is listed twice\n";
        return false;
    }
    if (p.category == -1) {
        log << "Error on line " << lineNo << ": unknown category '" << words[2] << "'\n";
        return false;
    }
    if (!parseNumber(words[3], p.lat) || !parseNumber(words[4], p.lon)) {
        log << "Error on line " << lineNo << ": latitude/longitude must be numbers\n";
        return false;
    }
    places.add(p);
    return true;
}

// DIST <from> <20 numbers>. distLineOf[row] remembers the line number of each row.
bool CityMap::readDistLine(char* words[], int wordCount, int lineNo, int distLineOf[], std::ostream& log) {
    if (places.size() != EXPECTED_PLACES) {
        log << "Error on line " << lineNo << ": DIST line found before all "
            << EXPECTED_PLACES << " PLACE lines\n";
        return false;
    }
    std::string from = underscoresToSpaces(words[1]);
    int row = indexOf(from);
    if (row == -1) {
        log << "Error on line " << lineNo << ": unknown place '" << from << "'\n";
        return false;
    }
    if (distLineOf[row] != 0) {
        log << "Error on line " << lineNo << ": second DIST line for '" << from << "'\n";
        return false;
    }
    if (wordCount - 2 != EXPECTED_PLACES) {
        log << "Error on line " << lineNo << ": expected " << EXPECTED_PLACES
            << " distances, found " << (wordCount - 2) << "\n";
        return false;
    }
    for (int col = 0; col < EXPECTED_PLACES; col++) {
        if (!parseNumber(words[col + 2], matrix[row][col])) {
            log << "Error on line " << lineNo << ": '" << words[col + 2] << "' is not a number\n";
            return false;
        }
    }
    distLineOf[row] = lineNo;
    return true;
}

// After reading: every row present, diagonal 0, every other value positive.
bool CityMap::checkTable(const int distLineOf[], std::ostream& log) {
    if (places.size() != EXPECTED_PLACES) {
        log << "Error: found " << places.size() << " PLACE lines, expected " << EXPECTED_PLACES << "\n";
        return false;
    }
    for (int i = 0; i < n; i++) {
        if (distLineOf[i] == 0) {
            log << "Error: no DIST line for '" << places.get(i).name << "'\n";
            return false;
        }
        for (int j = 0; j < n; j++) {
            if (i == j && matrix[i][j] != 0.0) {
                log << "Error on line " << distLineOf[i] << ": distance from a place to itself must be 0\n";
                return false;
            }
            if (i != j && matrix[i][j] <= 0.0) {
                log << "Error on line " << distLineOf[i] << ": distance to '" << places.get(j).name
                    << "' must be positive\n";
                return false;
            }
        }
    }
    return true;
}

// Read the file line by line. Comments (#) and blank lines are skipped.
bool CityMap::loadFromFile(const char* path, std::ostream& log) {
    freeMemory();
    std::ifstream file(path);
    if (!file) {
        log << "Error: cannot open map file '" << path << "'\n";
        return false;
    }
    allocateMatrix(EXPECTED_PLACES);
    int distLineOf[EXPECTED_PLACES] = {0};
    char line[MAX_LINE];
    char* words[MAX_WORDS];
    int lineNo = 0;
    bool ok = true;
    while (ok && file.getline(line, MAX_LINE)) {
        lineNo++;
        int wordCount = splitWords(line, words, MAX_WORDS);
        if (wordCount == 0 || words[0][0] == '#') {
            continue;
        }
        if (strcmp(words[0], "PLACE") == 0) {
            ok = readPlaceLine(words, wordCount, lineNo, log);
        } else if (strcmp(words[0], "DIST") == 0) {
            ok = readDistLine(words, wordCount, lineNo, distLineOf, log);
        } else {
            log << "Error on line " << lineNo << ": unknown line type '" << words[0] << "'\n";
            ok = false;
        }
    }
    if (ok && !file.eof()) {
        log << "Error on line " << (lineNo + 1) << ": line is too long\n";
        ok = false;
    }
    if (ok) {
        ok = checkTable(distLineOf, log);
    }
    if (!ok) {
        freeMemory();
        return false;
    }
    buildAdjacencyList();
    loaded = true;
    log << n << " places, " << directedEdgeCount() << " directed distances loaded\n";
    return true;
}

// For every pair from != to, add Edge{to, km} to the list of `from`.
void CityMap::buildAdjacencyList() {
    adjList = new LinkedList<Edge>[n];
    for (int from = 0; from < n; from++) {
        for (int to = 0; to < n; to++) {
            if (from != to) {
                Edge e;
                e.to = to;
                e.km = matrix[from][to];
                adjList[from].addBack(e);
            }
        }
    }
}

// True after a successful load.
bool CityMap::isLoaded() const {
    return loaded;
}

// Number of places.
int CityMap::placeCount() const {
    return n;
}

// Place stored at row/column id.
const Place& CityMap::place(int id) const {
    return places.get(id);
}

// Display name of place id.
const std::string& CityMap::nameOf(int id) const {
    return places.get(id).name;
}

// Linear search over the place list (ignores case and underscores).
int CityMap::indexOf(const std::string& name) const {
    for (int i = 0; i < places.size(); i++) {
        if (sameName(places.get(i).name, name)) {
            return i;
        }
    }
    return -1;
}

// Linear search for a place whose name CONTAINS the typed text ("zoo" -> Lahore Zoo).
// Returns -1 if no place or more than one place matches.
int CityMap::findPartial(const std::string& text) const {
    std::string part = makeKey(text);
    if (part.empty()) {
        return -1;
    }
    int found = -1;
    for (int i = 0; i < places.size(); i++) {
        std::string key = makeKey(places.get(i).name);
        if (strstr(key.c_str(), part.c_str()) != 0) {
            if (found != -1) {
                return -1;   // ambiguous, e.g. "mosque"
            }
            found = i;
        }
    }
    return found;
}

// Direct driving distance from the table (not necessarily the shortest!).
double CityMap::distance(int from, int to) const {
    return matrix[from][to];
}

// Outgoing edges of place id.
const LinkedList<Edge>& CityMap::neighbours(int id) const {
    return adjList[id];
}

// Count all edges in the adjacency lists.
int CityMap::directedEdgeCount() const {
    int total = 0;
    for (int i = 0; i < n; i++) {
        total += adjList[i].size();
    }
    return total;
}

// n rows of n doubles plus the array of n row pointers.
long CityMap::matrixBytes() const {
    return (long)n * n * sizeof(double) + (long)n * sizeof(double*);
}

// n list headers plus one node per edge.
long CityMap::listBytes() const {
    return (long)n * sizeof(LinkedList<Edge>) + (long)directedEdgeCount() * sizeof(ListNode<Edge>);
}

// Print the table; row = from, column = to (columns numbered by place id).
void CityMap::printMatrix(std::ostream& out) const {
    out.setf(std::ios::fixed);
    out.precision(1);
    out << "Adjacency matrix (row = from, column = to, km). Column numbers = place ids.\n";
    out << "    ";
    for (int j = 0; j < n; j++) {
        out.width(5);
        out << j;
    }
    out << "\n";
    for (int i = 0; i < n; i++) {
        out.width(3);
        out << i << " ";
        for (int j = 0; j < n; j++) {
            out.width(5);
            out << matrix[i][j];
        }
        out << "  " << places.get(i).name << "\n";
    }
}

// Print each place followed by its linked list of (to: km) edges.
void CityMap::printAdjacencyList(std::ostream& out) const {
    out.setf(std::ios::fixed);
    out.precision(1);
    out << "Adjacency list (place -> [to-id: km] -> ...)\n";
    for (int i = 0; i < n; i++) {
        out.width(2);
        out << i << " " << places.get(i).name << ":";
        for (ListNode<Edge>* node = adjList[i].first(); node != 0; node = node->next) {
            out << " -> " << node->data.to << ":" << node->data.km;
        }
        out << "\n";
    }
}

// Explain the memory cost of both representations.
void CityMap::printMemoryComparison(std::ostream& out) const {
    int edges = directedEdgeCount();
    int possible = n * (n - 1);
    out << "Memory comparison for " << n << " places and " << edges << " directed edges"
        << " (" << possible << " possible, density " << (100 * edges / possible) << "%):\n";
    out << "  Adjacency matrix: " << matrixBytes() << " bytes  (" << n << " x " << n
        << " doubles of " << sizeof(double) << " bytes + row pointers)\n";
    out << "  Adjacency list:   " << listBytes() << " bytes  (" << edges << " nodes of "
        << sizeof(ListNode<Edge>) << " bytes + " << n << " list headers)\n";
    out << "  The graph is complete (dense), so the matrix is smaller and gives O(1) lookup.\n";
}

// Average of |A->B - B->A| / (the longer of the two) over all unordered pairs, in percent.
void CityMap::asymmetryStats(double& averagePercent, int& pairsOver50) const {
    double sum = 0.0;
    int pairs = 0;
    pairsOver50 = 0;
    for (int a = 0; a < n; a++) {
        for (int b = a + 1; b < n; b++) {
            double ab = matrix[a][b];
            double ba = matrix[b][a];
            double diff = ab > ba ? ab - ba : ba - ab;
            double longer = ab > ba ? ab : ba;
            double percent = 100.0 * diff / longer;
            sum += percent;
            pairs++;
            if (percent > 50.0) {
                pairsOver50++;
            }
        }
    }
    averagePercent = pairs > 0 ? sum / pairs : 0.0;
}
