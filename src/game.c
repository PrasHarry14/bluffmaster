#define _POSIX_C_SOURCE 200809L
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include "game.h"


void initializeDeck(Card deck[]) {
    int index=0;
    for(int suit=0;suit<4;suit++){
        for(int rank=1;rank<=13;rank++){
            deck[index].rank=rank;
            deck[index].suit=suit;
            index++;
        }
    }
}

void shuffleDeck(Card deck[]){
    for(int i=DECK_SIZE-1;i>0;i--){
        int j=rand()%(i+1);
        Card Temp=deck[i];
        deck[i]=deck[j];
        deck[j]=Temp;
    }
}

int addCard(Player *Player, Card card){
    if(Player->cardCount>=MAX_HANDS){
        return 0;
    }
    Player->hand[Player->cardCount] = card;
    Player->cardCount++;

    return 1;
}

int removeCard(Player *player, int index){
    if(index<0 || index>=player->cardCount){
        return 0;
    }
    for (int i = index; i < player->cardCount - 1; i++) {
        player->hand[i] = player->hand[i + 1];
    }
    player->cardCount--;
    return 1;
}

int nextPlayer(int currentPlayer){
    return (currentPlayer + 1) % PLAYERS;
}

void dealCards(Card deck[], Player players[]){
    int index = 0;

    for (int player = 0; player < PLAYERS; player++) {
        for (int card = 0; card < CARDS_PER_PLAYERS; card++) {
            addCard(&players[player], deck[index]);
            index++;
        }
    }
}

void printCard(Card card){
    char *suits[] = {"Hearts", "Diamonds", "Clubs", "Spades"};
    char *ranks[] = {"Ace", "2", "3", "4", "5", "6", "7","8", "9", "10", "Jack", "Queen", "King" };
    printf("%s of %s\n", ranks[card.rank-1],suits[card.suit]);
}
int validateGame(Game *game, Player players[]) {

    int seen[4][13] = {0};
    int total = game->pileCount;

    // Check that the pile size is valid
    if (game->pileCount < 0 ||
        game->pileCount > DECK_SIZE) {
        printf("ERROR: Invalid pile size!\n");
        return 0;
    }

    // STEP 1: Check every player's hand
    for (int i = 0; i < PLAYERS; i++) {

        if (players[i].cardCount < 0 ||
            players[i].cardCount > MAX_HANDS) {
            printf("ERROR: Invalid hand size!\n");
            return 0;
        }

        total += players[i].cardCount;

        for (int j = 0; j < players[i].cardCount; j++) {

            Card card = players[i].hand[j];

            if (card.rank < 1 || card.rank > 13 ||
                card.suit < 0 || card.suit > 3) {

                printf("ERROR: Invalid card!\n");
                return 0;
            }

            seen[card.suit][card.rank - 1]++;
        }
    }

    // STEP 2: Check every card in the pile
    for (int i = 0; i < game->pileCount; i++) {

        Card card = game->pile[i];

        if (card.rank < 1 || card.rank > 13 ||
            card.suit < 0 || card.suit > 3) {

            printf("ERROR: Invalid card in pile!\n");
            return 0;
        }

        seen[card.suit][card.rank - 1]++;
    }

    // STEP 3: Check the total number of cards
    if (total != DECK_SIZE) {

        printf("ERROR: Card count mismatch!\n");
        printf("Expected: 52, Actual: %d\n", total);

        return 0;
    }

    // STEP 4: Check for missing and duplicate cards
    int valid = 1;

    for (int suit = 0; suit < 4; suit++) {

        for (int rank = 0; rank < 13; rank++) {

            Card card = {rank + 1, suit};

            if (seen[suit][rank] == 0) {

                printf("ERROR: Missing card: ");
                printCard(card);

                valid = 0;
            }

            else if (seen[suit][rank] > 1) {

                printf("ERROR: Duplicate card: ");
                printCard(card);

                valid = 0;
            }
        }
    }

    return valid;
}
int shouldCallBluff(Game *game, int playerIndex) {

    // Nobody can challenge before someone plays
    if (game->lastPlayer == -1 || game->lastPlayCount == 0) {
        return 0;
    }

    // A player cannot challenge themselves
    if (game->lastPlayer == playerIndex) {
        return 0;
    }

    int chance;

    if (playerIndex == 1) {
        chance = 35;  // HARVEY
    } else if (playerIndex == 2) {
        chance = 15;  // MIKE
    } else {
        chance = 25;  // JOE
    }

    return (rand() % 100) < chance;
}
void callBluff(Game *game, Player players[], int challenger) {

    // Nobody can challenge before the first play
    if (game->lastPlayer == -1 || game->lastPlayCount == 0) {
        printf("There is no play to challenge!\n");
        return;
    }

    // The player cannot challenge their own play
    if (challenger == game->lastPlayer) {
        printf("You cannot challenge yourself!\n");
        return;
    }

    int accused = game->lastPlayer;

    printf("\n=== BLUFF CALLED! ===\n");
    printf("%s challenges %s!\n",
           players[challenger].name,
           players[accused].name);

    // Reveal only the last played cards
    int start = game->pileCount - game->lastPlayCount;

    printf("\nRevealed cards:\n");

    for (int i = start; i < game->pileCount; i++) {
        printCard(game->pile[i]);
    }

    int bluffDetected = checkBluff(game);

    int winner;
    int loser;

    if (bluffDetected) {
        printf("\nBLUFF DETECTED!\n");

        winner = challenger;
        loser = accused;
    } else {
        printf("\nThe cards were truthful!\n");

        winner = accused;
        loser = challenger;
    }

    printf("%s loses and picks up the pile!\n",
           players[loser].name);

    givePile(game, &players[loser]);

    // The winner starts the next round
    game->currentPlayer = winner;

    // Reset the round information
    game->currentRank = 0;
    game->lastPlayer = -1;
    game->lastPlayCount = 0;

    printf("\n%s wins the challenge!\n",
           players[winner].name);

    printf("%s will choose the next rank.\n",
           players[winner].name);
}

