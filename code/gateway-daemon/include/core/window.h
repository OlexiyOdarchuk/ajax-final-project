/* The last WINDOW readings of one value. */
#ifndef IOGW_WINDOW_H
#define IOGW_WINDOW_H

#define WINDOW 5

struct window {
    double value[WINDOW];
    unsigned count, next;
};

static inline void window_clear(struct window *w)
{
    w->count = w->next = 0;
}

static inline void window_push(struct window *w, double x)
{
    w->value[w->next] = x;
    w->next = (w->next + 1) % WINDOW;
    if (w->count < WINDOW) {
        w->count++;
    }
}

/* count must not be 0 */
static inline double window_mean(const struct window *w)
{
    double sum = 0;

    for (unsigned i = 0; i < w->count; i++) {
        sum += w->value[i];
    }
    return sum / w->count;
}

/* count must not be 0 */
static inline double window_median(const struct window *w)
{
    double s[WINDOW];

    for (unsigned i = 0; i < w->count; i++) {
        unsigned j = i;

        for (; j > 0 && s[j - 1] > w->value[i]; j--) {
            s[j] = s[j - 1];
        }
        s[j] = w->value[i];
    }
    return (s[(w->count - 1) / 2] + s[w->count / 2]) / 2;
}

#endif
