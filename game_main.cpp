#include <iostream>
#include <cstdlib>       //standard c library functions (rand()/srand() & atoi/exit) 
#include <ctime>         
#include <string>

#include <unistd.h>      //unix standard (terminal control, input handling)
#include <termios.h>    //terminal io (essential to give responsive gameplay)
#include <fcntl.h>     //file control (it gives immediate nice responsive gameplay giving more cleanliness to termios)
#include <sys/ioctl.h>    //io control responsive more functionalities to termios 

using namespace std;

// Game constants
const int MAP_WIDTH = 98;
const int MAP_HEIGHT = 28;
const int STARTING_HEALTH = 100;
const int KAMEHAMEHA_DAMAGE = 40;
const int NORMAL_ATTACK_DAMAGE = 15;

// Difficulty setting (1=Easy, 2=Normal, 3=Hard)
int DIFFICULTY = 2;                                    

// Player variables
int playerX = 15;           //15 starting initial position
int playerY = 12;
int playerHealth = 100;
int playerMaxHealth = 100;
int playerAttackPower = 15;
int playerKamehamehaCharges = 3;
int playerScore = 0;
int playerLastDirection = 1; // 1=right, -1=left

// Enemy variables
int enemyX = 78;
int enemyY = 14;
int enemyHealth = 60;
int enemyMaxHealth = 60;
int enemyAttackPower = 10;
string enemyName = "Metal Cooler";
int enemyMoveCounter = 0;
int enemyRegenCounter = 0;
int enemyAttackCounter = 0;
int enemySpecialCharges = 2; // Boss special move charges

// Energy ball projectile variables
int ballX[3];
int ballY[3];
bool ballActive[3];
int ballCount = 0;

// Game state
int currentLevel = 1;
bool gameRunning = true;
char gameMap[MAP_HEIGHT][MAP_WIDTH];
string combatMessage = "";

// Terminal settings (it ensures the terminal to be in original form)
termios orig_term;

// Color codes for terminal
const string RESET = "\033[0m";       //\033 start to terminal command to change colour or position
const string RED = "\033[31m";
const string GREEN = "\033[32m";
const string YELLOW = "\033[33m";
const string CYAN = "\033[36m";
const string WHITE = "\033[37m";
const string BRIGHT_RED = "\033[91m";
const string BRIGHT_GREEN = "\033[92m";
const string BRIGHT_YELLOW = "\033[93m";
const string BRIGHT_CYAN = "\033[96m";
const string BRIGHT_MAGENTA = "\033[95m";

// Function declarations
void animateKamehameha();
void animateEnemyCharge();
void animateEnemyMeleeAttack();
void animateBossSpecialMove();
void initializeMap(int level);
void drawGoku(int x, int y);
void drawMetalCooler(int x, int y);
void drawFrieza(int x, int y);
void drawCell(int x, int y);
void updateGame();
void runGame();
void showLevelTransition(int level);
void showBigIntro();
void showVillainDialogue(int level);
void flushInputBuffer();
void selectDifficulty();
void showGameInstructions();
int showMainMenu();
int askAfterGame();

// Disable raw mode terminal (after the game played)
void disableRawMode() {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_term);      //resets the terminal to original after the game through tcsetattr applies the setting of original terminal settings to the terminal
}

// Enable raw mode for non-blocking input (before the game is played)
void enableRawMode() {
    tcgetattr(STDIN_FILENO, &orig_term);                //get the settings and stores to orig_term
    termios new_term = orig_term;                  //it makes the copy of original setting so modifiaction can be easier
    new_term.c_lflag &= ~(ECHO | ICANON);    //setup the terminal to a specific setting to ensure direct input and responsive gameplay.
    new_term.c_cc[VMIN] = 0;            // not echo means terminal doesnt display input,not icanon gives simoultaneously input
    new_term.c_cc[VTIME] = 0;            
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &new_term); 
}

// Check if key is pressed, keyboard hit
int kbhit() {
    int byteswaiting;   
    ioctl(STDIN_FILENO, FIONREAD, &byteswaiting);
    return byteswaiting > 0;
}

// Get character without waiting
char getch() {
    char c = 0;
    read(STDIN_FILENO, &c, 1);
    return c;
}

// Clear input buffer
void flushInputBuffer() {
    while (kbhit()) {
        getch();
    }
    tcflush(STDIN_FILENO, TCIFLUSH);
}

// Clear terminal screen
void clearScreen() {
    cout << "\033[H\033[2J" << flush;
}

// Hide cursor
void hideCursor() {
    cout << "\033[?25l" << flush;
}

// Show cursor
void showCursor() {
    cout << "\033[?25h" << flush;
}

// Sleep for milliseconds
void sleepMs(int milliseconds) {
    usleep(milliseconds * 1000);
}

// Generate border string
string generateBorder() {
    string border = "+";
    for (int i = 0; i < MAP_WIDTH - 2; i++) {
        border += "=";
    }
    border += "+";
    return border;
}

