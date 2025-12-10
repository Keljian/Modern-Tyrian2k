#include "authentic_game_logic.h"
#include "core/feature_flags.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace tyrian::logic {

// Global game state instance
std::unique_ptr<GameState> g_gameState;

// Deterministic RNG implementation (exact original algorithm)
static uint32_t rng_state = 0;

uint32_t GameState::random() {
    // Original Tyrian RNG: Simple linear congruential generator
    rng_state = rng_state * 1103515245 + 12345;
    return (rng_state >> 16) & 0x7FFF;
}

void GameState::seedRandom(uint32_t seed) {
    rng_state = seed ? seed : 1;  // Original behavior
}

GameState::GameState() {
    initialize();
}

void GameState::initialize() {
    std::cout << "[GameState] Initializing authentic OpenTyrian game logic\n";
    
    // Initialize arrays with original limits
    players.resize(2);  // Support 2 players
    enemies.resize(MAX_ENEMIES);
    playerShots.resize(MAX_PLAYER_SHOTS);
    enemyShots.resize(MAX_ENEMY_SHOTS);
    events.resize(200);  // Reasonable event limit
    
    // Reset game state
    reset();
    
    std::cout << "[GameState] Initialized with original limits:\n";
    std::cout << "  Enemies: " << MAX_ENEMIES << "\n";
    std::cout << "  Player shots: " << MAX_PLAYER_SHOTS << "\n";
    std::cout << "  Enemy shots: " << MAX_ENEMY_SHOTS << "\n";
    std::cout << "  Screen: " << VGA_WIDTH << "x" << VGA_HEIGHT << "\n";
    std::cout << "  Logic rate: " << LOGIC_HZ << "Hz (" << LOGIC_TIMESTEP * 1000.0 << "ms)\n";
}

void GameState::reset() {
    // Clear all game objects
    for (auto& player : players) {
        memset(&player, 0, sizeof(Player));
        player.is_alive = 1;  // Players start alive
        player.shield = 100;
        player.shield_max = 100;
        player.armor = 10;
        player.x = VGA_WIDTH / 2;
        player.y = VGA_HEIGHT - 50;
        player.shot_hit_area_x = 15;
        player.shot_hit_area_y = 15;
    }
    
    for (auto& enemy : enemies) {
        memset(&enemy, 0, sizeof(Enemy));
    }
    
    for (auto& shot : playerShots) {
        memset(&shot, 0, sizeof(Shot));
        shot.owner = 0;  // Mark as player shot
    }
    
    for (auto& shot : enemyShots) {
        memset(&shot, 0, sizeof(Shot));
        shot.owner = 1;  // Mark as enemy shot
    }
    
    for (auto& event : events) {
        memset(&event, 0, sizeof(Event));
    }
    
    // Reset game status
    currentLevel = 1;
    currentEpisode = 1;
    difficulty = DIFFICULTY_NORMAL;
    frameNumber = 0;
    gameTime = 0.0;
    gameOver = false;
    paused = false;
    
    score = 0;
    highScore = 0;
    lives = 3;
    continues = 3;
    
    // Reset input
    memset(&input, 0, sizeof(Input));
    memset(&previousInput, 0, sizeof(Input));
    
    // Initialize RNG with deterministic seed
    seedRandom(0x12345678);
    
    // Reset shot availability arrays
    memset(shotMultiPos, 0, sizeof(shotMultiPos));
    memset(enemyShotAvail, 0, sizeof(enemyShotAvail));
    memset(playerShotAvail, 0, sizeof(playerShotAvail));
    
    std::cout << "[GameState] Reset complete - ready for authentic gameplay\n";
}

void GameState::update(double deltaTime) {
    if (paused || gameOver) return;
    
    // Update frame counter and game time
    frameNumber++;
    gameTime += deltaTime;
    
    // Update game systems in original order
    handleInput();
    updatePlayerMovement();
    updatePlayerWeapons();
    updateEnemyAI();
    updateShotMovement();
    updateCollisions();
    processEvents();
    updateScore();
}

void GameState::handleInput() {
    // Store previous input
    previousInput = input;
    
    // Original input handling (direct mapping)
    // This would connect to SDL2 input system
    // For now, maintaining the structure for integration
}