void givePile(Game *game, Player *player) {

    for (int i = 0; i < game->pileCount; i++) {
        addCard(player, game->pile[i]);
    }

    game->pileCount = 0;
}
int checkBluff(Game*game){
    int start=game->pileCount - game->lastPlayCount;

    // Check only the cards from the last play
    for (int i = start; i < game->pileCount; i++) {

        if (game->pile[i].rank != game->currentRank) {
            return 1; // Bluff detected
        }
    }

    return 0; // All cards match the claimed rank
}
void computerPlay(Game *game, Player players[]) {
    int playerIndex = game->currentPlayer;

    if (playerIndex <= 0 || playerIndex >= PLAYERS) {
    return;
}

    Player *player = &players[playerIndex];

    if (player->cardCount == 0 ||
        game->currentRank < 1 ||
        game->currentRank > 13 ||
        game->pileCount >= DECK_SIZE) {
        return;
    }

    int wantMatch;

    // HARVEY: 80% preference for truthful play
    if (playerIndex == 1) {
        wantMatch = (rand() % 100 < 80);
    }

    // MIKE: 70% preference for bluffing
    else if (playerIndex == 2) {
        wantMatch = (rand() % 100 < 30);
    }

    // JOE: 50/50
    else {
        wantMatch = (rand() % 100 < 50);
    }

    // Search for a suitable card
    int cardIndex = findCard(
        player,
        game->currentRank,
        wantMatch
    );

    // If no suitable card exists, try the opposite
    if (cardIndex == -1) {
        cardIndex = findCard(
            player,
            game->currentRank,
            !wantMatch
        );
    }

    if (cardIndex == -1) {
        return;
    }

    // Perform the computer's play using the shared engine
    if(!playSelected(game, players, &cardIndex, 1)){
    return;
}

    // Announce only the claim, not the actual card
    printf("\n%s placed 1 card face down.\n", player->name);
    printf("%s claims to have played one %s.\n",
           player->name,
           rankName(game->currentRank));

    printf("%s has %d cards remaining.\n",
           player->name,
           player->cardCount);

    printf("Cards in pile: %d\n", game->pileCount);
}
int findCard(Player*player, int rank,int wantMatch){
    for(int i=0;i<player->cardCount;i++){
        if(wantMatch&&player->hand[i].rank==rank){
            return i;
        }
        if (!wantMatch && player->hand[i].rank != rank) {
            return i;
    }
}
return -1;
}
const char *rankName(int rank) {
    static const char *names[] = {
        "Ace", "2", "3", "4", "5", "6", "7",
        "8", "9", "10", "Jack", "Queen", "King"
    };
    if (rank < 1 || rank > 13) {
        return "Invalid";
    }
    return names[rank - 1];
}
int chooseRank(Game *game, int rank){

    if(rank < 1 || rank > 13){
        return 0;
    }

    game->currentRank = rank;
    game->lastPlayer = -1;
    game->lastPlayCount = 0;

    return 1;
}
int playSelected(Game *game, Player players[],
                 const int selected[], int count){

    // Check whether the current player is valid
    if(game->currentPlayer < 0 ||
       game->currentPlayer >= PLAYERS){
        return 0;
    }

    Player *player = &players[game->currentPlayer];

    // Check whether the current rank is valid
    if(game->currentRank < 1 || game->currentRank > 13){
        return 0;
    }

    // Check the hand and pile boundaries
    if(player->cardCount < 0 ||
       player->cardCount > MAX_HANDS ||
       game->pileCount < 0 ||
       game->pileCount > DECK_SIZE){
        return 0;
    }

    // Validate the number of cards
    if(count < 1 || count > 4 ||
       count > player->cardCount ||
       count > DECK_SIZE - game->pileCount){
        return 0;
    }

    // Store a local copy of the selected indices
    int indices[4];

    // Validate all selected cards before modifying the game
    for(int i = 0; i < count; i++){

        if(selected[i] < 0 ||
           selected[i] >= player->cardCount){
            return 0;
        }

        // Check for duplicate selections
        for(int j = 0; j < i; j++){
            if(selected[i] == selected[j]){
                return 0;
            }
        }

        indices[i] = selected[i];
    }

    // Move selected cards into the pile
    for(int i = 0; i < count; i++){
        game->pile[game->pileCount] =
            player->hand[indices[i]];

        game->pileCount++;
    }

    // Sort indices from highest to lowest
    for(int i = 0; i < count; i++){
        for(int j = i + 1; j < count; j++){
            if(indices[i] < indices[j]){
                int temp = indices[i];
                indices[i] = indices[j];
                indices[j] = temp;
            }
        }
    }

    // Remove selected cards from the hand
    for(int i = 0; i < count; i++){
        removeCard(player, indices[i]);
    }

    // Record the last play
    game->lastPlayer = game->currentPlayer;
    game->lastPlayCount = count;

    // Move to the next player
    game->currentPlayer = nextPlayer(game->currentPlayer);

    return 1;
}

