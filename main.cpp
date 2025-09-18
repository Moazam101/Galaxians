// Moazam Mustafa

#include "SSDL.h"
#include <vector>
#include <chrono>

using namespace std;
using namespace chrono;

//structs for the game objects
struct GameObject 
{
    int x, y, width, height;
    bool isAttacking;  //this indicates if the enemy is actively attacking the player
    SSDL_Sprite sprite; //sprite for the game object
};

//struct for the stars in the background
struct Star 
{
    int x, y;
};

//store the functions here
void drawGameObject(GameObject& obj); 
void updateEnemies(vector<GameObject>& enemies, vector<GameObject>& attackingEnemies, bool& newRowPending, SSDL_Sound& newRowSound);
bool isColliding(const GameObject& a, const GameObject& b);
void movePlayer(GameObject& player, int speed);
void updateBullets(vector<GameObject>& bullets, vector<GameObject>& enemies, vector<GameObject>& attackingEnemies, vector<GameObject>& enemyBullets, int& score, SSDL_Sound& explosionSound);
void updateAttackingEnemies(vector<GameObject>& attackingEnemies, const GameObject& player, vector<GameObject>& enemyBullets, steady_clock::time_point& lastEnemyShootTime, int enemyShootDelaySeconds, SSDL_Sound& enemyLaserSound);
void updateAndDrawStars(vector<Star>& stars, int windowWidth, int windowHeight);