void GameState::updatePlayerMovement() {
    for (auto& player : players) {
        if (!player.is_alive || player.exploding_ticks > 0) continue;
        
        // Original movement: direct position manipulation
        if (input.up) player.y -= CURRENT_KEY_SPEED;
        if (input.down) player.y += CURRENT_KEY_SPEED;
        if (input.left) player.x -= CURRENT_KEY_SPEED;
        if (input.right) player.x += CURRENT_KEY_SPEED;
        
        // Apply knockback velocity from enemy hits
        if (player.x_velocity != 0 || player.y_velocity != 0) {
            player.x += player.x_velocity;
            player.y += player.y_velocity;
            
            // Friction
            player.x_velocity = (player.x_velocity * 7) / 8;
            player.y_velocity = (player.y_velocity * 7) / 8;
            
            // Stop when very small
            if (abs(player.x_velocity) < 2) player.x_velocity = 0;
            if (abs(player.y_velocity) < 2) player.y_velocity = 0;
        }
        
        // Screen boundaries (original values)
        player.x = std::clamp(player.x, 0, VGA_WIDTH_PLAYABLE);
        player.y = std::clamp(player.y, 0, VGA_HEIGHT_PLAYABLE);
        
        // Update position history for trails
        for (int i = 19; i > 0; i--) {
            player.old_x[i] = player.old_x[i-1];
            player.old_y[i] = player.old_y[i-1];
        }
        player.old_x[0] = player.x;
        player.old_y[0] = player.y;
        
        // Update movement tracking
        player.last_x_move = player.x - player.last_x_move;
        player.last_y_move = player.y - player.last_y_move;
        player.last_x_move = player.x;
        player.last_y_move = player.y;
    }
}

void GameState::updatePlayerWeapons() {
    for (auto& player : players) {
        if (!player.is_alive || player.exploding_ticks > 0) continue;
        
        // Handle weapon firing
        if (input.fire) {
            // Find available shot slot
            for (int i = 0; i < MAX_PLAYER_SHOTS; i++) {
                if (playerShotAvail[i]) {
                    Shot& shot = playerShots[i];
                    memset(&shot, 0, sizeof(Shot));
                    
                    // Position shot at player
                    shot.sx = player.x;
                    shot.sy = player.y - 10;
                    
                    // Set shot velocity (upward by default)
                    shot.sxm = 0;
                    shot.sym = -500;  // Original shot speed
                    
                    // Set shot properties
                    shot.shottype = player.front_weapon.id;
                    shot.shotdamage = 10;  // Base damage
                    shot.owner = 0;  // Player shot
                    shot.port = 0;  // Front weapon
                    
                    playerShotAvail[i] = false;
                    break;
                }
            }
        }
    }
}

void GameState::updateEnemyAI() {
    for (auto& enemy : enemies) {
        if (enemy.armorleft == 0) continue;
        
        // Update enemy movement (original AI algorithm)
        updateEnemyMovement(enemy);
        
        // Update enemy weapons
        updateEnemyWeapons(enemy);
        
        // Update animation
        if (++enemy.enemycycle >= 70) {  // 1 second at 70Hz
            enemy.enemycycle = 0;
            if (enemy.enemyanimtype < 20) {
                enemy.enemyanimtype++;
            }
        }
    }
}

void GameState::updateEnemyMovement(Enemy& enemy) {
    // Original enemy AI movement algorithm
    if (enemy.xaccel && enemy.xaccel - 89 > random() % 11) {
        if (players[0].x > enemy.ex) {
            if (enemy.exc < enemy.xaccel - 89)
                enemy.exc++;
        } else {
            if (enemy.exc >= 0 || -enemy.exc < enemy.xaccel - 89)
                enemy.exc--;
        }
    }
    
    // Similar logic for Y acceleration
    if (enemy.yaccel && enemy.yaccel - 89 > random() % 11) {
        if (players[0].y > enemy.ey) {
            if (enemy.eyc < enemy.yaccel - 89)
                enemy.eyc++;
        } else {
            if (enemy.eyc >= 0 || -enemy.eyc < enemy.yaccel - 89)
                enemy.eyc--;
        }
    }
    
    // Apply acceleration to velocity
    if (enemy.excc > 0) {
        enemy.excc--;
    } else {
        if (enemy.exc > 0) {
            enemy.exc--;
        } else if (enemy.exc < 0) {
            enemy.exc++;
        }
    }
    
    if (enemy.eycc > 0) {
        enemy.eycc--;
    } else {
        if (enemy.eyc > 0) {
            enemy.eyc--;
        } else if (enemy.eyc < 0) {
            enemy.eyc++;
        }
    }
    
    // Update position
    enemy.ex += enemy.exc;
    enemy.ey += enemy.eyc;
    
    // Apply boundaries
    if (enemy.xminbounce != 0 || enemy.xmaxbounce != 0) {
        if (enemy.ex < enemy.xminbounce) {
            enemy.ex = enemy.xminbounce;
            enemy.exc = -enemy.exc;
        } else if (enemy.ex > enemy.xmaxbounce) {
            enemy.ex = enemy.xmaxbounce;
            enemy.exc = -enemy.exc;
        }
    }
    
    if (enemy.yminbounce != 0 || enemy.ymaxbounce != 0) {
        if (enemy.ey < enemy.yminbounce) {
            enemy.ey = enemy.yminbounce;
            enemy.eyc = -enemy.eyc;
        } else if (enemy.ey > enemy.ymaxbounce) {
            enemy.ey = enemy.ymaxbounce;
            enemy.eyc = -enemy.eyc;
        }
    }
}

