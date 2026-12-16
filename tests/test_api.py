
import json
import urllib.request
import urllib.error

BASE_URL = "http://127.0.0.1:8080"


def request(path, method="GET", body=None, expected=200):

    data = None if body is None else json.dumps(body).encode()

    req = urllib.request.Request(
        BASE_URL + path,
        data=data,
        method=method,
        headers={"Content-Type": "application/json"}
    )

    try:
        with urllib.request.urlopen(req, timeout=5) as response:
            assert response.status == expected
            return json.loads(response.read())

    except urllib.error.HTTPError as error:
        assert error.code == expected
        return None


# Test 1: Start a new game

state = request("/api/start", "POST")

assert state["phase"] == "rank"
assert state["round"] == 1
assert state["pileCount"] == 0
assert state["playerCounts"] == [13, 13, 13, 13]

print("PASS 01: Start new game")


# Test 2: Retrieve game state

state = request("/api/state")

assert len(state["hand"]) == 13

print("PASS 02: Retrieve game state")


# Test 3: Reject invalid rank

request("/api/rank", "POST", {"rank": 14}, 400)

print("PASS 03: Invalid rank rejection")


# Test 4: Select valid rank

state = request("/api/rank", "POST", {"rank": 5})

assert state["currentRank"] == 5
assert state["phase"] == "play"

print("PASS 04: Valid rank selection")


# Test 5: Reject duplicate cards

request("/api/play", "POST", [0, 0], 400)

print("PASS 05: Duplicate card rejection")


# Test 6: Reject invalid card index

request("/api/play", "POST", [99], 400)

print("PASS 06: Invalid card index rejection")


# Test 7: Play two cards

state = request("/api/play", "POST", [0, 2])

assert state["playerCounts"][0] == 11
assert state["pileCount"] == 2
assert state["lastPlayCount"] == 2
assert state["phase"] == "challenge"

print("PASS 07: Playing multiple cards")


# Test 8: Card conservation

assert sum(state["playerCounts"]) + state["pileCount"] == 52

print("PASS 08: Card conservation")


# Test 9: Restart game

state = request("/api/start", "POST")

assert state["playerCounts"] == [13, 13, 13, 13]
assert state["pileCount"] == 0
assert state["round"] == 1

print("PASS 09: Game restart")


print("\n====================================")
print("     ALL API TESTS PASSED: 9/9")
print("====================================")
