#define _POSIX_C_SOURCE 200809L
#include <sys/select.h>
#include <unistd.h>
#include <errno.h>
#include <termios.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"
void showHand(Player *player) {
    printf("\n=== YOUR HAND ===\n");

    for (int i = 0; i < player->cardCount; i++) {
        printf("%d. ", i + 1);
        printCard(player->hand[i]);
    }
}
void startRound(Game*game,Player players[]){
    int chosenRank;
    printf("\n=== NEW ROUND ===\n");
    printf("%s is starting this round!\n",
           players[game->currentPlayer].name);

    if (game->currentPlayer == 0) {
        do {
            printf("Choose a rank (1-13): ");

            if (scanf("%d", &chosenRank) != 1) {
                if (feof(stdin)) {
                exit(0);
                }
                printf("Please enter a number.\n");

                int ch;
                while ((ch = getchar()) != '\n' && ch != EOF) {
                }

                chosenRank = 0;
                continue;
            }

            if (chosenRank < 1 || chosenRank > 13) {
                printf("Invalid rank! Choose between 1 and 13.\n");
            }

        } while (chosenRank < 1 || chosenRank > 13);
    } else {
        chosenRank = rand() % 13 + 1;
    }
    chooseRank(game, chosenRank);

    printf("%s chose %s!\n",
           players[game->currentPlayer].name,
           rankName(game->currentRank));
}

void playCards(Game *game, Player players[]) {
    Player *player = &players[game->currentPlayer];

    int count;
    int selected[4];

    // Step 1: Display the player's hand
    showHand(player);

    // Step 2: Ask how many cards to play
    while (1) {
        printf("\nHow many cards do you want to play (1-4)? ");

        if (scanf("%d", &count) != 1) {
            if (feof(stdin)) {
            exit(0);
        }
            printf("Invalid input! Enter a number.\n");

            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }
            continue;
        }

        if (count >= 1 && count <= 4 &&
            count <= player->cardCount &&
            count <= DECK_SIZE - game->pileCount) {
            break;
        }

        printf("Invalid number of cards! Try again.\n");
    }

    // Step 3: Ask which cards to play
    for (int i = 0; i < count; i++) {
        int choice;

        printf("Choose card %d (enter its number): ", i + 1);

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input! Enter a number.\n");

            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {
            }

            i--;
            continue;
        }

        // Check whether the card number exists
        if (choice < 1 || choice > player->cardCount) {
            printf("Invalid card number. Try again.\n");
            i--;
            continue;
        }

        // Check whether this card was already selected
        int duplicate = 0;

        for (int j = 0; j < i; j++) {
            if (selected[j] == choice - 1) {
                duplicate = 1;
                break;
            }
        }

        if (duplicate) {
            printf("You already selected that card. Try again.\n");
            i--;
            continue;
        }

        selected[i] = choice - 1;
    }

    // Perform the selected play using the shared game engine
    if(!playSelected(game, players, selected, count)){
    printf("Invalid play!\n");
    return;
}

    // Step 8: Announce the play without revealing the cards
    printf("\n%s placed %d card(s) face down!\n",
           player->name, count);

    printf("%s claims to have played %d %s(s).\n",
           player->name, count, rankName(game->currentRank));

    printf("Cards remaining: %d\n", player->cardCount);
    printf("Cards in pile: %d\n", game->pileCount);
}

static long long nowMs(void) {
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);

    return (long long)t.tv_sec * 1000
           + t.tv_nsec / 1000000;
}
void clearPendingInput(void) {

    if (isatty(STDIN_FILENO)) {
        tcflush(STDIN_FILENO, TCIFLUSH);
    }
}

