#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include <climits>
#include <cstring>
#include <chrono>

using namespace std;

// Game constants
const int NUM_HOLES = 16;
const int INITIAL_RED = 2;
const int INITIAL_BLUE = 2;
const int INITIAL_TRANSPARENT = 2;
const int TOTAL_SEEDS = 96;
const int WIN_THRESHOLD = 49;
const int MIN_SEEDS_TO_CONTINUE = 10;
const int MAX_MOVES = 400;
const int MAX_DEPTH = 8;

// Seed colors
enum Color { RED = 0, BLUE = 1, TRANSPARENT = 2 };

// Game state structure
struct Hole {
    int red;
    int blue;
    int transparent;
    
    int total() const { return red + blue + transparent; }
};

struct GameState {
    Hole holes[NUM_HOLES + 1]; // 1-indexed
    int scoreOdd;  // Player 1 (odd holes)
    int scoreEven; // Player 2 (even holes)
    int moveCount;
    
    GameState() {
        for (int i = 1; i <= NUM_HOLES; i++) {
            holes[i].red = INITIAL_RED;
            holes[i].blue = INITIAL_BLUE;
            holes[i].transparent = INITIAL_TRANSPARENT;
        }
        scoreOdd = 0;
        scoreEven = 0;
        moveCount = 0;
    }
    
    int totalSeedsOnBoard() const {
        int total = 0;
        for (int i = 1; i <= NUM_HOLES; i++) {
            total += holes[i].total();
        }
        return total;
    }
    
    bool isOddHole(int h) const { return h % 2 == 1; }
    bool isEvenHole(int h) const { return h % 2 == 0; }
    
    bool isGameOver() const {
        return scoreOdd >= WIN_THRESHOLD || 
               scoreEven >= WIN_THRESHOLD || 
               totalSeedsOnBoard() < MIN_SEEDS_TO_CONTINUE ||
               moveCount >= MAX_MOVES;
    }
};

// Move structure
struct Move {
    int hole;
    char color; // 'R', 'B', 'T'
    char transparentAs; // 'R' or 'B' (only used if color == 'T')
    
    string toString() const {
        if (color == 'T') {
            return to_string(hole) + "T" + transparentAs;
        }
        return to_string(hole) + color;
    }
};

class PowerBot {
private:
    GameState state;
    bool isOddPlayer; // true if we are player 1 (odd holes)
    chrono::steady_clock::time_point startTime;
    int timeLimit; // milliseconds
    
public:
    PowerBot() : isOddPlayer(true), timeLimit(1800) {}
    
    // Get next hole in clockwise direction
    int nextHole(int h) const {
        return (h % NUM_HOLES) + 1;
    }
    
    // Check if hole belongs to opponent
    bool isOpponentHole(int h, bool playerIsOdd) const {
        return playerIsOdd ? (h % 2 == 0) : (h % 2 == 1);
    }
    
    // Check if hole belongs to current player
    bool isMyHole(int h, bool playerIsOdd) const {
        return playerIsOdd ? (h % 2 == 1) : (h % 2 == 0);
    }
    
    // Generate all valid moves for a player
    vector<Move> generateMoves(const GameState& gs, bool playerIsOdd) {
        vector<Move> moves;
        
        for (int h = 1; h <= NUM_HOLES; h++) {
            if (!isMyHole(h, playerIsOdd)) continue;
            
            // Red moves - only if there are red seeds
            if (gs.holes[h].red > 0) {
                moves.push_back({h, 'R', ' '});
            }
            
            // Blue moves - only if there are blue seeds
            if (gs.holes[h].blue > 0) {
                moves.push_back({h, 'B', ' '});
            }
            
            // Transparent moves (as red or blue) - only if there are transparent seeds
            // When playing T, we also need either red or blue seeds to play with
            if (gs.holes[h].transparent > 0) {
                // TR: transparent + red (need transparent, red is optional but preferred)
                if (gs.holes[h].red > 0 || gs.holes[h].transparent > 0) {
                    moves.push_back({h, 'T', 'R'});
                }
                // TB: transparent + blue (need transparent, blue is optional but preferred)
                if (gs.holes[h].blue > 0 || gs.holes[h].transparent > 0) {
                    moves.push_back({h, 'T', 'B'});
                }
            }
        }
        
        return moves;
    }
    
