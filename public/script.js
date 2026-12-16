
// =========================================
// BLUFFMASTER - JAVASCRIPT
// =========================================


// =========================================
// 1. HTML ELEMENTS
// =========================================

const mainMenu = document.getElementById("main-menu");
const rulesScreen = document.getElementById("rules-screen");
const gameScreen = document.getElementById("game-screen");

const startButton = document.getElementById("start-button");
const rulesButton = document.getElementById("rules-button");
const rulesBackButton = document.getElementById("rules-back-button");
const exitButton = document.getElementById("exit-button");

const playerHand = document.getElementById("player-hand");
const playButton = document.getElementById("play-cards-button");
const bluffButton = document.getElementById("bluff-button");

const announcement = document.getElementById("announcement");
const currentRank = document.getElementById("current-rank");
const pileCount = document.getElementById("pile-count");
const cardPile = document.getElementById("card-pile");

const rankModal = document.getElementById("rank-modal");
const gameOverModal = document.getElementById("game-over-modal");

const activityLog = document.getElementById("activity-log");

const challengeTimer = document.getElementById("challenge-timer");
const timerText = document.getElementById("timer-text");
const timerBar = document.getElementById("timer-bar");


// =========================================
// 2. TEMPORARY GAME STATE
// =========================================

let hand = [];
let selectedCards = [];

let round = 1;
let pile = 0;
let chosenRank = 0;

let activePlayer = "you";
let challengeActive = false;
let gameFinished = false;

let countdown = null;
let gamePolling = null;
let serverState = null;
let requestBusy = false;
let gameSession = 0;

const players = ["you", "harvey", "mike", "joe"];

const playerCounts = {
    you: 13,
    harvey: 13,
    mike: 13,
    joe: 13
};

const ranks = [
    "A", "2", "3", "4", "5", "6", "7",
    "8", "9", "10", "J", "Q", "K"
];

const rankNames = [
    "Ace", "2", "3", "4", "5", "6", "7",
    "8", "9", "10", "Jack", "Queen", "King"
];

const suits = ["♥", "♦", "♣", "♠"];


// =========================================
// 3. SCREEN NAVIGATION
// =========================================

function showScreen(screen) {

    mainMenu.hidden = true;
    rulesScreen.hidden = true;
    gameScreen.hidden = true;

    screen.hidden = false;

    window.scrollTo(0, 0);
}

startButton.addEventListener("click", startGame);

rulesButton.addEventListener("click", function () {
    showScreen(rulesScreen);
});

rulesBackButton.addEventListener("click", function () {
    showScreen(mainMenu);
});

exitButton.addEventListener("click", function () {

    const confirmed = confirm(
        "Are you sure you want to exit the game?"
    );

    if (confirmed) {
        returnToMenu();
    }
});

function returnToMenu() {

    gameSession++;

    stopGamePolling();
    stopCountdown();

    serverState = null;

    if (rankModal.open) {
        rankModal.close();
    }

    if (gameOverModal.open) {
        gameOverModal.close();
    }

    clearRevealedCards();

    showScreen(mainMenu);
}


// =========================================
// 4. TEMPORARY DECK GENERATION
// =========================================

// This will later be handled by C.

function createDeck() {

    let deck = [];

    for (let suit of suits) {

        for (let rank of ranks) {

            deck.push({
                rank: rank,
                suit: suit
            });
        }
    }

    return deck;
}


// Fisher-Yates shuffle

function shuffleDeck(deck) {

    for (let i = deck.length - 1; i > 0; i--) {

        let j = Math.floor(Math.random() * (i + 1));

        let temp = deck[i];

        deck[i] = deck[j];
        deck[j] = temp;
    }

    return deck;
}


// =========================================
// 5. START A NEW GAME
// =========================================


async function startGame() {

    if (requestBusy) return;
        savePlayerName();

    stopGamePolling();
    stopCountdown();

    requestBusy = true;

    const session = ++gameSession;

    if (gameOverModal.open) {
        gameOverModal.close();
    }

    try {

        const response = await fetch("/api/start", {
            method: "POST"
        });

        if (!response.ok) {
            throw new Error("Failed to start game");
        }

        const data = await response.json();

        if (session !== gameSession) return;

        serverState = null;
        selectedCards = [];
        hand = [];
        gameFinished = false;

        activityLog.innerHTML = "";
        clearRevealedCards();

        showScreen(gameScreen);

        addActivity("A new game has started.");
        addActivity("You received 13 cards.");

        applyGameState(data);

        startGamePolling();

    } catch (error) {

        console.error(error);
        alert("Could not start the game.");

    } finally {

        requestBusy = false;
        updateButtons();
    }
}



