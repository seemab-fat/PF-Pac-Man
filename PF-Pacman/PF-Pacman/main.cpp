#include <SFML/Graphics.hpp>
#include <string>
#include <fstream>
#include <iostream>
#include <cstdlib>
#include <ctime>
using namespace std;

//Using Global Variables, yay!
//Constants (Feature 10: no magic numbers)
const int Rows = 21;
const int Cols = 19;
const float Tiles = static_cast<float>(30);
const float heightHUD = static_cast<float>(50);

const int stopDir = 0, upDir = 1, downDir = 2, leftDir = 3, rightDir = 4;
const int playerSpeed = 8;
const int ghostSpeed = 10;
const int bGhostSpeed = 16;
const int blueFrames = 300; // 5 seconds at 60 FPS

// Maze and game state variables
char maze[Rows][Cols];
int pellets = 0;
int score = 0;
int lives = 3;

//2D array mechanics
int playerRow = 0, playerCol = 0;
int playerStartRow = 0, playerStartCol = 0;
int playerDir = stopDir;
int desiredDir = stopDir;
int playerMoveTimer = 0;

int ghostRow[4], ghostCol[4];
int ghostStartRow[4], ghostStartCol[4];
int ghostDir[4] = { stopDir, stopDir, stopDir, stopDir };
int ghostMoveTimer = 0;
int blueTimer = 0;

// Function prototypes
bool loadMaze(const std::string& filename);
bool canMove(int r, int c, int dir);
void getNextCell(int r, int c, int dir, int& nextR, int& nextC);
int getOppositeDir(int dir);
void resetPositions();
void handleInput(sf::RenderWindow& window);
void updateGame();
void movePlayer();
void moveGhosts();
void checkCollisions(int prevPlayerR, int prevPlayerC, int prevGhostR[4], int prevGhostC[4]);
void drawGame(sf::RenderWindow& window);
void drawMaze(sf::RenderWindow& window);
void drawPlayer(sf::RenderWindow& window);
void drawGhosts(sf::RenderWindow& window);

int main() {
    srand(static_cast<unsigned int>(time(0)));

    // Feature 2: If Maze doesn't load
    if (!loadMaze("maze.txt")) {
        cout << "Error: Could not open maze.txt!\n";
        system("pause");
        return 1;
    }

    //Feature 1: Game Window and Game Loop
    sf::RenderWindow window(sf::VideoMode({ 570, 680 }), "Pac-Man");
    window.setFramerateLimit(60);

    while (window.isOpen()) {
        handleInput(window);
        updateGame();
        drawGame(window);
    }

    return 0;
}

bool loadMaze(const std::string& filename) {
    ifstream file(filename);
    if (!file.is_open()) 
        return false;

    int fileRows, fileCols;
    file >> fileRows >> fileCols;

    pellets = 0;
    int gIndex = 0;

    for (int r = 0; r < Rows; r++) {
        for (int c = 0; c < Cols; c++) {
            file >> maze[r][c];

            //counting the pellets
            if (maze[r][c] == '.' || maze[r][c] == 'o') {
                pellets++;
            }
            else if (maze[r][c] == 'P') {
                playerStartRow = r;
                playerRow = r;
                playerStartCol = c;
                playerCol = c;
                maze[r][c] = '-';
            }
            else if (maze[r][c] == 'G' && gIndex < 4) {
                ghostStartRow[gIndex] = r;
                ghostRow[gIndex] = r;
                ghostStartCol[gIndex] = c;
                ghostCol[gIndex] = c;
                ghostDir[gIndex] = stopDir;
                maze[r][c] = '-';
                gIndex++;
            }
        }
    }
    file.close();
    return true;
}

void getNextCell(int r, int c, int dir, int& nextR, int& nextC) {
    nextR = r;
    nextC = c;
    if (dir == upDir) 
        nextR--;
    else if (dir == downDir) 
        nextR++;
    else if (dir == leftDir) 
        nextC--;
    else if (dir == rightDir) 
        nextC++;
}

bool canMove(int r, int c, int dir) {
    if (dir == stopDir) 
        return false;
    int nextR, nextC;
    getNextCell(r, c, dir, nextR, nextC);

    if (nextR < 0 || nextR >= Rows || nextC < 0 || nextC >= Cols) 
        return false;
    return maze[nextR][nextC] != '#';
}

int getOppositeDir(int dir) {
    if (dir == upDir) 
        return downDir;
    if (dir == downDir) 
        return upDir;
    if (dir == leftDir) 
        return rightDir;
    if (dir == rightDir) 
        return leftDir;
    return stopDir;
}

