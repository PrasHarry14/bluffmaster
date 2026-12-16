#include "../src/game.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// Additional test function declarations

void testChooseRank(void);
void testInvalidRank(void);
void testRankReset(void);
void testPlaySingleCard(void);
void testPlayMultipleCards(void);
void testDuplicateSelection(void);
void testInvalidSelection(void);
void testInvalidPlayCount(void);
void testPlayWithoutRank(void);
void testCardConservation(void);
// ========================================
// TEST 1: Deck initialization
// ========================================

void testInitializeDeck(void) {

    Card deck[DECK_SIZE];

    initializeDeck(deck);

    int seen[4][13] = {0};

    for (int i = 0; i < DECK_SIZE; i++) {

        assert(deck[i].rank >= 1);
        assert(deck[i].rank <= 13);

        assert(deck[i].suit >= 0);
        assert(deck[i].suit <= 3);

        seen[deck[i].suit][deck[i].rank - 1]++;
    }

    for (int s = 0; s < 4; s++) {
        for (int r = 0; r < 13; r++) {
            assert(seen[s][r] == 1);
        }
    }

    printf("PASS 01: Deck initialization\n");
}


// ========================================
// TEST 2: Deck shuffling
// ========================================

void testShuffleDeck(void) {

    Card deck[DECK_SIZE];

    initializeDeck(deck);
    shuffleDeck(deck);

    int seen[4][13] = {0};

    for (int i = 0; i < DECK_SIZE; i++) {

        assert(deck[i].rank >= 1);
        assert(deck[i].rank <= 13);
        assert(deck[i].suit >= 0);
        assert(deck[i].suit <= 3);

        seen[deck[i].suit][deck[i].rank - 1]++;
    }

    for (int s = 0; s < 4; s++) {
        for (int r = 0; r < 13; r++) {
            assert(seen[s][r] == 1);
        }
    }

    printf("PASS 02: Shuffled deck integrity\n");
}


// ========================================
// TEST 3: Adding a card
// ========================================

void testAddCard(void) {

    Player player = {"TEST", {{0}}, 0};

    Card card = {10, 0};

    addCard(&player, card);

    assert(player.cardCount == 1);
    assert(player.hand[0].rank == 10);
    assert(player.hand[0].suit == 0);

    printf("PASS 03: Adding cards\n");
}


// ========================================
// TEST 4: Removing a card
// ========================================

void testRemoveCard(void) {

    Player player = {"TEST", {{0}}, 0};

    addCard(&player, (Card){5, 0});
    addCard(&player, (Card){10, 1});
    addCard(&player, (Card){13, 2});

    removeCard(&player, 1);

    assert(player.cardCount == 2);
    assert(player.hand[0].rank == 5);
    assert(player.hand[1].rank == 13);

    printf("PASS 04: Removing cards\n");
}


// ========================================
// TEST 5: Invalid card removal
// ========================================

void testInvalidRemoval(void) {

    Player player = {"TEST", {{0}}, 0};

    addCard(&player, (Card){5, 0});

    removeCard(&player, -1);
    removeCard(&player, 10);

    assert(player.cardCount == 1);
    assert(player.hand[0].rank == 5);

    printf("PASS 05: Invalid card removal\n");
}


// ========================================
// TEST 6: Maximum hand capacity
// ========================================

void testHandCapacity(void) {

    Player player = {"TEST", {{0}}, 0};

    for (int i = 0; i < MAX_HANDS; i++) {
        addCard(&player, (Card){5, 0});
    }

    assert(player.cardCount == MAX_HANDS);

    // Attempt to exceed maximum capacity
    addCard(&player, (Card){10, 1});

    assert(player.cardCount == MAX_HANDS);

    printf("PASS 06: Maximum hand capacity\n");
}


// ========================================
// TEST 7: Turn rotation
// ========================================

void testNextPlayer(void) {

    assert(nextPlayer(0) == 1);
    assert(nextPlayer(1) == 2);
    assert(nextPlayer(2) == 3);
    assert(nextPlayer(3) == 0);

    printf("PASS 07: Turn rotation\n");
}


