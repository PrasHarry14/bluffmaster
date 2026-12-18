# ♠️BluffMaster🃏
Four players. Fifty-two cards. One winner. Trust no one.
-
# Welcome to the TABLE.
-
BluffMaster is a strategy-based card game where players make claims about the cards they play, and their opponents decide whether to trust them. Play against three computer-controlled opponents. Choose a rank, place cards face down, call bluffs and try to empty your hand before everyone else. But remember: a wrong accusation means collecting the entire pile, and your objective is to be the first player to get rid of all your cards.
-
# How to Play:
Your goal is pretty simple. You gotta get rid of all your cards before the other players do. But there's a catch: you don't always have to tell the truth. And remember: a wrong accusation means collecting the entire pile.
-
1. Choose a Rank
At the start of each round, select a rank. Your plays must claim that rank.
-
2. Play Your Cards
Select between one and four cards from your hand and place them face down on the table. Declare that they belong to the selected rank.
-
3. Tell the Truth... or Bluff
Your declared rank doesn't necessarily have to match the cards you've played. Deception is part of the game.
-
4. Call BLUFF!
Think someone is lying? Challenge their play during the challenge window.
If the challenge succeeds: The player who lied collects the pile.
If the challenge fails: The challenger collects the pile.
-
5. Win the Game
Be the first player to empty your hand. Even the final play can be challenged, so don't celebrate too early.

# Project Purpose

BluffMaster uses a C-based game engine to manage and calculate the state of a four-player bluffing card game.

The engine handles card distribution, player turns, move validation, bluff detection, challenge outcomes and winner determination. It also implements probability-based decision-making for computer-controlled opponents.

Rather than performing a single mathematical calculation, the program combines multiple inputs, game rules and state transitions to determine the outcome of each action.

# Meet Your Opponents:
Harvey - The calculated strategist

Mike - The guy whose bluffs are unpredictable

Joe - The balanced competitor


# Getting Started:
Ready to take a seat at the table? Pick your preferred way to play.

1. Get the code
First, clone the repository and enter the project directory:
# git clone https://github.com/PrasHarry14/bluffmaster.git
# cd bluffmaster

2. Play in your browser with Docker
Have Docker installed and running? You can build and launch BluffMaster directly from your terminal.
Build the Docker image:
# docker build -t bluffmaster:1.0 .
Start the game:
# docker run --rm -p 127.0.0.1:8080:8080 bluffmaster:1.0
# Open http://localhost:8080 in your browser and have fun!
Press Ctrl + C to stop the container.

3. Prefer running it natively in VS Code?
No Docker needed! You can build and run the browser version directly from Visual Studio Code.
- Open the cloned bluffmaster folder in VS Code.
- Open the integrated terminal using Terminal → New Terminal.
- Make sure GCC is installed, then compile the C HTTP server:
# gcc -Wall -Wextra -Werror -std=c11 src/server.c src/game.c -o server
- Start the server:
# ./server
- # Open http://localhost:8080 in your browser and take your seat at the table!

4. Prefer the terminal game?
You can also run the command-line version directly from the VS Code terminal:
# make run


# Behind the table:
Beneath the casino-inspired interface lie a modular C game engine, a custom HTTP server, automated testing and containerised infrastructure.
- 52-card game engine: A complete deck distributed among four players.
- Three computer opponents: Different probability-based playing and bluff-challenging behaviours.
- Interactive browser interface: A casino-inspired interface with player status indicators.
- Bluff challenges: Timed challenge windows with card reveals and pile collection.
- Custom C HTTP server: Serves the frontend and exposes game operations through a JSON API.
- Terminal gameplay: A separate command-line version of the game.
- Automated testing: C unit tests and Python HTTP API integration tests.
- Docker: Multi-stage container build with a non-root runtime user.
- Kubernetes: Deployment and Service manifests with health probes and resource limits.
- GitHub Actions: Automated compilation, testing and container verification.

# Tech Stack:
Component:      Stack:
Game Engine       C
HTTP Server       C, POSIX sockets
Frontend          HTML, JS, CSS
Unit Test         C
API Test          Python
Communication     HTTP, JSON
Containerization  Docker
Orchestration     Kubernetes
CI                GitHub Actions
Version Control   GitHub, Git

# Architecture:

BluffMaster follows a layered client-server architecture. The browser handles presentation and player interactions, while the C backend manages the game logic and maintains the authoritative game state.

```mermaid
flowchart TD
    A["Player"] --> B["Browser Frontend<br/>HTML · CSS · JavaScript"]
    B <-->|"HTTP / JSON"| C["C HTTP Server<br/>POSIX Sockets"]
    C --> D["Game Controller"]
    D --> E["C Game Engine"]
    E --> F["In-memory Game State<br/>Deck · Hands · Turns"]
    E --> G["Computer Opponents"]
    E --> H["Challenge Resolution"]
    F --> E
    G --> E
    H --> E
    E --> D
    D --> C
    C --> B
```

# Component Responsibilities
Browser frontend: Renders cards, handles player input and updates the interface.
C HTTP server: Serves static files and processes HTTP API requests.
Game engine: Validates moves, manages turns and resolves challenges.
Computer opponents: Make automated plays and bluff-challenge decisions.
Game state: Maintains the deck, player hands and current game information in memory.

**Communication flow:** The browser sends player actions through HTTP requests. The C backend processes them, updates the game state and returns JSON responses. The frontend polls for updated state every 250 ms.

# Structure:
bluffmaster/
│
├── src/
│   ├── game.c             # Game engine and game logic
│   ├── game.h             # Game structures and declarations
│   ├── main.c             # Terminal game interface
│   └── server.c           # HTTP server
│
├── public/
│   ├── index.html         # Browser interface
│   ├── style.css          # Styling and animations
│   └── script.js          # Frontend interactions
│
├── tests/
│   ├── test_game.c        # C unit tests
│   └── test_api.py        # HTTP API integration tests
│
├── k8s/
│   ├── deployment.yaml    # Kubernetes Deployment
│   └── service.yaml       # Kubernetes Service
│
├── .github/
│   └── workflows/
│       └── ci.yml         # GitHub Actions workflow
│
├── Dockerfile
├── .dockerignore
├── Makefile
└── README.md

# Built to be played. Tested to be trusted.
BluffMaster was tested through automated unit tests, API integration tests, and additional randomized game simulations to verify game logic, API behaviour, and card consistency.
- 30/30 C unit tests passed.
- 9/9 API integration tests passed.
- 500 simulated games.
- 72,006 card-playing turns.
- 43,976 resolved challenges.
- Zero detected memory errors during the stress test.
The randomized simulations were additional development-time checks, not part of the automated CI test suite.


Author:
Prasanna Hari Munnetta Raja
Constructor University Bremen

GitHub: @PrasHarry14
