#include "main.h"


#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

UART_HandleTypeDef huart2;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);


extern void str_to_lower(char *s);
extern void str_to_upper(char *s);
extern unsigned int has_items(unsigned int items, unsigned int need);


void game_print(const char *s)
{
    HAL_UART_Transmit(&huart2, (uint8_t *)s, strlen(s), HAL_MAX_DELAY);
}

char game_getchar(void)
{
    uint8_t c;
    HAL_UART_Receive(&huart2, &c, 1, HAL_MAX_DELAY);
    return (char)c;
}

void game_readline(char *buf, int max)
{
    int i = 0;
    while (1) {
        char c = game_getchar();
        if (c == '\r' || c == '\n') { game_print("\r\n"); break; }
        if ((c == 8 || c == 127) && i > 0) { i--; game_print("\b \b"); }
        else if (i < max - 1 && c >= 32) {
            buf[i++] = c;
            HAL_UART_Transmit(&huart2, (uint8_t *)&c, 1, HAL_MAX_DELAY);
        }
    }
    buf[i] = '\0';
}

void game_printf(const char *fmt, ...)
{
    char buf[384];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof buf, fmt, args);
    va_end(args);
    game_print(buf);
}

//defines the rooms characteristics
typedef struct {
    const char *name;
    const char *text;
    const char *options[3];
    int next[3];
    void (*on_enter)(void);
    unsigned int requires;      // 0 = anyone can enter
} Room;

//defines the rooms
enum { START = 1, Station = 2, Bedroom = 3, Diner = 4,
       TrainLock = 5, Win1 = 6, Win2 = 7, DEAD = 8 };

#define NAME_MAX_LENGTH 16

//items
#define ITEM_Key   (1 << 0)
#define ITEM_Code  (1 << 1)
#define ITEM_Box   (1 << 2)

//difficulty level
typedef enum { easy, hard } Difficulty;

//sets hp based on difficulty
static const int start_hp[] = {
    [easy] = 3,
    [hard] = 1,
};

//defines player characteristics
typedef struct {
    char name[NAME_MAX_LENGTH];
    int  hp;
    Difficulty difficulty;
    unsigned int items;
} Player;
static Player player;

//ASCII image 1
static const char cop_art[] =
"              ,\r\n"
"        _.-\"` `'-.\r\n"
"       '._ __{}_(\r\n"
"         |'--.__\\\r\n"
"        (   ^_\\^\r\n"
"         |   _ |\r\n"
"         )\\___/\r\n"
"     .--'`:._]\r\n"
"    /  \\      '-.\r\n";

//ASCII image 2
static const char bed_art[] =
"     _   ()\r\n"
"() .'_`'.||\r\n"
"||/.| ||\\ |\r\n"
"| /|| || ||         _   ()\r\n"
"|| || || ||    () .'_`'.||\r\n"
"|| || || ||    ||/.| ||\\ |\r\n"
"|| || |I-'`-._ | /|| || ||\r\n"
"||_I'`_.-||-._`'| || || ||\r\n"
"m._ <'_  ||   `|| || || ||\r\n"
"i| `-._`-'|    || || |I-'|\r\n"
"c)     `-._`-._||_I'`_.-||\r\n"
"           `-._` _.-'   ()\r\n"
"               ||       `\r\n"
"               ()\r\n";

//ASCII image 3
static const char chef_art[] =
"      .-~~~-.   .-~~~-.\r\n"
"   .-(       )-(       )-.\r\n"
"  (                       )\r\n"
"  (                       )\r\n"
"   `-.                 .-'\r\n"
"      |               |\r\n"
"      |_______________|\r\n"
"      |               |\r\n"
"      |_______________|\r\n";

static const char win_art[] =
		"\\                 /       ---------       |\\    | \r\n"
		" \\      /\\      /            |           | \\   | \r\n"
		"  \\    /  \\    /             |           |  \\  | \r\n"
		"   \\  /    \\  /              |           |   \\ | \r\n"
		"    \\/      \\/           ---------       |    \\| \r\n";

//what happens when entering the police station
void station_event(void)
{
    game_print(cop_art);
}

void win_event(void)
{
	game_print(win_art);
}

//defines the puzzles
typedef int (*PuzzleFn)(void);

