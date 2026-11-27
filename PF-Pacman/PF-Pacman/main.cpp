#include <SFML/Graphics.hpp>
#include <fstream>
#include <iostream>
#include <optional>

// Constants (Feature 10: no magic numbers)
const int ROWS = 21;
const int COLS = 19;
const float TILE = 30.f;
const float HUD_HEIGHT = 50.f;

// Maze and entity positions
char maze[ROWS][COLS];
int totalPellets = 0;

int playerRow = 0, playerCol = 0;
int playerStartRow = 0, playerStartCol = 0;

int ghostRow[4], ghostCol[4];
int ghostStartRow[4], ghostStartCol[4];

// Function prototypes
bool loadMaze(const std::string& filename);
void handleInput(sf::RenderWindow& window);
void updateGame();
void drawGame(sf::RenderWindow& window);
void drawMaze(sf::RenderWindow& window);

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
    }
}

void updateGame() {
    // Next step: Player movement & eating pellets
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

void drawGame(sf::RenderWindow& window) {
    window.clear(sf::Color(15, 20, 45));
    drawMaze(window);
    window.display();
}