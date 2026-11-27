#include <SFML/Graphics.hpp>
#include <fstream>
#include <iostream>
#include <optional>

// Constants (Feature 10: no magic numbers)
const int ROWS = 21;
const int COLS = 19;
const float TILE = 30.f;
const float HUD_HEIGHT = 50.f;

const int DIR_STOP = 0, DIR_UP = 1, DIR_DOWN = 2, DIR_LEFT = 3, DIR_RIGHT = 4;
const int PLAYER_SPEED_FRAMES = 8;
const int BLUE_DURATION_FRAMES = 300; // 5 seconds at 60 FPS


// Maze and entity positions
char maze[ROWS][COLS];
int totalPellets = 0;
int score = 0;
int lives = 3;

int playerRow = 0, playerCol = 0;
int playerStartRow = 0, playerStartCol = 0;
int playerDir = DIR_STOP;
int desiredDir = DIR_STOP;
int playerMoveTimer = 0;

int ghostRow[4], ghostCol[4];
int ghostStartRow[4], ghostStartCol[4];
int blueTimer = 0; // > 0 means ghots are blue/frightened

// Function prototypes
bool loadMaze(const std::string& filename);
bool canMove(int r, int c, int dir);
void getNextCell(int r, int c, int dir, int& nextR, int& nextC);
void handleInput(sf::RenderWindow& window);
void updateGame();
void movePlayer();
void drawGame(sf::RenderWindow& window);
void drawMaze(sf::RenderWindow& window);
void drawPlayer(sf::RenderWindow& window);

int main() {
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
    if (!file.is_open()) {
        return false;
    }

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
                maze[r][c] = '-'; // Empty cell after recording start
            }
            else if (maze[r][c] == 'G' && ghostIndex < 4) {
                ghostStartRow[ghostIndex] = ghostRow[ghostIndex] = r;
                ghostStartCol[ghostIndex] = ghostCol[ghostIndex] = c;
                maze[r][c] = '-';
                ghostIndex++;
            }
        }
    }

    file.close();
    return true;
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


void getNextCell(int r, int c, int dir, int& nextR, int& nextC) {
    nextR = r;
    nextC = c;
    if (dir == DIR_UP) nextR--;
    else if (dir == DIR_DOWN) nextR++;
    else if (dir == DIR_LEFT) nextC--;
    else if (dir == DIR_RIGHT) nextC++;
}

bool canMove(int r, int c, int dir) {
    if (dir == DIR_STOP) return false;
    int nextR, nextC;
    getNextCell(r, c, dir, nextR, nextC);

    if (nextR < 0 || nextR >= ROWS || nextC < 0 || nextC >= COLS) return false;
    return maze[nextR][nextC] != '#';
}

void movePlayer() {
    playerMoveTimer++;
    if (playerMoveTimer < PLAYER_SPEED_FRAMES) return;
    playerMoveTimer = 0;

    // Switch to buffered direction if open; otherwise keep current direction
    if (canMove(playerRow, playerCol, desiredDir)) {
        playerDir = desiredDir;
    }

    if (canMove(playerRow, playerCol, playerDir)) {
        getNextCell(playerRow, playerCol, playerDir, playerRow, playerCol);

        // Eat pellets
        if (maze[playerRow][playerCol] == '.') {
            maze[playerRow][playerCol] = '-';
            score += 10;
            totalPellets--;
        }
        else if (maze[playerRow][playerCol] == 'o') {
            maze[playerRow][playerCol] = '-';
            score += 50;
            totalPellets--;
            blueTimer = BLUE_DURATION_FRAMES; // Triggers blue ghosts in Feature 5
        }
    }
    else {
        playerDir = DIR_STOP;
    }
}

void updateGame() {
    if (blueTimer > 0) blueTimer--;
    movePlayer();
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

void drawGame(sf::RenderWindow& window) {
    window.clear(sf::Color(15, 20, 45));
    drawMaze(window);
    drawPlayer(window);
    window.display();
}