#include <stddef.h>
#include <string.h>

#include "game.h"

#define DECK_SIZE 52
#define MAX_HAND_CARDS 12
#define CARD_WIDTH 24
#define CARD_HEIGHT 29

#define COLOR_TABLE 0x04A8
#define COLOR_TABLE_DARK 0x0365
#define COLOR_HEADER 0x0224
#define COLOR_CARD 0xFFFF
#define COLOR_CARD_EDGE 0x18E3
#define COLOR_CARD_BACK 0x2D7F
#define COLOR_RED 0xF800

typedef struct {
    uint8_t rank;
    uint8_t suit;
} card_t;

typedef struct {
    card_t cards[MAX_HAND_CARDS];
    uint8_t count;
} hand_t;

enum round_phase {
    PLAYER_TURN,
    ROUND_DONE
};

enum round_result {
    PLAYER_WON,
    DEALER_WON,
    ROUND_PUSH
};

static card_t deck[DECK_SIZE];
static size_t deck_index;
static hand_t player_hand;
static hand_t dealer_hand;
static enum round_phase phase;
static enum round_result result;
static uint32_t wins;
static uint32_t best_wins;
static uint32_t random_state = 0x1C3A5E79u;
static bool menu_requested;

static uint32_t next_random(void) {
    random_state = random_state * 1664525u + 1013904223u;
    return random_state;
}

static void shuffle_deck(void) {
    size_t index = 0;
    for (uint8_t suit = 0; suit < 4; ++suit) {
        for (uint8_t rank = 1; rank <= 13; ++rank) {
            deck[index++] = (card_t){.rank = rank, .suit = suit};
        }
    }
    for (size_t i = DECK_SIZE - 1; i > 0; --i) {
        const size_t j = next_random() % (i + 1);
        const card_t temp = deck[i];
        deck[i] = deck[j];
        deck[j] = temp;
    }
    deck_index = 0;
}

static card_t draw_from_deck(void) {
    if (deck_index >= DECK_SIZE) {
        shuffle_deck();
    }
    return deck[deck_index++];
}

static void add_card(hand_t *hand) {
    if (hand->count < MAX_HAND_CARDS) {
        hand->cards[hand->count++] = draw_from_deck();
    }
}

static uint8_t card_value(uint8_t rank) {
    if (rank == 1) {
        return 11;
    }
    return rank > 10 ? 10 : rank;
}

static uint8_t hand_value(const hand_t *hand) {
    uint8_t total = 0;
    uint8_t aces = 0;
    for (uint8_t i = 0; i < hand->count; ++i) {
        const uint8_t rank = hand->cards[i].rank;
        total += card_value(rank);
        if (rank == 1) {
            ++aces;
        }
    }
    while (total > 21 && aces > 0) {
        total -= 10;
        --aces;
    }
    return total;
}

static bool is_blackjack(const hand_t *hand) {
    return hand->count == 2 && hand_value(hand) == 21;
}

static void complete_round(bool dealer_draws) {
    if (dealer_draws) {
        while (hand_value(&dealer_hand) < 17 && dealer_hand.count < MAX_HAND_CARDS) {
            add_card(&dealer_hand);
        }
    }

    const uint8_t player_total = hand_value(&player_hand);
    const uint8_t dealer_total = hand_value(&dealer_hand);
    if (player_total > 21) {
        result = DEALER_WON;
    } else if (dealer_total > 21 || player_total > dealer_total) {
        result = PLAYER_WON;
    } else if (player_total < dealer_total) {
        result = DEALER_WON;
    } else {
        result = ROUND_PUSH;
    }

    if (result == PLAYER_WON) {
        ++wins;
        if (wins > best_wins) {
            best_wins = wins;
        }
    }
    phase = ROUND_DONE;
}

static void start_hand(void) {
    shuffle_deck();
    memset(&player_hand, 0, sizeof(player_hand));
    memset(&dealer_hand, 0, sizeof(dealer_hand));
    phase = PLAYER_TURN;
    menu_requested = false;

    add_card(&player_hand);
    add_card(&dealer_hand);
    add_card(&player_hand);
    add_card(&dealer_hand);

    if (is_blackjack(&player_hand) || is_blackjack(&dealer_hand)) {
        complete_round(false);
    }
}

static void blackjack_start(void) {
    wins = 0;
    start_hand();
}

static void update(float delta_seconds, game_input_t input) {
    (void)delta_seconds;
    if (phase == ROUND_DONE) {
        if (input.long_press) {
            menu_requested = true;
        } else if (input.tap) {
            start_hand();
        }
        return;
    }

    if (input.long_press) {
        complete_round(true);
    } else if (input.tap) {
        add_card(&player_hand);
        if (hand_value(&player_hand) >= 21 || player_hand.count == MAX_HAND_CARDS) {
            complete_round(hand_value(&player_hand) <= 21);
        }
    }
}

static uint16_t suit_color(uint8_t suit) {
    return suit == 1 || suit == 2 ? COLOR_RED : COLOR_CARD_EDGE;
}