// Show game instructions screen
void showGameInstructions() {
    clearScreen();
    string border = generateBorder();
    int contentWidth = MAP_WIDTH - 4;

    cout << BRIGHT_YELLOW << "\n\n" << border << "\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string title = "* DRAGON BALL Z: GOKU'S JOURNEY *";
    int titlePad = (contentWidth - title.length()) / 2;
    cout << "| ";
    for (int i = 0; i < titlePad; i++) cout << " ";
    cout << BRIGHT_CYAN << title << RESET;
    for (int i = 0; i < contentWidth - titlePad - title.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string quote = "\"I am the hope of the universe. I will answer all living things that cry out for peace.\"";
    int quotePad = (contentWidth - quote.length()) / 2;
    cout << "| ";
    for (int i = 0; i < quotePad; i++) cout << " ";
    cout << BRIGHT_YELLOW << quote << RESET;
    for (int i = 0; i < contentWidth - quotePad - quote.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    cout << BRIGHT_CYAN << "| ";
    string howto = "HOW TO PLAY:";
    int howtoPad = (contentWidth - howto.length()) / 2;
    for (int i = 0; i < howtoPad; i++) cout << " ";
    cout << howto << RESET;
    for (int i = 0; i < contentWidth - howtoPad - howto.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string control1 = "[W/A/S/D] - Move Goku Up/Left/Down/Right";
    int c1Pad = (contentWidth - control1.length()) / 2;
    cout << "| ";
    for (int i = 0; i < c1Pad; i++) cout << " ";
    cout << WHITE << control1 << RESET;
    for (int i = 0; i < contentWidth - c1Pad - control1.length(); i++) cout << " ";
    cout << " |\n";

    string control2 = "[SPACE] - Normal Punch Attack (15 Damage)";
    int c2Pad = (contentWidth - control2.length()) / 2;
    cout << "| ";
    for (int i = 0; i < c2Pad; i++) cout << " ";
    cout << WHITE << control2 << RESET;
    for (int i = 0; i < contentWidth - c2Pad - control2.length(); i++) cout << " ";
    cout << " |\n";

    string control3 = "[K] - KAMEHAMEHA!!! (40 Damage - 3 Per Battle)";
    int c3Pad = (contentWidth - control3.length()) / 2;
    cout << "| ";
    for (int i = 0; i < c3Pad; i++) cout << " ";
    cout << WHITE << control3 << RESET;
    for (int i = 0; i < contentWidth - c3Pad - control3.length(); i++) cout << " ";
    cout << " |\n";

    string control4 = "[ESC] - Quit Game";
    int c4Pad = (contentWidth - control4.length()) / 2;
    cout << "| ";
    for (int i = 0; i < c4Pad; i++) cout << " ";
    cout << WHITE << control4 << RESET;
    for (int i = 0; i < contentWidth - c4Pad - control4.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    cout << BRIGHT_RED << "| ";
    string mission = "MISSION: Defeat all 3 villains to save Earth!";
    int missionPad = (contentWidth - mission.length()) / 2;
    for (int i = 0; i < missionPad; i++) cout << " ";
    cout << mission << RESET;
    for (int i = 0; i < contentWidth - missionPad - mission.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string level1 = "Level 1: Metal Cooler - The Ultimate Machine";
    int l1Pad = (contentWidth - level1.length()) / 2;
    cout << "| ";
    for (int i = 0; i < l1Pad; i++) cout << " ";
    cout << YELLOW << level1 << RESET;
    for (int i = 0; i < contentWidth - l1Pad - level1.length(); i++) cout << " ";
    cout << " |\n";

    string level2 = "Level 2: Frieza - Final Form Terror";
    int l2Pad = (contentWidth - level2.length()) / 2;
    cout << "| ";
    for (int i = 0; i < l2Pad; i++) cout << " ";
    cout << YELLOW << level2 << RESET;
    for (int i = 0; i < contentWidth - l2Pad - level2.length(); i++) cout << " ";
    cout << " |\n";

    string level3 = "Level 3: Perfect Cell - The Perfect Warrior";
    int l3Pad = (contentWidth - level3.length()) / 2;
    cout << "| ";
    for (int i = 0; i < l3Pad; i++) cout << " ";
    cout << YELLOW << level3 << RESET;
    for (int i = 0; i < contentWidth - l3Pad - level3.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string press = "Press ANY KEY to continue...";
    int pressPad = (contentWidth - press.length()) / 2;
    cout << "| ";
    for (int i = 0; i < pressPad; i++) cout << " ";
    cout << BRIGHT_GREEN << press << RESET;
    for (int i = 0; i < contentWidth - pressPad - press.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    cout << border << "\n" << RESET;
    cout << flush;

    termios old_term;
    tcgetattr(STDIN_FILENO, &old_term);
    termios new_term = old_term;
    new_term.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &new_term);

    char key;
    read(STDIN_FILENO, &key, 1);

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &old_term);
}

// Show main menu and return choice
int showMainMenu() {
    clearScreen();
    string border = generateBorder();
    int contentWidth = MAP_WIDTH - 4;

    cout << BRIGHT_YELLOW << "\n\n\n\n\n" << border << "\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string title = "MAIN MENU";
    int titlePad = (contentWidth - title.length()) / 2;
    cout << "| ";
    for (int i = 0; i < titlePad; i++) cout << " ";
    cout << BRIGHT_CYAN << title << RESET;
    for (int i = 0; i < contentWidth - titlePad - title.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string option1 = "[P] - PLAY GAME";
    int o1Pad = (contentWidth - option1.length()) / 2;
    cout << "| ";
    for (int i = 0; i < o1Pad; i++) cout << " ";
    cout << BRIGHT_GREEN << option1 << RESET;
    for (int i = 0; i < contentWidth - o1Pad - option1.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string option2 = "[Q] - QUIT GAME";
    int o2Pad = (contentWidth - option2.length()) / 2;
    cout << "| ";
    for (int i = 0; i < o2Pad; i++) cout << " ";
    cout << BRIGHT_RED << option2 << RESET;
    for (int i = 0; i < contentWidth - o2Pad - option2.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string prompt = "Select an option...";
    int promptPad = (contentWidth - prompt.length()) / 2;
    cout << "| ";
    for (int i = 0; i < promptPad; i++) cout << " ";
    cout << WHITE << prompt << RESET;
    for (int i = 0; i < contentWidth - promptPad - prompt.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    cout << border << "\n" << RESET << flush;

    termios old_term;
    tcgetattr(STDIN_FILENO, &old_term);
    termios new_term = old_term;
    new_term.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &new_term);

    int choice = 0;
    char key;
    while (true) {
        read(STDIN_FILENO, &key, 1);
        if (key == 'p' || key == 'P') {
            choice = 1;
            break;
        }
        else if (key == 'q' || key == 'Q') {
            choice = 0;
            break;
        }
    }

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &old_term);
    return choice;
}

// Select difficulty level
void selectDifficulty() {
    clearScreen();
    string border = generateBorder();
    int contentWidth = MAP_WIDTH - 4;

    cout << BRIGHT_YELLOW << "\n\n\n\n\n" << border << "\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string title = "SELECT DIFFICULTY MODE";
    int titlePad = (contentWidth - title.length()) / 2;
    cout << "| ";
    for (int i = 0; i < titlePad; i++) cout << " ";
    cout << BRIGHT_CYAN << title << RESET;
    for (int i = 0; i < contentWidth - titlePad - title.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string easy = "[1] EASY MODE";
    int easyPad = (contentWidth - easy.length()) / 2;
    cout << "| ";
    for (int i = 0; i < easyPad; i++) cout << " ";
    cout << BRIGHT_GREEN << easy << RESET;
    for (int i = 0; i < contentWidth - easyPad - easy.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string normal = "[2] NORMAL MODE (Bosses have SPECIAL MOVES!)";
    int normalPad = (contentWidth - normal.length()) / 2;
    cout << "| ";
    for (int i = 0; i < normalPad; i++) cout << " ";
    cout << BRIGHT_YELLOW << normal << RESET;
    for (int i = 0; i < contentWidth - normalPad - normal.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string hard = "[3] HARD MODE (Bosses have SPECIAL MOVES!)";
    int hardPad = (contentWidth - hard.length()) / 2;
    cout << "| ";
    for (int i = 0; i < hardPad; i++) cout << " ";
    cout << BRIGHT_RED << hard << RESET;
    for (int i = 0; i < contentWidth - hardPad - hard.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string prompt = "Press 1, 2, or 3 to select...";
    int promptPad = (contentWidth - prompt.length()) / 2;
    cout << "| ";
    for (int i = 0; i < promptPad; i++) cout << " ";
    cout << WHITE << prompt << RESET;
    for (int i = 0; i < contentWidth - promptPad - prompt.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    cout << border << "\n" << RESET << flush;

    termios old_term;
    tcgetattr(STDIN_FILENO, &old_term);
    termios new_term = old_term;
    new_term.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &new_term);

    char choice;
    while (true) {
        read(STDIN_FILENO, &choice, 1);
        if (choice == '1' || choice == '2' || choice == '3') {
            DIFFICULTY = choice - '0';
            break;
        }
    }

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &old_term);
}

// Show big ASCII art intro
void showBigIntro() {
    clearScreen();
    cout << BRIGHT_YELLOW;

    cout << "\n\n";
    cout << "        ██████╗ ██████╗  █████╗  ██████╗  ██████╗ ███╗   ██╗    ██████╗  █████╗ ██╗     ██╗     \n";
    cout << "        ██╔══██╗██╔══██╗██╔══██╗██╔════╝ ██╔═══██╗████╗  ██║    ██╔══██╗██╔══██╗██║     ██║     \n";
    cout << "        ██║  ██║██████╔╝███████║██║  ███╗██║   ██║██╔██╗ ██║    ██████╔╝███████║██║     ██║     \n";
    cout << "        ██║  ██║██╔══██╗██╔══██║██║   ██║██║   ██║██║╚██╗██║    ██╔══██╗██╔══██║██║     ██║     \n";
    cout << "        ██████╔╝██║  ██║██║  ██║╚██████╔╝╚██████╔╝██║ ╚████║    ██████╔╝██║  ██║███████╗███████╗\n";
    cout << "        ╚═════╝ ╚═╝  ╚═╝╚═╝  ╚═╝ ╚═════╝  ╚═════╝ ╚═╝  ╚═══╝    ╚═════╝ ╚═╝  ╚═╝╚══════╝╚══════╝\n";
    cout << "\n";
    cout << "                         ██████╗  ██████╗ ██╗  ██╗██╗   ██╗███████╗                              \n";
    cout << "                        ██╔════╝ ██╔═══██╗██║ ██╔╝██║   ██║██╔════╝                              \n";
    cout << "                        ██║  ███╗██║   ██║█████╔╝ ██║   ██║███████╗                              \n";
    cout << "                        ██║   ██║██║   ██║██╔═██╗ ██║   ██║╚════██║                              \n";
    cout << "                        ╚██████╔╝╚██████╔╝██║  ██╗╚██████╔╝███████║                              \n";
    cout << "                         ╚═════╝  ╚═════╝ ╚═╝  ╚═╝ ╚═════╝ ╚══════╝                              \n";
    cout << "\n";
    cout << "                       ██╗ ██████╗ ██╗   ██╗██████╗ ███╗   ██╗███████╗██╗   ██╗                  \n";
    cout << "                       ██║██╔═══██╗██║   ██║██╔══██╗████╗  ██║██╔════╝╚██╗ ██╔╝                  \n";
    cout << "                       ██║██║   ██║██║   ██║██████╔╝██╔██╗ ██║█████╗   ╚████╔╝                   \n";
    cout << "                  ██   ██║██║   ██║██║   ██║██╔══██╗██║╚██╗██║██╔══╝    ╚██╔╝                    \n";
    cout << "                  ╚█████╔╝╚██████╔╝╚██████╔╝██║  ██║██║ ╚████║███████╗   ██║                     \n";
    cout << "                   ╚════╝  ╚═════╝  ╚═════╝ ╚═╝  ╚═╝╚═╝  ╚═══╝╚══════╝   ╚═╝                     \n";

    cout << "\n\n" << BRIGHT_RED;
    cout << "                            ╔═══════════════════════════════════════╗\n";
    cout << "                            ║     ULTIMATE CHALLENGE - FIGHT HARD   ║\n";
    cout << "                            ╚═══════════════════════════════════════╝\n";
    cout << RESET;

    cout << "\n\n" << BRIGHT_GREEN << "                              Press ANY KEY to continue..." << RESET;
    cout << flush;

    termios old_term;
    tcgetattr(STDIN_FILENO, &old_term);
    termios new_term = old_term;
    new_term.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &new_term);

    char key;
    read(STDIN_FILENO, &key, 1);

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &old_term);
}

// Show villain dialogue for each level
void showVillainDialogue(int level) {
    clearScreen();
    string border = generateBorder();
    int contentWidth = MAP_WIDTH - 4;

    cout << "\n\n\n\n\n" << border << "\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    if (level == 1) {
        cout << BRIGHT_RED << "| ";
        string line1 = "METAL COOLER:";
        int pad1 = (contentWidth - line1.length()) / 2;
        for (int i = 0; i < pad1; i++) cout << " ";
        cout << line1;
        for (int i = 0; i < contentWidth - pad1 - line1.length(); i++) cout << " ";
        cout << " |\n" << RESET;

        cout << "| ";
        for (int i = 0; i < contentWidth; i++) cout << " ";
        cout << " |\n";

        cout << BRIGHT_YELLOW << "| ";
        string line2 = "\"I am the ultimate machine. You cannot defeat me!\"";
        int pad2 = (contentWidth - line2.length()) / 2;
        for (int i = 0; i < pad2; i++) cout << " ";
        cout << line2;
        for (int i = 0; i < contentWidth - pad2 - line2.length(); i++) cout << " ";
        cout << " |\n" << RESET;

    } else if (level == 2) {
        cout << BRIGHT_MAGENTA << "| ";
        string line1 = "FRIEZA:";
        int pad1 = (contentWidth - line1.length()) / 2;
        for (int i = 0; i < pad1; i++) cout << " ";
        cout << line1;
        for (int i = 0; i < contentWidth - pad1 - line1.length(); i++) cout << " ";
        cout << " |\n" << RESET;

        cout << "| ";
        for (int i = 0; i < contentWidth; i++) cout << " ";
        cout << " |\n";

        cout << BRIGHT_YELLOW << "| ";
        string line2 = "\"Your power level is insignificant!\"";
        int pad2 = (contentWidth - line2.length()) / 2;
        for (int i = 0; i < pad2; i++) cout << " ";
        cout << line2;
        for (int i = 0; i < contentWidth - pad2 - line2.length(); i++) cout << " ";
        cout << " |\n" << RESET;

        cout << "| ";
        for (int i = 0; i < contentWidth; i++) cout << " ";
        cout << " |\n";

        cout << BRIGHT_YELLOW << "| ";
        string line3 = "\"This is my final form!\"";
        int pad3 = (contentWidth - line3.length()) / 2;
        for (int i = 0; i < pad3; i++) cout << " ";
        cout << line3;
        for (int i = 0; i < contentWidth - pad3 - line3.length(); i++) cout << " ";
        cout << " |\n" << RESET;

    } else {
        cout << BRIGHT_GREEN << "| ";
        string line1 = "PERFECT CELL:";
        int pad1 = (contentWidth - line1.length()) / 2;
        for (int i = 0; i < pad1; i++) cout << " ";
        cout << line1;
        for (int i = 0; i < contentWidth - pad1 - line1.length(); i++) cout << " ";
        cout << " |\n" << RESET;

        cout << "| ";
        for (int i = 0; i < contentWidth; i++) cout << " ";
        cout << " |\n";

        cout << BRIGHT_YELLOW << "| ";
        string line2 = "\"I am the perfect warrior!\"";
        int pad2 = (contentWidth - line2.length()) / 2;
        for (int i = 0; i < pad2; i++) cout << " ";
        cout << line2;
        for (int i = 0; i < contentWidth - pad2 - line2.length(); i++) cout << " ";
        cout << " |\n" << RESET;

        cout << "| ";
        for (int i = 0; i < contentWidth; i++) cout << " ";
        cout << " |\n";

        cout << BRIGHT_YELLOW << "| ";
        string line3 = "\"Your attacks mean nothing to perfection!\"";
        int pad3 = (contentWidth - line3.length()) / 2;
        for (int i = 0; i < pad3; i++) cout << " ";
        cout << line3;
        for (int i = 0; i < contentWidth - pad3 - line3.length(); i++) cout << " ";
        cout << " |\n" << RESET;
    }

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    cout << border << "\n" << flush;

    flushInputBuffer();
    sleepMs(3000);
    flushInputBuffer();
}

// Draw Goku sprite (5x5 character sprite)
void drawGoku(int x, int y) {
    string gokuSprite[5] = {" /W\\ ", " (o) ", " /|\\ ", "  |  ", " / \\ "};
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            if (y + i >= 1 && y + i < MAP_HEIGHT - 1 && x + j >= 1 && x + j < MAP_WIDTH - 1) {
                gameMap[y + i][x + j] = gokuSprite[i][j];
            }
        }
    }
}

// Draw Metal Cooler sprite
void drawMetalCooler(int x, int y) {
    string coolerSprite[5] = {" [^] ", " |o| ", "<###>", " |H| ", " | | "};
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            if (y + i >= 1 && y + i < MAP_HEIGHT - 1 && x + j >= 1 && x + j < MAP_WIDTH - 1) {
                gameMap[y + i][x + j] = coolerSprite[i][j];
            }
        }
    }
}

// Draw Frieza sprite
void drawFrieza(int x, int y) {
    string friezaSprite[5] = {" <@> ", " (O) ", " )|( ", " )|( ", " / \\ "};
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            if (y + i >= 1 && y + i < MAP_HEIGHT - 1 && x + j >= 1 && x + j < MAP_WIDTH - 1) {
                gameMap[y + i][x + j] = friezaSprite[i][j];
            }
        }
    }
}

// Draw Perfect Cell sprite
void drawCell(int x, int y) {
    string cellSprite[5] = {" {*} ", " (@) ", "[###]", " ### ", " | | "};
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 5; j++) {
            if (y + i >= 1 && y + i < MAP_HEIGHT - 1 && x + j >= 1 && x + j < MAP_WIDTH - 1) {
                gameMap[y + i][x + j] = cellSprite[i][j];
            }
        }
    }
}