// ========================================
// TEST 8: Card distribution
// ========================================

void testDealCards(void) {

    Card deck[DECK_SIZE];

    Player players[PLAYERS] = {
        {"YOU", {{0}}, 0},
        {"HARVEY", {{0}}, 0},
        {"MIKE", {{0}}, 0},
        {"JOE", {{0}}, 0}
    };

    Game game = {0};

    initializeDeck(deck);
    shuffleDeck(deck);
    dealCards(deck, players);

    for (int i = 0; i < PLAYERS; i++) {
        assert(players[i].cardCount == 13);
    }

    assert(validateGame(&game, players) == 1);

    printf("PASS 08: Card distribution\n");
}


// ========================================
// TEST 9: Truthful play detection
// ========================================

void testTruthfulPlay(void) {

    Game game = {0};

    game.currentRank = 10;
    game.pileCount = 2;
    game.lastPlayCount = 2;

    game.pile[0] = (Card){10, 0};
    game.pile[1] = (Card){10, 1};

    assert(checkBluff(&game) == 0);

    printf("PASS 09: Truthful play detection\n");
}


// ========================================
// TEST 10: Bluff detection
// ========================================

void testBluffDetection(void) {

    Game game = {0};

    game.currentRank = 10;
    game.pileCount = 2;
    game.lastPlayCount = 2;

    game.pile[0] = (Card){10, 0};
    game.pile[1] = (Card){13, 1};

    assert(checkBluff(&game) == 1);

    printf("PASS 10: Bluff detection\n");
}


// ========================================
// TEST 11: Checking only the latest play
// ========================================

void testLastPlayOnly(void) {

    Game game = {0};

    game.currentRank = 10;
    game.pileCount = 4;
    game.lastPlayCount = 2;

    // Previous player's cards
    game.pile[0] = (Card){5, 0};
    game.pile[1] = (Card){13, 1};

    // Latest player's cards
    game.pile[2] = (Card){10, 2};
    game.pile[3] = (Card){10, 3};

    assert(checkBluff(&game) == 0);

    printf("PASS 11: Latest play verification\n");
}


// ========================================
// TEST 12: Pile collection
// ========================================

void testGivePile(void) {

    Game game = {0};

    Player player = {"TEST", {{0}}, 0};

    addCard(&player, (Card){7, 0});

    game.pileCount = 2;

    game.pile[0] = (Card){10, 1};
    game.pile[1] = (Card){13, 2};

    givePile(&game, &player);

    assert(player.cardCount == 3);
    assert(game.pileCount == 0);

    assert(player.hand[1].rank == 10);
    assert(player.hand[2].rank == 13);

    printf("PASS 12: Pile collection\n");
}


// ========================================
// TEST 13: Duplicate card detection
// ========================================

void testDuplicateCard(void) {

    Card deck[DECK_SIZE];

    Player players[PLAYERS] = {
        {"YOU", {{0}}, 0},
        {"HARVEY", {{0}}, 0},
        {"MIKE", {{0}}, 0},
        {"JOE", {{0}}, 0}
    };

    Game game = {0};

    initializeDeck(deck);
    dealCards(deck, players);

    // Deliberately replace one card with another
    players[0].hand[0] = players[0].hand[1];

    assert(validateGame(&game, players) == 0);

    printf("PASS 13: Duplicate card detection\n");
}


// ========================================
// TEST 14: Missing card detection
// ========================================

void testMissingCard(void) {

    Card deck[DECK_SIZE];

    Player players[PLAYERS] = {
        {"YOU", {{0}}, 0},
        {"HARVEY", {{0}}, 0},
        {"MIKE", {{0}}, 0},
        {"JOE", {{0}}, 0}
    };

    Game game = {0};

    initializeDeck(deck);
    dealCards(deck, players);

    // Deliberately remove a card
    players[0].cardCount--;

    assert(validateGame(&game, players) == 0);

    printf("PASS 14: Missing card detection\n");
}


// ========================================
// TEST 15: Invalid card detection
// ========================================