int main(int argc, char** argv) 
{
    SSDL_SetWindowTitle("Galaxy by Moazam");

    const SSDL_Font FONT = SSDL_OpenFont("Public Pixel.ttf", 18);
    SSDL_SetFont(FONT);

    SSDL_SetWindowSize(800, 500);

    int windowWidth = SSDL_GetWindowWidth();
    int windowHeight = SSDL_GetWindowHeight();

    //setup of the stars in the background
    vector<Star> stars(100); 
    for (auto& star : stars) 
    {
        star.x = rand() % windowWidth;
        star.y = rand() % windowHeight;
    }

    //load the background music and play it here
    //SSDL_Music backgroundMusic = SSDL_LoadMUS("media/Music.wav");
    //SSDL_PlayMusic(backgroundMusic);
  
    //intro screen for the game 
    while (SSDL_IsNextFrame()) 
    {
        SSDL_RenderClear();
        updateAndDrawStars(stars, windowWidth, windowHeight); 

        for (auto& star : stars) 
        {
            star.y += 2;
            if (star.y > windowHeight) 
            {
                star.y = 0;
                star.x = rand() % windowWidth;
            }
        }

        //menu text here
        SSDL_RenderTextCentered("Galaxy", windowWidth / 2, windowHeight/ 2 - 45);
        SSDL_RenderTextCentered("By Moazam\n", windowWidth / 2, windowHeight / 2 - 20);
        SSDL_RenderTextCentered("Press any button to continue", windowWidth / 2, windowHeight / 2 + 20);

        // Wait for any key press to start the game
        if (SSDL_WaitKey()) break;
    }

    //setup for the player 
    GameObject player = 
    {windowWidth / 2 - 20, windowHeight - 100, 40, 40, false }; //center the player
    player.sprite = SSDL_LoadImage("media/MainShip.png");
    SSDL_SetSpriteSize(player.sprite, 40, 40);

    //load the sound effects
    SSDL_Sound laserSound = SSDL_LoadWAV("media/Laser.wav");
    SSDL_Sound explosionSound = SSDL_LoadWAV("media/Explosion.wav");
    SSDL_Sound enemyLaserSound = SSDL_LoadWAV("media/EnemyLaser.wav");
    SSDL_Sound newRowSound = SSDL_LoadWAV("media/NewRow.wav");
    SSDL_Sound gameOverSound = SSDL_LoadWAV("media/GameOver.wav");

    //setup for the enemy 
    vector<GameObject> enemies;
    vector<GameObject> attackingEnemies; //enemies that actively attack the player
    int numRows = 4;
    int numCols = 10; 
    int enemyWidth = 40;
    int enemyHeight = 40;
    int startX = (windowWidth - (numCols * (enemyWidth + 20))) / 2; //center the enemies horizontally
    int startY = 50;

    vector<SSDL_Sprite> enemySprites = 
    {
        SSDL_LoadImage("media/FlagShip.png"),
        SSDL_LoadImage("media/Blue.png"),
        SSDL_LoadImage("media/Purple.png"),
        SSDL_LoadImage("media/Red.png")
    };

    for (int row = 0; row < numRows; ++row) 
    {
        for (int col = 0; col < numCols; ++col) 
        {
            GameObject enemy = 
            {startX + col * 60, startY + row * 50, enemyWidth, enemyHeight, false };
            enemy.sprite = enemySprites[row];
            SSDL_SetSpriteSize(enemy.sprite, enemyWidth, enemyHeight);
            enemies.push_back(enemy);
        }
    }

    //the variables for the enemy movement
    int enemyDirection = 1; // 1 = right, -1 = left
    bool newRowPending = false; //this is like a flag to indicate if a new row of enemies should appear

    //setup for the bullets
    vector<GameObject> bullets;
    vector<GameObject> enemyBullets;
    bool canShoot = true;

    //score setup
    int score = 0;

    //setup for the delay of the spawn of enemies and when enemies attack
    steady_clock::time_point lastAttackTime = steady_clock::now();
    const int ATTACK_DELAY_SECONDS = 3;
    const int ENEMY_SHOOT_DELAY_SECONDS = 2;
    steady_clock::time_point lastEnemyShootTime = steady_clock::now();

    //game loop
    while (SSDL_IsNextFrame()) 
    {
        //clear screen
        SSDL_RenderClear();

        //update and draw the stars for the background
        updateAndDrawStars(stars, windowWidth, windowHeight);

        //this is important to handle all events
        SSDL_DefaultEventHandler();

        //the player movement
        movePlayer(player, 5);

        //boundary checks for the player
        if (player.x < 0) player.x = 0;
        if (player.x + player.width > windowWidth) player.x = windowWidth - player.width;

        //player shooting
        if (SSDL_IsKeyPressed(SDLK_SPACE) && canShoot) 
        {
            GameObject bullet = 
            {player.x + player.width / 2 - 5, player.y, 10, 20, false };
            bullets.push_back(bullet);
            SSDL_PlaySound(laserSound); //play laser sound every time player shoots
            canShoot = false;
        }
        if (!SSDL_IsKeyPressed(SDLK_SPACE)) 
        {canShoot = true;}

        //update and draw the bullets
        updateBullets(bullets, enemies, attackingEnemies, enemyBullets, score, explosionSound);
        for (auto& bullet : bullets) 
        {
            drawGameObject(bullet);
        }
        for (auto& bullet : enemyBullets) 
        {
            drawGameObject(bullet);
        }

        //update and draw the enemies
        updateEnemies(enemies, attackingEnemies, newRowPending, newRowSound);
        for (auto& enemy : enemies) 
        {
            drawGameObject(enemy);
        }

        //update and draw the attacking enemies
        updateAttackingEnemies(attackingEnemies, player, enemyBullets, lastEnemyShootTime, ENEMY_SHOOT_DELAY_SECONDS, enemyLaserSound);
        for (auto& attackingEnemy : attackingEnemies) 
        {
            drawGameObject(attackingEnemy);
        }

        //random enemy to go after player
        if (!enemies.empty() && attackingEnemies.size() < 1) 
        {
            steady_clock::time_point currentTime = steady_clock::now();
            if (duration_cast<seconds>(currentTime - lastAttackTime).count() >= ATTACK_DELAY_SECONDS) 
            {
                int randomIndex = rand() % enemies.size();
                GameObject attackingEnemy = enemies[randomIndex];
                attackingEnemy.isAttacking = true;
                attackingEnemies.push_back(attackingEnemy);
                enemies.erase(enemies.begin() + randomIndex);
                lastAttackTime = currentTime;
            }
        }

        //draw the player
        drawGameObject(player);

        //draw the score
        SSDL_RenderText("Score: " + to_string(score), 10, 10);

        //check the collision between player and enemies
        for (auto& enemy : enemies) 
        {
            if (isColliding(player, enemy)) 
            {
                SSDL_PlaySound(gameOverSound); //play the game over sound effect when you lose 
                SSDL_RenderTextCentered("Game Over!", windowWidth / 2, windowHeight / 2 - 45);
                SSDL_WaitKey();
                return 0;
            }
        }
        for (auto& attackingEnemy : attackingEnemies) 
        {
            if (isColliding(player, attackingEnemy)) 
            {
                SSDL_PlaySound(gameOverSound);
                SSDL_RenderTextCentered("Game Over!", windowWidth / 2, windowHeight / 2 - 45);
                SSDL_WaitKey();
                return 0;
            }
        }
        for (auto& bullet : enemyBullets) 
        {
            if (isColliding(player, bullet)) 
            {
                SSDL_PlaySound(gameOverSound); 
                SSDL_RenderTextCentered("Game Over!", windowWidth / 2, windowHeight / 2 - 45);
                SSDL_WaitKey();
                return 0;
            }
        }
    }

    return 0;
}