void GameState::updateEnemyWeapons(Enemy& enemy) {
    // Original enemy firing logic
    for (int weapon = 0; weapon < 3; weapon++) {
        if (enemy.tur[weapon] == 0) continue;
        
        if (--enemy.eshotwait[weapon] == 0) {
            // Find available enemy shot slot
            for (int i = 0; i < MAX_ENEMY_SHOTS; i++) {
                if (enemyShotAvail[i]) {
                    Shot& shot = enemyShots[i];
                    memset(&shot, 0, sizeof(Shot));
                    
                    // Position shot at enemy
                    shot.sx = enemy.ex + enemy.mapoffset;
                    shot.sy = enemy.ey;
                    
                    // Set shot velocity toward player
                    int dx = players[0].x - shot.sx;
                    int dy = players[0].y - shot.sy;
                    int dist = std::max(abs(dx), abs(dy));
                    
                    if (dist > 0) {
                        shot.sxm = (dx * 200) / dist;  // Enemy shot speed
                        shot.sym = (dy * 200) / dist;
                    }
                    
                    shot.shottype = enemy.tur[weapon];
                    shot.shotdamage = 5;  // Base enemy damage
                    shot.owner = 1;  // Enemy shot
                    shot.port = weapon;
                    
                    enemyShotAvail[i] = false;
                    break;
                }
            }
            
            // Reset fire rate with difficulty scaling
            enemy.eshotwait[weapon] = enemy.freq[weapon];
            if (difficulty > DIFFICULTY_NORMAL) {
                enemy.eshotwait[weapon] = (enemy.eshotwait[weapon] / 2) + 1;
                if (difficulty > DIFFICULTY_MANIACAL)
                    enemy.eshotwait[weapon] = (enemy.eshotwait[weapon] / 2) + 1;
            }
        }
    }
}

void GameState::updateShotMovement() {
    // Update player shots
    for (auto& shot : playerShots) {
        if (playerShotAvail[&shot - &playerShots[0]]) continue;
        
        updateShotPhysics(shot);
        
        // Remove if off screen
        if (shot.sx < -50 || shot.sx > VGA_WIDTH + 50 ||
            shot.sy < -50 || shot.sy > VGA_HEIGHT + 50) {
            playerShotAvail[&shot - &playerShots[0]] = true;
        }
    }
    
    // Update enemy shots
    for (auto& shot : enemyShots) {
        if (enemyShotAvail[&shot - &enemyShots[0]]) continue;
        
        updateShotPhysics(shot);
        
        // Remove if off screen
        if (shot.sx < -50 || shot.sx > VGA_WIDTH + 50 ||
            shot.sy < -50 || shot.sy > VGA_HEIGHT + 50) {
            enemyShotAvail[&shot - &enemyShots[0]] = true;
        }
    }
}

void GameState::updateShotPhysics(Shot& shot) {
    // Original shot physics with acceleration
    shot.shotXC += shot.shotXC;
    shot.sx += shot.sxm;
    
    shot.shotYC += shot.shotYC;
    shot.sy += shot.sym;
    
    // Complicated movement patterns
    if (shot.shotComplicated != 0) {
        shot.shotDevX += shot.shotDirX;
        shot.sx += shot.shotDevX;
        if (abs(shot.shotDevX) == shot.shotCirSizeX)
            shot.shotDirX = -shot.shotDirX;
        
        shot.shotDevY += shot.shotDirY;
        shot.sy += shot.shotDevY;
        if (abs(shot.shotDevY) == shot.shotCirSizeY)
            shot.shotDirY = -shot.shotDirY;
    }
}