static void draw_suit(uint8_t suit, int x, int y, uint16_t color) {
    if (suit == 0) {
        ui_fill_rect(x + 2, y, 3, 3, color);
        ui_fill_rect(x, y + 2, 3, 3, color);
        ui_fill_rect(x + 4, y + 2, 3, 3, color);
        ui_fill_rect(x + 2, y + 3, 3, 4, color);
        ui_fill_rect(x + 1, y + 6, 5, 2, color);
    } else if (suit == 1) {
        ui_fill_rect(x + 1, y, 3, 3, color);
        ui_fill_rect(x + 5, y, 3, 3, color);
        ui_fill_rect(x, y + 2, 9, 3, color);
        ui_fill_rect(x + 1, y + 4, 7, 2, color);
        ui_fill_rect(x + 2, y + 6, 5, 2, color);
        ui_fill_rect(x + 3, y + 8, 3, 2, color);
    } else if (suit == 2) {
        ui_fill_rect(x + 3, y, 3, 3, color);
        ui_fill_rect(x + 1, y + 2, 7, 3, color);
        ui_fill_rect(x + 3, y + 4, 3, 3, color);
        ui_fill_rect(x + 1, y + 7, 2, 2, color);
        ui_fill_rect(x + 6, y + 7, 2, 2, color);
    } else {
        ui_fill_rect(x + 3, y, 3, 3, color);
        ui_fill_rect(x + 1, y + 3, 7, 3, color);
        ui_fill_rect(x + 3, y + 6, 3, 3, color);
    }
}

static void draw_card_back(int x, int y) {
    ui_fill_rect(x, y, CARD_WIDTH, CARD_HEIGHT, COLOR_CARD_EDGE);
    ui_fill_rect(x + 2, y + 2, CARD_WIDTH - 4, CARD_HEIGHT - 4, COLOR_CARD_BACK);
    for (int offset = 4; offset < CARD_WIDTH - 2; offset += 5) {
        ui_fill_rect(x + offset, y + 3, 1, CARD_HEIGHT - 6, COLOR_ACCENT);
    }
}

static void draw_card(const card_t *card, int x, int y) {
    ui_fill_rect(x, y, CARD_WIDTH, CARD_HEIGHT, COLOR_CARD_EDGE);
    ui_fill_rect(x + 1, y + 1, CARD_WIDTH - 2, CARD_HEIGHT - 2, COLOR_CARD);

    const uint16_t color = suit_color(card->suit);
    if (card->rank == 1) {
        ui_draw_text(x + 3, y + 3, "A", color, 1);
    } else if (card->rank <= 10) {
        ui_draw_number(x + 3, y + 3, card->rank, color);
    } else {
        const char face[] = {card->rank == 11 ? 'J' : card->rank == 12 ? 'Q' : 'K', '\0'};
        ui_draw_text(x + 3, y + 3, face, color, 1);
    }
    draw_suit(card->suit, x + 7, y + 15, color);
}

static void draw_hand(const hand_t *hand, int y, bool hide_hole_card) {
    const int spacing = hand->count > 10 ? 11 : 14;
    const int hand_width = CARD_WIDTH + (hand->count > 0 ? (hand->count - 1) * spacing : 0);
    const int start_x = (SCREEN_WIDTH - hand_width) / 2;
    for (uint8_t i = 0; i < hand->count; ++i) {
        const int x = start_x + i * spacing;
        if (hide_hole_card && i == 1) {
            draw_card_back(x, y);
        } else {
            draw_card(&hand->cards[i], x, y);
        }
    }
}

static void draw(void) {
    ui_clear_screen(COLOR_TABLE);
    ui_fill_rect(0, 0, SCREEN_WIDTH, 16, COLOR_BLACK);
    ui_draw_text(6, 5, "W", COLOR_ACCENT, 1);
    ui_draw_number(14, 5, wins, COLOR_TEXT);
    ui_draw_text(53, 5, "BLACKJACK", COLOR_TEXT, 1);
    ui_draw_text(120, 5, "BEST", COLOR_ACCENT, 1);
    ui_draw_number(147, 5, best_wins, COLOR_TEXT);

    ui_draw_text(7, 20, "DEALER", COLOR_TEXT, 1);
    if (dealer_hand.count > 0) {
        const uint8_t shown_value = phase == PLAYER_TURN
            ? card_value(dealer_hand.cards[0].rank)
            : hand_value(&dealer_hand);
        ui_draw_number(52, 20, shown_value, COLOR_ACCENT);
    }
    draw_hand(&dealer_hand, 30, phase == PLAYER_TURN);

    ui_draw_text(7, 63, "YOU", COLOR_TEXT, 1);
    ui_draw_number(31, 63, hand_value(&player_hand), COLOR_ACCENT);
    draw_hand(&player_hand, 72, false);

    if (phase == PLAYER_TURN) {
        ui_draw_text(14, 109, "TAP HIT", COLOR_TEXT, 1);
        ui_draw_text(82, 109, "HOLD STAND", COLOR_ACCENT, 1);
    } else {
        if (result == PLAYER_WON) {
            ui_draw_text(53, 106, "YOU WIN", COLOR_ACCENT, 1);
        } else if (result == DEALER_WON) {
            ui_draw_text(47, 106, "DEALER WINS", COLOR_TEXT, 1);
        } else {
            ui_draw_text(68, 106, "PUSH", COLOR_TEXT, 1);
        }
        ui_draw_text(42, 118, "TAP NEXT HAND", COLOR_MUTED, 1);
    }
}

static bool is_over(void) {
    return false;
}

static bool take_menu_request(void) {
    const bool requested = menu_requested;
    menu_requested = false;
    return requested;
}

static uint32_t score(void) {
    return wins;
}

static uint32_t high_score(void) {
    return best_wins;
}

const game_t blackjack_game = {
    .name = "BLACKJACK",
    .start = blackjack_start,
    .update = update,
    .draw = draw,
    .is_over = is_over,
    .take_menu_request = take_menu_request,
    .score = score,
    .best_score = high_score
};
