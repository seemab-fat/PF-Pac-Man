#include <SFML/Graphics.hpp>
#include <string>
#include <fstream>
#include <iostream>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdint>
using namespace std;

//Using Global Variables, yay!
//Constants (Feature 10: no magic numbers)
const int Rows = 21;
const int Cols = 19;
const float Tiles = static_cast<float>(30);
const float heightHUD = static_cast<float>(50);

const int stopDir = 0, upDir = 1, downDir = 2, leftDir = 3, rightDir = 4;
const int playerSpeed = 10;
const int ghostSpeed = 10;
const int bGhostSpeed = 16;
const int blueFrames = 300; // 5 seconds at 60 FPS
const int MENU = 0, PLAYING = 1, GAME_OVER = 2;
//const string SAVE_FILE = "savegame.txt";

// Maze and game state variables
char maze[Rows][Cols];
int pellets = 0;
int totalPellets = 0;
int score = 0;
int lives = 3;
int gameState = MENU;
bool noSavedGame = false;

//2D array mechanics
int playerRow = 0, playerCol = 0;
int playerStartRow = 0, playerStartCol = 0;
int playerDir = stopDir;
int desiredDir = stopDir;
int playerMoveTimer = 0;


int ghostRow[4], ghostCol[4];
int ghostStartRow[4], ghostStartCol[4];
int ghostDir[4] = { stopDir, stopDir, stopDir, stopDir };
int ghostMoveTimer[4] = {};
int blueTimer = 0;
bool eatenGhost[4] = {};
int menuChoice = 0;



bool won = false;          // .............................
bool lost = false;





// Visual-only animation & particle state (does not affect gameplay logic)
constexpr float PI_F = 3.14159265f;
unsigned int animFrame = 0;
int lastFacingDir = rightDir;

struct SparkParticle {
    float x, y;
    float vx, vy;
    float size;
    int life, maxLife;
    sf::Color color;
    bool diamond;
};

struct ShockwaveRing {
    float x, y;
    float radius, maxRadius;
    int life, maxLife;
    sf::Color color;
};

std::vector<SparkParticle> particles;
std::vector<ShockwaveRing> rings;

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
bool isBlue(int ghost);

void startNewGame();
void saveGame();
bool loadGame();
void clearSaveGame();
void drawMenu(sf::RenderWindow& window);
void drawGameOver(sf::RenderWindow& window);

// Visual helper prototypes
void spawnParticles(float x, float y, int count, float minSpeed, float maxSpeed, int maxLife,
    const sf::Color& c1, const sf::Color& c2, bool diamond = false);
void spawnTrailParticle(float x, float y, int dir);
void spawnRing(float x, float y, float maxRadius, int maxLife, const sf::Color& color);
void updateVisualEffects();
void drawVisualEffects(sf::RenderWindow& window);
void drawHUD(sf::RenderWindow& window);
void drawD20(sf::RenderWindow& window, float cx, float cy, float baseRadius, float rotAngle, float pulse);
void drawPixelGlyph(sf::RenderWindow& window, char ch, float x, float y, float pxSize, const sf::Color& color);
void drawPixelText(sf::RenderWindow& window, const std::string& text, float x, float y, float pxSize, const sf::Color& color);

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


//Faeture 2: Maze Loading
bool loadMaze(const std::string& filename) {
    ifstream file(filename);
    if (!file.is_open()) file.open("PF-Pacman/" + filename);
    if (!file.is_open()) file.open("../../PF-Pacman/" + filename);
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
    totalPellets = pellets;
    file.close();
    return true;
}

void getNextCell(int r, int c, int dir, int& nextR, int& nextC) {
    nextR = r;
    nextC = c;
    if (dir == upDir) //change the next cells without changing the current one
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

    if (maze[nextR][nextC] == '#')
        return false;
    else
        return true;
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
    lastFacingDir = rightDir;//graphics
    blueTimer = 0;

    for (int i = 0; i < 4; i++) {
        ghostRow[i] = ghostStartRow[i];
        ghostCol[i] = ghostStartCol[i];
        ghostDir[i] = stopDir;
        eatenGhost[i] = false;
        ghostMoveTimer[i] = 0;
    }

    particles.clear();
    rings.clear();
}

//Faeture 3
void handleInput(sf::RenderWindow& window) {
    auto event = window.pollEvent();
    while (event)               
    {
        if (event->is<sf::Event::Closed>()) {
            window.close();

        } // Feature 3: Player Movement Controls && Feature 7: States
        else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            switch (gameState) {
            case MENU:
                if (key->code == sf::Keyboard::Key::Up || key->code == sf::Keyboard::Key::W) {
                    noSavedGame = false;
                    if (menuChoice - 1 < 0) {
                        menuChoice = 2;
                    }
                    else {
                        menuChoice = (menuChoice - 1) % 3;
                    }
                }
                else if (key->code == sf::Keyboard::Key::Down || key->code == sf::Keyboard::Key::S) {
                    noSavedGame = false;
                    menuChoice = (menuChoice + 1) % 3;
                }
                else if (key->code == sf::Keyboard::Key::Enter) {
                    if (menuChoice == 0) {
                        // New Game: start fresh
                        noSavedGame = false;
                        startNewGame();
                    }
                    else if (menuChoice == 1) {
                        // Continue: load savegame.txt if valid, otherwise show message and stay on menu
                        if (loadGame()) {
                            noSavedGame = false;
                            gameState = PLAYING;
                        }
                        else {
                            noSavedGame = true;
                        }
                    }
                    else if (menuChoice == 2) {
                        // Exit
                        window.close();
                    }
                }
                break;

            case PLAYING:
                if (key->code == sf::Keyboard::Key::Up || key->code == sf::Keyboard::Key::W)
                    desiredDir = upDir;
                else if (key->code == sf::Keyboard::Key::Down || key->code == sf::Keyboard::Key::S)
                    desiredDir = downDir;
                else if (key->code == sf::Keyboard::Key::Left || key->code == sf::Keyboard::Key::A)
                    desiredDir = leftDir;
                else if (key->code == sf::Keyboard::Key::Right || key->code == sf::Keyboard::Key::D)
                    desiredDir = rightDir;
                else if (key->code == sf::Keyboard::Key::Escape) {
                    saveGame();
                    gameState = MENU;
                }
                break;

            case GAME_OVER:
                if (key->code == sf::Keyboard::Key::Enter) {
                    clearSaveGame();
                    gameState = MENU;
                }
                break;
            }
        }

        event = window.pollEvent();
    }
}


//Feature 3 and 4
void movePlayer() {
    playerMoveTimer++;
    if (playerMoveTimer < playerSpeed) 
        return;
    playerMoveTimer = 0;

    if (canMove(playerRow, playerCol, desiredDir)) {
        playerDir = desiredDir;
    }
    else
        desiredDir = playerDir;

    if (canMove(playerRow, playerCol, playerDir)) {
        lastFacingDir = playerDir;
        getNextCell(playerRow, playerCol, playerDir, playerRow, playerCol);

        float cx = playerCol * Tiles + Tiles / 2.f;
        float cy = playerRow * Tiles + heightHUD + Tiles / 2.f;

        if (maze[playerRow][playerCol] == '.') {
            maze[playerRow][playerCol] = '-';
            score += 10;
            pellets--;
            spawnParticles(cx, cy, 8, 0.7f, 2.3f, 20,
                sf::Color(255, 215, 0), sf::Color(255, 245, 165), false);
        }
        else if (maze[playerRow][playerCol] == 'o') {
            maze[playerRow][playerCol] = '-';
            score += 50;
            pellets--;
            blueTimer = blueFrames;
            for (int i = 0; i < 4; i++)
                eatenGhost[i] = false;
            spawnParticles(cx, cy, 20, 1.2f, 3.6f, 30,
                sf::Color(165, 95, 255), sf::Color(115, 235, 255), true);
            spawnRing(cx, cy, 28.f, 22, sf::Color(175, 110, 255));
        }
    }
    else {
        playerDir = stopDir;
    }
}
bool isBlue(int ghost) {
    if (blueTimer > 0 && !eatenGhost[ghost])
        return true;
    else
        return false;
}

