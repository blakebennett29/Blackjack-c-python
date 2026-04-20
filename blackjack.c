/*
ECE 1400 Semester Project - Simplified Blackjack (C)

Author: Blake Bennett

This program implements the Blackjack game described in the project PDF.
Notes:
- Unicode suit characters can be tricky in some terminals/compilers.
  The PDF allows substituting: s, h, c, d for ♠, ♥, ♣, ♦.
  This program uses the ASCII letters: 's','h','c','d'.
- Aces count as 1 or 11, whichever is most beneficial.
- Dealer hits while total <= 16, then stands (i.e., stands on 17+).
- Player can (H)it, (S)tand, or (Q)uit (first character determines action).
- After each game ends, a new game automatically starts.

Compile (example):
    gcc -std=c11 -O2 -Wall -Wextra blackjack.c -o blackjack
    gcc blackjack.c -o blackjack

Run:
    ./blackjack
*/

// includes
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>
#include <string.h>

/* -----------------------------
   Card / Deck
   ----------------------------- */

typedef struct {
    int rank;   /* 1..13 where 1=Ace, 11=Jack, 12=Queen, 13=King */
    char suit;  /* 's','h','c','d' */
} Card;

#define DECK_SIZE 52
#define MAX_HAND  12 /* worst case hand size in blackjack is small; 12 is safe */

typedef struct {
    Card cards[DECK_SIZE];
    int top; /* index of next undealt card (0..DECK_SIZE). When top==DECK_SIZE => empty */
} Deck;

static const char *rank_to_str(int rank, char *buf, size_t n) {
    /* Convert rank to display string: "A", "2".."10", "J", "Q", "K" */
    if (rank == 1) {
        snprintf(buf, n, "A");
    }
    else if (rank >= 2 && rank <= 10){
        snprintf(buf, n, "%d", rank);
    } 
    else if (rank == 11){
        snprintf(buf, n, "J");
    } 
    else if (rank == 12){
        snprintf(buf, n, "Q");
    } 
    else{
        snprintf(buf, n, "K");
    }
    return buf;
}

static int rank_value_base(int rank) {
    /* Base values: 2-10 face value, J/Q/K=10, Ace=1 (special handling for 11) */
    if (rank == 1){
        return 1;
    } 
    if (rank >= 2 && rank <= 10){
        return rank;
    }
    return 10;
}

static void deck_shuffle(Deck *d) {
    /* Reload deck with 52 unique cards, then shuffle (Fisher-Yates). */
    int idx = 0;
    char suits[4] = {'s','h','c','d'};
    // Create ordered deck: 1..13 of each suit
    // Note: the order doesn't matter since we shuffle immediately after.
    for (int s = 0; s < 4; s++) {
        for (int r = 1; r <= 13; r++) {
            // Note: we rely on the fact that DECK_SIZE == 4*13 here.
            // d->cards[idx] gets assigned rank r and suit suits[s] in order as idx goes from 0 to 51.
            d->cards[idx].rank = r; // assign rank r to current card
            // Note: we rely on the fact that suits[] is in the same order as the deck filling loop.
            // d ->cards[idx].suit gets assigned 's','h','c','d' in order as idx goes from 0 to 51.
            d->cards[idx].suit = suits[s]; // assign suit suits[s] to current card
            idx++;
        }
    }

    /* Fisher-Yates shuffle */
    for (int i = DECK_SIZE - 1; i > 0; i--) {
        int j = rand() % (i + 1); // random index from 0 to i
        Card tmp = d->cards[i]; // swap d->cards[i] and d->cards[j]
        d->cards[i] = d->cards[j]; // replace the old value of d->cards[i] with the value of d->cards[j] or the new shuffled deck
        d->cards[j] = tmp; 
    }

    d->top = 0;
}

static Card deck_deal_one(Deck *d) {
    /* If deck is empty, shuffle (reload) first. */
    if (d->top >= DECK_SIZE) {
        deck_shuffle(d);
    }
    return d->cards[d->top++]; // return next card and advance top index
}

/* -----------------------------
   Hand helpers
   ----------------------------- */

typedef struct {
    Card cards[MAX_HAND];
    int count;
} Hand;

static void hand_init(Hand *h) {
    h->count = 0;
}

static void hand_add(Hand *h, Card c) {
    if (h->count < MAX_HAND) {
        h->cards[h->count++] = c;
    } else {
        /* In practice this won't happen in blackjack. If it does, treat as fatal. */
        fprintf(stderr, "Hand overflow (too many cards)\n");
        exit(1);
    }
}