static Card webDeck[DECK_SIZE];
static Player webPlayers[PLAYERS];
static Game webGame;

// Possible stages of the game.
enum {
    RANK,
    PLAY,
    CHALLENGE,
    RESULT,
    FINISHED
};

static int webPhase;
static int webRound;
static int webWinner;
static int webBotChallenger;
static int webChallenger;
static int webAccused;
static int webLoser;
static int webBluffDetected;
static int webRevealCount;
static int webPlayId;

static Card webRevealed[4];

static long long webDeadline;
static long long webBotDeadline;

// Return monotonic time in milliseconds.
static long long webNowMs(void){

    struct timespec time;

    clock_gettime(CLOCK_MONOTONIC, &time);

    return (long long)time.tv_sec * 1000
           + time.tv_nsec / 1000000;
}

// Initialize a new game.
void initializeWebGame(void){

    webGame = (Game){0};

    webPlayers[0] = (Player){.name = "YOU"};
    webPlayers[1] = (Player){.name = "HARVEY"};
    webPlayers[2] = (Player){.name = "MIKE"};
    webPlayers[3] = (Player){.name = "JOE"};

    webGame.currentPlayer = 0;
    webGame.currentRank = 0;
    webGame.lastPlayer = -1;

    webPhase = RANK;
    webRound = 1;
    webWinner = -1;
    webBotChallenger = -1;
    webChallenger = -1;
    webAccused = -1;
    webLoser = -1;
    webBluffDetected = 0;
    webRevealCount = 0;
    webPlayId = 0;

    webDeadline = 0;
    webBotDeadline = 0;

    initializeDeck(webDeck);
    shuffleDeck(webDeck);
    dealCards(webDeck, webPlayers);

    validateGame(&webGame, webPlayers);
}