void resetPositions() {
    playerRow = playerStartRow;
    playerCol = playerStartCol;
    playerDir = stopDir;
    desiredDir = stopDir;
    blueTimer = 0;

    for (int i = 0; i < 4; i++) {
        ghostRow[i] = ghostStartRow[i];
        ghostCol[i] = ghostStartCol[i];
        ghostDir[i] = stopDir;
    }
}

void handleInput(sf::RenderWindow& window) {
    auto event = window.pollEvent();
    while (event)               
    {
        if (event->is<sf::Event::Closed>()) {
            window.close();

        } // Feature 3: Player Movement Controls (WASD and Arrow Keys) -- Referred to git
        else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Up || key->code == sf::Keyboard::Key::W)
                desiredDir = upDir;
            else if (key->code == sf::Keyboard::Key::Down || key->code == sf::Keyboard::Key::S)
                desiredDir = downDir;
            else if (key->code == sf::Keyboard::Key::Left || key->code == sf::Keyboard::Key::A)
                desiredDir = leftDir;
            else if (key->code == sf::Keyboard::Key::Right || key->code == sf::Keyboard::Key::D)
                desiredDir = rightDir;
        }

        event = window.pollEvent();
    }
}

void movePlayer() {
    playerMoveTimer++;
    if (playerMoveTimer < playerSpeed) 
        return;
    playerMoveTimer = 0;

    if (canMove(playerRow, playerCol, desiredDir)) {
        playerDir = desiredDir;
    }

    if (canMove(playerRow, playerCol, playerDir)) {
        getNextCell(playerRow, playerCol, playerDir, playerRow, playerCol);

        if (maze[playerRow][playerCol] == '.') {
            maze[playerRow][playerCol] = '-';
            score += 10;
            pellets--;
        }
        else if (maze[playerRow][playerCol] == 'o') {
            maze[playerRow][playerCol] = '-';
            score += 50;
            pellets--;
            blueTimer = blueFrames;
        }
    }
    else {
        playerDir = stopDir;
    }
}

void moveGhosts() {
    int speedLimit;
    if (blueTimer > 0) {
        speedLimit = bGhostSpeed;
    } else {
        speedLimit = ghostSpeed;
    }
    ghostMoveTimer++;
    if (ghostMoveTimer < speedLimit) return;
    ghostMoveTimer = 0;

    // Tie-break priority by rubric: UP, LEFT, DOWN, RIGHT
    const int priorityDirs[4] = { upDir, leftDir, downDir, rightDir };

    for (int i = 0; i < 4; i++) {
        int validDirs[4];
        int validCount = 0;
        int oppDir = getOppositeDir(ghostDir[i]);

        // Collect all open directions excluding reverse
        for (int d = 0; d < 4; d++) {
            int dir = priorityDirs[d];
            if (dir != oppDir && canMove(ghostRow[i], ghostCol[i], dir)) {
                validDirs[validCount++] = dir;
            }
        }

        // Dead-end fallback: allow turning back only if no other move exists
        if (validCount == 0 && canMove(ghostRow[i], ghostCol[i], oppDir)) {
            validDirs[validCount++] = oppDir;
        }

        if (validCount > 0) {
            int chosenDir = validDirs[0];

            // Chasers (ghosts 0 and 2) when NOT blue minimize Manhattan distance
            if (blueTimer == 0 && (i == 0 || i == 2)) {
                int bestDist = 999999;
                for (int k = 0; k < validCount; k++) {
                    int nr, nc;
                    getNextCell(ghostRow[i], ghostCol[i], validDirs[k], nr, nc);
                    int dist = std::abs(nr - playerRow) + std::abs(nc - playerCol);
                    if (dist < bestDist) { // Strict '<' preserves UP, LEFT, DOWN, RIGHT tie order
                        bestDist = dist;
                        chosenDir = validDirs[k];
                    }
                }
            }
            else {
                // Wanderers (ghosts 1 and 3) or any blue ghost pick randomly
                chosenDir = validDirs[rand() % validCount];
            }

            ghostDir[i] = chosenDir;
            getNextCell(ghostRow[i], ghostCol[i], ghostDir[i], ghostRow[i], ghostCol[i]);
        }
    }
}