static int hand_total(const Hand *h) {
    /*
      Compute best blackjack total:
      1) Count all aces as 1.
      2) Promote as many aces as possible to 11 without busting (+10 each).
    */
    int total = 0;
    int aces = 0;

    for (int i = 0; i < h->count; i++) {
        int r = h->cards[i].rank;
        total += rank_value_base(r);
        if (r == 1) aces++;
    }

    while (aces > 0 && total + 10 <= 21) {
        total += 10;
        aces--;
    }

    return total;
}

static int hand_is_bust(const Hand *h) {
    return hand_total(h) > 21;
}

static void print_hand_inline(const Hand *h) {
    /* Prints cards as: "6d 10c As" (rank then suit letter) */
    for (int i = 0; i < h->count; i++) {
        char rbuf[4];
        printf("%s%c", rank_to_str(h->cards[i].rank, rbuf, sizeof(rbuf)), h->cards[i].suit);
        if (i + 1 < h->count) printf(" ");
    }
}

static void print_dealer_first_card(const Hand *dealer) {
    /* Requirement: show only ONE dealer card initially */
    char rbuf[4];
    printf("Dealer has: %s%c\n", rank_to_str(dealer->cards[0].rank, rbuf, sizeof(rbuf)), dealer->cards[0].suit);
}

static void print_player_hand(const Hand *player) {
    printf("Player has: ");
    print_hand_inline(player);
    printf("\n");
}

static void print_dealer_hand(const Hand *dealer) {
    printf("Dealer has: ");
    print_hand_inline(dealer);
    printf("\n");
}

/* -----------------------------
   Prompting
   ----------------------------- */

static char prompt_action(void) {
    /*
      Prompt player until first char is H/h, S/s, or Q/q.
      Returns uppercase 'H','S','Q'.
    */
    char line[128];

    while (1) {
        printf("(H)it, (S)tand or (Q)uit? ");
        if (!fgets(line, sizeof(line), stdin)) {
            /* EOF: treat like quit */
            return 'Q';
        }

        /* Skip leading whitespace */
        int i = 0;
        while (line[i] && isspace((unsigned char)line[i])) i++;

        if (!line[i]) continue;

        char c0 = (char)toupper((unsigned char)line[i]);
        if (c0 == 'H' || c0 == 'S' || c0 == 'Q') return c0;
    }
}

/* -----------------------------
   One full game
   ----------------------------- */

static int play_one_game(Deck *deck) {
    /*
      Returns:
        1 -> keep playing (game ended in win/lose)
        0 -> player chose quit, terminate program immediately
    */
    Hand player, dealer;
    hand_init(&player);
    hand_init(&dealer);

    /* Deal 2 to player, 2 to dealer (Requirement 5) */
    hand_add(&player, deck_deal_one(deck));
    hand_add(&player, deck_deal_one(deck));
    hand_add(&dealer, deck_deal_one(deck));
    hand_add(&dealer, deck_deal_one(deck));

    /* Show one dealer card, show both player cards */
    print_dealer_first_card(&dealer);
    print_player_hand(&player);

    /* Player turn loop */
    while (1) {
        char action = prompt_action();

        if (action == 'Q') {
            /* Requirement 7: terminate immediately */
            return 0;
        }

        if (action == 'H') {
            hand_add(&player, deck_deal_one(deck));
            print_player_hand(&player);

            if (hand_is_bust(&player)) {
                printf("You Lose\n");
                return 1; /* game ends */
            }
            /* else continue prompting */
            continue;
        }

        /* action == 'S' */
        break;
    }

    /* Dealer turn: show both dealer cards, then hit while total <= 16 */
    print_dealer_hand(&dealer);

    while (hand_total(&dealer) <= 16) {
        hand_add(&dealer, deck_deal_one(deck));
        print_dealer_hand(&dealer);

        if (hand_is_bust(&dealer)) {
            printf("You Win!\n");
            return 1;
        }
    }

    /* Neither bust: compare totals (Requirement 11) */
    int pt = hand_total(&player);
    int dt = hand_total(&dealer);

    if (pt > dt) printf("You Win!\n");
    else printf("You Lose\n");

    return 1;
}

int main(void) {
    Deck deck;

    /* Seed RNG once at program start */
    srand((unsigned int)time(NULL));

    /* Requirement 4: initially shuffle deck */
    deck_shuffle(&deck);

    /* Repeat games until quit */
    while (1) {
    int keep_playing = play_one_game(&deck); // play one game, returns 0 if player chose quit, 1 if game ended normally

    if (!keep_playing) {
        break;              // player chose Q, exit immediately
    }

    deck_shuffle(&deck);     // <-- shuffle after each concluded game
}

    return 0;
}
