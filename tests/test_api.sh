#!/usr/bin/env bash
# BluffMaster HTTP API tests (bash + curl).
# Usage: ./tests/test_api.sh [base_url]     (default http://127.0.0.1:8080)
# The server must already be running (locally, in Docker, or in Kubernetes).
# Exit code is 0 only if every test passes, so CI can rely on it.

BASE_URL="${1:-http://127.0.0.1:8080}"
PASS=0
FAIL=0

# http_code METHOD PATH [BODY] -> prints only the HTTP status code
http_code() {
    curl -s -o /dev/null -w "%{http_code}" -X "$1" \
        -H "Content-Type: application/json" ${3:+-d "$3"} "$BASE_URL$2"
}

# http_body METHOD PATH [BODY] -> prints only the response body
http_body() {
    curl -s -X "$1" -H "Content-Type: application/json" \
        ${3:+-d "$3"} "$BASE_URL$2"
}

# check NAME CONDITION_EXIT_CODE
check() {
    if [ "$2" -eq 0 ]; then
        echo "PASS: $1"; PASS=$((PASS + 1))
    else
        echo "FAIL: $1"; FAIL=$((FAIL + 1))
    fi
}

# Test 1: the web page is served
[ "$(http_code GET /)" = "200" ]; check "01 GET / returns 200" $?

# Test 2: static assets are served
[ "$(http_code GET /style.css)" = "200" ] && [ "$(http_code GET /script.js)" = "200" ]
check "02 style.css and script.js return 200" $?

# Test 3: unknown route gives 404
[ "$(http_code GET /does-not-exist)" = "404" ]; check "03 unknown route returns 404" $?

# Test 4: starting a game deals 13 cards to each of 4 players
BODY="$(http_body POST /api/start)"
echo "$BODY" | grep -q '"playerCounts":\[13,13,13,13\]'
check "04 /api/start deals 13/13/13/13" $?

# Test 5: new game starts in the rank-selection phase with an empty pile
echo "$BODY" | grep -q '"phase":"rank"' && echo "$BODY" | grep -q '"pileCount":0'
check "05 new game is in rank phase with empty pile" $?

# Test 6: invalid rank is rejected
[ "$(http_code POST /api/rank '{"rank":14}')" = "400" ]; check "06 rank 14 rejected with 400" $?

# Test 7: valid rank moves the game to the play phase
BODY="$(http_body POST /api/rank '{"rank":5}')"
echo "$BODY" | grep -q '"currentRank":5' && echo "$BODY" | grep -q '"phase":"play"'
check "07 rank 5 accepted, phase becomes play" $?

# Test 8: duplicate card indices are rejected
[ "$(http_code POST /api/play '[0,0]')" = "400" ]; check "08 duplicate card rejected with 400" $?

# Test 9: out-of-range card index is rejected
[ "$(http_code POST /api/play '[99]')" = "400" ]; check "09 card index 99 rejected with 400" $?

# Test 10: playing two cards puts them on the pile and opens a challenge window
BODY="$(http_body POST /api/play '[0,2]')"
echo "$BODY" | grep -q '"pileCount":2' && echo "$BODY" | grep -q '"phase":"challenge"'
check "10 playing 2 cards -> pile of 2, challenge phase" $?

# Test 11: restarting resets the pile and hands
BODY="$(http_body POST /api/start)"
echo "$BODY" | grep -q '"pileCount":0' && echo "$BODY" | grep -q '"playerCounts":\[13,13,13,13\]'
check "11 restart resets the game" $?

echo "===================================="
echo " Passed: $PASS   Failed: $FAIL"
echo "===================================="
[ "$FAIL" -eq 0 ]