// Initialize player stats
void initializePlayer() {
    playerX = 15;
    playerY = 12;
    playerHealth = STARTING_HEALTH;
    playerMaxHealth = STARTING_HEALTH;
    playerAttackPower = NORMAL_ATTACK_DAMAGE;
    playerKamehamehaCharges = 3; // Always 3 per battle
    playerScore = 0;
    playerLastDirection = 1;
}

// Initialize enemy based on level and difficulty
void initializeEnemy(int level) {
    enemyX = MAP_WIDTH - 20;
    enemyY = MAP_HEIGHT / 2;
    enemyMoveCounter = 0;
    enemyRegenCounter = 0;
    enemyAttackCounter = 0;

    int baseHP, baseATK;

    // Set base stats per level
    if (level == 1) {
        baseHP = 60;
        baseATK = 10;
        enemyName = "Metal Cooler";
    } else if (level == 2) {
        baseHP = 100;
        baseATK = 15;
        enemyName = "Frieza";
    } else {
        baseHP = 150;
        baseATK = 20;
        enemyName = "Cell";
    }

    // Apply difficulty modifier to HP only
    if (DIFFICULTY == 1) {
        enemyHealth = baseHP / 2;
        enemyMaxHealth = baseHP / 2;
        enemySpecialCharges = 0; // No special moves in Easy
    } else if (DIFFICULTY == 2) {
        enemyHealth = baseHP;
        enemyMaxHealth = baseHP;
        enemySpecialCharges = 2; // 2 special moves in Normal
    } else {
        enemyHealth = baseHP * 2;
        enemyMaxHealth = baseHP * 2;
        enemySpecialCharges = 3; // 3 special moves in Hard
    }

    enemyAttackPower = baseATK;

    // Clear energy ball states
    for (int i = 0; i < 3; i++) {
        ballActive[i] = false;
    }
    ballCount = 0;
}