// Start a challenge window after a play.
static void startWebChallenge(void){

    long long now = webNowMs();

    webPhase = CHALLENGE;
    webDeadline = now + 5000;

    webBotChallenger = -1;
    webBotDeadline = webDeadline;

    webPlayId++;
    webRevealCount = 0;
    webBluffDetected = 0;
    webChallenger = -1;
    webAccused = -1;
    webLoser = -1;

    // Give every eligible bot a chance to challenge.
    for(int i = 1; i < PLAYERS; i++){

        if(i == webGame.lastPlayer){
            continue;
        }

        if(shouldCallBluff(&webGame, i)){

            long long reaction =
                now + 500 + rand() % 4500;

            if(reaction < webBotDeadline){

                webBotDeadline = reaction;
                webBotChallenger = i;
            }
        }
    }
}

// Check whether a player has won.
static int checkWebWinner(int player){

    if(player >= 0 &&
       player < PLAYERS &&
       webPlayers[player].cardCount == 0){

        webWinner = player;
        webPhase = FINISHED;

        return 1;
    }

    return 0;
}

// Resolve a challenge.
static void resolveWebChallenge(int challenger){

    webChallenger = challenger;
    webAccused = webGame.lastPlayer;

    webBluffDetected = checkBluff(&webGame);

    webLoser = webBluffDetected
        ? webAccused
        : webChallenger;

    // Save the revealed cards before collecting the pile.
    webRevealCount = webGame.lastPlayCount;

    int start =
        webGame.pileCount - webRevealCount;

    for(int i = 0; i < webRevealCount; i++){

        webRevealed[i] = webGame.pile[start + i];
    }

    // Reuse the existing challenge logic.
    callBluff(&webGame, webPlayers, challenger);

    validateGame(&webGame, webPlayers);

    webPhase = RESULT;

    // Give the frontend time to display the result.
    webDeadline = webNowMs() + 3000;
}

// Advance the game when a deadline expires.
void updateWebGame(void){

    long long now = webNowMs();

    if(webPhase == FINISHED){
        return;
    }

    if(webPhase == CHALLENGE){

        // A bot called bluff first.
        if(webBotChallenger != -1 &&
           now >= webBotDeadline){

            resolveWebChallenge(webBotChallenger);
            return;
        }

        // Nobody challenged.
        if(now >= webDeadline){

            if(checkWebWinner(webGame.lastPlayer)){
                return;
            }

            webPhase = PLAY;
            webDeadline = now + 1000;
        }

        return;
    }

    if(webPhase == RESULT){

        if(now >= webDeadline){

            if(checkWebWinner(webAccused)){
                return;
            }

            webRound++;
            webPhase = RANK;
            webRevealCount = 0;

            webDeadline = now + 1000;
        }

        return;
    }

    // Automatically select a rank for a bot.
    if(webPhase == RANK &&
       webGame.currentPlayer != 0 &&
       now >= webDeadline){

        chooseRank(&webGame, rand() % 13 + 1);

        webPhase = PLAY;
        webDeadline = now + 1000;

        return;
    }

    // Automatically play a bot's card.
    if(webPhase == PLAY &&
       webGame.currentPlayer != 0 &&
       now >= webDeadline){

        int previousPlayer = webGame.currentPlayer;

        computerPlay(&webGame, webPlayers);

        if(webGame.currentPlayer != previousPlayer){

            validateGame(&webGame, webPlayers);

            startWebChallenge();
        }
    }
}