void GameState::updateCollisions() {
    // Player shots vs enemies
    for (auto& shot : playerShots) {
        if (playerShotAvail[&shot - &playerShots[0]]) continue;
        
        for (auto& enemy : enemies) {
            if (enemy.armorleft == 0) continue;
            
            if (checkEnemyPlayerShotCollision(enemy, shot)) {
                // Apply damage
                enemy.armorleft -= shot.shotdamage;
                
                // Remove shot
                playerShotAvail[&shot - &playerShots[0]] = true;
                
                // Score increase
                score += getEnemyScoreValue(enemy);
                
                // Create explosion effect (trigger for particle system)
                // TODO: Trigger particle effect
                
                if (enemy.armorleft <= 0) {
                    // Enemy destroyed
                    // TODO: Trigger large explosion
                }
                break;
            }
        }
    }
    
    // Enemy shots vs player
    for (auto& player : players) {
        if (!player.is_alive || player.invulnerable_ticks > 0) continue;
        
        for (auto& shot : enemyShots) {
            if (enemyShotAvail[&shot - &enemyShots[0]]) continue;
            
            if (checkPlayerEnemyShotCollision(player, shot)) {
                // Apply damage
                int damage = shot.shotdamage;
                if (damage > player.armor) {
                    damage = player.armor;
                    player.armor = 0;
                    player.shield -= (damage - player.armor);
                } else {
                    player.armor -= damage;
                }
                
                // Remove shot
                enemyShotAvail[&shot - &enemyShots[0]] = true;
                
                // Apply knockback
                player.x_velocity += (shot.sxm * damage) / 2;
                player.y_velocity += (shot.sym * damage) / 2;
                
                // Invulnerability frames
                player.invulnerable_ticks = 70;  // 1 second at 70Hz
                
                // Check death
                if (player.shield <= 0) {
                    player.is_alive = 0;
                    player.exploding_ticks = 70;  // 1 second death animation
                    // TODO: Trigger death explosion
                }
                
                break;
            }
        }
    }
}

bool GameState::checkEnemyPlayerShotCollision(const Enemy& enemy, const Shot& shot) {
    // Original collision detection with size variations
    if (enemy.enemycycle == 0) {
        // Large enemy hitbox
        return (abs(enemy.ex + enemy.mapoffset - shot.sx) < 25) && 
               (abs(enemy.ey - shot.sy - 12) < 29);
    } else {
        // Small enemy hitbox
        return (abs(enemy.ex + enemy.mapoffset - shot.sx) < 13) && 
               (abs(enemy.ey - shot.sy - 6) < 15);
    }
}

bool GameState::checkPlayerEnemyShotCollision(const Player& player, const Shot& shot) {
    // Original player collision detection
    return (shot.sx > player.x - player.shot_hit_area_x &&
            shot.sx < player.x + player.shot_hit_area_x &&
            shot.sy > player.y - player.shot_hit_area_y &&
            shot.sy < player.y + player.shot_hit_area_y);
}

void GameState::processEvents() {
    // Process level events
    for (auto& event : events) {
        if (event.eventtime <= frameNumber) {
            // TODO: Implement event processing
            // This handles enemy spawns, power-ups, level transitions
        }
    }
}

void GameState::updateScore() {
    // Update high score
    if (score > highScore) {
        highScore = score;
    }
}

uint16_t GameState::getEnemyScoreValue(const Enemy& enemy) {
    // Original score value with difficulty scaling
    uint16_t baseValue = enemy.scorevalue;
    
    switch (difficulty) {
        case DIFFICULTY_WIMP:
            return baseValue * 0.75f;
        case DIFFICULTY_EASY:
        case DIFFICULTY_NORMAL:
            return baseValue;
        case DIFFICULTY_HARD:
            return baseValue * 1.125f;
        case DIFFICULTY_IMPOSSIBLE:
            return baseValue * 1.5f;
        case DIFFICULTY_INSANITY:
            return baseValue * 2.0f;
        default:
            return baseValue * 2.5f;  // Higher difficulties
    }
}

// Factory function
std::unique_ptr<GameState> createGameState() {
    auto gameState = std::make_unique<GameState>();
    g_gameState = std::unique_ptr<GameState>(gameState.get());
    return gameState;
}

} // namespace tyrian::logic