// Move player based on input
void movePlayer(char direction) {
    int newX = playerX;
    int newY = playerY;

    if (direction == 'w' || direction == 'W') newY -= 2;
    else if (direction == 's' || direction == 'S') newY += 2;
    else if (direction == 'a' || direction == 'A') {
        newX -= 3;
        playerLastDirection = -1; // Moving left
    }
    else if (direction == 'd' || direction == 'D') {
        newX += 3;
        playerLastDirection = 1; // Moving right
    }

    // Boundary checking
    if (newX > 2 && newX < MAP_WIDTH - 8 && newY > 2 && newY < MAP_HEIGHT - 8) {
        playerX = newX;
        playerY = newY;
    }
}

void moveEnemyTowardsPlayer() {
    enemyMoveCounter++;

    // Speed varies by difficulty
    int moveSpeed = (DIFFICULTY == 1) ? 5 : (DIFFICULTY == 2) ? 4 : 3;

    if (enemyMoveCounter % moveSpeed != 0) return;

    int dx = playerX - enemyX;
    int dy = playerY - enemyY;

    int absX = abs(dx);
    int absY = abs(dy);

    // Move on X axis if far enough
    if (absX > 5) {
        enemyX += (dx > 0) ? 3 : -3;
    }
    // Move on Y axis if far enough
    if (absY > 3) {
        enemyY += (dy > 0) ? 2 : -2;
    }

    // Boundary limits
    if (enemyX < 5) enemyX = 5;
    if (enemyX > MAP_WIDTH - 10) enemyX = MAP_WIDTH - 10;
    if (enemyY < 3) enemyY = 3;
    if (enemyY > MAP_HEIGHT - 8) enemyY = MAP_HEIGHT - 8;
}

// Heal player by amount
void healPlayer(int amount) {
    playerHealth += amount;
    if (playerHealth > playerMaxHealth) {
        playerHealth = playerMaxHealth;
    }
}

// Cell regeneration ability (Hard mode only)
void cellRegenerate() {
    if (currentLevel == 3 && DIFFICULTY == 3) {
        enemyRegenCounter++;
        if (enemyRegenCounter % 3 == 0 && enemyHealth < enemyMaxHealth) {
            enemyHealth += 8;
            if (enemyHealth > enemyMaxHealth) {
                enemyHealth = enemyMaxHealth;
            }
        }
    }
}

// Spawn enemy energy ball projectile
void spawnEnemyBall() {
    for (int i = 0; i < 3; i++) {
        if (!ballActive[i]) {
            ballX[i] = enemyX - 5;
            ballY[i] = enemyY + 2;
            ballActive[i] = true;
            ballCount++;
            break;
        }
    }
}

// Update energy ball positions and check collisions
void updateEnemyBalls() {
    for (int i = 0; i < 3; i++) {
        if (ballActive[i]) {
            ballX[i] -= 4; // Move left towards player

            // Check collision with player hitbox (entire 5x5 sprite area)
            bool hitPlayer = false;

            // Check if ball is within player's bounding box
            if (ballX[i] >= playerX && ballX[i] <= playerX + 5 &&
                ballY[i] >= playerY && ballY[i] <= playerY + 5) {
                hitPlayer = true;
            }

            if (hitPlayer) {
                playerHealth -= enemyAttackPower;
                if (playerHealth < 0) playerHealth = 0;
                combatMessage = "Energy ball hit! -" + to_string(enemyAttackPower) + " HP!";
                ballActive[i] = false;
                ballCount--;
            }

            // Deactivate if off screen
            if (ballX[i] < 0 || ballX[i] >= MAP_WIDTH) {
                ballActive[i] = false;
                ballCount--;
            }
        }
    }
}

// Draw all active energy balls
void drawEnergyBalls() {
    for (int i = 0; i < 3; i++) {
        if (ballActive[i]) {
            int x = ballX[i];
            int y = ballY[i];
            if (x >= 1 && x < MAP_WIDTH - 1 && y >= 1 && y < MAP_HEIGHT - 1) {
                gameMap[y][x] = 'O';
                if (x+1 < MAP_WIDTH - 1) gameMap[y][x+1] = 'o';
            }
        }
    }
}

// Initialize game map with borders and decorations
void initializeMap(int level) {
    // Clear map
    for (int i = 0; i < MAP_HEIGHT; i++) {
        for (int j = 0; j < MAP_WIDTH; j++) {
            gameMap[i][j] = ' ';
        }
    }

    // Draw borders
    for (int i = 0; i < MAP_WIDTH; i++) {
        gameMap[0][i] = '=';
        gameMap[MAP_HEIGHT-1][i] = '=';
    }
    for (int i = 0; i < MAP_HEIGHT; i++) {
        gameMap[i][0] = '|';
        gameMap[i][MAP_WIDTH-1] = '|';
    }
    gameMap[0][0] = '+';
    gameMap[0][MAP_WIDTH-1] = '+';
    gameMap[MAP_HEIGHT-1][0] = '+';
    gameMap[MAP_HEIGHT-1][MAP_WIDTH-1] = '+';

    // Level-specific decorations
    if (level == 1) {
        // Wasteland stars
        for (int i = 5; i < MAP_WIDTH - 5; i += 20) {
            if (i + 4 < MAP_WIDTH - 1) {
                gameMap[2][i] = '.';
                gameMap[2][i+1] = 'o';
                gameMap[2][i+2] = 'O';
                gameMap[2][i+3] = 'o';
                gameMap[2][i+4] = '.';
            }
        }
        for (int i = 1; i < MAP_WIDTH - 1; i++) {
            gameMap[MAP_HEIGHT-2][i] = '~';
        }
    } else if (level == 2) {
        // Namek environment
        for (int i = 8; i < MAP_WIDTH - 8; i += 18) {
            if (i + 2 < MAP_WIDTH - 1) {
                gameMap[2][i] = '*';
                gameMap[2][i+1] = '.';
                gameMap[2][i+2] = '*';
            }
        }
        for (int i = 1; i < MAP_WIDTH - 1; i++) {
            gameMap[MAP_HEIGHT-2][i] = (i % 3 == 0) ? '~' : '-';
        }
    } else if (level == 3) {
        // Cell Games arena
        for (int i = 10; i < MAP_WIDTH - 10; i += 15) {
            if (i + 1 < MAP_WIDTH - 1) {
                gameMap[2][i] = 'X';
                gameMap[2][i+1] = 'X';
            }
        }
        for (int i = 1; i < MAP_WIDTH - 1; i++) {
            gameMap[MAP_HEIGHT-2][i] = (i % 2 == 0) ? '#' : '=';
        }
    }
}