    // Apply a move and return the new game state
    GameState applyMove(const GameState& gs, const Move& move, bool playerIsOdd) {
        GameState newState = gs;
        newState.moveCount++;
        
        int startHole = move.hole;
        vector<int> seedsToSow;
        
        // Determine which seeds to sow
        bool sowAsRed = false;
        
        if (move.color == 'R') {
            sowAsRed = true;
            // Only red seeds (NOT transparent)
            for (int i = 0; i < newState.holes[startHole].red; i++) {
                seedsToSow.push_back(RED);
            }
            newState.holes[startHole].red = 0;
        } else if (move.color == 'B') {
            sowAsRed = false;
            // Only blue seeds (NOT transparent)
            for (int i = 0; i < newState.holes[startHole].blue; i++) {
                seedsToSow.push_back(BLUE);
            }
            newState.holes[startHole].blue = 0;
        } else { // Transparent - play transparent + the designated color
            sowAsRed = (move.transparentAs == 'R');
            // Transparent seeds are distributed FIRST
            for (int i = 0; i < newState.holes[startHole].transparent; i++) {
                seedsToSow.push_back(TRANSPARENT);
            }
            newState.holes[startHole].transparent = 0;
            
            if (sowAsRed) {
                // Then red seeds
                for (int i = 0; i < newState.holes[startHole].red; i++) {
                    seedsToSow.push_back(RED);
                }
                newState.holes[startHole].red = 0;
            } else {
                // Then blue seeds
                for (int i = 0; i < newState.holes[startHole].blue; i++) {
                    seedsToSow.push_back(BLUE);
                }
                newState.holes[startHole].blue = 0;
            }
        }
        
        if (seedsToSow.empty()) return newState;
        
        // Sow seeds
        int currentHole = startHole;
        int lastSownHole = startHole;
        
        for (int seedColor : seedsToSow) {
            // Advance to next hole - matching Arbitre_test.java's nextHole function
            if (!sowAsRed) {
                // Blue sowing: only sow in opponent holes
                do {
                    currentHole = (currentHole % NUM_HOLES) + 1;
                } while (isMyHole(currentHole, playerIsOdd));
            } else {
                // Red sowing: sow in all holes (including starting hole on wrap-around)
                // Note: Arbitre_test.java doesn't skip starting hole for red
                currentHole = (currentHole % NUM_HOLES) + 1;
            }
            
            // Place seed
            if (seedColor == RED) {
                newState.holes[currentHole].red++;
            } else if (seedColor == BLUE) {
                newState.holes[currentHole].blue++;
            } else {
                newState.holes[currentHole].transparent++;
            }
            
            lastSownHole = currentHole;
        }
        
        // Capture phase - start from last sown hole and go backwards
        int captureHole = lastSownHole;
        int captured = 0;
        
        while (true) {
            int total = newState.holes[captureHole].total();
            if (total == 2 || total == 3) {
                captured += total;
                newState.holes[captureHole].red = 0;
                newState.holes[captureHole].blue = 0;
                newState.holes[captureHole].transparent = 0;
                
                // Go to previous hole (counter-clockwise)
                captureHole = captureHole - 1;
                if (captureHole < 1) captureHole = NUM_HOLES;
            } else {
                break;
            }
        }
        
        // Add captured seeds to player's score
        if (playerIsOdd) {
            newState.scoreOdd += captured;
        } else {
            newState.scoreEven += captured;
        }
        
        // Check for starvation - if opponent has no seeds, current player takes all
        bool opponentHasSeeds = false;
        for (int h = 1; h <= NUM_HOLES; h++) {
            if (isOpponentHole(h, playerIsOdd) && newState.holes[h].total() > 0) {
                opponentHasSeeds = true;
                break;
            }
        }
        
        if (!opponentHasSeeds) {
            // Take all remaining seeds
            for (int h = 1; h <= NUM_HOLES; h++) {
                if (newState.holes[h].total() > 0) {
                    int total = newState.holes[h].total();
                    newState.holes[h].red = 0;
                    newState.holes[h].blue = 0;
                    newState.holes[h].transparent = 0;
                    if (playerIsOdd) {
                        newState.scoreOdd += total;
                    } else {
                        newState.scoreEven += total;
                    }
                }
            }
        }
        
        return newState;
    }
    
