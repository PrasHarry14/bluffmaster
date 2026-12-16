#ifndef GAME_H
#define GAME_H
#include <stddef.h>
#define DECK_SIZE 52
#define PLAYERS 4
#define CARDS_PER_PLAYERS 13
#define MAX_HANDS 52

typedef struct{
    int rank;
    int suit;
} Card;

typedef struct{
    const char *name;
    Card hand[MAX_HANDS];
    int cardCount;
}Player;

typedef struct {
    Card pile[DECK_SIZE];
    int pileCount;
    int currentPlayer;
    int currentRank;
    int lastPlayer;
    int lastPlayCount;
} Game;

void initializeWebGame(void);
// Deck management
void initializeDeck(Card deck[]);
void shuffleDeck(Card deck[]);
void dealCards(Card deck[], Player players[]);

// Card management
int addCard(Player *player, Card card);
int removeCard(Player *player, int index);
void printCard(Card card);
int findCard(Player *player, int rank, int wantMatch);

// Game management
int nextPlayer(int currentPlayer);
const char *rankName(int rank);
void computerPlay(Game *game, Player players[]);

// Bluff management
int checkBluff(Game *game);
void givePile(Game *game, Player *player);
void callBluff(Game *game, Player players[], int challenger);
int shouldCallBluff(Game *game, int playerIndex);

// Game validation
int validateGame(Game *game, Player players[]);
int chooseRank(Game *game, int rank);
int playSelected(Game *game, Player players[],const int selected[], int count);
void initializeWebGame(void);
int getWebState(char *buffer, size_t size);
int chooseWebRank(int rank);
int playWebCards(const int selected[], int count);
void updateWebGame(void);
int callWebBluff(int playId);
#endif