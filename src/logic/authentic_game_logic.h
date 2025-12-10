#pragma once

#include <cstdint>
#include <vector>
#include <memory>

// Original OpenTyrian constants - MUST BE PRESERVED EXACTLY
namespace tyrian::logic::constants {

// Screen dimensions (original VGA)
constexpr int VGA_WIDTH = 320;
constexpr int VGA_HEIGHT = 200;
constexpr int VGA_WIDTH_PLAYABLE = 280;  // Actual play area
constexpr int VGA_HEIGHT_PLAYABLE = 190;

// Game timing (SACRED - NEVER MODIFY)
constexpr int LOGIC_HZ = 70;
constexpr double LOGIC_TIMESTEP = 1.0 / 70.0;  // 14.285714ms
constexpr int LDS_UPDATE_RATE = 139;  // 69.5 Hz * 2 for OPL timing

// Game limits (exact original values)
constexpr int MAX_ENEMIES = 100;
constexpr int MAX_PLAYER_SHOTS = 50;
constexpr int MAX_ENEMY_SHOTS = 60;
constexpr int MAX_EXPLOSIONS = 200;
constexpr int MAX_REPEATING_EXPLOSIONS = 20;
constexpr int MAX_SUPERPIXELS = 101;  // Particle effects

// Difficulty levels (exact original enum)
enum DifficultyLevel {
    DIFFICULTY_WIMP = -1,
    DIFFICULTY_EASY = 0,
    DIFFICULTY_NORMAL = 1,
    DIFFICULTY_HARD = 2,
    DIFFICULTY_IMPOSSIBLE = 3,
    DIFFICULTY_INSANITY = 4,
    DIFFICULTY_SUICIDE = 5,
    DIFFICULTY_MANIACAL = 6,
    DIFFICULTY_ZINGLON = 7,
    DIFFICULTY_NORTANEOUS = 8,
    DIFFICULTY_10 = 9
};

// Input constants
constexpr int CURRENT_KEY_SPEED = 1;  // Original movement rate

} // namespace tyrian::logic::constants

// Original OpenTyrian data structures
namespace tyrian::logic {

// Import constants for easier use
using namespace constants;

// Exact original player structure
struct Player {
    // Position and movement
    int32_t x, y;                    // Current position
    int32_t x_velocity, y_velocity;     // Knockback from enemy hits
    int32_t old_x[20], old_y[20];    // Position history for trails
    
    // Combat status
    uint8_t shield, shield_max;        // Shield points
    uint8_t armor;                    // Armor/hit points
    uint8_t invulnerable_ticks;         // Invincibility frames
    uint8_t is_alive;                 // Life state
    uint8_t exploding_ticks;           // Death animation
    
    // Score and items
    uint32_t cash;                    // Score/money
    uint8_t purple_balls_needed;       // Power-up collection progress
    
    // Weapon systems (simplified for now)
    struct {
        uint8_t id;                   // Weapon type
        uint8_t power;                 // Power level (1-11)
        uint32_t last_x_shot_move;      // Weapon tracking
        uint32_t last_y_shot_move;
    } front_weapon, rear_weapon;
    
    // Ship configuration
    uint8_t is_dragonwing;            // Ship variant
    uint8_t shot_hit_area_x, shot_hit_area_y; // Collision box
    
    // Movement tracking
    int32_t last_x_move, last_y_move; // For weapon positioning
};

// Exact original enemy structure
struct Enemy {
    // Position and movement
    int32_t ex, ey;                  // Current position
    int16_t exc, eyc;                // Current velocity
    int16_t exca, eyca;              // Random acceleration
    int16_t excc, eycc;              // Fixed acceleration wait time
    int16_t xaccel, yaccel;          // AI pursuit acceleration
    int32_t xminbounce, xmaxbounce;    // Movement boundaries
    int32_t yminbounce, ymaxbounce;
    
    // Combat status
    uint8_t armorleft;               // Hit points
    uint8_t enemycycle;              // Animation frame
    uint8_t size;                    // 0=1x1, 1=2x2 enemy
    uint8_t linknum;                 // Enemy grouping/boss parts
    uint16_t enemytype;               // Enemy data index
    
    // Graphics
    uint16_t egr[20];                // Graphics references [1..20]
    
    // Weapon systems
    uint8_t freq[3];                 // Fire rate for 3 weapons [1..3]
    uint8_t tur[3];                  // Weapon types [1..3]
    int16_t eshotwait[3];            // Shot timing
    uint16_t eshotavail[3];          // Shot availability
    
    // Movement and AI
    uint8_t enemyphase;              // AI behavior phase
    uint8_t enemymove;              // Movement pattern
    uint8_t enemyanimtype;           // Animation type
    uint8_t eneav;                  // Enemy avoidance behavior
    uint16_t mapoffset;              // Screen offset
    uint8_t edrawphase;              // Drawing phase
    
