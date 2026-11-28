/* Q2: Batch acceptance using defect rate, sample size and safety veto */

#include <stdio.h>

#define MAX_LINES        4
#define MIN_SAMPLE       20
#define RATE_DENOMINATOR 50
#define ARRAY_LEN(a)     ((int)(sizeof (a) / sizeof (a)[0]))

typedef struct {
    const char *lot;
    int line;
    int sample;
    int defects;
    int veto;
} Record;

typedef enum {
    DECISION_ACCEPT,
    DECISION_INVALID,
    DECISION_VETO,
    DECISION_SMALL_SAMPLE,
    DECISION_HIGH_RATE
} Decision;

typedef struct {
    int accepted_per_line[MAX_LINES + 1];
    int accepted_total;
    int processed;
} Tally;

static int is_valid_record(const Record *r)
{
    if (r->line < 1 || r->line > MAX_LINES)  return 0;
    if (r->sample < 0)                       return 0;
    if (r->defects < 0)                      return 0;
    if (r->defects > r->sample)              return 0;
    if (r->veto != 0 && r->veto != 1)        return 0;
    return 1;
}

static Decision decide(const Record *r)
{
    if (!is_valid_record(r))
        return DECISION_INVALID;
    else if (r->veto == 1)
        return DECISION_VETO;
    else if (r->sample < MIN_SAMPLE)
        return DECISION_SMALL_SAMPLE;
    else if (RATE_DENOMINATOR * r->defects > r->sample)
        return DECISION_HIGH_RATE;
    else
        return DECISION_ACCEPT;
}

static const char *decision_text(Decision d)
{
    switch (d) {
    case DECISION_ACCEPT:       return "ACCEPT";
    case DECISION_INVALID:      return "REJECT - invalid record";
    case DECISION_VETO:         return "REJECT - safety veto";
    case DECISION_SMALL_SAMPLE: return "REJECT - sample < 20";
    case DECISION_HIGH_RATE:    return "REJECT - rate > 0.02";
    }
    return "UNKNOWN";
}

static void tally_init(Tally *t)
{
    for (int i = 0; i <= MAX_LINES; i++)
        t->accepted_per_line[i] = 0;
    t->accepted_total = 0;
    t->processed      = 0;
}

static void tally_record(Tally *t, const Record *r, Decision d)
{
    t->processed++;
    if (d != DECISION_ACCEPT)
        return;
    t->accepted_per_line[r->line]++;
    t->accepted_total++;
}

static void print_rate(const Record *r)
{
    if (is_valid_record(r) && r->sample > 0)
        printf("%-7.4f", (double)r->defects / r->sample);
    else
        printf("%-7s", "n/a");
}

static void print_header(void)
{
    printf("%-6s %-4s %-6s %-7s %-4s %-7s %-24s %s\n",
           "Lot", "Line", "Sample", "Defects", "Veto", "Rate", "Decision", "Total");
    printf("%-6s %-4s %-6s %-7s %-4s %-7s %-24s %s\n",
           "---", "----", "------", "-------", "----", "----", "--------", "-----");
}

static void print_row(const Record *r, Decision d, int total)
{
    printf("%-6s %-4d %-6d %-7d %-4d ",
           r->lot, r->line, r->sample, r->defects, r->veto);
    print_rate(r);
    printf(" %-24s %d\n", decision_text(d), total);
}

static void print_summary(const Tally *t)
{
    printf("\nAccepted lots by production line:\n");
    for (int line = 1; line <= MAX_LINES; line++)
        printf("  Line %d : %d\n", line, t->accepted_per_line[line]);
    printf("  Total  : %d accepted out of %d records\n",
           t->accepted_total, t->processed);
}

static void process_all(const Record recs[], int n, Tally *t)
{
    print_header();
    for (int i = 0; i < n; i++) {
        Decision d = decide(&recs[i]);
        tally_record(t, &recs[i], d);
        print_row(&recs[i], d, t->accepted_total);
    }
    print_summary(t);
}

int main(void)
{
    const Record records[] = {
        { "L01",  1,   100,   1,      0 },
        { "L02",  1,    50,   1,      0 },
        { "L03",  2,    50,   2,      0 },
        { "L04",  2,    20,   0,      0 },
        { "L05",  3,    19,   0,      0 },
        { "L06",  3,     0,   0,      0 },
        { "L07",  1,   100,   5,      1 },
        { "L08",  4,   200,   2,      1 },
        { "L09",  2,    40,  -3,      0 },
        { "L10",  4,   300,   6,      0 }
    };

    Tally tally;
    tally_init(&tally);
    process_all(records, ARRAY_LEN(records), &tally);
    return 0;
}