// Render the game map with colors
void renderMap() {
    initializeMap(currentLevel);
    drawEnergyBalls();

    // Draw enemy if alive
    if (enemyHealth > 0) {
        if (currentLevel == 1) drawMetalCooler(enemyX, enemyY);
        else if (currentLevel == 2) drawFrieza(enemyX, enemyY);
        else drawCell(enemyX, enemyY);
    }

    // Draw player
    drawGoku(playerX, playerY);

    // Move cursor to top and render
    cout << "\033[H";

    for (int i = 0; i < MAP_HEIGHT; i++) {
        for (int j = 0; j < MAP_WIDTH; j++) {
            char c = gameMap[i][j];

            // Color mapping for different characters
            if (c == 'W' || c == '(' || c == ')' || c == 'o') {
                cout << BRIGHT_YELLOW << c << RESET;
            }
            else if (c == '[' || c == ']' || c == '{' || c == '}' || c == '<' || c == '>') {
                cout << BRIGHT_RED << c << RESET;
            }
            else if (c == '#' || c == '@' || c == 'H' || c == '^' || c == '*' || c == 'V') {
                cout << RED << c << RESET;
            }
            else if (c == 'O') {
                cout << BRIGHT_MAGENTA << c << RESET;
            }
            else if (c == '/' || c == '\\' || c == '|') {
                if (i > 5 && i < MAP_HEIGHT - 5 && j > 5 && j < MAP_WIDTH - 5) {
                    cout << BRIGHT_YELLOW << c << RESET;
                } else {
                    cout << CYAN << c << RESET;
                }
            }
            else if (c == '~' || c == '-') {
                cout << BRIGHT_CYAN << c << RESET;
            }
            else if (c == '.' && i < 5) {
                cout << WHITE << c << RESET;
            }
            else if (c == 'X') {
                cout << RED << c << RESET;
            }
            else if (c == '+' || c == '=') {
                cout << CYAN << c << RESET;
            }
            else {
                cout << c;
            }
        }
        cout << "\n";
    }
    cout << flush;
}

// Get level name with difficulty
string getLevelName(int level) {
    string diffText = (DIFFICULTY == 1) ? "[EASY]" : (DIFFICULTY == 2) ? "[NORMAL]" : "[HARD]";

    if (level == 1) return "WASTELAND - VS METAL COOLER " + diffText;
    if (level == 2) return "PLANET NAMEK - VS FRIEZA " + diffText;
    return "CELL GAMES - VS PERFECT CELL " + diffText;
}

// Display UI with health bars and stats
void displayUI() {
    string line = generateBorder();
    int contentWidth = MAP_WIDTH - 4;
    string levelName = getLevelName(currentLevel);

    cout << BRIGHT_CYAN << line << "\n" << RESET;
    cout << BRIGHT_CYAN << "| " << RESET << BRIGHT_YELLOW << levelName << RESET;
    for (int i = 0; i < contentWidth - levelName.length(); i++) cout << " ";
    cout << BRIGHT_CYAN << " |\n" << RESET;
    cout << BRIGHT_CYAN << line << "\n" << RESET;

    // Player health bar
    cout << BRIGHT_CYAN << "| " << RESET << BRIGHT_YELLOW << "GOKU" << RESET << " HP: [";
    int healthBars = (playerHealth * 30) / playerMaxHealth;
    for (int i = 0; i < 30; i++) {
        cout << (i < healthBars ? GREEN : RED) << (i < healthBars ? "=" : "-") << RESET;
    }
    string hpText = "] " + to_string(playerHealth) + "/" + to_string(playerMaxHealth);
    cout << hpText;
    int hpPadding = contentWidth - 4 - 5 - 30 - hpText.length();
    for (int i = 0; i < hpPadding; i++) cout << " ";
    cout << BRIGHT_CYAN << " |\n" << RESET;

    // Enemy health bar
    if (enemyHealth > 0) {
        cout << BRIGHT_CYAN << "| " << RESET << BRIGHT_RED << enemyName << RESET << " HP: [";
        healthBars = (enemyHealth * 30) / enemyMaxHealth;
        for (int i = 0; i < 30; i++) {
            cout << (i < healthBars ? RED : WHITE) << (i < healthBars ? "=" : "-") << RESET;
        }
        string enemyHp = "] " + to_string(enemyHealth) + "/" + to_string(enemyMaxHealth);
        cout << enemyHp;
        int padding = contentWidth - enemyName.length() - 5 - 30 - enemyHp.length();
        for (int i = 0; i < padding; i++) cout << " ";
        cout << BRIGHT_CYAN << " |\n" << RESET;
    }

    cout << BRIGHT_CYAN << line << "\n" << RESET;

    // Score and info
    string scoreLine = "Score: " + to_string(playerScore) + " | Kamehameha: *x" + to_string(playerKamehamehaCharges);
    if (DIFFICULTY >= 2 && enemySpecialCharges > 0) {
        scoreLine += " | Boss Special: " + to_string(enemySpecialCharges);
    }
    scoreLine += " | Level: " + to_string(currentLevel) + "/3";
    cout << BRIGHT_CYAN << "| " << RESET << scoreLine;
    for (int i = 0; i < contentWidth - scoreLine.length(); i++) cout << " ";
    cout << BRIGHT_CYAN << " |\n" << RESET;

    cout << BRIGHT_CYAN << line << "\n" << RESET;

    // Controls
    string controls = "[WASD] Move | [SPACE] Punch | [K] Kamehameha | [ESC] Quit";
    cout << BRIGHT_CYAN << "| " << RESET << controls;
    for (int i = 0; i < contentWidth - controls.length(); i++) cout << " ";
    cout << BRIGHT_CYAN << " |\n" << RESET;

    // Combat message
    if (!combatMessage.empty()) {
        string msg = "> " + combatMessage;
        cout << BRIGHT_CYAN << "| " << RESET << BRIGHT_YELLOW << msg << RESET;
        for (int i = 0; i < contentWidth - msg.length(); i++) cout << " ";
        cout << BRIGHT_CYAN << " |\n" << RESET;
    }

    cout << BRIGHT_CYAN << line << "\n" << RESET;
    cout << flush;
}

// Animate enemy melee attack 
void animateEnemyMeleeAttack() {
    // Determine attack direction based on player position relative to enemy
    int attackDirection;
    if (playerX < enemyX) {
        attackDirection = -1; // Player is to the LEFT of enemy, attack LEFT
    } else {
        attackDirection = 1;  // Player is to the RIGHT of enemy, attack RIGHT
    }

    for (int wave = 0; wave < 2; wave++) {
        initializeMap(currentLevel);
        drawEnergyBalls();

        // Draw enemy first
        if (enemyHealth > 0) {
            if (currentLevel == 1) drawMetalCooler(enemyX, enemyY);
            else if (currentLevel == 2) drawFrieza(enemyX, enemyY);
            else drawCell(enemyX, enemyY);
        }

        // Draw player
        drawGoku(playerX, playerY);

        // Calculate attack starting position based on direction
        int attackStartX;
        if (attackDirection < 0) {
            // Attacking left: start from left edge of enemy
            attackStartX = enemyX - 1;
        } else {
            // Attacking right: start from right edge of enemy
            attackStartX = enemyX + 6; // Enemy sprite is 5 wide, so +6 is just after
        }

        int attackY = enemyY + 2;

        // Draw 8 attack characters extending in the direction towards player
        for (int i = 0; i < 8; i++) {
            int posX = attackStartX + (i * attackDirection);

            // Make sure attack doesn't overlap player sprite area
            if (posX >= 1 && posX < MAP_WIDTH - 1 && attackY >= 1 && attackY < MAP_HEIGHT - 1) {
                // Don't draw on player sprite area (playerX to playerX+5)
                if (posX < playerX || posX > playerX + 5) {
                    gameMap[attackY][posX] = (wave % 2 == 0) ? '<' : '>';
                }
            }
        }

        // Render with colors
        cout << "\033[H";
        for (int i = 0; i < MAP_HEIGHT; i++) {
            for (int j = 0; j < MAP_WIDTH; j++) {
                char c = gameMap[i][j];
                if (c == '<' || c == '>') {
                    cout << BRIGHT_RED << c << RESET;
                }
                else if (c == 'W' || c == '(' || c == ')' || c == 'o') {
                    cout << BRIGHT_YELLOW << c << RESET;
                }
                else if (c == '[' || c == ']' || c == '{' || c == '}') {
                    cout << BRIGHT_RED << c << RESET;
                }
                else if (c == '#' || c == '@' || c == 'H' || c == '^' || c == '*' || c == 'V') {
                    cout << RED << c << RESET;
                }
                else if (c == 'O') {
                    cout << BRIGHT_MAGENTA << c << RESET;
                }
                else {
                    cout << c;
                }
            }
            cout << "\n";
        }
        cout << flush;
        sleepMs(80);
    }
}