// =========================================
// 6. RANK SELECTION
// =========================================

const rankButtons = document.querySelectorAll(
    "#rank-options button"
);

rankButtons.forEach(function (button) {

    button.addEventListener("click", async function () {

        if (requestBusy) return;

        const selectedRank = Number(button.dataset.rank);

        rankButtons.forEach(b => b.disabled = true);

        try {

            await sendGameAction("/api/rank", {
                rank: selectedRank
            });

        } finally {

            rankButtons.forEach(b => b.disabled = false);
        }
    });
});
// Prevent Escape from skipping rank selection.

rankModal.addEventListener("cancel", function (event) {
    event.preventDefault();
});


// =========================================
// 7. CREATE PLAYING CARDS
// =========================================

function createCardElement(card, index) {

    const cardElement = document.createElement("button");

    cardElement.classList.add("playing-card");

    if (card.suit === "♥" || card.suit === "♦") {
        cardElement.classList.add("red");
    }

    cardElement.innerHTML = `
        <span class="card-top">
            ${card.rank}
        </span>

        <span class="card-suit">
            ${card.suit}
        </span>

        <span class="card-bottom">
            ${card.rank}
        </span>
    `;

    cardElement.setAttribute(
        "aria-label",
        card.rank + " " + card.suit
    );

    cardElement.setAttribute(
        "aria-pressed",
        selectedCards.includes(index)
    );

    if (selectedCards.includes(index)) {
        cardElement.classList.add("selected");
    }

    cardElement.addEventListener("click", function () {
        selectCard(index);
    });

    return cardElement;
}


// =========================================
// 8. DISPLAY YOUR HAND
// =========================================

function renderHand() {

    playerHand.innerHTML = "";

    for (let i = 0; i < hand.length; i++) {

        let cardElement = createCardElement(hand[i], i);

        playerHand.appendChild(cardElement);
    }

    updateButtons();
}


// =========================================
// 9. SELECT AND DESELECT CARDS
// =========================================

function selectCard(index) {

    if (
        activePlayer !== "you" ||
        challengeActive ||
        gameFinished ||
        chosenRank === 0
    ) {
        return;
    }

    if (selectedCards.includes(index)) {

        selectedCards = selectedCards.filter(
            cardIndex => cardIndex !== index
        );

    } else {

        if (selectedCards.length >= 4) {

            setAnnouncement("SELECT A MAXIMUM OF 4 CARDS");

            return;
        }

        selectedCards.push(index);
    }

    renderHand();
}


function updateButtons() {

    playButton.disabled =
        requestBusy ||
        selectedCards.length === 0 ||
        activePlayer !== "you" ||
        challengeActive ||
        gameFinished ||
        chosenRank === 0 ||
        serverState?.phase !== "play";

    playButton.textContent =
        selectedCards.length === 0
            ? "PLAY CARDS"
            : "PLAY " + selectedCards.length +
              (selectedCards.length === 1 ? " CARD" : " CARDS");

    bluffButton.disabled =
        requestBusy ||
        gameFinished ||
        serverState?.phase !== "challenge" ||
        serverState?.lastPlayer === 0 ||
        serverState?.remainingMs <= 0;
}

// =========================================
// 11. PLAY SELECTED CARDS
// =========================================

playButton.addEventListener("click", playCards);


async function playCards() {

    if (playButton.disabled || requestBusy) {
        return;
    }

    const selected = [...selectedCards];

    await sendGameAction(
        "/api/play",
        selected,
        function () {

            const handElements = playerHand.children;

            const destination = cardPile.hidden
                ? document.querySelector(".table-centre")
                : cardPile;

            selected.forEach(function (index, position) {

                animateCardMovement(
                    handElements[index],
                    destination,
                    position * 120
                );
            });

            selectedCards = [];
        }
    );
}



// =========================================
// 12. UPDATE THE CARD PILE
// =========================================

function updatePile() {

    pileCount.textContent =
        pile + (pile === 1 ? " card in pile" : " cards in pile");

    cardPile.hidden = pile === 0;
}


// =========================================
// 13. UPDATE PLAYER CARD COUNTS
// =========================================

