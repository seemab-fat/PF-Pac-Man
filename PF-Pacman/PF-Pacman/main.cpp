#include <SFML/Graphics.hpp>
#include <fstream>
#include <iostream>
#include <optional>//check headers
#include <cstdlib>
#include <ctime>
#include <cmath>

// Constants (Feature 10: no magic numbers)
const int ROWS = 21;
const int COLS = 19;
const float TILE = 30.f;
const float HUD_HEIGHT = 50.f;

const int DIR_STOP = 0, DIR_UP = 1, DIR_DOWN = 2, DIR_LEFT = 3, DIR_RIGHT = 4;
const int PLAYER_SPEED_FRAMES = 8;
const int GHOST_SPEED_FRAMES = 10;
const int BLUE_GHOST_SPEED_FRAMES = 16;
const int BLUE_DURATION_FRAMES = 300; // 5 seconds at 60 FPS, needs to evaluate

// Maze and game state variables
char maze[ROWS][COLS];
int totalPellets = 0;
int score = 0;
int lives = 3;

//2D array mechanics
int playerRow = 0, playerCol = 0;
int playerStartRow = 0, playerStartCol = 0;
int playerDir = DIR_STOP;
int desiredDir = DIR_STOP;
int playerMoveTimer = 0;

int ghostRow[4], ghostCol[4];
int ghostStartRow[4], ghostStartCol[4];
int ghostDir[4] = { DIR_STOP, DIR_STOP, DIR_STOP, DIR_STOP };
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

    if (!loadMaze("maze.txt")) {
        std::cout << "Error: Could not open maze.txt!\n";
        system("pause");
        return 1;
    }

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
    std::ifstream file(filename);
    if (!file.is_open()) return false;

    int fileRows, fileCols;
    file >> fileRows >> fileCols;

    totalPellets = 0;
    int ghostIndex = 0;

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            file >> maze[r][c];

            if (maze[r][c] == '.' || maze[r][c] == 'o') {
                totalPellets++;
            }
            else if (maze[r][c] == 'P') {
                playerStartRow = playerRow = r;
                playerStartCol = playerCol = c;
                maze[r][c] = '-';
            }
            else if (maze[r][c] == 'G' && ghostIndex < 4) {
                ghostStartRow[ghostIndex] = ghostRow[ghostIndex] = r;
                ghostStartCol[ghostIndex] = ghostCol[ghostIndex] = c;
                ghostDir[ghostIndex] = DIR_STOP;
                maze[r][c] = '-';
                ghostIndex++;
            }
        }
    }
    file.close();
    return true;
}

void getNextCell(int r, int c, int dir, int& nextR, int& nextC) {
    nextR = r;
    nextC = c;
    if (dir == DIR_UP) nextR--;
    else if (dir == DIR_DOWN) nextR++;
    else if (dir == DIR_LEFT) nextC--;
    else if (dir == DIR_RIGHT) nextC++;
}
//???
bool canMove(int r, int c, int dir) {
    if (dir == DIR_STOP) return false;
    int nextR, nextC;
    getNextCell(r, c, dir, nextR, nextC);

    if (nextR < 0 || nextR >= ROWS || nextC < 0 || nextC >= COLS) return false;
    return maze[nextR][nextC] != '#';
}

int getOppositeDir(int dir) {
    if (dir == DIR_UP) return DIR_DOWN;
    if (dir == DIR_DOWN) return DIR_UP;
    if (dir == DIR_LEFT) return DIR_RIGHT;
    if (dir == DIR_RIGHT) return DIR_LEFT;
    return DIR_STOP;
}

void resetPositions() {
    playerRow = playerStartRow;
    playerCol = playerStartCol;
    playerDir = DIR_STOP;
    desiredDir = DIR_STOP;
    blueTimer = 0;

    for (int i = 0; i < 4; i++) {
        ghostRow[i] = ghostStartRow[i];
        ghostCol[i] = ghostStartCol[i];
        ghostDir[i] = DIR_STOP;
    }
}

void handleInput(sf::RenderWindow& window) {
    while (const std::optional event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
        }
        else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::Up || key->code == sf::Keyboard::Key::W)
                desiredDir = DIR_UP;
            else if (key->code == sf::Keyboard::Key::Down || key->code == sf::Keyboard::Key::S)
                desiredDir = DIR_DOWN;
            else if (key->code == sf::Keyboard::Key::Left || key->code == sf::Keyboard::Key::A)
                desiredDir = DIR_LEFT;
            else if (key->code == sf::Keyboard::Key::Right || key->code == sf::Keyboard::Key::D)
                desiredDir = DIR_RIGHT;
        }
    }
}