//puzzle 1
int puzzle_bed_easy(void)
{
    char buf[16];
    game_print("The lock asks: what is 2 + 3?\r\n> ");
    game_readline(buf, sizeof buf);
    return atoi(buf) == 5;
}

int puzzle_bed_hard(void)
{
    char buf[16];
    game_print("The lock asks: what is 7 * 8 - 6?\r\n> ");
    game_readline(buf, sizeof buf);
    return atoi(buf) == 50;
}

//sets puzzle based on difficulty
static const PuzzleFn bed_puzzle[] = {
    [easy] = puzzle_bed_easy,
    [hard] = puzzle_bed_hard,
};

//what happens when entering the bedroom
void bedroom_event(void)
{
    game_print(bed_art);

    if (player.items & ITEM_Key) {
        game_printf("It's good to see you again %s! I see you already got the key.\r\n", player.name);
        return;
    }
    game_printf("Hey %s, I'm Dan's sister Emily. The chief told me you would stop by. I'll show you to his room.\r\n", player.name);
    game_print("*You walk into Dan's bedroom and notice a night stand with a lock on it*\r\n");
    game_print("Solve the puzzle to open it.\r\n");
    while (player.hp > 0) {
        if (bed_puzzle[player.difficulty]()) {
            game_print("Correct! The night stand opens up and you find a key!\r\n");
            player.items |= ITEM_Key;
            game_print("Press any key to continue...\r\n");
            game_getchar();
            return;
        }
        player.hp -= 1;
        game_printf("Wrong! Lives left: %d\r\n", player.hp);
    }
}

// puzzle 2
int puzzle_diner_easy(void)
{
    char buf[24];
    game_print("The cook asks: I'm hot in the pan and cold in the fridge. "
               "You crack me for breakfast. I am an ___? (3 letters)\r\n> ");
    game_readline(buf, sizeof buf);

    //converts their answer to lower-case so it matches the expected string answer no matter the capitalization
    str_to_lower(buf);
    return strcmp(buf, "egg") == 0;
}

int puzzle_diner_hard(void)
{
    char buf[24];
    game_print("The cook asks: I have a face and two hands, "
               "but no arms or legs. I am a ____? (5 letters)\r\n> ");
    game_readline(buf, sizeof buf);

    str_to_lower(buf);
    return strcmp(buf, "clock") == 0;
}

//sets diner puzzle based on difficulty
static const PuzzleFn diner_puzzle[] = {
    [easy] = puzzle_diner_easy,
    [hard] = puzzle_diner_hard,
};

//what happens when entering the diner
void diner_event(void)
{
    game_print(chef_art);

    if (player.items & ITEM_Code) {
        game_print("The cook looks at you and nods.\r\n");
        return;
    }
    game_printf("Hey %s, I'm the cook around here.\r\n", player.name);
    game_print("Dan used to love this place and I remember him writing something on the receipts.\r\n");
    game_print("I've been trying to figure out this riddle in the newspaper. Help me out and I'll give you his receipts.\r\n");
    while (player.hp > 0) {
        if (diner_puzzle[player.difficulty]()) {
            game_print("Correct! The cook hands you a receipt with a locker code!\r\n");
            player.items |= ITEM_Code;
            game_print("Press any key to continue...\r\n");
            game_getchar();
            return;
        }
        player.hp -= 1;
        game_printf("Wrong! Lives left: %d\r\n", player.hp);
    }
}

//puzzle 3
int puzzle_train_easy(void)
{
    char buf[16];
    game_print("A 3-digit combination lock hangs on the locker.\r\n"
               "Scratched into the metal:\r\n"
               "  1st digit: the train's 8 cars, divided by 2\r\n"
               "  2nd digit: platform 3, plus 4\r\n"
               "  3rd digit: 9 minus 6\r\n"
               "Enter code: ");
    game_readline(buf, sizeof buf);
    return atoi(buf) == 473;
}

int puzzle_train_hard(void)
{
    char buf[16];
    game_print("a 3-letter lock hangs on the locker.\r\n"
               "a note is taped to the door:\r\n"
               "\"to get the Door to open, take A trip oN the capitals\"\r\n"
               "Enter code: ");
    game_readline(buf, sizeof buf);
    //Changes the input to capital to match the expected answer
    str_to_upper(buf);
    return strcmp(buf, "DAN") == 0;
}