function updatePlayerCounts() {

    for (let player of players) {

        const countID = player === "you"
            ? "your-count"
            : player + "-count";

        const countElement = document.getElementById(countID);

        const circle = document.getElementById(player);

        let count = playerCounts[player];

        countElement.textContent =
            count + (count === 1 ? " card left" : " cards");

        circle.classList.toggle("one-card", count === 1);

        countElement.style.color =
            count === 1 ? "#38a5ff" : "";
    }
}


// =========================================
// 14. PLAYER ANIMATIONS
// =========================================

function setPlayerState(player, state, statusText = "") {

    const circle = document.getElementById(player);

    const statusID = player === "you"
        ? "your-status"
        : player + "-status";

    const statusElement = document.getElementById(statusID);

    circle.classList.remove(
        "active",
        "calling",
        "caught",
        "success",
        "winner"
    );

    if (state !== "waiting") {
        circle.classList.add(state);
    }

    circle.classList.toggle(
        "one-card",
        playerCounts[player] === 1
    );

    statusElement.textContent = statusText;
}


function setActivePlayer(player) {

    activePlayer = player;

    for (let name of players) {

        if (name === player) {

            setPlayerState(name, "active", "PLAYING");

        } else {

            setPlayerState(name, "waiting");
        }
    }

    updateButtons();
}


// =========================================
// 15. GAME ANNOUNCEMENTS
// =========================================

function setAnnouncement(message, state = "") {

    announcement.className = "announcement";

    if (state !== "") {
        announcement.classList.add(state);
    }

    announcement.textContent = message;
}


// =========================================
// 16. FIVE-SECOND COUNTDOWN
// =========================================

function startCountdown(onComplete) {

    stopCountdown();

    challengeActive = true;

    challengeTimer.hidden = false;

    timerBar.style.width = "100%";

    timerText.textContent = "5.0 seconds remaining";

    const deadline = performance.now() + 5000;

    updateButtons();

    countdown = setInterval(function () {

        const remaining = Math.max(
            0,
            deadline - performance.now()
        );

        timerText.textContent =
            (remaining / 1000).toFixed(1) +
            " seconds remaining";

        timerBar.style.width =
            (remaining / 5000) * 100 + "%";

        if (remaining <= 0) {

            stopCountdown();

            onComplete();
        }

    }, 100);
}


function stopCountdown() {

    clearInterval(countdown);

    countdown = null;

    challengeActive = false;

    challengeTimer.hidden = true;

    updateButtons();
}


// =========================================
// 17. GAME ACTIVITY LOG
// =========================================

function addActivity(message) {

    const entry = document.createElement("p");

    entry.textContent = message;

    activityLog.appendChild(entry);

    activityLog.scrollTop = activityLog.scrollHeight;
}


// =========================================
// 18. GAME OVER
// =========================================

function showWinner(player) {

    gameFinished = true;

    stopCountdown();

    setPlayerState(player, "winner", "WINNER");

    const name = displayName(player);

    const winMessage = name +
        (isUnnamedHuman(player) ? " WIN" : " WINS");

    document.getElementById("winner-title").textContent =
        winMessage + "!";

    document.getElementById("winner-message").textContent =
        winMessage + " BLUFFMASTER!";

    setAnnouncement(winMessage + " BLUFFMASTER!");

    addActivity(name + " won the game.");

    gameOverModal.showModal();

    launchConfetti();
}


document.getElementById("play-again-button")
    .addEventListener("click", startGame);

document.getElementById("menu-button")
    .addEventListener("click", returnToMenu);


// =========================================
// 19. TEMPORARY ANIMATION TESTING
// =========================================

// These functions are for browser console testing.
// They will be removed after backend integration.

window.testBluff = function () {

    setPlayerState("harvey", "calling", "BLUFF!");

    setAnnouncement("HARVEY CALLED BLUFF!", "calling");
};


window.testCaught = function () {

    setPlayerState("mike", "caught", "CAUGHT BLUFFING");

    setAnnouncement("MIKE WAS CAUGHT BLUFFING!", "caught");
};


window.testChallengeWon = function () {

    setPlayerState("harvey", "success", "CHALLENGE WON");

    setAnnouncement("HARVEY WINS THE CHALLENGE!", "success");
};


window.testOneCard = function () {

    playerCounts.joe = 1;

    updatePlayerCounts();

    setAnnouncement("JOE HAS ONE CARD LEFT!", "final-card");
};


window.testWinner = function () {

    showWinner("joe");
};


window.testTurn = function () {

    setActivePlayer("mike");

    setAnnouncement("MIKE'S TURN");
};

// =========================================
// 20. CARD MOVEMENT ANIMATION
// =========================================