    // Evaluation function
    int evaluate(const GameState& gs, bool maximizingOdd) {
        int scoreDiff = gs.scoreOdd - gs.scoreEven;
        
        // Seed control on board
        int oddSeeds = 0, evenSeeds = 0;
        int oddHolesWithSeeds = 0, evenHolesWithSeeds = 0;
        
        for (int h = 1; h <= NUM_HOLES; h++) {
            int total = gs.holes[h].total();
            if (h % 2 == 1) {
                oddSeeds += total;
                if (total > 0) oddHolesWithSeeds++;
            } else {
                evenSeeds += total;
                if (total > 0) evenHolesWithSeeds++;
            }
        }
        
        // Mobility bonus
        int mobilityOdd = 0, mobilityEven = 0;
        for (int h = 1; h <= NUM_HOLES; h++) {
            if (h % 2 == 1) {
                if (gs.holes[h].red > 0) mobilityOdd++;
                if (gs.holes[h].blue > 0) mobilityOdd++;
                if (gs.holes[h].transparent > 0) mobilityOdd++;
            } else {
                if (gs.holes[h].red > 0) mobilityEven++;
                if (gs.holes[h].blue > 0) mobilityEven++;
                if (gs.holes[h].transparent > 0) mobilityEven++;
            }
        }
        
        // Capture potential - holes with 1 or 2 seeds are vulnerable
        int captureOdd = 0, captureEven = 0;
        for (int h = 1; h <= NUM_HOLES; h++) {
            int total = gs.holes[h].total();
            if (total == 1 || total == 2) {
                if (h % 2 == 0) captureOdd += 3 - total; // Odd can capture from even
                else captureEven += 3 - total;
            }
        }
        
        int eval = scoreDiff * 100 + 
                   (oddSeeds - evenSeeds) * 5 + 
                   (mobilityOdd - mobilityEven) * 10 +
                   (captureOdd - captureEven) * 15;
        
        // Winning/losing bonus
        if (gs.scoreOdd >= WIN_THRESHOLD) eval += 10000;
        if (gs.scoreEven >= WIN_THRESHOLD) eval -= 10000;
        
        return maximizingOdd ? eval : -eval;
    }
    
    // Check if time is running out
    bool isTimeOut() {
        auto now = chrono::steady_clock::now();
        auto elapsed = chrono::duration_cast<chrono::milliseconds>(now - startTime).count();
        return elapsed > timeLimit;
    }
    
    // Minimax with alpha-beta pruning
    int minimax(GameState& gs, int depth, int alpha, int beta, bool maximizing, bool playerIsOdd) {
        if (depth == 0 || gs.isGameOver() || isTimeOut()) {
            return evaluate(gs, isOddPlayer);
        }
        
        vector<Move> moves = generateMoves(gs, playerIsOdd);
        
        if (moves.empty()) {
            return evaluate(gs, isOddPlayer);
        }
        
        if (maximizing) {
            int maxEval = INT_MIN;
            for (const Move& move : moves) {
                GameState newState = applyMove(gs, move, playerIsOdd);
                int eval = minimax(newState, depth - 1, alpha, beta, false, !playerIsOdd);
                maxEval = max(maxEval, eval);
                alpha = max(alpha, eval);
                if (beta <= alpha) break;
            }
            return maxEval;
        } else {
            int minEval = INT_MAX;
            for (const Move& move : moves) {
                GameState newState = applyMove(gs, move, playerIsOdd);
                int eval = minimax(newState, depth - 1, alpha, beta, true, !playerIsOdd);
                minEval = min(minEval, eval);
                beta = min(beta, eval);
                if (beta <= alpha) break;
            }
            return minEval;
        }
    }
    