void drawGameObject(GameObject& obj) 
{ 
    if (obj.sprite != nullptr) 
    {
        SSDL_SetSpriteLocation(obj.sprite, obj.x, obj.y);
        SSDL_RenderSprite(obj.sprite);
    }
    else 
    {
        SSDL_RenderFillRect(obj.x, obj.y, obj.width, obj.height);
    }
}

void updateEnemies(vector<GameObject>& enemies, vector<GameObject>& attackingEnemies, bool& newRowPending, SSDL_Sound& newRowSound) {
    //move enemies left and right
    static int direction = 1; // 1 = right, -1 = left
    const int speed = 1; //slow down the movement

    for (auto& enemy : enemies) 
    {
        enemy.x += speed * direction;
    }

    //check for boundary collisions and reverse direction if needed
    for (auto& enemy : enemies) 
    {
        if (enemy.x < 0 || enemy.x + enemy.width > SSDL_GetWindowWidth()) 
        {
            direction *= -1;
            break;
        }
    }

    //check if all enemies are dead, and a new set of rows needs to be added
    if (enemies.empty() && !newRowPending) 
    {
        newRowPending = true;
        //add 4 new rows of enemies from the right side of the screen
        int startX = SSDL_GetWindowWidth();
        int startY = 50;
        int numRows = 4;
        int numCols = 10; 

        vector<SSDL_Sprite> enemySprites = 
        {
            SSDL_LoadImage("media/FlagShip.png"),
            SSDL_LoadImage("media/Blue.png"),
            SSDL_LoadImage("media/Purple.png"),
            SSDL_LoadImage("media/Red.png")
        };

        for (int row = 0; row < numRows; ++row) 
        {
            for (int col = 0; col < numCols; ++col) 
            {
                GameObject enemy = 
                { startX + col * 60, startY + row * 50, 40, 40, false };
                enemy.sprite = enemySprites[row];
                SSDL_SetSpriteSize(enemy.sprite, 40, 40);
                enemies.push_back(enemy);
            }
        }

        //play new row sound effect when new enemies appear
        SSDL_PlaySound(newRowSound);
    }

    //move the new rows of enemies left until they are in position
    if (newRowPending) 
    {
        bool allInPosition = true; //tracks whether all new enemies are aligned
        for (auto& enemy : enemies) 
        {
            //calculate the target X position for each enemy
            int colIndex = (&enemy - &enemies[0]) % 10; 
            int targetX = 50 + (enemy.width + 20) * colIndex;

            if (enemy.x > targetX) 
            {
                enemy.x -= 2; //move left slowly toward target position
                allInPosition = false;
            }
            else if (enemy.x < targetX) 
            {
                enemy.x += 2; //correct if slightly overshot
                allInPosition = false;
            }
        }

        //once all enemies are in position, stop the new row movement
        if (allInPosition) 
        {
            newRowPending = false;
        }
    }
}

bool isColliding(const GameObject& a, const GameObject& b) 
{
    return a.x < b.x + b.width &&
        a.x + a.width > b.x &&
        a.y < b.y + b.height &&
        a.y + a.height > b.y;
}

void movePlayer(GameObject& player, int speed) 
{
    if (SSDL_IsKeyPressed(SDLK_LEFT)) player.x -= speed;
    if (SSDL_IsKeyPressed(SDLK_RIGHT)) player.x += speed;
    SSDL_SetSpriteLocation(player.sprite, player.x, player.y);
}