    // Special properties
    uint8_t scorevalue;               // Point value
    uint8_t hurtby;                  // What can damage this enemy
    uint8_t specialkill;             // Special kill conditions
    uint16_t fix;                    // Fixed position flag
    uint16_t freqadjust;             // Fire rate adjustment
};

// Exact original shot structure
struct Shot {
    int32_t sx, sy;                 // Position
    int16_t sxm, sym;               // Velocity
    uint16_t shotXC, shotYC;         // Acceleration
    uint16_t shotCirSizeX, shotCirSizeY; // Circular pattern size
    int16_t shotDirX, shotDirY;      // Circular direction
    uint8_t shotComplicated;          // Movement pattern flag
    uint8_t shottype;               // Shot type
    uint8_t shotdamage;              // Damage value
    uint8_t shotgr;                 // Graphics
    uint8_t owner;                  // 0=player, 1=enemy
    uint8_t port;                   // Weapon port
};

// Exact original event structure
struct Event {
    uint16_t eventtime;              // When event triggers
    uint8_t eventtype;               // Event ID (1-82 different types)
    int32_t eventdat;                // Primary parameter
    int32_t eventdat2;               // Secondary parameter
    int16_t eventdat3;               // Tertiary parameter
    uint8_t eventdat4;               // Additional parameter
};

// Weapon data structure (simplified)
struct WeaponType {
    uint16_t attack[11];             // Damage per power level
    uint16_t bx[11], by[11];        // Barrel offsets per power level
    uint16_t sx[11], sy[11];        // Shot velocities per power level
    uint16_t sg[11];                // Sprite graphics per power level
    uint8_t del[11];                // Special firing behaviors
    uint8_t multi;                   // Number of simultaneous shots
    uint8_t acceleration;             // Shot acceleration
    uint8_t accelerationx;           // Horizontal acceleration
    uint8_t aim;                    // 0=none, 1-8=homing strength
    uint8_t sound;                   // Fire sound effect
};

// Enemy data structure
struct EnemyData {
    uint16_t value;                  // Score value
    uint8_t damage[11];             // Damage per difficulty level
    uint8_t armor[11];              // Armor per difficulty level
    uint8_t freq[11];               // Fire rate per difficulty
    // ... many more fields in original
};

// Game state
class GameState {
public:
    GameState();
    ~GameState() = default;
    
    // Core game state
    std::vector<Player> players;              // Usually 1 player
    std::vector<Enemy> enemies;              // MAX_ENEMIES
    std::vector<Shot> playerShots;           // MAX_PLAYER_SHOTS
    std::vector<Shot> enemyShots;            // MAX_ENEMY_SHOTS
    std::vector<Event> events;               // Level events
    
    // Game status
    uint8_t currentLevel;
    uint8_t currentEpisode;
    DifficultyLevel difficulty;
    uint32_t frameNumber;
    double gameTime;
    bool gameOver;
    bool paused;
    
    // Original game state preservation
    uint32_t score;
    uint32_t highScore;
    uint8_t lives;
    uint8_t continues;
    
    // Input state (exact original mapping)
    struct Input {
        bool up, down, left, right;
        bool fire, bomb;
        bool changeWeapon, changeSpecial;
        bool pause, menu;
    } input, previousInput;
    
    // Random number generator (deterministic)
    uint32_t rngSeed;
    
    // Methods
    void initialize();
    void reset();
    void update(double deltaTime);
    void handleInput();
    
    // Game logic methods (exact original algorithms)
    void updatePlayerMovement();
    void updatePlayerWeapons();
    void updateEnemyAI();
    void updateShotMovement();
    void updateCollisions();
    void processEvents();
    void updateScore();
    
    // Collision detection (exact original algorithms)
    bool checkPlayerEnemyShotCollision(const Player& player, const Shot& shot);
    bool checkEnemyPlayerShotCollision(const Enemy& enemy, const Shot& shot);
    bool checkPlayerEnemyCollision(const Player& player, const Enemy& enemy);
    
    // Random number generation (deterministic)
    uint32_t random();
    void seedRandom(uint32_t seed);
    
private:
    // Internal state
    uint8_t shotMultiPos[2];          // Multi-shot positioning
    uint8_t enemyShotAvail[MAX_ENEMY_SHOTS];
    uint8_t playerShotAvail[MAX_PLAYER_SHOTS];
    
    // Original game logic helpers
    void updateEnemyMovement(Enemy& enemy);
    void updateEnemyWeapons(Enemy& enemy);
    void updateShotPhysics(Shot& shot);
    void applyDifficultyScaling();
    uint16_t getEnemyScoreValue(const Enemy& enemy);
    uint8_t getEnemyDamage(const Enemy& enemy);
    uint8_t getEnemyArmor(const Enemy& enemy);
};

// Global game state instance
extern std::unique_ptr<GameState> g_gameState;

// Factory functions
std::unique_ptr<GameState> createGameState();

} // namespace tyrian::logic