function animateCardMovement(from, to, delay = 0) {

    if (window.matchMedia(
        "(prefers-reduced-motion: reduce)"
    ).matches) {
        return Promise.resolve();
    }

    const start = from.getBoundingClientRect();
    const end = to.getBoundingClientRect();

    const card = document.createElement("div");

    card.className = "flying-card";
    card.textContent = "♠";

    const startX = start.left + start.width / 2 - 32.5;
    const startY = start.top + start.height / 2 - 47.5;

    const endX = end.left + end.width / 2 - 32.5;
    const endY = end.top + end.height / 2 - 47.5;

    card.style.left = startX + "px";
    card.style.top = startY + "px";

    document.body.appendChild(card);

    const animation = card.animate([

        {
            transform: "translate(0, 0) rotate(0deg)",
            opacity: 1
        },

        {
            transform: `
                translate(
                    ${endX - startX}px,
                    ${endY - startY}px
                )
                rotate(12deg)
                scale(0.85)
            `,
            opacity: 1
        }

    ], {
        duration: 600,
        delay: delay,
        easing: "ease-in-out",
        fill: "both"
    });

    return animation.finished
        .catch(() => {})
        .finally(() => card.remove());
}

// =========================================
// 21. REVEAL PLAYED CARDS
// =========================================

function revealCards(cards) {

    const container = document.getElementById(
        "revealed-cards"
    );

    container.innerHTML = "";

    cards.forEach(function (card, index) {

        const element = document.createElement("div");

        element.className = "reveal-card";

        const redSuit =
            card.suit === "♥" || card.suit === "♦";

        element.innerHTML = `
            <div class="flip-inner">

                <div class="flip-back">
                    ♠
                </div>

                <div class="flip-front ${redSuit ? "red" : ""}">
                    ${card.rank}${card.suit}
                </div>

            </div>
        `;

        container.appendChild(element);

        setTimeout(function () {

            element.classList.add("flipped");

        }, 150 + index * 200);
    });
}


function clearRevealedCards() {

    document.getElementById(
        "revealed-cards"
    ).innerHTML = "";
}

// =========================================
// 22. PILE COLLECTION ANIMATION
// =========================================

async function animatePileCollection(loser, cardCount = pile) {

    const target = document.getElementById(loser);

    if (!target || cardCount === 0) {
        return;
    }

    clearRevealedCards();

    const animations = [];

    const visibleCards = Math.min(cardCount, 12);

    const source = cardPile.hidden
        ? document.querySelector(".table-centre")
        : cardPile;

    for (let i = 0; i < visibleCards; i++) {

        animations.push(
            animateCardMovement(
                source,
                target,
                i * 70
            )
        );
    }

    await Promise.all(animations);
}
// =========================================
// 23. VICTORY CONFETTI
// =========================================

function launchConfetti() {

    if (window.matchMedia(
        "(prefers-reduced-motion: reduce)"
    ).matches) {
        return;
    }

    const colours = [
        "#edc46b",
        "#ffffff",
        "#49dc8b",
        "#38a5ff",
        "#ff944d"
    ];

    for (let i = 0; i < 100; i++) {

        const piece = document.createElement("div");

        piece.className = "confetti";

        piece.style.left =
            Math.random() * 100 + "vw";

        piece.style.background =
            colours[
                Math.floor(Math.random() * colours.length)
            ];

        piece.style.animationDelay =
            Math.random() * 0.8 + "s";

        piece.style.animationDuration =
            2 + Math.random() * 2 + "s";

        document.body.appendChild(piece);

        setTimeout(function () {

            piece.remove();

        }, 5000);
    }
}

// =========================================
// 24. ADVANCED ANIMATION TESTS
// =========================================

window.testReveal = function () {

    setPlayerState("harvey", "calling", "BLUFF!");

    setAnnouncement(
        "HARVEY CALLED BLUFF!",
        "calling"
    );

    revealCards([
        { rank: "Q", suit: "♦" },
        { rank: "7", suit: "♣" },
        { rank: "Q", suit: "♠" }
    ]);
};


window.testCollection = async function () {

    if (pile === 0) {

        console.log("Play some cards first.");

        return;
    }

    setPlayerState("mike", "caught", "CAUGHT BLUFFING");

    setAnnouncement(
        "MIKE COLLECTS THE PILE!",
        "caught"
    );

    await animatePileCollection("mike");

    // Visual demonstration only.
    // The actual transfer will be handled by C.
};


window.testConfetti = function () {

    launchConfetti();
};