int challengeWindow(Game *game) {

    const int windowMs = 5000;

    int accused = game->lastPlayer;
    int firstBot = -1;
    int botDelay = windowMs;

    // Check whether each computer wants to challenge
    for (int i = 1; i < PLAYERS; i++) {

        // A player cannot challenge themselves
        if (i == accused) {
            continue;
        }

        if (shouldCallBluff(game, i)) {

            // Random reaction time
            int delay = 500 + rand() % 4500;

            // Find the fastest computer
            if (delay < botDelay) {
                botDelay = delay;
                firstBot = i;
            }
        }
    }

    printf("\nChallenge window: 5 seconds.\n");

    if (accused != 0) {
        printf("Type B and press Enter to call BLUFF!\n");
    }

    fflush(stdout);

    long long start = nowMs();
    long long deadline = start + botDelay;

    while (1) {

        long long remaining = deadline - nowMs();

        if (remaining <= 0) {
            break;
        }

        struct timeval timeout = {
            remaining / 1000,
            (remaining % 1000) * 1000
        };

        fd_set input;

        FD_ZERO(&input);
        FD_SET(STDIN_FILENO, &input);

        int ready = select(
            STDIN_FILENO + 1,
            &input,
            NULL,
            NULL,
            &timeout
        );

        if (ready < 0) {

            if (errno == EINTR) {
                continue;
            }

            perror("select");
            exit(EXIT_FAILURE);
        }

        if (ready == 0) {
            break;
        }

        char line[128];

        if (!fgets(line, sizeof line, stdin)) {
            exit(0);
        }

        // Human challenges before the fastest computer
        if (nowMs() < deadline && accused != 0 && (line[0] == 'b' || line[0] == 'B') && line[1] == '\n') {
            clearPendingInput();
            return 0;
        }
    }

    if (firstBot != -1) {

    const char *names[] = {
        "YOU", "HARVEY", "MIKE", "JOE"
    };

    printf("%s calls BLUFF first! (%.2f seconds)\n",
           names[firstBot], botDelay / 1000.0);
} else {
        printf("Nobody called BLUFF.\n");
    }
    clearPendingInput();
    return firstBot;
}

int main(void) {

    Card deck[DECK_SIZE];

    Player players[PLAYERS] = {
        {"YOU", {{0}}, 0},
        {"HARVEY", {{0}}, 0},
        {"MIKE", {{0}}, 0},
        {"JOE", {{0}}, 0}
    };

    Game game = {
        .pileCount = 0,
        .currentPlayer = 0,
        .currentRank = 0,
        .lastPlayer = -1,
        .lastPlayCount = 0
    };

    // Prevent input buffering problems
    setvbuf(stdin, NULL, _IONBF, 0);

    srand((unsigned int)time(NULL));

    printf("Welcome to BLUFF MASTER!\n");

    initializeDeck(deck);
    printf("\n52 cards successfully created!\n");

    shuffleDeck(deck);
    printf("Deck shuffled successfully!\n");

    dealCards(deck, players);
    printf("Cards dealt successfully!\n");

    while (1) {

        // Start a new round if necessary
        if (game.currentRank == 0) {

            if (game.currentPlayer == 0) {
                showHand(&players[0]);
            }

            startRound(&game, players);
        }

        // Remember who is playing
        int played = game.currentPlayer;

        // HUMAN TURN
        if (played == 0) {

            printf("\n========================\n");
            printf("       YOUR TURN\n");
            printf("========================\n");

            printf("Current rank: %s\n",
                   rankName(game.currentRank));

            printf("Cards in pile: %d\n",
                   game.pileCount);

            playCards(&game, players);

            // Remove leftover newline from scanf
            int ch;

            while ((ch = getchar()) != '\n' &&
                   ch != EOF) {
            }

            if (ch == EOF) {
                return 0;
            }

        } else {

            // COMPUTER TURN
            computerPlay(&game, players);
        }

        // Safety check
        if (game.lastPlayer != played ||
            game.currentPlayer == played) {

            printf("ERROR: Invalid game state.\n");
            return 1;
        }
        if (players[played].cardCount == 0) {
            printf("\n!!! FINAL CARD ALERT !!!\n");
            printf("%s has no cards remaining!\n",
            players[played].name);
            printf("This is the final chance to call BLUFF!\n");
}

        // Everyone can now challenge
        int challenger = challengeWindow(&game);

        if (challenger != -1) {
            callBluff(&game, players, challenger);
        }
        // Verifies that no cards have been lost or created
        if (validateGame(&game, players) == 0) {
            return 1;}

        // Check for a winner AFTER the challenge
        if (players[played].cardCount == 0) {

            printf("\n============================\n");
            printf("        GAME OVER!\n");
            printf("============================\n");

            printf("%s WINS BLUFF MASTER!!!\n",
                   players[played].name);

            printf("CONGRATULATIONS %s, YOU ARE THE "
                   "ULTIMATE BLUFF MASTER!!\n",
                   players[played].name);

            break;
        }
    }

    return 0;
}