//Faeture 5
void moveGhosts() {

    // UP, LEFT, DOWN, RIGHT
    const int priorityDirs[4] = { upDir, leftDir, downDir, rightDir };

    for (int i = 0; i < 4; i++) {
        int validDirs[4];
        int validCount = 0;
        int oppDir = getOppositeDir(ghostDir[i]);

        //checking for waiting position
        int speedLimit;
        if (isBlue(i)) {
            speedLimit = bGhostSpeed;
        }
        else {
            speedLimit = ghostSpeed;
        }
        ghostMoveTimer[i]++;
        if (ghostMoveTimer[i] < speedLimit) 
            continue;
        ghostMoveTimer[i] = 0;


        // NO reversing
        for (int d = 0; d < 4; d++) {
            int dir = priorityDirs[d];
            if (dir != oppDir && canMove(ghostRow[i], ghostCol[i], dir)) {
                validDirs[validCount++] = dir;
            }
        }

        // Allow turning back only if no other move exists
        if (validCount == 0 && canMove(ghostRow[i], ghostCol[i], oppDir)) {
            validDirs[validCount++] = oppDir;
        }

        if (validCount > 0) {
            int chosenDir = validDirs[0];

            // Chasers (ghosts 0 and 2) when NOT blue mode
            if (!isBlue(i) && (i == 0 || i == 2)) {
                int bestDist = 999999;
                for (int k = 0; k < validCount; k++) {
                    int nr, nc;
                    getNextCell(ghostRow[i], ghostCol[i], validDirs[k], nr, nc);
                    int dist = std::abs(nr - playerRow) + std::abs(nc - playerCol);
                    if (dist < bestDist) {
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

void checkCollisions(int prevPlayerR, int prevPlayerC, int prevGhostR[], int prevGhostC[]) {
    for (int i = 0; i < 4; i++) {
        bool sameCell;
        if (playerRow == ghostRow[i] && playerCol == ghostCol[i])
            sameCell = true;
        else
            sameCell = false;
        bool swappedCells;
        if (playerRow == prevGhostR[i] && playerCol == prevGhostC[i] &&
            ghostRow[i] == prevPlayerR && ghostCol[i] == prevPlayerC)
            swappedCells = true;
        else
            swappedCells = false;

        if (sameCell || swappedCells) {
            if (isBlue(i)) {
                // Eat blue ghost
				eatenGhost[i] = true;

                float gx = ghostCol[i] * Tiles + Tiles / 2.f;
                float gy = ghostRow[i] * Tiles + heightHUD + Tiles / 2.f;
                spawnParticles(gx, gy, 26, 1.3f, 4.0f, 32,
                    sf::Color(110, 235, 255), sf::Color(255, 215, 90), true);
                spawnRing(gx, gy, 32.f, 24, sf::Color(120, 235, 255));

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
    animFrame++;

    switch (gameState) {
    case MENU:
        break;

    case PLAYING: {
        if (blueTimer > 0)
            blueTimer--;

        int prevPlayerR = playerRow, prevPlayerC = playerCol;
        int prevGhostR[4], prevGhostC[4];
        for (int i = 0; i < 4; i++) {
            prevGhostR[i] = ghostRow[i];
            prevGhostC[i] = ghostCol[i];
        }

        movePlayer();
        moveGhosts();
        checkCollisions(prevPlayerR, prevPlayerC, prevGhostR, prevGhostC);

        if (lives <= 0 || pellets <= 0) {
            if (pellets == 0)
                won = true;
            if (lives <= 0)
                lost = true;
            clearSaveGame();
            gameState = GAME_OVER;
        }

        if (playerDir != stopDir && animFrame % 3 == 0) {
            float px = playerCol * Tiles + Tiles / 2.f;
            float py = playerRow * Tiles + heightHUD + Tiles / 2.f;
            spawnTrailParticle(px, py, playerDir);
        }
        updateVisualEffects();
        break;
    }

    case GAME_OVER:
        updateVisualEffects();
        break;
    }
}

//Feature 7
void startNewGame() {
    score = 0;
    lives = 3;
    blueTimer = 0;
    won = false;
    lost = false;
    loadMaze("maze.txt");
    resetPositions();
    gameState = PLAYING;
}


void saveGame() {
    ofstream fout("savegame.txt");
    if (!fout.is_open()) return;

    // Score and lives
    fout << score << " " << lives << "\n";

    fout << playerRow << " " << playerCol << "\n";

    // row and col for each 4 ghosts
    for (int i = 0; i < 4; i++) {
        fout << ghostRow[i] << " " << ghostCol[i];
        if (i < 3) fout << " ";
    }
    fout << "\n";

    // 21 rows of the maze
    for (int r = 0; r < Rows; r++) {
        for (int c = 0; c < Cols; c++) {
            fout << maze[r][c];
        }
        fout << "\n";
    }

    fout.close();
}

bool loadGame() {
    ifstream fin("savegame.txt"); // Opens file for reading
    if (!fin.is_open()) return false;

    if (!(fin >> score >> lives)) {
        fin.close();
        return false;
    }

    if (!(fin >> playerRow >> playerCol)) {
        fin.close();
        return false;
    }

    for (int i = 0; i < 4; i++) {
        if (!(fin >> ghostRow[i] >> ghostCol[i])) {
            fin.close();
            return false;
        }
    }

    pellets = 0;
    for (int r = 0; r < Rows; r++) {
        for (int c = 0; c < Cols; c++) {
            if (!(fin >> maze[r][c])) {
                fin.close();
                return false;
            }
            if (maze[r][c] == '.' || maze[r][c] == 'o') {
                pellets++;
            }
        }
    }

    fin.close();

    // Reset movement and blue-ghost state
    playerDir = stopDir;
    desiredDir = stopDir;
    playerMoveTimer = 0;
    blueTimer = 0;
    for (int i = 0; i < 4; i++) {
        ghostDir[i] = stopDir;
        ghostMoveTimer[i] = 0;
        eatenGhost[i] = false;
    }

    won = false;
    lost = false;
    return true;
}

void clearSaveGame() {
    ofstream fout("savegame.txt");
    fout.close();
}

void spawnParticles(float x, float y, int count, float minSpeed, float maxSpeed, int maxLife,
    const sf::Color& c1, const sf::Color& c2, bool diamond) {
    for (int i = 0; i < count; i++) {
        float angle = (static_cast<float>(rand() % 3600) / 3600.f) * 2.f * PI_F;
        float t = static_cast<float>(rand() % 100) / 100.f;
        float speed = minSpeed + t * (maxSpeed - minSpeed);

        SparkParticle p;
        p.x = x;
        p.y = y;
        p.vx = std::cos(angle) * speed;
        p.vy = std::sin(angle) * speed;
        p.size = diamond ? (2.2f + (rand() % 20) * 0.1f) : (1.8f + (rand() % 16) * 0.1f);
        p.maxLife = maxLife + (rand() % 7) - 3;
        if (p.maxLife < 8) p.maxLife = 8;
        p.life = p.maxLife;
        p.color = (i % 2 == 0) ? c1 : c2;
        p.diamond = diamond;
        particles.push_back(p);
    }
}

void spawnTrailParticle(float x, float y, int dir) {
    float dx = 0.f, dy = 0.f;
    if (dir == upDir) dy = 1.f;
    else if (dir == downDir) dy = -1.f;
    else if (dir == leftDir) dx = 1.f;
    else if (dir == rightDir) dx = -1.f;

    SparkParticle p;
    p.x = x + dx * 6.f + (static_cast<float>((rand() % 9) - 4));
    p.y = y + dy * 6.f + (static_cast<float>((rand() % 9) - 4));
    p.vx = dx * 0.45f + (static_cast<float>((rand() % 11) - 5)) * 0.05f;
    p.vy = dy * 0.45f + (static_cast<float>((rand() % 11) - 5)) * 0.05f - 0.15f;
    p.size = 2.1f;
    p.maxLife = 16;
    p.life = p.maxLife;
    p.color = (rand() % 3 == 0) ? sf::Color(115, 220, 255) : sf::Color(255, 195, 75);
    p.diamond = (rand() % 2 == 0);
    particles.push_back(p);
}

void spawnRing(float x, float y, float maxRadius, int maxLife, const sf::Color& color) {
    ShockwaveRing ring;
    ring.x = x;
    ring.y = y;
    ring.radius = 4.f;
    ring.maxRadius = maxRadius;
    ring.life = maxLife;
    ring.maxLife = maxLife;
    ring.color = color;
    rings.push_back(ring);
}

void updateVisualEffects() {
    for (size_t i = 0; i < particles.size();) {
        particles[i].x += particles[i].vx;
        particles[i].y += particles[i].vy;
        particles[i].vx *= 0.94f;
        particles[i].vy *= 0.94f;
        particles[i].life--;
        if (particles[i].life <= 0) {
            particles[i] = particles.back();
            particles.pop_back();
        } else {
            i++;
        }
    }

    for (size_t i = 0; i < rings.size();) {
        rings[i].life--;
        float progress = 1.f - static_cast<float>(rings[i].life) / static_cast<float>(rings[i].maxLife);
        rings[i].radius = 4.f + (rings[i].maxRadius - 4.f) * progress;
        if (rings[i].life <= 0) {
            rings[i] = rings.back();
            rings.pop_back();
        } else {
            i++;
        }
    }
}

void drawVisualEffects(sf::RenderWindow& window) {
    for (const auto& ring : rings) {
        float t = static_cast<float>(ring.life) / static_cast<float>(ring.maxLife);
        sf::CircleShape c(ring.radius);
        c.setOrigin({ ring.radius, ring.radius });
        c.setPosition({ ring.x, ring.y });
        c.setFillColor(sf::Color::Transparent);
        c.setOutlineThickness(2.f * t + 0.5f);
        sf::Color col = ring.color;
        col.a = static_cast<std::uint8_t>(210.f * t);
        c.setOutlineColor(col);
        window.draw(c);
    }

    for (const auto& p : particles) {
        float t = static_cast<float>(p.life) / static_cast<float>(p.maxLife);
        float sz = p.size * (0.4f + 0.6f * t);
        sf::Color col = p.color;
        col.a = static_cast<std::uint8_t>(240.f * t);

        if (p.diamond) {
            sf::ConvexShape d(4);
            d.setPoint(0, { p.x, p.y - sz * 1.3f });
            d.setPoint(1, { p.x + sz * 1.1f, p.y });
            d.setPoint(2, { p.x, p.y + sz * 1.3f });
            d.setPoint(3, { p.x - sz * 1.1f, p.y });
            d.setFillColor(col);
            window.draw(d);
        } else {
            sf::RectangleShape px({ sz * 2.f, sz * 2.f });
            px.setOrigin({ sz, sz });
            px.setPosition({ p.x, p.y });
            px.setFillColor(col);
            window.draw(px);
        }
    }
}

void drawD20(sf::RenderWindow& window, float cx, float cy, float baseRadius, float rotAngle, float pulse) {
    // Outer pulsing arcane aura
    sf::CircleShape outerAura(baseRadius + 5.5f + 2.5f * pulse);
    outerAura.setOrigin({ outerAura.getRadius(), outerAura.getRadius() });
    outerAura.setPosition({ cx, cy });
    outerAura.setFillColor(sf::Color(145, 70, 255, static_cast<std::uint8_t>(36 + 32 * pulse)));
    window.draw(outerAura);

    sf::CircleShape innerAura(baseRadius + 2.2f + 1.4f * pulse);
    innerAura.setOrigin({ innerAura.getRadius(), innerAura.getRadius() });
    innerAura.setPosition({ cx, cy });
    innerAura.setFillColor(sf::Color(95, 220, 255, static_cast<std::uint8_t>(48 + 38 * pulse)));
    window.draw(innerAura);

    float R = baseRadius + 0.9f * pulse;
    float rIn = R * 0.50f;

    sf::Vector2f V[6];
    for (int k = 0; k < 6; k++) {
        float a = rotAngle + k * (PI_F / 3.f);
        V[k] = { cx + std::cos(a) * R, cy + std::sin(a) * R };
    }

    sf::Vector2f I[3];
    for (int k = 0; k < 3; k++) {
        float a = rotAngle + k * (2.f * PI_F / 3.f);
        I[k] = { cx + std::cos(a) * rIn, cy + std::sin(a) * rIn };
    }

    // 10 visible icosahedron facets
    sf::VertexArray facets(sf::PrimitiveType::Triangles, 30);
    auto setTri = [&](int idx, sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, const sf::Color& col) {
        facets[idx * 3 + 0].position = a; facets[idx * 3 + 0].color = col;
        facets[idx * 3 + 1].position = b; facets[idx * 3 + 1].color = col;
        facets[idx * 3 + 2].position = c; facets[idx * 3 + 2].color = col;
    };

    sf::Color cCenter(static_cast<std::uint8_t>(160 + 50 * pulse), static_cast<std::uint8_t>(110 + 70 * pulse), 255);
    sf::Color cMidA(125, 65, 225);
    sf::Color cMidB(95, 165, 245);
    sf::Color cEdgeA(85, 45, 175);
    sf::Color cEdgeB(110, 55, 195);
    sf::Color cEdgeC(75, 130, 215);

    setTri(0, I[0], I[1], I[2], cCenter);
    setTri(1, I[0], I[1], V[1], cMidA);
    setTri(2, I[1], I[2], V[3], cMidB);
    setTri(3, I[2], I[0], V[5], cMidA);

    setTri(4, I[0], V[0], V[1], cEdgeA);
    setTri(5, I[0], V[5], V[0], cEdgeC);
    setTri(6, I[1], V[1], V[2], cEdgeB);
    setTri(7, I[1], V[2], V[3], cEdgeA);
    setTri(8, I[2], V[3], V[4], cEdgeC);
    setTri(9, I[2], V[4], V[5], cEdgeB);

    window.draw(facets);

    // Crisp gold/arcane wireframe lines along all D20 facets (18 edges = 36 vertices)
    sf::VertexArray lines(sf::PrimitiveType::Lines, 36);
    sf::Color edgeCol(255, 225, 140, 230);
    int li = 0;
    auto addLine = [&](sf::Vector2f a, sf::Vector2f b) {
        lines[li].position = a; lines[li].color = edgeCol; li++;
        lines[li].position = b; lines[li].color = edgeCol; li++;
    };

    for (int k = 0; k < 6; k++) addLine(V[k], V[(k + 1) % 6]);
    for (int k = 0; k < 3; k++) addLine(I[k], I[(k + 1) % 3]);
    addLine(I[0], V[0]); addLine(I[0], V[1]); addLine(I[0], V[5]);
    addLine(I[1], V[1]); addLine(I[1], V[2]); addLine(I[1], V[3]);
    addLine(I[2], V[3]); addLine(I[2], V[4]); addLine(I[2], V[5]);
    window.draw(lines);

    // Central crit spark dot
    sf::CircleShape core(1.6f);
    core.setOrigin({ 1.6f, 1.6f });
    core.setPosition({ cx, cy });
    core.setFillColor(sf::Color(255, 250, 220, static_cast<std::uint8_t>(180 + 75 * pulse)));
    window.draw(core);
}

void drawMaze(sf::RenderWindow& window) {
    // Subtle dark dungeon flagstones on walkable floor cells
    sf::RectangleShape flagstone({ Tiles - 2.f, Tiles - 2.f });
    flagstone.setFillColor(sf::Color(17, 14, 27));
    flagstone.setOutlineThickness(1.f);
    flagstone.setOutlineColor(sf::Color(24, 20, 38));

    sf::RectangleShape lairFloor({ Tiles, Tiles });
    lairFloor.setFillColor(sf::Color(23, 15, 34, 150));

    sf::RectangleShape wallBlock({ Tiles - 2.f, Tiles - 2.f });
    wallBlock.setFillColor(sf::Color(35, 32, 50));
    wallBlock.setOutlineThickness(1.5f);
    wallBlock.setOutlineColor(sf::Color(122, 66, 210));

    sf::RectangleShape mortarH({ Tiles - 4.f, 1.5f });
    mortarH.setFillColor(sf::Color(20, 18, 31));
    sf::RectangleShape mortarV({ 1.5f, (Tiles - 4.f) * 0.5f });
    mortarV.setFillColor(sf::Color(20, 18, 31));
    sf::RectangleShape brickHi({ Tiles - 6.f, 1.5f });
    brickHi.setFillColor(sf::Color(56, 51, 78, 170));

    for (int r = 0; r < Rows; r++) {
        for (int c = 0; c < Cols; c++) {
            float x = c * Tiles;
            float y = r * Tiles + heightHUD;
            float cx = x + Tiles / 2.f;
            float cy = y + Tiles / 2.f;

            if (maze[r][c] == '#') {
                // Stone dungeon brick base + arcane purple outline
                wallBlock.setPosition({ x + 1.f, y + 1.f });
                window.draw(wallBlock);

                // Staggered stone masonry mortar seams & top bevel highlight
                brickHi.setPosition({ x + 3.f, y + 3.f });
                window.draw(brickHi);

                mortarH.setPosition({ x + 2.f, y + Tiles * 0.5f - 0.75f });
                window.draw(mortarH);

                float vOffset = (r % 2 == 0) ? 0.35f : 0.65f;
                mortarV.setPosition({ x + Tiles * vOffset, y + 2.f });
                window.draw(mortarV);
                mortarV.setPosition({ x + Tiles * (1.f - vOffset), y + Tiles * 0.5f });
                window.draw(mortarV);

                // Glowing arcane purple/gold bevel borders facing open corridors
                bool openUp = (r > 0 && maze[r - 1][c] != '#');
                bool openDown = (r < Rows - 1 && maze[r + 1][c] != '#');
                bool openLeft = (c > 0 && maze[r][c - 1] != '#');
                bool openRight = (c < Cols - 1 && maze[r][c + 1] != '#');

                sf::Color arcaneEdge(165, 98, 255, 200);
                sf::Color goldTrim(218, 172, 70, 175);

                if (openUp) {
                    sf::RectangleShape edge({ Tiles, 2.f });
                    edge.setPosition({ x, y });
                    edge.setFillColor(arcaneEdge);
                    window.draw(edge);
                    sf::RectangleShape trim({ Tiles - 4.f, 1.f });
                    trim.setPosition({ x + 2.f, y + 2.f });
                    trim.setFillColor(goldTrim);
                    window.draw(trim);
                }
                if (openDown) {
                    sf::RectangleShape edge({ Tiles, 2.f });
                    edge.setPosition({ x, y + Tiles - 2.f });
                    edge.setFillColor(arcaneEdge);
                    window.draw(edge);
                    sf::RectangleShape trim({ Tiles - 4.f, 1.f });
                    trim.setPosition({ x + 2.f, y + Tiles - 3.f });
                    trim.setFillColor(goldTrim);
                    window.draw(trim);
                }
                if (openLeft) {
                    sf::RectangleShape edge({ 2.f, Tiles });
                    edge.setPosition({ x, y });
                    edge.setFillColor(arcaneEdge);
                    window.draw(edge);
                    sf::RectangleShape trim({ 1.f, Tiles - 4.f });
                    trim.setPosition({ x + 2.f, y + 2.f });
                    trim.setFillColor(goldTrim);
                    window.draw(trim);
                }
                if (openRight) {
                    sf::RectangleShape edge({ 2.f, Tiles });
                    edge.setPosition({ x + Tiles - 2.f, y });
                    edge.setFillColor(arcaneEdge);
                    window.draw(edge);
                    sf::RectangleShape trim({ 1.f, Tiles - 4.f });
                    trim.setPosition({ x + Tiles - 3.f, y + 2.f });
                    trim.setFillColor(goldTrim);
                    window.draw(trim);
                }

                // Subtle torchlight or arcane rune accents on select corridor-facing walls
                if (openUp || openDown || openLeft || openRight) {
                    unsigned int h = static_cast<unsigned int>(r * 73 + c * 37);
                    if (h % 13 == 0) {
                        float flicker = 0.5f + 0.5f * std::sin(animFrame * 0.24f + r * 1.7f + c * 0.9f);
                        sf::CircleShape glow(14.f + 3.f * flicker);
                        glow.setOrigin({ glow.getRadius(), glow.getRadius() });
                        glow.setPosition({ cx, cy });
                        glow.setFillColor(sf::Color(255, 145, 40, static_cast<std::uint8_t>(22 + 16 * flicker)));
                        window.draw(glow);

                        sf::RectangleShape sconce({ 4.f, 5.f });
                        sconce.setOrigin({ 2.f, 0.f });
                        sconce.setPosition({ cx, cy + 1.f });
                        sconce.setFillColor(sf::Color(90, 75, 65));
                        window.draw(sconce);

                        sf::ConvexShape flame(4);
                        flame.setPoint(0, { cx, cy - 6.f - 2.f * flicker });
                        flame.setPoint(1, { cx + 3.f, cy });
                        flame.setPoint(2, { cx, cy + 2.f });
                        flame.setPoint(3, { cx - 3.f, cy });
                        flame.setFillColor(sf::Color(255, static_cast<std::uint8_t>(160 + 60 * flicker), 45));
                        window.draw(flame);
                    }
                    else if (h % 17 == 5) {
                        float runePulse = 0.5f + 0.5f * std::sin(animFrame * 0.08f + r + c);
                        sf::ConvexShape rune(4);
                        rune.setPoint(0, { cx, cy - 5.f });
                        rune.setPoint(1, { cx + 4.f, cy });
                        rune.setPoint(2, { cx, cy + 5.f });
                        rune.setPoint(3, { cx - 4.f, cy });
                        rune.setFillColor(sf::Color::Transparent);
                        rune.setOutlineThickness(1.1f);
                        rune.setOutlineColor(sf::Color(175, 115, 255, static_cast<std::uint8_t>(75 + 85 * runePulse)));
                        window.draw(rune);

                        sf::CircleShape runeDot(1.4f);
                        runeDot.setOrigin({ 1.4f, 1.4f });
                        runeDot.setPosition({ cx, cy });
                        runeDot.setFillColor(sf::Color(225, 185, 85, static_cast<std::uint8_t>(90 + 90 * runePulse)));
                        window.draw(runeDot);
                    }
                }
            }
            else {
                // Walkable dungeon floor flagstone
                flagstone.setPosition({ x + 1.f, y + 1.f });
                window.draw(flagstone);

                // Subtle monster lair floor tint in the center chamber
                if (r >= 8 && r <= 12 && c >= 7 && c <= 11) {
                    lairFloor.setPosition({ x, y });
                    window.draw(lairFloor);
                }

                if (maze[r][c] == '.') {
                    // Shining Gold Coin
                    float twinkle = ((animFrame / 7 + static_cast<unsigned int>(r * 3 + c * 5)) % 23 == 0) ? 1.f : 0.f;

                    sf::CircleShape coinHalo(6.8f);
                    coinHalo.setOrigin({ 6.8f, 6.8f });
                    coinHalo.setPosition({ cx, cy });
                    coinHalo.setFillColor(sf::Color(255, 215, 0, static_cast<std::uint8_t>(24 + 28 * twinkle)));
                    window.draw(coinHalo);

                    sf::CircleShape coin(4.3f);
                    coin.setOrigin({ 4.3f, 4.3f });
                    coin.setPosition({ cx, cy });
                    coin.setFillColor(sf::Color(255, 215, 0));
                    coin.setOutlineThickness(1.f);
                    coin.setOutlineColor(sf::Color(175, 118, 12));
                    window.draw(coin);

                    sf::CircleShape innerRim(2.4f);
                    innerRim.setOrigin({ 2.4f, 2.4f });
                    innerRim.setPosition({ cx, cy });
                    innerRim.setFillColor(sf::Color(255, 238, 120));
                    window.draw(innerRim);

                    sf::CircleShape glint(1.1f);
                    glint.setOrigin({ 1.1f, 1.1f });
                    glint.setPosition({ cx - 1.2f, cy - 1.2f });
                    glint.setFillColor(twinkle > 0.f ? sf::Color(255, 255, 240) : sf::Color(255, 248, 185));
                    window.draw(glint);
                }
                else if (maze[r][c] == 'o') {
                    // Pulsing, Rotating Arcane D20 Power-Up
                    float pulse = 0.5f + 0.5f * std::sin(animFrame * 0.11f + r * 0.8f + c * 0.6f);
                    float rot = animFrame * 0.04f + (r + c) * 0.5f;
                    drawD20(window, cx, cy, 8.4f, rot, pulse);
                }
            }
        }
    }
}

void drawPlayer(sf::RenderWindow& window) {
    float cx = playerCol * Tiles + Tiles / 2.f;
    float cy = playerRow * Tiles + heightHUD + Tiles / 2.f;

    float facingDeg = 0.f;
    if (lastFacingDir == rightDir) facingDeg = 0.f;
    else if (lastFacingDir == downDir) facingDeg = 90.f;
    else if (lastFacingDir == leftDir) facingDeg = 180.f;
    else if (lastFacingDir == upDir) facingDeg = 270.f;

    float facingRad = facingDeg * PI_F / 180.f;
    float auraPulse = 0.5f + 0.5f * std::sin(animFrame * 0.12f);

    // 1. Glowing sword / lantern aura behind hero
    sf::CircleShape lanternAura(16.5f + 1.8f * auraPulse);
    lanternAura.setOrigin({ lanternAura.getRadius(), lanternAura.getRadius() });
    lanternAura.setPosition({ cx, cy });
    lanternAura.setFillColor(sf::Color(255, 195, 75, static_cast<std::uint8_t>(30 + 18 * auraPulse)));
    window.draw(lanternAura);

    sf::CircleShape arcaneAura(13.2f + 1.0f * auraPulse);
    arcaneAura.setOrigin({ arcaneAura.getRadius(), arcaneAura.getRadius() });
    arcaneAura.setPosition({ cx, cy });
    arcaneAura.setFillColor(sf::Color(100, 215, 255, static_cast<std::uint8_t>(26 + 16 * auraPulse)));
    window.draw(arcaneAura);

    // 2. Enchanted glowing sword held forward-side
    float bob = (playerDir != stopDir) ? std::sin(animFrame * 0.32f) * 1.4f : std::sin(animFrame * 0.09f) * 0.5f;
    float sideSign = (lastFacingDir == leftDir) ? -1.f : 1.f;
    float swordAngleDeg = facingDeg - sideSign * 18.f;
    float swordRad = swordAngleDeg * PI_F / 180.f;
    float swordBaseX = cx + std::cos(facingRad + sideSign * 1.15f) * 7.5f;
    float swordBaseY = cy + std::sin(facingRad + sideSign * 1.15f) * 7.5f + bob;

    sf::ConvexShape bladeGlow(5);
    bladeGlow.setPoint(0, { 0.f, -2.6f });
    bladeGlow.setPoint(1, { 12.f, -2.1f });
    bladeGlow.setPoint(2, { 15.5f, 0.f });
    bladeGlow.setPoint(3, { 12.f, 2.1f });
    bladeGlow.setPoint(4, { 0.f, 2.6f });
    bladeGlow.setPosition({ swordBaseX, swordBaseY });
    bladeGlow.setRotation(sf::degrees(swordAngleDeg));
    bladeGlow.setFillColor(sf::Color(90, 225, 255, 85));
    window.draw(bladeGlow);

    sf::ConvexShape blade(5);
    blade.setPoint(0, { 1.f, -1.4f });
    blade.setPoint(1, { 10.5f, -1.2f });
    blade.setPoint(2, { 13.8f, 0.f });
    blade.setPoint(3, { 10.5f, 1.2f });
    blade.setPoint(4, { 1.f, 1.4f });
    blade.setPosition({ swordBaseX, swordBaseY });
    blade.setRotation(sf::degrees(swordAngleDeg));
    blade.setFillColor(sf::Color(190, 245, 255));
    blade.setOutlineThickness(0.7f);
    blade.setOutlineColor(sf::Color(80, 195, 255));
    window.draw(blade);

    sf::RectangleShape crossguard({ 2.2f, 6.4f });
    crossguard.setOrigin({ 1.1f, 3.2f });
    crossguard.setPosition({ swordBaseX + std::cos(swordRad) * 1.f, swordBaseY + std::sin(swordRad) * 1.f });
    crossguard.setRotation(sf::degrees(swordAngleDeg));
    crossguard.setFillColor(sf::Color(255, 215, 70));
    window.draw(crossguard);

    // 3. Dynamic chomping D&D Knight Helm / Visor wedge
    float chompWave = (playerDir != stopDir)
        ? (0.5f + 0.5f * std::sin(animFrame * 0.45f))
        : (0.15f + 0.10f * std::sin(animFrame * 0.1f));
    float mouthHalfRad = (8.f + 29.f * chompWave) * PI_F / 180.f;

    const int segs = 22;
    float R = 11.4f;
    sf::VertexArray helmFan(sf::PrimitiveType::TriangleFan, segs + 2);
    helmFan[0].position = { cx, cy };
    helmFan[0].color = sf::Color(255, 228, 110);

    float startA = facingRad + mouthHalfRad;
    float spanA = 2.f * PI_F - 2.f * mouthHalfRad;
    for (int s = 0; s <= segs; s++) {
        float a = startA + spanA * (static_cast<float>(s) / static_cast<float>(segs));
        helmFan[s + 1].position = { cx + std::cos(a) * R, cy + std::sin(a) * R };
        // Knightly steel-gold gradient with darker royal crimson/slate back hood
        float backFactor = 0.5f - 0.5f * std::cos(a - facingRad);
        std::uint8_t rr = static_cast<std::uint8_t>(250 - 70 * backFactor);
        std::uint8_t gg = static_cast<std::uint8_t>(205 - 95 * backFactor);
        std::uint8_t bb = static_cast<std::uint8_t>(65 + 45 * backFactor);
        helmFan[s + 1].color = sf::Color(rr, gg, bb);
    }
    window.draw(helmFan);

    // Crisp gold helm rim / visor outline
    sf::VertexArray helmRim(sf::PrimitiveType::LineStrip, segs + 3);
    helmRim[0].position = { cx, cy };
    helmRim[0].color = sf::Color(255, 230, 125);
    for (int s = 0; s <= segs; s++) {
        helmRim[s + 1].position = helmFan[s + 1].position;
        helmRim[s + 1].color = sf::Color(255, 215, 70);
    }
    helmRim[segs + 2].position = { cx, cy };
    helmRim[segs + 2].color = sf::Color(255, 230, 125);
    window.draw(helmRim);

    // 4. Golden Helm / Hood Crest (oriented so crest stays on top even when facing left)
    float crestDeg = (lastFacingDir == leftDir) ? 0.f : facingDeg;
    sf::ConvexShape crest(5);
    if (lastFacingDir == leftDir) {
        crest.setPoint(0, { -2.f, -10.5f });
        crest.setPoint(1, { 6.f, -14.8f });
        crest.setPoint(2, { 11.5f, -12.5f });
        crest.setPoint(3, { 6.5f, -9.2f });
        crest.setPoint(4, { -5.f, -8.5f });
    } else {
        crest.setPoint(0, { 2.f, -10.5f });
        crest.setPoint(1, { -6.f, -14.8f });
        crest.setPoint(2, { -11.5f, -12.5f });
        crest.setPoint(3, { -6.5f, -9.2f });
        crest.setPoint(4, { 5.f, -8.5f });
    }
    crest.setPosition({ cx, cy });
    crest.setRotation(sf::degrees(crestDeg));
    crest.setFillColor(sf::Color(210, 42, 62));
    crest.setOutlineThickness(1.1f);
    crest.setOutlineColor(sf::Color(255, 218, 75));
    window.draw(crest);

    // 5. Glowing heroic visor eye
    float eyeAngle = facingRad - sideSign * 0.85f;
    float ex = cx + std::cos(eyeAngle) * 5.2f;
    float ey = cy + std::sin(eyeAngle) * 5.2f;
    sf::CircleShape eyeGlow(3.2f);
    eyeGlow.setOrigin({ 3.2f, 3.2f });
    eyeGlow.setPosition({ ex, ey });
    eyeGlow.setFillColor(sf::Color(90, 225, 255, 110));
    window.draw(eyeGlow);

    sf::CircleShape eye(1.8f);
    eye.setOrigin({ 1.8f, 1.8f });
    eye.setPosition({ ex, ey });
    eye.setFillColor(sf::Color(180, 250, 255));
    window.draw(eye);
}

void drawGhosts(sf::RenderWindow& window) {
    for (int i = 0; i < 4; i++) {
        float cx = ghostCol[i] * Tiles + Tiles / 2.f;
        float cy = ghostRow[i] * Tiles + heightHUD + Tiles / 2.f;
        float bob = std::sin(animFrame * 0.14f + i * 1.6f) * 1.4f;

        if (isBlue(i)) {
            // Frightened Mode: Trembling, cursed stone / blue spectral spirits
            float tx = std::sin(animFrame * 1.8f + i * 2.3f) * 1.5f;
            float ty = std::cos(animFrame * 2.1f + i * 1.7f) * 1.1f;
            float gx = cx + tx;
            float gy = cy + ty + bob * 0.5f;

            bool stoneFlash = (blueTimer <= 90 && (blueTimer / 8) % 2 == 0);
            sf::Color bodyCol = stoneFlash ? sf::Color(135, 148, 178, 235) : sf::Color(48, 92, 198, 225);
            sf::Color rimCol = stoneFlash ? sf::Color(225, 235, 255) : sf::Color(145, 208, 255);

            sf::CircleShape aura(13.5f);
            aura.setOrigin({ 13.5f, 13.5f });
            aura.setPosition({ gx, gy });
            aura.setFillColor(sf::Color(70, 145, 255, 42));
            window.draw(aura);

            // Ragged spectral/stone body
            sf::ConvexShape spirit(9);
            spirit.setPoint(0, { gx - 9.5f, gy + 10.f });
            spirit.setPoint(1, { gx - 10.f, gy - 2.f });
            spirit.setPoint(2, { gx - 6.f, gy - 10.f });
            spirit.setPoint(3, { gx, gy - 11.5f });
            spirit.setPoint(4, { gx + 6.f, gy - 10.f });
            spirit.setPoint(5, { gx + 10.f, gy - 2.f });
            spirit.setPoint(6, { gx + 9.5f, gy + 10.f });
            spirit.setPoint(7, { gx + 3.5f, gy + 6.5f });
            spirit.setPoint(8, { gx - 3.5f, gy + 6.5f });
            spirit.setFillColor(bodyCol);
            spirit.setOutlineThickness(1.3f);
            spirit.setOutlineColor(rimCol);
            window.draw(spirit);

            // Cursed stone cracks
            sf::VertexArray cracks(sf::PrimitiveType::Lines, 6);
            sf::Color crackCol(25, 35, 65, 200);
            cracks[0].position = { gx - 4.f, gy - 10.f }; cracks[0].color = crackCol;
            cracks[1].position = { gx - 1.f, gy - 5.f };  cracks[1].color = crackCol;
            cracks[2].position = { gx - 1.f, gy - 5.f };  cracks[2].color = crackCol;
            cracks[3].position = { gx + 2.f, gy - 7.f };  cracks[3].color = crackCol;
            cracks[4].position = { gx + 6.f, gy - 1.f };  cracks[4].color = crackCol;
            cracks[5].position = { gx + 3.f, gy + 2.f };  cracks[5].color = crackCol;
            window.draw(cracks);

            // Hollow trembling spectral eyes
            sf::CircleShape eye(2.2f);
            eye.setOrigin({ 2.2f, 2.2f });
            eye.setFillColor(sf::Color(220, 248, 255));
            eye.setPosition({ gx - 4.f, gy - 2.5f });
            window.draw(eye);
            eye.setPosition({ gx + 4.f, gy - 2.5f });
            window.draw(eye);

            // Wavy frightened spirit mouth
            sf::VertexArray mouth(sf::PrimitiveType::LineStrip, 5);
            for (int m = 0; m < 5; m++) {
                mouth[m].position = { gx - 5.f + m * 2.5f, gy + 3.2f + ((m % 2 == 0) ? -1.2f : 1.2f) };
                mouth[m].color = sf::Color(220, 248, 255);
            }
            window.draw(mouth);
            continue;
        }

        float gy = cy + bob;

        if (i == 0) {
            // Red Ghost: Beholder / Fire Demon with horns, central glowing eye, and jagged tentacles
            sf::CircleShape aura(14.f);
            aura.setOrigin({ 14.f, 14.f });
            aura.setPosition({ cx, gy });
            aura.setFillColor(sf::Color(255, 50, 45, 38));
            window.draw(aura);

            // Curved demon horns
            for (int side = -1; side <= 1; side += 2) {
                sf::ConvexShape horn(4);
                horn.setPoint(0, { cx + side * 4.5f, gy - 7.f });
                horn.setPoint(1, { cx + side * 11.5f, gy - 14.f });
                horn.setPoint(2, { cx + side * 9.5f, gy - 7.f });
                horn.setPoint(3, { cx + side * 7.5f, gy - 4.f });
                horn.setFillColor(sf::Color(55, 22, 28));
                horn.setOutlineThickness(1.f);
                horn.setOutlineColor(sf::Color(255, 135, 65));
                window.draw(horn);
            }

            // Writhing upper eyestalks
            for (int s = -1; s <= 1; s += 2) {
                float sway = std::sin(animFrame * 0.2f + s) * 1.5f;
                sf::ConvexShape stalk(4);
                stalk.setPoint(0, { cx + s * 6.5f, gy - 2.f });
                stalk.setPoint(1, { cx + s * 12.f + sway, gy - 8.f });
                stalk.setPoint(2, { cx + s * 12.5f + sway, gy - 5.f });
                stalk.setPoint(3, { cx + s * 7.5f, gy + 1.f });
                stalk.setFillColor(sf::Color(185, 35, 50));
                window.draw(stalk);

                sf::CircleShape miniEye(1.7f);
                miniEye.setOrigin({ 1.7f, 1.7f });
                miniEye.setPosition({ cx + s * 12.2f + sway, gy - 6.5f });
                miniEye.setFillColor(sf::Color(255, 220, 90));
                window.draw(miniEye);
            }

            // Jagged lower tentacles / fangs
            for (int t = -2; t <= 2; t++) {
                float wiggle = std::sin(animFrame * 0.22f + t * 1.3f) * 1.4f;
                sf::ConvexShape tent(3);
                tent.setPoint(0, { cx + t * 3.6f - 2.f, gy + 5.f });
                tent.setPoint(1, { cx + t * 3.6f + 2.f, gy + 5.f });
                tent.setPoint(2, { cx + t * 4.2f + wiggle, gy + 12.5f });
                tent.setFillColor(sf::Color(165, 25, 42));
                window.draw(tent);
            }

            // Central Beholder orb
            sf::CircleShape body(9.5f);
            body.setOrigin({ 9.5f, 9.5f });
            body.setPosition({ cx, gy - 1.f });
            body.setFillColor(sf::Color(205, 32, 52));
            body.setOutlineThickness(1.4f);
            body.setOutlineColor(sf::Color(255, 115, 75));
            window.draw(body);

            // Central glowing Beholder eye
            sf::CircleShape sclera(4.8f);
            sclera.setOrigin({ 4.8f, 4.8f });
            sclera.setPosition({ cx, gy - 1.5f });
            sclera.setFillColor(sf::Color(255, 238, 175));
            sclera.setOutlineThickness(1.f);
            sclera.setOutlineColor(sf::Color(120, 15, 25));
            window.draw(sclera);

            sf::ConvexShape pupil(4);
            pupil.setPoint(0, { cx, gy - 5.2f });
            pupil.setPoint(1, { cx + 1.6f, gy - 1.5f });
            pupil.setPoint(2, { cx, gy + 2.2f });
            pupil.setPoint(3, { cx - 1.6f, gy - 1.5f });
            pupil.setFillColor(sf::Color(165, 10, 25));
            window.draw(pupil);

            sf::CircleShape eyeGlint(1.1f);
            eyeGlint.setOrigin({ 1.1f, 1.1f });
            eyeGlint.setPosition({ cx - 1.4f, gy - 3.0f });
            eyeGlint.setFillColor(sf::Color::White);
            window.draw(eyeGlint);
        }
        else if (i == 1) {
            // Pink Ghost: Mind Flayer (Illithid) with purple robes and writhing face tentacles
            sf::CircleShape aura(14.f);
            aura.setOrigin({ 14.f, 14.f });
            aura.setPosition({ cx, gy });
            aura.setFillColor(sf::Color(215, 75, 245, 38));
            window.draw(aura);

            // Flared Illithid robe & high arcane collar
            sf::ConvexShape robe(6);
            robe.setPoint(0, { cx - 10.5f, gy - 5.f });
            robe.setPoint(1, { cx, gy - 1.f });
            robe.setPoint(2, { cx + 10.5f, gy - 5.f });
            robe.setPoint(3, { cx + 9.f, gy + 11.5f });
            robe.setPoint(4, { cx, gy + 9.5f });
            robe.setPoint(5, { cx - 9.f, gy + 11.5f });
            robe.setFillColor(sf::Color(102, 28, 138));
            robe.setOutlineThickness(1.2f);
            robe.setOutlineColor(sf::Color(235, 125, 230));
            window.draw(robe);

            // Bulbous Illithid cranium
            sf::CircleShape head(7.6f);
            head.setOrigin({ 7.6f, 7.6f });
            head.setPosition({ cx, gy - 4.5f });
            head.setFillColor(sf::Color(225, 130, 215));
            head.setOutlineThickness(1.2f);
            head.setOutlineColor(sf::Color(150, 60, 165));
            window.draw(head);

            // 4 writhing face tentacles (layered triangle strips avoid outline miter division-by-zero)
            for (int t = 0; t < 4; t++) {
                float baseOff = -4.2f + t * 2.8f;
                float wave1 = std::sin(animFrame * 0.22f + t * 1.1f) * 1.6f;
                float wave2 = std::cos(animFrame * 0.20f + t * 1.4f) * 2.1f;

                float xTop = cx + baseOff;
                float xMid = cx + baseOff * 1.25f + wave1;
                float xTip = cx + baseOff * 1.45f + wave2;
                float yTop = gy - 0.5f;
                float yMid = gy + 6.0f;
                float yTip = gy + 11.8f;

                auto drawTentLayer = [&](float wTop, float wMid, float tipExt, const sf::Color& col) {
                    sf::VertexArray tri(sf::PrimitiveType::Triangles, 9);
                    sf::Vector2f tl(xTop - wTop, yTop), tr(xTop + wTop, yTop);
                    sf::Vector2f ml(xMid - wMid, yMid), mr(xMid + wMid, yMid);
                    sf::Vector2f tip(xTip, yTip + tipExt);

                    tri[0].position = tl; tri[1].position = tr; tri[2].position = mr;
                    tri[3].position = tl; tri[4].position = mr; tri[5].position = ml;
                    tri[6].position = ml; tri[7].position = mr; tri[8].position = tip;
                    for (int k = 0; k < 9; k++) tri[k].color = col;
                    window.draw(tri);
                };

                drawTentLayer(1.6f, 1.25f, 0.7f, sf::Color(145, 45, 145));
                drawTentLayer(1.05f, 0.75f, 0.f, sf::Color(242, 115, 215));
            }

            // Glowing psychic almond eyes
            for (int s = -1; s <= 1; s += 2) {
                sf::ConvexShape eye(4);
                eye.setPoint(0, { cx + s * 1.8f, gy - 4.8f });
                eye.setPoint(1, { cx + s * 4.8f, gy - 6.2f });
                eye.setPoint(2, { cx + s * 5.2f, gy - 4.2f });
                eye.setPoint(3, { cx + s * 2.4f, gy - 3.3f });
                eye.setFillColor(sf::Color(155, 255, 255));
                window.draw(eye);
            }
        }
        else if (i == 2) {
            // Cyan Ghost: Spectral Lich / Wraith with tattered hood, glowing cyan eyes, phylactery wisps
            sf::CircleShape aura(14.f);
            aura.setOrigin({ 14.f, 14.f });
            aura.setPosition({ cx, gy });
            aura.setFillColor(sf::Color(45, 220, 250, 38));
            window.draw(aura);

            // Tattered spectral cloak & pointed necromancer hood
            sf::ConvexShape cloak(10);
            cloak.setPoint(0, { cx, gy - 13.5f });
            cloak.setPoint(1, { cx + 7.5f, gy - 6.5f });
            cloak.setPoint(2, { cx + 10.5f, gy + 6.f });
            cloak.setPoint(3, { cx + 7.f, gy + 12.f });
            cloak.setPoint(4, { cx + 3.5f, gy + 7.5f });
            cloak.setPoint(5, { cx, gy + 12.5f });
            cloak.setPoint(6, { cx - 3.5f, gy + 7.5f });
            cloak.setPoint(7, { cx - 7.f, gy + 12.f });
            cloak.setPoint(8, { cx - 10.5f, gy + 6.f });
            cloak.setPoint(9, { cx - 7.5f, gy - 6.5f });
            cloak.setFillColor(sf::Color(22, 62, 88, 235));
            cloak.setOutlineThickness(1.4f);
            cloak.setOutlineColor(sf::Color(75, 235, 255));
            window.draw(cloak);

            // Void face inside hood
            sf::CircleShape hoodVoid(5.2f);
            hoodVoid.setOrigin({ 5.2f, 5.2f });
            hoodVoid.setPosition({ cx, gy - 3.5f });
            hoodVoid.setFillColor(sf::Color(10, 15, 26));
            window.draw(hoodVoid);

            // Piercing glowing cyan lich eyes
            for (int s = -1; s <= 1; s += 2) {
                sf::CircleShape eyeGlow(2.8f);
                eyeGlow.setOrigin({ 2.8f, 2.8f });
                eyeGlow.setPosition({ cx + s * 2.4f, gy - 3.5f });
                eyeGlow.setFillColor(sf::Color(60, 235, 255, 110));
                window.draw(eyeGlow);

                sf::CircleShape eye(1.5f);
                eye.setOrigin({ 1.5f, 1.5f });
                eye.setPosition({ cx + s * 2.4f, gy - 3.5f });
                eye.setFillColor(sf::Color(190, 255, 255));
                window.draw(eye);
            }

            // Orbiting phylactery wisps
            for (int w = 0; w < 3; w++) {
                float wa = animFrame * 0.08f + w * (2.f * PI_F / 3.f);
                float wx = cx + std::cos(wa) * 12.f;
                float wy = gy + std::sin(wa) * 5.5f - 1.f;
                sf::ConvexShape wisp(4);
                wisp.setPoint(0, { wx, wy - 2.6f });
                wisp.setPoint(1, { wx + 2.1f, wy });
                wisp.setPoint(2, { wx, wy + 2.6f });
                wisp.setPoint(3, { wx - 2.1f, wy });
                wisp.setFillColor(sf::Color(145, 250, 255, 220));
                window.draw(wisp);
            }
        }
        else {
            // Orange Ghost: Gelatinous Cube / Mimic with teeth and translucent glowing edges
            sf::CircleShape aura(14.5f);
            aura.setOrigin({ 14.5f, 14.5f });
            aura.setPosition({ cx, gy });
            aura.setFillColor(sf::Color(255, 155, 40, 38));
            window.draw(aura);

            // Inner dense amber core
            sf::RectangleShape core({ 14.f, 14.f });
            core.setOrigin({ 7.f, 7.f });
            core.setPosition({ cx, gy });
            core.setFillColor(sf::Color(185, 82, 18, 175));
            window.draw(core);

            // Translucent glowing Gelatinous Cube outer wall
            sf::RectangleShape cube({ 21.f, 21.f });
            cube.setOrigin({ 10.5f, 10.5f });
            cube.setPosition({ cx, gy });
            cube.setFillColor(sf::Color(255, 150, 35, 115));
            cube.setOutlineThickness(1.8f);
            cube.setOutlineColor(sf::Color(255, 210, 75));
            window.draw(cube);

            // Mimic glowing eyes
            for (int s = -1; s <= 1; s += 2) {
                sf::CircleShape eye(2.3f);
                eye.setOrigin({ 2.3f, 2.3f });
                eye.setPosition({ cx + s * 4.5f, gy - 4.5f });
                eye.setFillColor(sf::Color(255, 245, 130));
                window.draw(eye);

                sf::CircleShape pupil(1.0f);
                pupil.setOrigin({ 1.0f, 1.0f });
                pupil.setPosition({ cx + s * 4.5f, gy - 4.5f });
                pupil.setFillColor(sf::Color(90, 20, 5));
                window.draw(pupil);
            }

            // Snapping jagged Mimic teeth across maw
            float jawOpen = 0.8f + 1.4f * std::abs(std::sin(animFrame * 0.16f));
            sf::RectangleShape maw({ 15.f, 3.2f + jawOpen });
            maw.setOrigin({ 7.5f, (3.2f + jawOpen) * 0.5f });
            maw.setPosition({ cx, gy + 3.5f });
            maw.setFillColor(sf::Color(48, 14, 14, 220));
            window.draw(maw);

            for (int t = 0; t < 4; t++) {
                float tx = cx - 5.2f + t * 3.4f;
                sf::ConvexShape toothTop(3);
                toothTop.setPoint(0, { tx - 1.5f, gy + 2.f - jawOpen * 0.4f });
                toothTop.setPoint(1, { tx + 1.5f, gy + 2.f - jawOpen * 0.4f });
                toothTop.setPoint(2, { tx, gy + 4.4f });
                toothTop.setFillColor(sf::Color(250, 245, 225));
                window.draw(toothTop);
            }
        }
    }
}

void drawPixelGlyph(sf::RenderWindow& window, char ch, float x, float y, float pxSize, const sf::Color& color) {
    // 3x5 bitmasks packed top-to-bottom, left-to-right (15 bits)
    std::uint16_t mask = 0;
    switch (ch) {
        case '0': mask = 0b111101101101111; break;
        case '1': mask = 0b010110010010111; break;
        case '2': mask = 0b111001111100111; break;
        case '3': mask = 0b111001111001111; break;
        case '4': mask = 0b101101111001001; break;
        case '5': mask = 0b111100111001111; break;
        case '6': mask = 0b111100111101111; break;
        case '7': mask = 0b111001001001001; break;
        case '8': mask = 0b111101111101111; break;
        case '9': mask = 0b111101111001111; break;
        case 'G': mask = 0b111100101101111; break;
        case 'O': mask = 0b111101101101111; break;
        case 'L': mask = 0b100100100100111; break;
        case 'D': mask = 0b110101101101110; break;
        case 'H': mask = 0b101101111101101; break;
        case 'P': mask = 0b111101111100100; break;
        case 'S': mask = 0b111100111001111; break;
        case 'C': mask = 0b111100100100111; break;
        case 'R': mask = 0b110101110101101; break;
        case 'E': mask = 0b111100110100111; break;
        case 'W': mask = 0b101101111111101; break;
        case 'I': mask = 0b111010010010111; break;
        case 'N': mask = 0b111101101101101; break;
        case 'A': mask = 0b010101111101101; break;
        case 'V': mask = 0b101101101101010; break;
        case 'M': mask = 0b101111101101101; break;
        case 'Y': mask = 0b101101010010010; break;
        case ':': mask = 0b000010000010000; break;
        case '-': mask = 0b000000111000000; break;
        case 'U': mask = 0b101101101101111; break;
        case 'T': mask = 0b111010010010010; break;
        case 'X': mask = 0b101101010101101; break;
        case 'F': mask = 0b111100110100100; break;
        case 'B': mask = 0b110101110101110; break;
        case 'K': mask = 0b101101110101101; break;
        case 'Q': mask = 0b111101101101110; break;
        case 'Z': mask = 0b111001010100111; break;
        case '>': mask = 0b100010001010100; break;
        default:  mask = 0; break;
    }

    sf::RectangleShape px({ pxSize, pxSize });
    px.setFillColor(color);
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
            int bit = 14 - (row * 3 + col);
            if ((mask >> bit) & 1) {
                px.setPosition({ x + col * pxSize, y + row * pxSize });
                window.draw(px);
            }
        }
    }
}

void drawPixelText(sf::RenderWindow& window, const std::string& text, float x, float y, float pxSize, const sf::Color& color) {
    float cursor = x;
    for (char ch : text) {
        if (ch != ' ') {
            drawPixelGlyph(window, ch, cursor, y, pxSize, color);
        }
        cursor += pxSize * 4.f;
    }
}

void drawHUD(sf::RenderWindow& window) {
    float hudW = Cols * Tiles;

    // Ornate dark-slate dungeon HUD banner
    sf::RectangleShape hudBg({ hudW - 6.f, heightHUD - 8.f });
    hudBg.setPosition({ 3.f, 3.f });
    hudBg.setFillColor(sf::Color(18, 14, 30));
    hudBg.setOutlineThickness(1.5f);
    hudBg.setOutlineColor(sf::Color(115, 68, 195));
    window.draw(hudBg);

    // Inner gold filigree border + bottom divider
    sf::RectangleShape innerFrame({ hudW - 12.f, heightHUD - 14.f });
    innerFrame.setPosition({ 6.f, 6.f });
    innerFrame.setFillColor(sf::Color::Transparent);
    innerFrame.setOutlineThickness(1.f);
    innerFrame.setOutlineColor(sf::Color(200, 155, 58, 175));
    window.draw(innerFrame);

    // Corner diamond rivets
    auto drawRivet = [&](float rx, float ry) {
        sf::ConvexShape r(4);
        r.setPoint(0, { rx, ry - 3.5f });
        r.setPoint(1, { rx + 3.5f, ry });
        r.setPoint(2, { rx, ry + 3.5f });
        r.setPoint(3, { rx - 3.5f, ry });
        r.setFillColor(sf::Color(235, 185, 70));
        window.draw(r);
    };
    drawRivet(7.f, 7.f);
    drawRivet(hudW - 7.f, 7.f);
    drawRivet(7.f, heightHUD - 7.f);
    drawRivet(hudW - 7.f, heightHUD - 7.f);

    // Left: Paladin Shields for remaining lives
    drawPixelText(window, "HP", 16.f, 17.f, 2.6f, sf::Color(215, 185, 115));
    for (int i = 0; i < 3; i++) {
        float sx = 46.f + i * 20.f;
        float sy = 24.f;
        bool active = (i < lives);

        sf::ConvexShape shield(5);
        shield.setPoint(0, { sx - 6.f, sy - 7.f });
        shield.setPoint(1, { sx + 6.f, sy - 7.f });
        shield.setPoint(2, { sx + 6.f, sy + 1.f });
        shield.setPoint(3, { sx, sy + 8.f });
        shield.setPoint(4, { sx - 6.f, sy + 1.f });
        shield.setFillColor(active ? sf::Color(195, 38, 60) : sf::Color(35, 30, 48));
        shield.setOutlineThickness(1.2f);
        shield.setOutlineColor(active ? sf::Color(255, 215, 75) : sf::Color(75, 68, 95));
        window.draw(shield);

        if (active) {
            sf::RectangleShape crestV({ 2.f, 8.f });
            crestV.setOrigin({ 1.f, 4.f });
            crestV.setPosition({ sx, sy });
            crestV.setFillColor(sf::Color(255, 225, 115));
            window.draw(crestV);
        }
    }

    // Center: Gold Coin icon + Score
    float coinX = 195.f;
    float coinY = 24.f;
    sf::CircleShape hudCoin(6.5f);
    hudCoin.setOrigin({ 6.5f, 6.5f });
    hudCoin.setPosition({ coinX, coinY });
    hudCoin.setFillColor(sf::Color(255, 215, 0));
    hudCoin.setOutlineThickness(1.2f);
    hudCoin.setOutlineColor(sf::Color(175, 118, 12));
    window.draw(hudCoin);

    sf::CircleShape hudCoinIn(3.5f);
    hudCoinIn.setOrigin({ 3.5f, 3.5f });
    hudCoinIn.setPosition({ coinX, coinY });
    hudCoinIn.setFillColor(sf::Color(255, 240, 145));
    window.draw(hudCoinIn);

    std::string scoreStr = std::to_string(score);
    drawPixelText(window, "GOLD " + scoreStr, 210.f, 17.f, 2.8f, sf::Color(255, 225, 95));

    // Right: Active D20 Curse Timer OR Dungeon Treasure Progress Bar
    float barX = 425.f;
    float barY = 18.f;
    float barW = 122.f;
    float barH = 12.f;

    sf::RectangleShape barBg({ barW, barH });
    barBg.setPosition({ barX, barY });
    barBg.setFillColor(sf::Color(12, 10, 20));
    barBg.setOutlineThickness(1.2f);
    barBg.setOutlineColor(sf::Color(150, 105, 220));
    window.draw(barBg);

    if (blueTimer > 0) {
        float ratio = std::max(0.f, std::min(1.f, static_cast<float>(blueTimer) / static_cast<float>(blueFrames)));
        sf::RectangleShape barFill({ (barW - 4.f) * ratio, barH - 4.f });
        barFill.setPosition({ barX + 2.f, barY + 2.f });
        barFill.setFillColor(sf::Color(85, 220, 255));
        window.draw(barFill);

        float pulse = 0.5f + 0.5f * std::sin(animFrame * 0.25f);
        drawD20(window, 408.f, 24.f, 7.2f, animFrame * 0.09f, pulse);
    }
    else {
        float collected = (totalPellets > 0)
            ? static_cast<float>(totalPellets - pellets) / static_cast<float>(totalPellets)
            : 0.f;
        collected = std::max(0.f, std::min(1.f, collected));

        sf::RectangleShape barFill({ (barW - 4.f) * collected, barH - 4.f });
        barFill.setPosition({ barX + 2.f, barY + 2.f });
        barFill.setFillColor(sf::Color(235, 185, 55));
        window.draw(barFill);

        // Mini arcane gem icon
        sf::ConvexShape gem(4);
        gem.setPoint(0, { 408.f, 16.f });
        gem.setPoint(1, { 415.f, 24.f });
        gem.setPoint(2, { 408.f, 32.f });
        gem.setPoint(3, { 401.f, 24.f });
        gem.setFillColor(sf::Color(165, 95, 255));
        gem.setOutlineThickness(1.f);
        gem.setOutlineColor(sf::Color(235, 195, 95));
        window.draw(gem);
    }
}

void drawGame(sf::RenderWindow& window)
{
    // Deep dungeon obsidian (#0D0B14)
    window.clear(sf::Color(13, 11, 20));
    switch (gameState) {
    case MENU:
        drawMenu(window);
        break;

    case PLAYING:
        drawHUD(window);
        drawMaze(window);
        drawVisualEffects(window);
        drawPlayer(window);
        drawGhosts(window);
        break;

    case GAME_OVER:
        drawGameOver(window);
        break;
    }
    window.display();
}

void drawMenu(sf::RenderWindow& window) 
{
    sf::RectangleShape card({ 340.f, 260.f });
    card.setPosition({ 115.f, 180.f });
    card.setFillColor(sf::Color(22, 18, 36));
    card.setOutlineThickness(2.f);
    card.setOutlineColor(sf::Color(218, 172, 70));
    window.draw(card);

    drawPixelText(window, "DUNGEON MENU", 168.f, 205.f, 4.f, sf::Color(255, 215, 75));

    const string labels[3] = { "NEW GAME", "CONTINUE", "EXIT" };
    for (int i = 0; i < 3; i++) {
        float y = 265.f + i * 45.f;
        sf::Color col = (i == menuChoice) ? sf::Color(255, 225, 95) : sf::Color(170, 160, 195);
        string prefix = (i == menuChoice) ? "> " : "  ";
        drawPixelText(window, prefix + labels[i], 185.f, y, 3.5f, col);
    }

    if (noSavedGame) {
        drawPixelText(window, "NO SAVED GAME", 155.f, 415.f, 3.f, sf::Color(245, 95, 115));
    }
}

void drawGameOver(sf::RenderWindow& window) {
    string title = (pellets <= 0 && lives > 0) ? "YOU WIN" : "GAME OVER";
    sf::Color titleCol = (pellets <= 0 && lives > 0) ? sf::Color(255, 220, 80) : sf::Color(240, 80, 100);

    drawPixelText(window, title, 185.f, 230.f, 4.5f, titleCol);
    drawPixelText(window, "GOLD " + to_string(score), 195.f, 290.f, 3.8f, sf::Color(255, 235, 130));
    drawPixelText(window, "PRESS ENTER", 170.f, 355.f, 3.2f, sf::Color(150, 225, 255));
}