void testInvalidCard(void) {

    Card deck[DECK_SIZE];

    Player players[PLAYERS] = {
        {"YOU", {{0}}, 0},
        {"HARVEY", {{0}}, 0},
        {"MIKE", {{0}}, 0},
        {"JOE", {{0}}, 0}
    };

    Game game = {0};

    initializeDeck(deck);
    dealCards(deck, players);

    // Rank 20 does not exist
    players[0].hand[0].rank = 20;

    assert(validateGame(&game, players) == 0);

    printf("PASS 15: Invalid card detection\n");
}


// ========================================
// TEST 16: Successful challenge
// ========================================

void testSuccessfulChallenge(void) {

    Player players[PLAYERS] = {
        {"YOU", {{0}}, 0},
        {"HARVEY", {{0}}, 0},
        {"MIKE", {{0}}, 0},
        {"JOE", {{0}}, 0}
    };

    Game game = {0};

    game.currentRank = 10;
    game.currentPlayer = 2;
    game.lastPlayer = 1;
    game.lastPlayCount = 1;
    game.pileCount = 2;

    game.pile[0] = (Card){10, 0};
    game.pile[1] = (Card){13, 1};

    // YOU challenges HARVEY
    callBluff(&game, players, 0);

    // HARVEY must collect the entire pile
    assert(players[1].cardCount == 2);

    assert(players[0].cardCount == 0);
    assert(game.pileCount == 0);

    // YOU must start the next round
    assert(game.currentPlayer == 0);
    assert(game.currentRank == 0);
    assert(game.lastPlayer == -1);
    assert(game.lastPlayCount == 0);

    printf("PASS 16: Successful challenge\n");
}


// ========================================
// TEST 17: Unsuccessful challenge
// ========================================

void testUnsuccessfulChallenge(void) {

    Player players[PLAYERS] = {
        {"YOU", {{0}}, 0},
        {"HARVEY", {{0}}, 0},
        {"MIKE", {{0}}, 0},
        {"JOE", {{0}}, 0}
    };

    Game game = {0};

    game.currentRank = 10;
    game.currentPlayer = 2;
    game.lastPlayer = 1;
    game.lastPlayCount = 1;
    game.pileCount = 2;

    game.pile[0] = (Card){5, 0};
    game.pile[1] = (Card){10, 1};

    // YOU incorrectly challenges HARVEY
    callBluff(&game, players, 0);

    // YOU must collect the pile
    assert(players[0].cardCount == 2);
    assert(players[1].cardCount == 0);

    assert(game.pileCount == 0);

    // HARVEY must start the next round
    assert(game.currentPlayer == 1);
    assert(game.currentRank == 0);
    assert(game.lastPlayer == -1);
    assert(game.lastPlayCount == 0);

    printf("PASS 17: Unsuccessful challenge\n");
}


// ========================================
// TEST 18: Self-challenge prevention
// ========================================

void testSelfChallenge(void) {

    Player players[PLAYERS] = {
        {"YOU", {{0}}, 0},
        {"HARVEY", {{0}}, 0},
        {"MIKE", {{0}}, 0},
        {"JOE", {{0}}, 0}
    };

    Game game = {0};

    game.currentRank = 10;
    game.currentPlayer = 2;
    game.lastPlayer = 1;
    game.lastPlayCount = 1;
    game.pileCount = 1;

    game.pile[0] = (Card){10, 0};

    // HARVEY attempts to challenge himself
    callBluff(&game, players, 1);

    // Game state must remain unchanged
    assert(game.pileCount == 1);
    assert(game.currentPlayer == 2);
    assert(game.currentRank == 10);
    assert(game.lastPlayer == 1);
    assert(game.lastPlayCount == 1);
    assert(players[1].cardCount == 0);

    printf("PASS 18: Self-challenge prevention\n");
}


// ========================================
// TEST 19: Truthful final card
// ========================================