// Animate Boss Special Move - PURPLE DEATH BEAM!
void animateBossSpecialMove() {
    // Check if player is aligned and in front
    int yDiff = abs(enemyY - playerY);
    bool yAligned = (yDiff <= 5);

    int attackDirection = (playerX < enemyX) ? -1 : 1;
    bool inDirection = (attackDirection < 0 && playerX < enemyX) || (attackDirection > 0 && playerX > enemyX);

    bool playerHit = (yAligned && inDirection);

    // Get boss special move name based on level
    string specialName;
    if (currentLevel == 1) specialName = "SUPERNOVA";
    else if (currentLevel == 2) specialName = "DEATH BEAM";
    else specialName = "PERFECT BLAST";

    for (int wave = 0; wave < 3; wave++) {
        initializeMap(currentLevel);

        if (enemyHealth > 0) {
            if (currentLevel == 1) drawMetalCooler(enemyX, enemyY);
            else if (currentLevel == 2) drawFrieza(enemyX, enemyY);
            else drawCell(enemyX, enemyY);
        }
        drawGoku(playerX, playerY);

        int beamStart = enemyX + (attackDirection > 0 ? 6 : -1);
        int beamY = enemyY + 2;
        int beamLength = (wave + 1) * 25;

        // Draw PURPLE/GREEN beam (different from Kamehameha's cyan)
        for (int i = 0; i < beamLength; i++) {
            int posX = beamStart + (i * attackDirection);
            if (posX >= 1 && posX < MAP_WIDTH - 1 && beamY >= 1 && beamY < MAP_HEIGHT - 1) {
                // Use different characters: # and %
                gameMap[beamY][posX] = (wave % 2 == 0) ? '#' : '%';
                if (beamY - 1 >= 1) gameMap[beamY - 1][posX] = ':';
                if (beamY + 1 < MAP_HEIGHT - 1) gameMap[beamY + 1][posX] = ':';
            }
        }

        cout << "\033[H";
        for (int i = 0; i < MAP_HEIGHT; i++) {
            for (int j = 0; j < MAP_WIDTH; j++) {
                char c = gameMap[i][j];
                // Color boss beam BRIGHT_MAGENTA (purple)
                if (c == '#' || c == '%') cout << BRIGHT_MAGENTA << c << RESET;
                else if (c == ':') cout << BRIGHT_RED << c << RESET;
                else if (c == 'W' || c == '(' || c == ')' || c == 'o') cout << BRIGHT_YELLOW << c << RESET;
                else if (c == '[' || c == ']' || c == '{' || c == '}' || c == '<' || c == '>') cout << BRIGHT_RED << c << RESET;
                else if (c == '@' || c == 'H' || c == '^' || c == '*' || c == 'V') cout << RED << c << RESET;
                else cout << c;
            }
            cout << "\n";
        }
        cout << "\n" << BRIGHT_MAGENTA << "                    " << specialName << "!!! ";
        cout << RESET << "\n" << flush;

        sleepMs(150);
    }

    // Apply damage if hit
    if (playerHit) {
        int damage = 25; // Boss special does 25 damage
        playerHealth -= damage;
        if (playerHealth < 0) playerHealth = 0;
        combatMessage = specialName + " HIT! -" + to_string(damage) + " HP!";
    } else {
        combatMessage = specialName + " MISSED!";
    }
}

void handleCombat() {
    if (enemyHealth <= 0) return;

    int distance = abs(playerX - enemyX) + abs(playerY - enemyY);

    enemyAttackCounter++;

    int shootFreq = 20;  
    int meleeFreq = 10;  
    int specialFreq = 40; 

    // Boss Special Move (Normal/Hard difficulty only)
    if (DIFFICULTY >= 2 && enemySpecialCharges > 0 && enemyAttackCounter % specialFreq == 0) {
        animateBossSpecialMove();
        enemySpecialCharges--;
        return; // Skip other attacks this tick
    }

    // Long range: shoot energy balls
    if (distance > 15 && enemyAttackCounter % shootFreq == 0) {
        if (ballCount < 2) {
            animateEnemyCharge();
            spawnEnemyBall();
        }
    }

    // Close range: melee attack (DIRECTION-AWARE!)
    if (distance <= 25 && distance > 10 && enemyAttackCounter % meleeFreq == 0) {
        animateEnemyMeleeAttack(); // Now tracks player position!
        playerHealth -= enemyAttackPower;
        if (playerHealth < 0) playerHealth = 0;
        combatMessage = enemyName + " melee! -" + to_string(enemyAttackPower) + " HP!";
        cellRegenerate();
    }
}

// Player normal attack animation 
void playerNormalAttack() {
    if (enemyHealth <= 0) return;

    int distance = abs(playerX - enemyX) + abs(playerY - enemyY);

    if (distance <= 25) {
        for (int wave = 0; wave < 2; wave++) {
            initializeMap(currentLevel);
            drawEnergyBalls();

            // Draw enemy first
            if (enemyHealth > 0) {
                if (currentLevel == 1) drawMetalCooler(enemyX, enemyY);
                else if (currentLevel == 2) drawFrieza(enemyX, enemyY);
                else drawCell(enemyX, enemyY);
            }

            // Draw player
            drawGoku(playerX, playerY);

            // Attack starts from edge of player sprite in last movement direction
            int punchX = playerX + (playerLastDirection > 0 ? 6 : -6);
            int punchY = playerY + 2;

            // Draw 8 attack characters
            for (int i = 0; i < 8; i++) {
                int posX = punchX + (i * playerLastDirection);
                if (posX >= 1 && posX < MAP_WIDTH - 1 && punchY >= 1 && punchY < MAP_HEIGHT - 1) {
                    // Don't draw on enemy sprite area
                    if (posX < enemyX || posX > enemyX + 5) {
                        gameMap[punchY][posX] = (wave % 2 == 0) ? '-' : '*';
                    }
                }
            }

            cout << "\033[H";
            for (int i = 0; i < MAP_HEIGHT; i++) {
                for (int j = 0; j < MAP_WIDTH; j++) {
                    char c = gameMap[i][j];
                    if (c == '-' || c == '*') cout << YELLOW << c << RESET;
                    else if (c == 'W' || c == '(' || c == ')') cout << BRIGHT_YELLOW << c << RESET;
                    else cout << c;
                }
                cout << "\n";
            }
            cout << flush;
            sleepMs(80);
        }

        // Apply damage
        enemyHealth -= playerAttackPower;
        if (enemyHealth < 0) enemyHealth = 0;
        playerScore += playerAttackPower;
        combatMessage = "Goku punches! -" + to_string(playerAttackPower) + " HP!";
    } else {
        combatMessage = "Too far! Get closer!";
    }
}

