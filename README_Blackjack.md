# Simplified Blackjack (ECE 1400 Semester Project)

This folder contains **both** required implementations:
- `blackjack.py` (Python)
- `blackjack.c` (C)

They follow the PDF requirements:
- Maintain a deck of undealt cards; remove cards when dealt; if empty -> shuffle/reload.
- Deal randomly (implemented by shuffling then taking the next card).
- Values: 2–10 face value, J/Q/K = 10, Ace = 1 or 11 (whichever is most beneficial without busting).
- Deal 2 cards to player and 2 to dealer each game.
- Show both player cards but only one dealer card initially.
- Prompt player after the deal and after each successful hit: (H)it, (S)tand, (Q)uit.
- Quit exits immediately.
- Player bust -> "You Lose"
- If player stands:
  - Show dealer hand (both cards), then dealer hits while total <= 16.
  - Dealer bust -> "You Win"
  - Otherwise compare totals: player > dealer => "You Win" else "You Lose"
- After each game ends, automatically start a new game.

## Run Python version

```bash
python blackjack.py
```

## Build & run C version

```bash
gcc -std=c11 -O2 -Wall -Wextra blackjack.c -o blackjack
./blackjack
```

## Notes on suits

The PDF says that for the **C** version you may use `s, h, c, d` instead of suit symbols.
This C version uses those letters to avoid Unicode issues.
The Python version uses the Unicode suit characters `♠ ♥ ♣ ♦`.