void testTruthfulFinalCard(void) {

    Player players[PLAYERS] = {
        {"YOU", {{0}}, 0},
        {"HARVEY", {{0}}, 0},
        {"MIKE", {{0}}, 0},
        {"JOE", {{0}}, 0}
    };

    Game game = {0};

    // YOU has played the final card
    game.currentRank = 10;
    game.currentPlayer = 1;
    game.lastPlayer = 0;
    game.lastPlayCount = 1;
    game.pileCount = 1;

    game.pile[0] = (Card){10, 0};

    assert(players[0].cardCount == 0);

    // HARVEY challenges YOU
    callBluff(&game, players, 1);

    // YOU still has zero cards and can win
    assert(players[0].cardCount == 0);

    // HARVEY collects the pile
    assert(players[1].cardCount == 1);
    assert(game.pileCount == 0);

    printf("PASS 19: Truthful final card\n");
}


// ========================================
// TEST 20: Bluffing with the final card
// ========================================

void testBluffingFinalCard(void) {
testChooseRank();
testInvalidRank();
testRankReset();
testPlaySingleCard();
testPlayMultipleCards();
testDuplicateSelection();
testInvalidSelection();
testInvalidPlayCount();
testPlayWithoutRank();
testCardConservation();

    Player players[PLAYERS] = {
        {"YOU", {{0}}, 0},
        {"HARVEY", {{0}}, 0},
        {"MIKE", {{0}}, 0},
        {"JOE", {{0}}, 0}
    };

    Game game = {0};

    // YOU claims 10 but actually plays a King
    game.currentRank = 10;
    game.currentPlayer = 1;
    game.lastPlayer = 0;
    game.lastPlayCount = 1;
    game.pileCount = 1;

    game.pile[0] = (Card){13, 0};

    assert(players[0].cardCount == 0);

    // HARVEY catches the bluff
    callBluff(&game, players, 1);

    // YOU collects the pile and cannot win
    assert(players[0].cardCount == 1);

    assert(game.pileCount == 0);
    assert(game.currentPlayer == 1);
    assert(game.currentRank == 0);

    printf("PASS 20: Bluffing with final card\n");
}


// TEST 21: Valid rank selection

void testChooseRank(void) {

    Game game = {0};

    assert(chooseRank(&game, 5) == 1);
    assert(game.currentRank == 5);

    printf("PASS 21: Valid rank selection\n");
}


// TEST 22: Invalid rank selection

void testInvalidRank(void) {

    Game game = {0};

    game.currentRank = 5;

    assert(chooseRank(&game, 0) == 0);
    assert(chooseRank(&game, 14) == 0);
    assert(chooseRank(&game, -1) == 0);

    assert(game.currentRank == 5);

    printf("PASS 22: Invalid rank rejection\n");
}


// TEST 23: New round resets previous play

void testRankReset(void) {

    Game game = {0};

    game.lastPlayer = 2;
    game.lastPlayCount = 3;

    assert(chooseRank(&game, 10) == 1);

    assert(game.lastPlayer == -1);
    assert(game.lastPlayCount == 0);

    printf("PASS 23: New round reset\n");
}


// Helper: Prepare a simple game for testing

void preparePlayTest(Game *game, Player players[]) {

    *game = (Game){0};

    for (int i = 0; i < PLAYERS; i++) {
        players[i] = (Player){0};
    }

    game->currentPlayer = 0;
    game->currentRank = 5;
    game->lastPlayer = -1;

    players[0].hand[0] = (Card){5, 0};
    players[0].hand[1] = (Card){7, 1};
    players[0].hand[2] = (Card){5, 2};
    players[0].cardCount = 3;
}


// TEST 24: Playing one card

void testPlaySingleCard(void) {

    Game game;
    Player players[PLAYERS];

    preparePlayTest(&game, players);

    int selected[] = {0};

    assert(playSelected(&game, players, selected, 1) == 1);

    assert(players[0].cardCount == 2);
    assert(game.pileCount == 1);
    assert(game.pile[0].rank == 5);
    assert(game.currentPlayer == 1);
    assert(game.lastPlayer == 0);
    assert(game.lastPlayCount == 1);

    printf("PASS 24: Playing one card\n");
}


// TEST 25: Playing multiple cards