// Player Kamehameha special attack 
void playerKamehameha() {
    if (enemyHealth <= 0) return;

    if (playerKamehamehaCharges > 0) {
        // Check if enemy is in the beam's path
        bool enemyHit = false;

        // Check if enemy is roughly aligned on Y axis (within beam height)
        int yDiff = abs(enemyY - playerY);
        bool yAligned = (yDiff <= 5); // Beam is 3 lines tall, give some leeway

        // Check if enemy is in the direction we're attacking
        bool inDirection = false;
        if (playerLastDirection > 0) {
            // Attacking right: enemy must be to the right of player
            inDirection = (enemyX > playerX);
        } else {
            // Attacking left: enemy must be to the left of player
            inDirection = (enemyX < playerX);
        }

        // Enemy is hit only if aligned and in correct direction
        enemyHit = (yAligned && inDirection);

        // Show animation regardless
        animateKamehameha();
        playerKamehamehaCharges--;

        // Apply damage only if enemy was actually hit
        if (enemyHit) {
            enemyHealth -= KAMEHAMEHA_DAMAGE;
            if (enemyHealth < 0) enemyHealth = 0;
            playerScore += (KAMEHAMEHA_DAMAGE * 2);
            combatMessage = "KAMEHAMEHA!!! -" + to_string(KAMEHAMEHA_DAMAGE) + " HP!";
        } else {
            combatMessage = "KAMEHAMEHA MISSED! Enemy not in beam path!";
        }
    } else {
        combatMessage = "No charges left!";
    }
}

// Load a new level
void loadLevel(int level) {
    currentLevel = level;
    initializeMap(level);
    initializeEnemy(level);
    playerKamehamehaCharges = 3; // RESET to 3 each battle
    combatMessage = "NEW BATTLE!";
}

// Process keyboard input
void processInput() {
    if (kbhit()) {
        char key = getch();

        // Movement keys
        if (key == 'w' || key == 'W' || key == 's' || key == 'S' || 
            key == 'a' || key == 'A' || key == 'd' || key == 'D') {
            movePlayer(key);
            combatMessage = "";
        }
        // Normal attack
        else if (key == ' ') {
            playerNormalAttack();
        }
        // Kamehameha
        else if (key == 'k' || key == 'K') {
            playerKamehameha();
        }
        // Quit
        else if (key == 27) {
            gameRunning = false;
        }
    }
}