    // Find best move using iterative deepening
    Move findBestMove() {
        startTime = chrono::steady_clock::now();
        
        vector<Move> moves = generateMoves(state, isOddPlayer);
        
        if (moves.empty()) {
            return {0, ' ', ' '};
        }
        
        Move bestMove = moves[0];
        int bestScore = INT_MIN;
        
        // Iterative deepening
        for (int depth = 1; depth <= MAX_DEPTH && !isTimeOut(); depth++) {
            Move currentBest = moves[0];
            int currentBestScore = INT_MIN;
            
            for (const Move& move : moves) {
                if (isTimeOut()) break;
                
                GameState newState = applyMove(state, move, isOddPlayer);
                int score = minimax(newState, depth - 1, INT_MIN, INT_MAX, false, !isOddPlayer);
                
                if (score > currentBestScore) {
                    currentBestScore = score;
                    currentBest = move;
                }
            }
            
            if (!isTimeOut()) {
                bestMove = currentBest;
                bestScore = currentBestScore;
            }
        }
        
        return bestMove;
    }
    
    // Parse opponent's move and update state
    void parseAndApplyOpponentMove(const string& moveStr) {
        if (moveStr.empty() || moveStr == "START") return;
        
        // Parse move format: "NR", "NB", "NTR", "NTB"
        int hole = 0;
        char color = ' ';
        char transAs = ' ';
        
        size_t i = 0;
        while (i < moveStr.length() && isdigit(moveStr[i])) {
            hole = hole * 10 + (moveStr[i] - '0');
            i++;
        }
        
        if (i < moveStr.length()) {
            color = moveStr[i];
            i++;
        }
        
        if (color == 'T' && i < moveStr.length()) {
            transAs = moveStr[i];
        }
        
        if (hole >= 1 && hole <= NUM_HOLES) {
            Move opponentMove = {hole, color, transAs};
            state = applyMove(state, opponentMove, !isOddPlayer);
        }
    }
    
    void setPlayer(int playerNum) {
        isOddPlayer = (playerNum == 1);
    }
    
    void run() {
        string line;
        
        while (getline(cin, line)) {
            if (line == "END") {
                break;
            }
            
            if (line == "START") {
                // Game starting, we play first move
            } else {
                // Parse and apply opponent's move
                parseAndApplyOpponentMove(line);
            }
            
            // Check if game is over
            if (state.isGameOver()) {
                int myScore = isOddPlayer ? state.scoreOdd : state.scoreEven;
                int oppScore = isOddPlayer ? state.scoreEven : state.scoreOdd;
                
                if (myScore > oppScore) {
                    cout << "RESULT WIN " << myScore << "-" << oppScore << endl;
                } else if (myScore < oppScore) {
                    cout << "RESULT LOSS " << myScore << "-" << oppScore << endl;
                } else {
                    cout << "RESULT DRAW " << myScore << "-" << oppScore << endl;
                }
                cout.flush();
                break;
            }
            
            // Find and play best move
            Move bestMove = findBestMove();
            
            if (bestMove.hole == 0) {
                // No valid moves, game should be over
                int myScore = isOddPlayer ? state.scoreOdd : state.scoreEven;
                int oppScore = isOddPlayer ? state.scoreEven : state.scoreOdd;
                cout << "RESULT " << myScore << "-" << oppScore << endl;
                cout.flush();
                break;
            }
            
            // Apply our move
            state = applyMove(state, bestMove, isOddPlayer);
            
            // Output move
            cout << bestMove.toString() << endl;
            cout.flush();
            
            // Check if game is over after our move
            if (state.isGameOver()) {
                // Let opponent respond or wait for END
            }
        }
    }
};

int main(int argc, char* argv[]) {
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int playerNum = 1; // Default to player 1
    
    if (argc >= 2) {
        string arg = argv[1];
        // Accept both formats: "1"/"2" or "JoueurA"/"JoueurB"
        if (arg == "1" || arg == "JoueurA" || arg == "joueurA" || arg == "A" || arg == "a") {
            playerNum = 1;
        } else if (arg == "2" || arg == "JoueurB" || arg == "joueurB" || arg == "B" || arg == "b") {
            playerNum = 2;
        } else {
            // Try to parse as number
            playerNum = atoi(argv[1]);
            if (playerNum != 1 && playerNum != 2) playerNum = 1;
        }
    }
    
    PowerBot bot;
    bot.setPlayer(playerNum);
    bot.run();
    
    return 0;
}