window.testClearReveal = function () {

    clearRevealedCards();
};

// =========================================
// LIVE BACKEND SYNCHRONIZATION
// =========================================

// Convert C card values into display values.
function convertServerCard(card) {

    return {
        rank: ranks[card.rank - 1],
        suit: suits[card.suit]
    };
}


// Send an action to the C backend.
async function sendGameAction(path, body, onSuccess) {

    if (requestBusy) return;

    requestBusy = true;

    const session = gameSession;

    updateButtons();

    try {

        const response = await fetch(path, {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify(body)
        });

        if (session !== gameSession) return;

        if (!response.ok) {

            // The game may have advanced before our request.
            const latest = await fetch("/api/state");

            if (latest.ok) {

                const data = await latest.json();

                if (session === gameSession) {
                    applyGameState(data);
                }
            }

            return;
        }

        const data = await response.json();

        if (session !== gameSession) return;

        if (onSuccess) {
            onSuccess();
        }

        applyGameState(data);

    } catch (error) {

        console.error(error);
        setAnnouncement("CONNECTION ERROR — RETRYING");

    } finally {

        requestBusy = false;
        updateButtons();
    }
}


// Retrieve the latest game state.
async function pollGameState() {

    if (requestBusy || gameFinished) return;

    requestBusy = true;

    const session = gameSession;

    try {

        const response = await fetch("/api/state", {
            cache: "no-store"
        });

        if (!response.ok) {
            throw new Error("State request failed");
        }

        const data = await response.json();

        if (session !== gameSession) return;

        applyGameState(data);

    } catch (error) {

        console.error(error);

    } finally {

        requestBusy = false;
        updateButtons();
    }
}


// Start retrieving the state every 250 milliseconds.
function startGamePolling() {

    stopGamePolling();

    gamePolling = setInterval(pollGameState, 250);
}


// Stop polling when leaving the game.
function stopGamePolling() {

    clearInterval(gamePolling);
    gamePolling = null;
}


// Human calls bluff.
bluffButton.addEventListener("click", async function () {

    if (bluffButton.disabled || requestBusy) {
        return;
    }

    await sendGameAction("/api/bluff", {
        playId: serverState.playId
    });
});