// Show level transition screen
void showLevelTransition(int level) {
    flushInputBuffer();

    clearScreen();
    string border = generateBorder();
    int contentWidth = MAP_WIDTH - 4;

    cout << BRIGHT_YELLOW << "\n\n\n\n\n" << border << "\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string msg;
    if (level == 2) msg = ">>> LEVEL 2: FRIEZA APPROACHES! <<<";
    else msg = ">>> FINAL LEVEL: PERFECT CELL! <<<";

    int msgPad = (contentWidth - msg.length()) / 2;
    cout << "| ";
    for (int i = 0; i < msgPad; i++) cout << " ";
    cout << BRIGHT_RED << msg << RESET;
    for (int i = 0; i < contentWidth - msgPad - msg.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    cout << border << "\n" << RESET;
    cout << flush;

    flushInputBuffer();
    sleepMs(2000);
    flushInputBuffer();

    showVillainDialogue(level);
}

// Main game update loop
void updateGame() {
    if (enemyHealth > 0) {
        moveEnemyTowardsPlayer();
    }

    // Update projectiles
    updateEnemyBalls();

    // Check if enemy defeated
    if (enemyHealth <= 0) {
        playerScore += (100 * currentLevel);

        combatMessage = "*** " + enemyName + " DEFEATED! ***";
        renderMap();
        displayUI();

        flushInputBuffer();
        sleepMs(2000);
        flushInputBuffer();

        currentLevel++;
        if (currentLevel <= 3) {
            showLevelTransition(currentLevel);
            loadLevel(currentLevel);
            healPlayer(50);
            flushInputBuffer();
        } else {
            // Victory screen
            showCursor();
            clearScreen();
            string border = generateBorder();
            int contentWidth = MAP_WIDTH - 4;

            cout << BRIGHT_YELLOW << "\n\n\n\n" << border << "\n";

            cout << "| ";
            for (int i = 0; i < contentWidth; i++) cout << " ";
            cout << " |\n";

            string victory = "*** LEGENDARY VICTORY! ***";
            int victoryPad = (contentWidth - victory.length()) / 2;
            cout << "| ";
            for (int i = 0; i < victoryPad; i++) cout << " ";
            cout << victory;
            for (int i = 0; i < contentWidth - victoryPad - victory.length(); i++) cout << " ";
            cout << " |\n";

            cout << "| ";
            for (int i = 0; i < contentWidth; i++) cout << " ";
            cout << " |\n";

            string diffName = (DIFFICULTY == 1) ? "EASY" : (DIFFICULTY == 2) ? "NORMAL" : "HARD";
            string saved = "GOKU SAVED EARTH ON " + diffName + " MODE!";
            int savedPad = (contentWidth - saved.length()) / 2;
            cout << "| ";
            for (int i = 0; i < savedPad; i++) cout << " ";
            cout << saved;
            for (int i = 0; i < contentWidth - savedPad - saved.length(); i++) cout << " ";
            cout << " |\n";

            cout << "| ";
            for (int i = 0; i < contentWidth; i++) cout << " ";
            cout << " |\n";

            string scoreText = "FINAL SCORE: " + to_string(playerScore);
            int scorePad = (contentWidth - scoreText.length()) / 2;
            cout << "| ";
            for (int i = 0; i < scorePad; i++) cout << " ";
            cout << scoreText;
            for (int i = 0; i < contentWidth - scorePad - scoreText.length(); i++) cout << " ";
            cout << " |\n";

            cout << "| ";
            for (int i = 0; i < contentWidth; i++) cout << " ";
            cout << " |\n";

            cout << border << "\n" << RESET << "\n";
            gameRunning = false;
            return;
        }
    }

    // Check if player defeated
    if (playerHealth <= 0) {
        showCursor();
        clearScreen();
        string border = generateBorder();
        int contentWidth = MAP_WIDTH - 4;

        cout << BRIGHT_RED << "\n\n\n\n" << border << "\n";

        cout << "| ";
        for (int i = 0; i < contentWidth; i++) cout << " ";
        cout << " |\n";

        string gameOver = "XX GAME OVER XX";
        int goPad = (contentWidth - gameOver.length()) / 2;
        cout << "| ";
        for (int i = 0; i < goPad; i++) cout << " ";
        cout << gameOver;
        for (int i = 0; i < contentWidth - goPad - gameOver.length(); i++) cout << " ";
        cout << " |\n";

        cout << "| ";
        for (int i = 0; i < contentWidth; i++) cout << " ";
        cout << " |\n";

        string defeated = "The villains were too powerful...";
        int defPad = (contentWidth - defeated.length()) / 2;
        cout << "| ";
        for (int i = 0; i < defPad; i++) cout << " ";
        cout << defeated;
        for (int i = 0; i < contentWidth - defPad - defeated.length(); i++) cout << " ";
        cout << " |\n";

        cout << "| ";
        for (int i = 0; i < contentWidth; i++) cout << " ";
        cout << " |\n";

        string scoreText = "FINAL SCORE: " + to_string(playerScore);
        int scorePad = (contentWidth - scoreText.length()) / 2;
        cout << "| ";
        for (int i = 0; i < scorePad; i++) cout << " ";
        cout << scoreText;
        for (int i = 0; i < contentWidth - scorePad - scoreText.length(); i++) cout << " ";
        cout << " |\n";

        string levelText = "LEVEL REACHED: " + to_string(currentLevel) + "/3";
        int levelPad = (contentWidth - levelText.length()) / 2;
        cout << "| ";
        for (int i = 0; i < levelPad; i++) cout << " ";
        cout << levelText;
        for (int i = 0; i < contentWidth - levelPad - levelText.length(); i++) cout << " ";
        cout << " |\n";

        cout << "| ";
        for (int i = 0; i < contentWidth; i++) cout << " ";
        cout << " |\n";

        cout << border << "\n" << RESET << "\n";
        gameRunning = false;
        return;
    }

    // Handle enemy combat
    handleCombat();
}

// Initialize game state
void initializeGame() {
    srand(time(0));
    enableRawMode();
    hideCursor();
    initializePlayer();
    loadLevel(1);
    gameRunning = true;
}

// Main game loop
void runGame() {
    initializeGame();

    showVillainDialogue(1);

    flushInputBuffer();
    clearScreen();

    while (gameRunning) {
        renderMap();
        displayUI();
        processInput();
        updateGame();

        if (!gameRunning) {
            break;
        }

        sleepMs(30);
    }

    disableRawMode();
    showCursor();
}

// Kamehameha animation
void animateKamehameha() {
    for (int wave = 0; wave < 3; wave++) {
        initializeMap(currentLevel);

        if (enemyHealth > 0) {
            if (currentLevel == 1) drawMetalCooler(enemyX, enemyY);
            else if (currentLevel == 2) drawFrieza(enemyX, enemyY);
            else drawCell(enemyX, enemyY);
        }
        drawGoku(playerX, playerY);

        int beamStart = playerX + (playerLastDirection > 0 ? 6 : -6);
        int beamY = playerY + 2;
        int beamLength = (wave + 1) * 25;

        for (int i = 0; i < beamLength; i++) {
            int posX = beamStart + (i * playerLastDirection);
            if (posX >= 1 && posX < MAP_WIDTH - 1 && beamY >= 1 && beamY < MAP_HEIGHT - 1) {
                gameMap[beamY][posX] = (wave % 2 == 0) ? '=' : '~';
                if (beamY - 1 >= 1) gameMap[beamY - 1][posX] = '.';
                if (beamY + 1 < MAP_HEIGHT - 1) gameMap[beamY + 1][posX] = '.';
            }
        }

        cout << "\033[H";
        for (int i = 0; i < MAP_HEIGHT; i++) {
            for (int j = 0; j < MAP_WIDTH; j++) {
                char c = gameMap[i][j];
                if (c == '=' || c == '~') cout << BRIGHT_CYAN << c << RESET;
                else if (c == '.') cout << CYAN << c << RESET;
                else if (c == 'W' || c == '(' || c == ')' || c == 'o') cout << BRIGHT_YELLOW << c << RESET;
                else if (c == '[' || c == ']' || c == '{' || c == '}' || c == '<' || c == '>') cout << BRIGHT_RED << c << RESET;
                else if (c == '#' || c == '@' || c == 'H' || c == '^' || c == '*' || c == 'V') cout << RED << c << RESET;
                else cout << c;
            }
            cout << "\n";
        }
        cout << "\n" << BRIGHT_CYAN << "                    KA-ME-HA-ME-";
        if (wave == 2) cout << "HAAAA!!!";
        cout << RESET << "\n" << flush;

        sleepMs(150);
    }
}

// Enemy charge animation before energy ball
void animateEnemyCharge() {
    for (int wave = 0; wave < 2; wave++) {
        initializeMap(currentLevel);
        drawEnergyBalls();

        if (enemyHealth > 0) {
            if (currentLevel == 1) drawMetalCooler(enemyX, enemyY);
            else if (currentLevel == 2) drawFrieza(enemyX, enemyY);
            else drawCell(enemyX, enemyY);
        }
        drawGoku(playerX, playerY);

        int chargeX = enemyX + 2;
        int chargeY = enemyY + 1;

        // Draw charging effect around enemy
        for (int i = -2; i <= 2; i++) {
            for (int j = -2; j <= 2; j++) {
                int posX = chargeX + j;
                int posY = chargeY + i;
                if (posX >= 1 && posX < MAP_WIDTH - 1 && posY >= 1 && posY < MAP_HEIGHT - 1) {
                    if (abs(i) + abs(j) <= 2) {
                        gameMap[posY][posX] = (wave % 2 == 0) ? '+' : '*';
                    }
                }
            }
        }

        cout << "\033[H";
        for (int i = 0; i < MAP_HEIGHT; i++) {
            for (int j = 0; j < MAP_WIDTH; j++) {
                char c = gameMap[i][j];
                if (c == '+' || c == '*') cout << BRIGHT_MAGENTA << c << RESET;
                else if (c == 'W' || c == '(' || c == ')') cout << BRIGHT_YELLOW << c << RESET;
                else if (c == '[' || c == ']' || c == '{' || c == '}' || c == '<' || c == '>') cout << BRIGHT_RED << c << RESET;
                else if (c == '#' || c == '@' || c == 'H' || c == '^' || c == 'V') cout << RED << c << RESET;
                else if (c == 'O') cout << BRIGHT_MAGENTA << c << RESET;
                else cout << c;
            }
            cout << "\n";
        }
        cout << flush;
        sleepMs(120);
    }
}

// Ask player after game ends
int askAfterGame() {
    clearScreen();
    string border = generateBorder();
    int contentWidth = MAP_WIDTH - 4;

    cout << BRIGHT_CYAN << "\n\n\n\n\n" << border << "\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string title = "WHAT'S NEXT?";
    int titlePad = (contentWidth - title.length()) / 2;
    cout << "| ";
    for (int i = 0; i < titlePad; i++) cout << " ";
    cout << BRIGHT_YELLOW << title << RESET;
    for (int i = 0; i < contentWidth - titlePad - title.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string option1 = "[R] - REMATCH (Play Again - Same Difficulty)";
    int o1Pad = (contentWidth - option1.length()) / 2;
    cout << "| ";
    for (int i = 0; i < o1Pad; i++) cout << " ";
    cout << BRIGHT_GREEN << option1 << RESET;
    for (int i = 0; i < contentWidth - o1Pad - option1.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string option2 = "[M] - MAIN MENU (Change Difficulty)";
    int o2Pad = (contentWidth - option2.length()) / 2;
    cout << "| ";
    for (int i = 0; i < o2Pad; i++) cout << " ";
    cout << BRIGHT_YELLOW << option2 << RESET;
    for (int i = 0; i < contentWidth - o2Pad - option2.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string option3 = "[Q] - QUIT GAME (Exit)";
    int o3Pad = (contentWidth - option3.length()) / 2;
    cout << "| ";
    for (int i = 0; i < o3Pad; i++) cout << " ";
    cout << BRIGHT_RED << option3 << RESET;
    for (int i = 0; i < contentWidth - o3Pad - option3.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    string prompt = "Select an option...";
    int promptPad = (contentWidth - prompt.length()) / 2;
    cout << "| ";
    for (int i = 0; i < promptPad; i++) cout << " ";
    cout << WHITE << prompt << RESET;
    for (int i = 0; i < contentWidth - promptPad - prompt.length(); i++) cout << " ";
    cout << " |\n";

    cout << "| ";
    for (int i = 0; i < contentWidth; i++) cout << " ";
    cout << " |\n";

    cout << border << "\n" << RESET << flush;

    termios old_term;
    tcgetattr(STDIN_FILENO, &old_term);
    termios new_term = old_term;
    new_term.c_lflag &= ~(ECHO | ICANON);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &new_term);

    int choice = -1;
    char key;
    while (true) {
        read(STDIN_FILENO, &key, 1);
        if (key == 'r' || key == 'R') {
            choice = 1; // Rematch
            break;
        }
        else if (key == 'm' || key == 'M') {
            choice = 0; // Main menu
            break;
        }
        else if (key == 'q' || key == 'Q') {
            choice = -1; // Quit
            break;
        }
    }

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &old_term);
    return choice;
}

// Main function
int main() {
    bool running = true;
    bool showIntro = true;

    while (running) {
        if (showIntro) {
            showBigIntro();
            showGameInstructions();
            showIntro = false; // Show intro only once
        }

        int menuChoice = showMainMenu();

        if (menuChoice == 0) {
            break; // Quit from main menu
        }

        selectDifficulty();
        runGame();

        int afterChoice = askAfterGame();

        if (afterChoice == 1) {
            continue; // Rematch
        } else if (afterChoice == 0) {
            continue; // Main menu
        } else {
            running = false; // Quit
        }
    }

    // Goodbye message
    clearScreen();
    cout << BRIGHT_YELLOW << "\n\n\n";
    cout << "                    ╔══════════════════════════════════════╗\n";
    cout << "                    ║   THANKS FOR PLAYING! SEE YOU SOON!  ║\n";
    cout << "                    ╚══════════════════════════════════════╝\n";
    cout << RESET << "\n\n";

    return 0;
}
