"""
ECE 1400 Semester Project - Simplified Blackjack (Python)

Author: Blake Bennett

This program implements the Blackjack game described in the project PDF:
- No wagering, splitting, or doubling down.
- Deck is maintained: cards are removed when dealt; when empty -> shuffle (reload) 52.
- Aces count as 1 or 11, whichever is most beneficial (without busting if possible).
- Dealer stands on 17+ (dealer hits while total <= 16).
- Player can (H)it, (S)tand, or (Q)uit.
- After each game ends (win/lose), a new game automatically starts.

Run:
    python blackjack.py
"""

from __future__ import annotations

import random
from dataclasses import dataclass
from typing import List, Optional


# -----------------------------
# Card / Deck helpers
# -----------------------------
"""
spade = "\u2660"   # ♠
heart = "\u2665"   # ♥
club  = "\u2663"   # ♣
diamond = "\u2666" # ♦
print(spade, heart, club, diamond)

 """
SUITS = ["♠", "♥", "♣", "♦"] # Unicode characters for spades, hearts, clubs, diamonds (Requirement 1)
RANKS = ["A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"]

# Map ranks to their "base" Blackjack values.
# Ace is special and handled in hand_total().
RANK_VALUE = {
    "A": 1,   # base value; we treat it as 11 when helpful
    "2": 2, "3": 3, "4": 4, "5": 5, "6": 6,
    "7": 7, "8": 8, "9": 9, "10": 10,
    "J": 10, "Q": 10, "K": 10,
}


@dataclass(frozen=True)
class Card:
    """A playing card represented by a rank and a suit."""
    rank: str
    suit: str

    def __str__(self):
        # Display format required by the PDF: rank followed by suit, e.g., "Q♥", "10♣"
        return f"{self.rank}{self.suit}"


class Deck:
    """
    A deck that maintains undealt cards.
    - When created or shuffled, it contains all 52 unique cards.
    - When a card is dealt, it is removed from the undealt pile.
    - When empty, dealing triggers a shuffle (reload to 52 cards) before choosing.
    """

    def __init__(self):
        self._cards: List[Card] = []
        self.shuffle()

    def shuffle(self):
        """Reload deck to 52 cards and randomize order."""
        self._cards = [Card(rank, suit) for suit in SUITS for rank in RANKS]
        random.shuffle(self._cards)

    def deal_one(self):
        """
        Deal one card at random from the undealt pile.
        Requirement says: "selecting a card from the deck at random".
        Using pop() after shuffle is equivalent (randomized order).
        If the deck is empty, shuffle first.
        """
        if not self._cards:
            self.shuffle()
        return self._cards.pop()


# -----------------------------
# Hand evaluation
# -----------------------------

def hand_total(hand: List[Card]) -> int:
    """
    Compute the best Blackjack total for a hand.
    Aces count as 1 or 11, whichever is most beneficial.

    Strategy:
    1) Count everything with A as 1.
    2) Then "upgrade" as many aces as possible from 1 -> 11 (i.e., +10 each),
       without going over 21.
    """
    total = 0
    ace_count = 0

    for c in hand:
        total += RANK_VALUE[c.rank]
        if c.rank == "A":
            ace_count += 1

    # Try to promote aces from 1 to 11 (add 10), as long as it doesn't bust.
    # Each promotion corresponds to treating that ace as 11 instead of 1.
    while ace_count > 0 and total + 10 <= 21:
        total += 10
        ace_count -= 1

    return total


def is_bust(hand: List[Card]):
    """Return True if the hand is irrevocably above 21 (cannot be saved by ace logic)."""
    return hand_total(hand) > 21


def hand_str(hand: List[Card]):
    """Format a hand as space-separated cards, like: '6♦ 10♣ A♠'."""
    return " ".join(str(c) for c in hand)


# -----------------------------
# Input / Prompting
# -----------------------------

def prompt_action():
    """
    Ask player to (H)it, (S)tand, or (Q)uit.
    - First character determines choice.
    - Any other response repeats prompt.
    Returns: one of 'H', 'S', 'Q'
    """
    while True:
        resp = input("(H)it, (S)tand or (Q)uit? ").strip()
        if not resp:
            continue
        c0 = resp[0].upper()
        if c0 in ("H", "S", "Q"):
            return c0


# -----------------------------
# Game Loop
# -----------------------------

def play_one_game(deck: Deck):
    """
    Play one complete game (one deal + player actions + dealer actions).
    Returns:
        True  -> keep playing (start a new game)
        False -> player chose Quit, so terminate program
    """

    # Deal initial hands (Requirement 5)
    player: List[Card] = [deck.deal_one(), deck.deal_one()]
    dealer: List[Card] = [deck.deal_one(), deck.deal_one()]

    # Display: both player cards, but only ONE dealer card
    print(f"Dealer has: {dealer[0]}")
    print(f"Player has: {hand_str(player)}")

    # Player turn loop (Requirement 6, 8, 9)
    while True:
        action = prompt_action()

        if action == "Q":
            # Requirement 7: terminate immediately
            return False

        if action == "H":
            # Deal one more card to player (Requirement 8)
            player.append(deck.deal_one())
            print(f"Player has: {hand_str(player)}")

            # If player busts, player loses (Requirement 9)
            if is_bust(player):
                print("You Lose")
                return True  # game ends, re-deal

            # Otherwise continue prompting (Requirement 6)
            continue

        # action == "S": player stands
        break

    # Dealer turn (Requirement 10)
    # First, show BOTH dealer cards (on one line)
    print(f"Dealer has: {hand_str(dealer)}")

    # Then hit while total <= 16, printing after each dealt card
    while hand_total(dealer) <= 16:
        dealer.append(deck.deal_one())
        print(f"Dealer has: {hand_str(dealer)}")

        # If dealer busts, player wins (Requirement 10 -> win case)
        if is_bust(dealer):
            print("You Win")
            return True

    # Requirement 11: compare totals if nobody busts
    player_t = hand_total(player)
    dealer_t = hand_total(dealer)

    if player_t > dealer_t:
        print("You Win")
    else:
        print("You Lose")

    return True


def main():
    # Requirement 4: initially shuffle the deck at program start
    deck = Deck()

    # Keep playing games until user quits.
    while True:
        keep_playing = play_one_game(deck)
        if not keep_playing:
            break


if __name__ == "__main__":
    main()