//sets train puzzle based on the difficulty
static const PuzzleFn train_puzzle[] = {
    [easy] = puzzle_train_easy,
    [hard] = puzzle_train_hard,
};


//what happens when entering the train station
void train_event(void)
{
    if (player.items & ITEM_Box) {
        game_print("The locker is empty now. You've read Dan's note.\r\n");
        return;
    }
    game_printf("I'm the conductor around here. You're %s, right?\r\n", player.name);
    game_print("Dan has a locker over here, although I only saw him use it a couple of times...\r\n");
    game_print("I see you got the code and the key for his locker. I'll show you where it is.\r\n");
    game_print("*You open the locker and find another locked box inside with a hint to find the code*\r\n");
    while (player.hp > 0) {
        if (train_puzzle[player.difficulty]()) {
            game_print("*You successfully open the box to find a note left inside*\r\n");
            game_print("If you're reading this it means I am currently on the run.\r\n");
            game_print("I got into some trouble with the wrong people and owe a lot of money...\r\n");
            game_print("As you could've guessed I can't pay it which is why I ran away.\r\n");
            game_print("Please stop following me so they don't catch on... if they find me it's over.\r\n");
            game_print("- Dan\r\n");
            player.items |= ITEM_Box;
            game_print("Press any key to continue...\r\n");
            game_getchar();
            return;
        }
        player.hp -= 1;
        game_printf("Wrong! Lives left: %d\r\n", player.hp);
    }
}

//defines the characteristics of each room
static const Room rooms[] = {
    [START] = { .name = "Start",
                .text = "Welcome to Lost %s! Are you ready to dive into a new adventure?\r\n",
                .options = {"Start", NULL, NULL},
                .next = {Station, 0, 0} },

    [Station] = { .name = "Police Station",
                  .text = "Welcome in %s!\r\n"
                          "We've been waiting for you. One of the townsfolk, Dan, has gone missing.\r\n"
                          "We need your help finding him! Travel to the places below, find clues and crack the case!",
                  .options = {"Search Dan's bedroom", "Search the diner", "Search his train station locker"},
                  .next = {Bedroom, Diner, TrainLock},
                  .on_enter = station_event },

    [Bedroom] = { .name = "Bedroom",
                  .text = "Dan's room is quiet and tidy.",
                  .options = {"Go to the diner", "Go to the train station", NULL},
                  .next = {Diner, TrainLock, 0},
                  .on_enter = bedroom_event },

    [Diner] = { .name = "Diner",
                .text = "The diner smells like coffee and old grease.",
                .options = {"Go to Dan's bedroom", "Go to the train station", NULL},
                .next = {Bedroom, TrainLock, 0},
                .on_enter = diner_event },

    [TrainLock] = { .name = "Train Lockers",
                    .text = "What will you do with what you've learned?",
                    .options = {"Turn Dan in", "Let Dan go", NULL},
                    .next = {Win1, Win2, 0},
                    .on_enter = train_event,
                    .requires = ITEM_Key | ITEM_Code },

    [Win1] = { .name = "Ending",
               .text = "You found out Dan's secret and turned it in to the police.\r\n"
                       "The police are out searching and will inevitably bring Dan back.\r\n"
                       "You win %s!",
               .options = {NULL, NULL, NULL},
               .next = {0, 0, 0},
			   .on_enter = win_event },

    [Win2] = { .name = "Ending",
               .text = "You discovered Dan's secret and decided to let him go.\r\n"
                       "You never solve the case and Dan stays missing.\r\n"
                       "You win %s!",
               .options = {NULL, NULL, NULL},
               .next = {0, 0, 0},
			   .on_enter = win_event },

    [DEAD] = { .name = "Game Over",
               .text = "You have died.",
               .options = {NULL, NULL, NULL},
               .next = {0, 0, 0} },
};

//This is the "map" that tells where the player is
//and what items they have at all times
void show_status(int room)
{
    game_print("\r\n--------------------------------\r\n");
    game_printf("Location: %s\r\n", rooms[room].name);
    game_printf("Lives: %d\r\n", player.hp);

    game_print("Items: ");
    if (player.items == 0) game_print("(none)");
    if (player.items & ITEM_Key)  game_print("[Key] ");
    if (player.items & ITEM_Code) game_print("[Code] ");
    if (player.items & ITEM_Box)  game_print("[Note] ");
    game_print("\r\n--------------------------------\r\n");
}

