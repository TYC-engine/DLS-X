#include "libs/DGL.hpp"

int main()
{
    DLG::Window window("My First Game", 800, 600);

    float playerX = 100;
    float playerY = 100;
    float speed = 200;

    while (window.isOpen())
    {
        window.pollEvents();

        float dt = window.deltaTime();

        if (window.keyDown('W')) playerY -= speed * dt;
        if (window.keyDown('S')) playerY += speed * dt;
        if (window.keyDown('A')) playerX -= speed * dt;
        if (window.keyDown('D')) playerX += speed * dt;

        window.clear({25, 28, 38});

        window.fillRect(
            (int)playerX,
            (int)playerY,
            50, 50,
            {80, 160, 255}
        );

        window.drawText(10, 10, "DLG 1.0", DLG::Colors::White, 2);

        window.display();
    }

    return 0;
}