void checkCollisions(int prevPlayerR, int prevPlayerC, int prevGhostR[4], int prevGhostC[4]) {
    for (int i = 0; i < 4; i++) {
        bool sameCell = (playerRow == ghostRow[i] && playerCol == ghostCol[i]);
        bool swappedCells = (playerRow == prevGhostR[i] && playerCol == prevGhostC[i] &&
            ghostRow[i] == prevPlayerR && ghostCol[i] == prevPlayerC);

        if (sameCell || swappedCells) {
            if (blueTimer > 0) {
                // Eat blue ghost
                score += 200;
                ghostRow[i] = ghostStartRow[i];
                ghostCol[i] = ghostStartCol[i];
                ghostDir[i] = stopDir;
            }
            else {
                // Caught by normal ghost
                lives--;
                resetPositions();
                return;
            }
        }
    }
}

void updateGame() {
    if (blueTimer > 0) 
        blueTimer--;

    // Record previous positions to catch cell-swap collisions
    int prevPlayerR = playerRow, prevPlayerC = playerCol;
    int prevGhostR[4], prevGhostC[4];
    for (int i = 0; i < 4; i++) {
        prevGhostR[i] = ghostRow[i];
        prevGhostC[i] = ghostCol[i];
    }

    movePlayer();
    moveGhosts();
    checkCollisions(prevPlayerR, prevPlayerC, prevGhostR, prevGhostC);
}

void drawMaze(sf::RenderWindow& window) {
    sf::RectangleShape wallBlock({ Tiles - static_cast<float>(2), Tiles - static_cast<float>(2) });
    wallBlock.setFillColor(sf::Color(20, 35, 110));
    wallBlock.setOutlineThickness(static_cast<float>(1.5));
    wallBlock.setOutlineColor(sf::Color(55, 110, 255));

    sf::CircleShape pellet(static_cast<float>(3.5));
    pellet.setFillColor(sf::Color(255, 240, 200));

    sf::CircleShape powerPellet(static_cast<float>(8));
    powerPellet.setFillColor(sf::Color(255, 240, 200));

    for (int r = 0; r < Rows; r++) {
        for (int c = 0; c < Cols; c++) {
            float x = c * Tiles;
            float y = r * Tiles + heightHUD;

            if (maze[r][c] == '#') {
                wallBlock.setPosition({ x + static_cast<float>(1), y + static_cast<float>(1) });
                window.draw(wallBlock);
            }
            else if (maze[r][c] == '.') {
                pellet.setPosition({ x + Tiles / static_cast<float>(2) - static_cast<float>(3.5), y + Tiles / static_cast<float>(2) - static_cast<float>(3.5) });
                window.draw(pellet);
            }
            else if (maze[r][c] == 'o') {
                powerPellet.setPosition({ x + Tiles / static_cast<float>(2) - static_cast<float>(8), y + Tiles / static_cast<float>(2) - static_cast<float>(8) });
                window.draw(powerPellet);
            }
        }
    }
}

void drawPlayer(sf::RenderWindow& window) {
    sf::CircleShape pacman(static_cast<float>(12));
    pacman.setFillColor(sf::Color(255, 220, 40));
    pacman.setPosition({ playerCol * Tiles + (Tiles / static_cast<float>(2) - static_cast<float>(12)),
                        playerRow * Tiles + heightHUD + (Tiles / static_cast<float>(2) - static_cast<float>(12)) });
    window.draw(pacman);
}

void drawGhosts(sf::RenderWindow& window) {
    const sf::Color ghostColors[4] = {
        sf::Color(255, 65, 85),   // Ghost 0: Red (Chaser)
        sf::Color(255, 140, 210), // Ghost 1: Pink (Wanderer)
        sf::Color(60, 220, 240),  // Ghost 2: Cyan (Chaser)
        sf::Color(255, 165, 45)   // Ghost 3: Orange (Wanderer)
    };

    sf::RectangleShape ghostBody({ static_cast<float>(22), static_cast<float>(22) });

    for (int i = 0; i < 4; i++) {
        if (blueTimer > 0) {
            ghostBody.setFillColor(sf::Color(40, 100, 255));
        }
        else {
            ghostBody.setFillColor(ghostColors[i]);
        }

        ghostBody.setPosition({ ghostCol[i] * Tiles + (Tiles / static_cast<float>(2) - static_cast<float>(11)),

                               ghostRow[i] * Tiles + heightHUD + (Tiles / static_cast<float>(2) - static_cast<float>(11)) });
        window.draw(ghostBody);
    }
}

void drawGame(sf::RenderWindow& window) {
    window.clear(sf::Color(15, 20, 45));
    drawMaze(window);
    drawPlayer(window);
    drawGhosts(window);
    window.display();
}//graphics need to be evaluated still - make it dnd themed hehe