void testPlayMultipleCards(void) {

    Game game;
    Player players[PLAYERS];

    preparePlayTest(&game, players);

    int selected[] = {0, 2};

    assert(playSelected(&game, players, selected, 2) == 1);

    assert(players[0].cardCount == 1);
    assert(players[0].hand[0].rank == 7);

    assert(game.pileCount == 2);
    assert(game.lastPlayCount == 2);

    assert(game.pile[0].suit == 0);
    assert(game.pile[1].suit == 2);

    printf("PASS 25: Playing multiple cards\n");
}


// TEST 26: Duplicate card selection

void testDuplicateSelection(void) {

    Game game;
    Player players[PLAYERS];

    preparePlayTest(&game, players);

    int selected[] = {0, 0};

    assert(playSelected(&game, players, selected, 2) == 0);

    assert(players[0].cardCount == 3);
    assert(game.pileCount == 0);
    assert(game.currentPlayer == 0);

    printf("PASS 26: Duplicate selection rejection\n");
}


// TEST 27: Invalid card position

void testInvalidSelection(void) {

    Game game;
    Player players[PLAYERS];

    preparePlayTest(&game, players);

    int selected[] = {3};
    int negative[] = {-1};

    assert(playSelected(&game, players, selected, 1) == 0);
    assert(playSelected(&game, players, negative, 1) == 0);

    assert(players[0].cardCount == 3);
    assert(game.pileCount == 0);

    printf("PASS 27: Invalid position rejection\n");
}


// TEST 28: Invalid number of cards

void testInvalidPlayCount(void) {

    Game game;
    Player players[PLAYERS];

    preparePlayTest(&game, players);

    int selected[] = {0, 1, 2, 3, 4};

    assert(playSelected(&game, players, selected, 0) == 0);
    assert(playSelected(&game, players, selected, 4) == 0);
    assert(playSelected(&game, players, selected, 5) == 0);

    assert(players[0].cardCount == 3);
    assert(game.pileCount == 0);

    printf("PASS 28: Invalid play count rejection\n");
}


// TEST 29: Playing without choosing a rank

void testPlayWithoutRank(void) {

    Game game;
    Player players[PLAYERS];

    preparePlayTest(&game, players);

    game.currentRank = 0;

    int selected[] = {0};

    assert(playSelected(&game, players, selected, 1) == 0);

    assert(players[0].cardCount == 3);
    assert(game.pileCount == 0);

    printf("PASS 29: Play without rank rejection\n");
}


// TEST 30: Card conservation after playing

void testCardConservation(void) {

    Card deck[DECK_SIZE];
    Player players[PLAYERS] = {0};
    Game game = {0};

    initializeDeck(deck);
    shuffleDeck(deck);
    dealCards(deck, players);

    assert(chooseRank(&game, 5) == 1);

    int selected[] = {0, 2, 4};

    assert(playSelected(&game, players, selected, 3) == 1);

    assert(players[0].cardCount == 10);
    assert(game.pileCount == 3);

    assert(validateGame(&game, players) == 1);

    printf("PASS 30: Card conservation\n");
}


// ========================================
// MAIN TEST RUNNER
// ========================================

int main(void) {

    // Fixed seed for reproducible testing
    srand(42);

    printf("\n");
    printf("====================================\n");
    printf("      BLUFF MASTER UNIT TESTS       \n");
    printf("====================================\n\n");

    testInitializeDeck();
    testShuffleDeck();
    testAddCard();
    testRemoveCard();
    testInvalidRemoval();
    testHandCapacity();
    testNextPlayer();
    testDealCards();
    testTruthfulPlay();
    testBluffDetection();
    testLastPlayOnly();
    testGivePile();
    testDuplicateCard();
    testMissingCard();
    testInvalidCard();
    testSuccessfulChallenge();
    testUnsuccessfulChallenge();
    testSelfChallenge();
    testTruthfulFinalCard();
    testBluffingFinalCard();

    printf("\n====================================\n");
    printf("         ALL TESTS PASSED!          \n");
    printf("         TOTAL: 30/30 TESTS         \n");
    printf("====================================\n");

    return 0;
}
