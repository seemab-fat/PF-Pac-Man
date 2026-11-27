#include <SFML/Graphics.hpp>
#include <optional>

// Function prototypes (Feature 1 & Feature 10)
void handleInput(sf::RenderWindow& window);
void updateGame();
void drawGame(sf::RenderWindow& window);

int main() {
    sf::RenderWindow window(sf::VideoMode({ 570, 680 }), "Pac-Man");
    window.setFramerateLimit(60);

    while (window.isOpen()) {
        handleInput(window);
        updateGame();
        drawGame(window);
    }

    return 0;
}

void handleInput(sf::RenderWindow& window) {
    while (const std::optional event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
        }
    }
}

void updateGame() {
    // Movement, ghosts, collisions, and score will go here
}

void drawGame(sf::RenderWindow& window) {
    window.clear(sf::Color(15, 20, 45)); // Dark blue background
    // Maze, pellets, player, ghosts, and HUD will be drawn here
    window.display();
}