// Human selects a rank.
int chooseWebRank(int rank){

    updateWebGame();

    if(webPhase != RANK ||
       webGame.currentPlayer != 0){

        return 0;
    }

    if(!chooseRank(&webGame, rank)){
        return 0;
    }

    webPhase = PLAY;

    return 1;
}

// Human plays selected cards.
int playWebCards(const int selected[], int count){

    updateWebGame();

    if(webPhase != PLAY ||
       webGame.currentPlayer != 0){

        return 0;
    }

    if(!playSelected(&webGame, webPlayers,
                     selected, count)){

        return 0;
    }

    validateGame(&webGame, webPlayers);

    startWebChallenge();

    return 1;
}

// Human calls bluff on a specific play.
int callWebBluff(int playId){

    updateWebGame();

    if(webPhase != CHALLENGE ||
       webGame.lastPlayer == 0 ||
       playId != webPlayId){

        return 0;
    }

    resolveWebChallenge(0);

    return 1;
}

// Convert the current game state to JSON.
int getWebState(char *buffer, size_t size){

    updateWebGame();

    const char *phases[] = {
        "rank",
        "play",
        "challenge",
        "result",
        "finished"
    };

    long long remaining = 0;

    if(webPhase == CHALLENGE){

        remaining = webDeadline - webNowMs();

        if(remaining < 0){
            remaining = 0;
        }
    }

    int written = snprintf(
        buffer,
        size,
        "{\"currentPlayer\":%d,"
        "\"currentRank\":%d,"
        "\"pileCount\":%d,"
        "\"phase\":\"%s\","
        "\"round\":%d,"
        "\"winner\":%d,"
        "\"lastPlayer\":%d,"
        "\"lastPlayCount\":%d,"
        "\"playId\":%d,"
        "\"remainingMs\":%lld,"
        "\"challenger\":%d,"
        "\"accused\":%d,"
        "\"loser\":%d,"
        "\"bluffDetected\":%d,"
        "\"playerCounts\":[%d,%d,%d,%d],"
        "\"hand\":[",

        webGame.currentPlayer,
        webGame.currentRank,
        webGame.pileCount,
        phases[webPhase],
        webRound,
        webWinner,
        webGame.lastPlayer,
        webGame.lastPlayCount,
        webPlayId,
        remaining,
        webChallenger,
        webAccused,
        webLoser,
        webBluffDetected,
        webPlayers[0].cardCount,
        webPlayers[1].cardCount,
        webPlayers[2].cardCount,
        webPlayers[3].cardCount
    );

    if(written < 0 || (size_t)written >= size){
        return 0;
    }

    size_t used = (size_t)written;

    // Human player's hand.
    for(int i = 0; i < webPlayers[0].cardCount; i++){

        Card card = webPlayers[0].hand[i];

        written = snprintf(
            buffer + used,
            size - used,
            "%s{\"rank\":%d,\"suit\":%d}",
            i == 0 ? "" : ",",
            card.rank,
            card.suit
        );

        if(written < 0 ||
           (size_t)written >= size - used){

            return 0;
        }

        used += (size_t)written;
    }

    written = snprintf(
        buffer + used,
        size - used,
        "],\"revealedCards\":["
    );

    if(written < 0 ||
       (size_t)written >= size - used){

        return 0;
    }

    used += (size_t)written;

    // Reveal only cards involved in a challenge.
    for(int i = 0; i < webRevealCount; i++){

        written = snprintf(
            buffer + used,
            size - used,
            "%s{\"rank\":%d,\"suit\":%d}",
            i == 0 ? "" : ",",
            webRevealed[i].rank,
            webRevealed[i].suit
        );

        if(written < 0 ||
           (size_t)written >= size - used){

            return 0;
        }

        used += (size_t)written;
    }

    written = snprintf(
        buffer + used,
        size - used,
        "]}"
    );

    if(written < 0 ||
       (size_t)written >= size - used){

        return 0;
    }

    return 1;
}