void movePlayer() {
    playerMoveTimer++;
    if (playerMoveTimer < PLAYER_SPEED_FRAMES) return;
    playerMoveTimer = 0;

    if (canMove(playerRow, playerCol, desiredDir)) {
        playerDir = desiredDir;
    }

    if (canMove(playerRow, playerCol, playerDir)) {
        getNextCell(playerRow, playerCol, playerDir, playerRow, playerCol);

        if (maze[playerRow][playerCol] == '.') {
            maze[playerRow][playerCol] = '-';
            score += 10;
            totalPellets--;
        }
        else if (maze[playerRow][playerCol] == 'o') {
            maze[playerRow][playerCol] = '-';
            score += 50;
            totalPellets--;
            blueTimer = BLUE_DURATION_FRAMES;
        }
    }
    else {
        playerDir = DIR_STOP;
    }
}

void moveGhosts() {
    int speedLimit = (blueTimer > 0) ? BLUE_GHOST_SPEED_FRAMES : GHOST_SPEED_FRAMES;
    ghostMoveTimer++;
    if (ghostMoveTimer < speedLimit) return;
    ghostMoveTimer = 0;

    // Tie-breaking priority order required by rubric: UP, LEFT, DOWN, RIGHT
    const int priorityDirs[4] = { DIR_UP, DIR_LEFT, DIR_DOWN, DIR_RIGHT };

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
                ghostDir[i] = DIR_STOP;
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
    if (blueTimer > 0) blueTimer--;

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
    sf::RectangleShape wallBlock({ TILE - 2.f, TILE - 2.f });
    wallBlock.setFillColor(sf::Color(20, 35, 110));
    wallBlock.setOutlineThickness(1.5f);
    wallBlock.setOutlineColor(sf::Color(55, 110, 255));

    sf::CircleShape pellet(3.5f);
    pellet.setFillColor(sf::Color(255, 240, 200));

    sf::CircleShape powerPellet(8.f);
    powerPellet.setFillColor(sf::Color(255, 240, 200));

    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            float x = c * TILE;
            float y = r * TILE + HUD_HEIGHT;

            if (maze[r][c] == '#') {
                wallBlock.setPosition({ x + 1.f, y + 1.f });
                window.draw(wallBlock);
            }
            else if (maze[r][c] == '.') {
                pellet.setPosition({ x + TILE / 2.f - 3.5f, y + TILE / 2.f - 3.5f });
                window.draw(pellet);
            }
            else if (maze[r][c] == 'o') {
                powerPellet.setPosition({ x + TILE / 2.f - 8.f, y + TILE / 2.f - 8.f });
                window.draw(powerPellet);
            }
        }
    }
}

void drawPlayer(sf::RenderWindow& window) {
    sf::CircleShape pacman(12.f);
    pacman.setFillColor(sf::Color(255, 220, 40));
    pacman.setPosition({ playerCol * TILE + (TILE / 2.f - 12.f),
                        playerRow * TILE + HUD_HEIGHT + (TILE / 2.f - 12.f) });
    window.draw(pacman);
}

void drawGhosts(sf::RenderWindow& window) {
    const sf::Color ghostColors[4] = {
        sf::Color(255, 65, 85),   // Ghost 0: Red (Chaser)
        sf::Color(255, 140, 210), // Ghost 1: Pink (Wanderer)
        sf::Color(60, 220, 240),  // Ghost 2: Cyan (Chaser)
        sf::Color(255, 165, 45)   // Ghost 3: Orange (Wanderer)
    };

    sf::RectangleShape ghostBody({ 22.f, 22.f });

    for (int i = 0; i < 4; i++) {
        if (blueTimer > 0) {
            ghostBody.setFillColor(sf::Color(40, 100, 255));
        }
        else {
            ghostBody.setFillColor(ghostColors[i]);
        }

        ghostBody.setPosition({ ghostCol[i] * TILE + (TILE / 2.f - 11.f),
                               ghostRow[i] * TILE + HUD_HEIGHT + (TILE / 2.f - 11.f) });
        window.draw(ghostBody);
    }
}

void drawGame(sf::RenderWindow& window) {
    window.clear(sf::Color(15, 20, 45));
    drawMaze(window);
    drawPlayer(window);
    drawGhosts(window);
    window.display();
}//graphics need to be evaluated still