void updateBullets(vector<GameObject>& bullets, vector<GameObject>& enemies, vector<GameObject>& attackingEnemies, vector<GameObject>& enemyBullets, int& score, SSDL_Sound& explosionSound) {
    //move bullets up
    for (auto& bullet : bullets) 
    {
        bullet.y -= 10;
    }

    //remove bullets that go off screen
    bullets.erase(remove_if(bullets.begin(), bullets.end(), [](const GameObject& bullet) 
        {
        return bullet.y + bullet.height < 0;
        }), bullets.end());

    //move enemy bullets down
    for (auto& bullet : enemyBullets) 
    {
        bullet.y += 5;
    }

    //remove enemy bullets that go off screen
    enemyBullets.erase(remove_if(enemyBullets.begin(), enemyBullets.end(), [](const GameObject& bullet) 
        {
        return bullet.y > SSDL_GetWindowHeight();
        }), enemyBullets.end());

    //check for collisions with enemies
    for (auto it = bullets.begin(); it != bullets.end(); ) 
    {
        bool bulletRemoved = false;
        for (auto enemyIt = enemies.begin(); enemyIt != enemies.end(); ++enemyIt)
        {
            if (isColliding(*it, *enemyIt)) 
            {
                //play explosion sound effect when an enemy dies
                SSDL_PlaySound(explosionSound);

                //calculate score based on enemy row
                int row = (enemyIt->y - 50) / 50;
                switch (row)
                 {
                case 0: score += 400; break;
                case 1: score += 300; break;
                case 2: score += 200; break;
                case 3: score += 100; break;
                }
                enemies.erase(enemyIt);
                it = bullets.erase(it);
                bulletRemoved = true;
                break;
            }
        }
        if (!bulletRemoved) 
        {
            ++it;
        }
    }

    //check for collisions with attacking enemies
    for (auto it = bullets.begin(); it != bullets.end(); ) 
    {
        bool bulletRemoved = false;
        for (auto enemyIt = attackingEnemies.begin(); enemyIt != attackingEnemies.end(); ++enemyIt) 
        {
            if (isColliding(*it, *enemyIt)) 
            {
                //play explosion sound effect
                SSDL_PlaySound(explosionSound);

                attackingEnemies.erase(enemyIt);
                it = bullets.erase(it);
                bulletRemoved = true;
                break;
            }
        }
        if (!bulletRemoved) 
        {
            ++it;
        }
    }
}

void updateAttackingEnemies(vector<GameObject>& attackingEnemies, const GameObject& player, vector<GameObject>& enemyBullets, steady_clock::time_point& lastEnemyShootTime, int enemyShootDelaySeconds, SSDL_Sound& enemyLaserSound) {
    //move attacking enemies towards the player
    int speed = 1; 
    steady_clock::time_point currentTime = steady_clock::now();

    for (auto& enemy : attackingEnemies)
    {
        if (enemy.x < player.x) 
        {
            enemy.x += speed;  //move towards the player's position
        }
        else if (enemy.x > player.x) 
        {
            enemy.x -= speed;  
        }
        enemy.y += speed; 

        //enemy Shooting
        if (duration_cast<seconds>(currentTime - lastEnemyShootTime).count() >= enemyShootDelaySeconds) 
        {
            GameObject enemyBullet = 
            { enemy.x + enemy.width / 2 - 5, enemy.y + enemy.height, 10, 20, false };
            enemyBullets.push_back(enemyBullet);
            SSDL_PlaySound(enemyLaserSound); // Play enemy laser sound effect
            lastEnemyShootTime = currentTime;
        }
    }

    //remove attacking enemies that go off screen
    attackingEnemies.erase(remove_if(attackingEnemies.begin(), attackingEnemies.end(), [](const GameObject& enemy) {
        return enemy.y > SSDL_GetWindowHeight();
        }), attackingEnemies.end());
}

//function to draw the stars in the background and update them
void updateAndDrawStars(vector<Star>& stars, int windowWidth, int windowHeight) 
{
    for (auto& star : stars) 
    {
        //move stars down
        star.y += 2;

        //reset star position if it goes off screen
        if (star.y > windowHeight) 
        {
            star.y = 0;
            star.x = rand() % windowWidth;
        }

        //draw star
        SSDL_RenderDrawPoint(star.x, star.y);
    }
}