//shows a title at the start
void title_screen(void)
{
    game_print("\033[2J\033[H");
    game_print("=== LOST ===\r\n\r\n");
    game_print("Press any key to start...\r\n");
    game_getchar();
}

//main menu function
int main_menu(void)
{
    char input[8];

    while (1) {
		//clears page 
        game_print("\033[2J\033[H");
        game_print("=== MAIN MENU ===\r\n\r\n");
        game_print("  1) Continue\r\n");
        game_print("  2) Restart game\r\n");
        game_print("> ");
        game_readline(input, sizeof input);

        if (input[0] == '1') return 0;
        if (input[0] == '2') return 1;

        game_print("Invalid choice.\r\n");
        game_print("Press any key to continue...\r\n");
        game_getchar();
    }
}

//character customization function
void character_screen(void)
{
    char input[NAME_MAX_LENGTH];
    char diff[8];

    game_print("\033[2J\033[H");
    game_print("{Character Creation}\r\n");
    game_print("____________________\r\n\r\n");

    while (1) {
        game_print("Input your name: ");
        game_readline(input, sizeof input);
        if (input[0] != '\0') break;
        game_print("Your name can't be empty silly!\r\n");
    }
    strcpy(player.name, input);

    game_print("\033[2J\033[H");
    game_print("Choose a difficulty:\r\n");
    game_print("1)  Easy (3 lives and easier puzzles)\r\n");
    game_print("2)  Hard (1 life and harder puzzles)\r\n");
    while (1) {
        game_print("> ");
        game_readline(diff, sizeof diff);
        if (diff[0] == '1') { player.difficulty = easy; break; }
        if (diff[0] == '2') { player.difficulty = hard; break; }
        game_print("Invalid choice.\r\n");
    }

    player.hp = start_hp[player.difficulty];
}


void run_game(void)
{
    int room = START;
    char input[16], line[48];

    player.items = 0;

    while (1) {
        const Room *r = &rooms[room];

        game_print("\033[2J\033[H");
        show_status(room);

        if (r->on_enter) r->on_enter();

        game_print("\r\n");
        game_printf(r->text, player.name);
        game_print("\r\n");

        if (player.hp <= 0 && room != DEAD) { room = DEAD; continue; }

        if (r->options[0] == NULL) break;

        for (int i = 0; i < 3 && r->options[i]; i++) {
            snprintf(line, sizeof line, "  %d) %s\r\n", i + 1, r->options[i]);
            game_print(line);
        }
		//adds main menu as an option whenever given the option to go to another room
        game_print("  0) Main menu\r\n");
        game_print("> ");
        game_readline(input, sizeof input);

		//if they input the number fior main menu it send them there and if they input a 1, 
		//they continue where they left off in the same room
        if (input[0] == '0') {
            if (main_menu()) return;
            continue;
        }

        int choice = input[0] - '1';
        if (choice >= 0 && choice < 3 && r->options[choice]) {
            int dest = r->next[choice];
            unsigned int need = rooms[dest].requires;

            if (has_items(player.items, need)) {
                room = dest;
            } else {
                game_print("The way is locked. You still need to find the key and the locker code.\r\n");
                game_print("Press any key to continue...\r\n");
                game_getchar();
            }
        } else {
            game_print("Invalid choice.\r\n");
            game_print("Press any key to continue...\r\n");
            game_getchar();
        }
    }
    game_print("\r\nGame over. Press any key to play again.\r\n");
    game_getchar();
}

int main(void)
{

  HAL_Init();

  SystemClock_Config();

  MX_GPIO_Init();
  MX_USART2_UART_Init();

  title_screen();

  while (1)
  {
    character_screen();
    run_game();
  }

}



void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}


static void MX_USART2_UART_Init(void)
{

  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }

}

static void MX_GPIO_Init(void)
{
  __HAL_RCC_GPIOA_CLK_ENABLE();

}


void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }

}
#ifdef USE_FULL_ASSERT

void assert_failed(uint8_t *file, uint32_t line)
{

}
#endif