// Apply the authoritative C game state.
function applyGameState(data) {

    const previous = serverState;

    const phaseChanged =
        !previous || previous.phase !== data.phase;

    const newPlay =
        data.playId !== (previous?.playId ?? 0);

    const newRound =
        !previous || previous.round !== data.round;

    const handChanged =
        !previous ||
        JSON.stringify(previous.hand) !==
        JSON.stringify(data.hand);

    serverState = data;

    // Update the shared game variables.
    round = data.round;
    chosenRank = data.currentRank;
    pile = data.pileCount;

    challengeActive = data.phase === "challenge";

    activePlayer = data.phase === "play"
        ? players[data.currentPlayer]
        : "";

    players.forEach(function (player, index) {

        playerCounts[player] = data.playerCounts[index];
    });

    // Only redraw the hand when its contents change.
    if (handChanged) {

        hand = data.hand.map(convertServerCard);

        selectedCards = [];

        renderHand();
    }

    updatePlayerCounts();
    updatePile();

    document.getElementById("round-number").textContent =
        "ROUND " + String(round).padStart(2, "0");

    currentRank.textContent = chosenRank === 0
        ? "—"
        : rankNames[chosenRank - 1].toUpperCase();

    if (newRound && round > 1) {

        addActivity("Round " + round + " has started.");
    }

    // Display the backend-controlled timer.
    challengeTimer.hidden = !challengeActive;

    if (challengeActive) {

        timerText.textContent =
            (data.remainingMs / 1000).toFixed(1) +
            " seconds remaining";

        timerBar.style.width =
            (data.remainingMs / 5000) * 100 + "%";
    }

    // Rank selection phase.
    if (data.phase === "rank") {

        if (phaseChanged || newRound) {

            clearRevealedCards();

            setActivePlayer(players[data.currentPlayer]);

            setAnnouncement(
                data.currentPlayer === 0
                    ? "CHOOSE A RANK"
                    : displayName(players[data.currentPlayer]) +
                      " IS CHOOSING A RANK"
            );
        }

        if (data.currentPlayer === 0 && !rankModal.open) {

            rankModal.showModal();
        }
    }

    // Playing phase.
    else if (data.phase === "play") {

        if (rankModal.open) {
            rankModal.close();
        }

        if (phaseChanged) {

            clearRevealedCards();

            setActivePlayer(players[data.currentPlayer]);

            setAnnouncement(
                data.currentPlayer === 0
                    ? "YOUR TURN"
                    : displayName(players[data.currentPlayer]) +
                      "'S TURN"
            );

            if (previous?.phase === "rank") {

                addActivity(
                    displayName(players[data.currentPlayer]) +
                    " selected " +
                    rankNames[chosenRank - 1] + "."
                );
            }
        }
    }

    // Challenge phase.
    else if (data.phase === "challenge") {

        if (rankModal.open) {
            rankModal.close();
        }

        if (newPlay || phaseChanged) {

            const player = players[data.lastPlayer];

            setActivePlayer(player);

            // No player may play during a challenge.
            activePlayer = "";

            setAnnouncement(
                displayName(player) + " PLAYED " +
                data.lastPlayCount +
                (data.lastPlayCount === 1 ? " CARD" : " CARDS")
            );

            addActivity(
                displayName(player) + " claimed " +
                data.lastPlayCount + " × " +
                rankNames[chosenRank - 1] + "."
            );

            // Animate the bot's card entering the pile.
            if (data.lastPlayer !== 0) {

                animateCardMovement(
                    document.getElementById(player),
                    cardPile
                );
            }

            if (data.playerCounts[data.lastPlayer] === 0) {

                setAnnouncement(
                    "FINAL CHALLENGE WINDOW!",
                    "final-card"
                );
            }
        }
    }


else if (data.phase === "result") {

    if (phaseChanged || newPlay) {

        const challenger = players[data.challenger];
        const accused = players[data.accused];
        const loser = players[data.loser];
        const winner = players[data.currentPlayer];

        const collectedCards =
            previous?.pileCount || data.revealedCards.length;

        const session = gameSession;
        const resultPlayId = data.playId;

        function resultStillActive() {

            return session === gameSession &&
                serverState?.phase === "result" &&
                serverState?.playId === resultPlayId;
        }

        players.forEach(function (player) {

            setPlayerState(player, "waiting");
        });

        // Stage 1: Someone calls bluff.
        setPlayerState(challenger, "calling", "BLUFF!");

        setAnnouncement(
            displayName(challenger) +
    (isUnnamedHuman(challenger)
        ? " CALL BLUFF!"
        : " CALLS BLUFF!")
        );

        addActivity(
            displayName(challenger) +
            " challenged " + displayName(accused) + "."
        );

        // Stage 2: Reveal the cards.
        setTimeout(function () {

            if (!resultStillActive()) return;

            revealCards(
                data.revealedCards.map(convertServerCard)
            );

        }, 1000);

        // Stage 3: Announce the result.
        setTimeout(function () {

            if (!resultStillActive()) return;

            setPlayerState(loser, "caught", "LOST");
            setPlayerState(winner, "success", "WON");

           setAnnouncement(
    displayName(accused) +
    (isUnnamedHuman(accused) ? " WERE " : " WAS ") +
    (data.bluffDetected ? "BLUFFING!" : "TRUTHFUL!")
);
        }, 2000);

        // Stage 4: Animate pile collection.
        setTimeout(function () {

            if (!resultStillActive()) return;

            animatePileCollection(loser, collectedCards);

            addActivity(
                displayName(loser) + " collected " +
                collectedCards + " cards."
            );

        }, 3500);
    }
}


    // Game finished.
    else if (data.phase === "finished") {

        if (!gameFinished) {

            stopGamePolling();

            if (rankModal.open) {
                rankModal.close();
            }

            clearRevealedCards();

            showWinner(players[data.winner]);
        }
    }

    updateButtons();
}
// =========================================
// PLAYER NAME CUSTOMIZATION
// =========================================

const playerNameInput =
    document.getElementById("player-name");

let playerName = "";

try {
    playerNameInput.value =
        localStorage.getItem("bluffmasterName") || "";
} catch (error) {
    console.warn("Name storage unavailable.");
}

function savePlayerName() {

    playerName = playerNameInput.value.trim().slice(0, 15);

    try {
        localStorage.setItem("bluffmasterName", playerName);
    } catch (error) {
        console.warn("Could not save player name.");
    }

    document.getElementById("you").textContent =
        displayName("you");
}

function displayName(player) {

    if (player === "you") {
        return playerName
            ? playerName.toUpperCase()
            : "YOU";
    }

    return player.toUpperCase();
}

function isUnnamedHuman(player) {

    return player === "you" && playerName === "";
}