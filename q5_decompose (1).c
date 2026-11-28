/* Q5: Decomposed validation, rate calculation and decision */

#include <stdio.h>

#define MIN_SAMPLE  20
#define MAX_RATE    0.02
#define NO_RATE     (-1.0)

typedef struct {
    const char *lot;
    int sample;
    int defects;
    int veto;
} Batch;

typedef enum {
    STATUS_OK,
    STATUS_FAIL
} Status;

typedef enum {
    REJECT_NONE,
    REJECT_BAD_INPUT,
    REJECT_TOO_MANY_DEFECTS,
    REJECT_VETO
} RejectCode;

static Status validate_batch(const Batch *b, RejectCode *reject_out);
static Status compute_rate  (int defects, int sample, double *rate_out);
static Status make_decision (const Batch *b, double rate, RejectCode *reject_out);
static Status process_batch (const Batch *b, double *rate_out,
                             RejectCode *reject_out, int *accepted_total);
static const char *reject_text(RejectCode code);

static Status validate_batch(const Batch *b, RejectCode *reject_out)
{
    if (b == NULL || b->sample < MIN_SAMPLE || b->defects < 0 ||
        b->defects > b->sample || (b->veto != 0 && b->veto != 1)) {
        *reject_out = REJECT_BAD_INPUT;
        return STATUS_FAIL;
    }
    *reject_out = REJECT_NONE;
    return STATUS_OK;
}

static Status compute_rate(int defects, int sample, double *rate_out)
{
    if (sample <= 0)
        return STATUS_FAIL;
    *rate_out = (double)defects / sample;
    return STATUS_OK;
}

static Status make_decision(const Batch *b, double rate, RejectCode *reject_out)
{
    if (b->veto == 1) {
        *reject_out = REJECT_VETO;
        return STATUS_FAIL;
    }
    if (rate > MAX_RATE) {
        *reject_out = REJECT_TOO_MANY_DEFECTS;
        return STATUS_FAIL;
    }
    *reject_out = REJECT_NONE;
    return STATUS_OK;
}

static Status process_batch(const Batch *b, double *rate_out,
                            RejectCode *reject_out, int *accepted_total)
{
    double     rate   = NO_RATE;
    RejectCode reject = REJECT_NONE;
    Status     st;

    st = validate_batch(b, &reject);
    if (st == STATUS_OK) {
        st = compute_rate(b->defects, b->sample, &rate);
        if (st != STATUS_OK)
            reject = REJECT_BAD_INPUT;
    }
    if (st == STATUS_OK)
        st = make_decision(b, rate, &reject);

    *rate_out   = rate;
    *reject_out = reject;
    if (st == STATUS_OK)
        (*accepted_total)++;

    return st;
}

static const char *reject_text(RejectCode code)
{
    switch (code) {
    case REJECT_NONE:             return "none (accepted)";
    case REJECT_BAD_INPUT:        return "bad input";
    case REJECT_TOO_MANY_DEFECTS: return "too many defects";
    case REJECT_VETO:             return "active veto";
    }
    return "unknown";
}

static void print_rate(double rate)
{
    if (rate < 0.0)
        printf("%-7s", "n/a");
    else
        printf("%-7.4f", rate);
}

static int g_passed = 0;
static int g_failed = 0;

static void run_case(const char *label, const Batch *b, int *total,
                     Status want_status, RejectCode want_code, int want_total)
{
    double     rate   = NO_RATE;
    RejectCode reject = REJECT_NONE;

    Status st = process_batch(b, &rate, &reject, total);
    int ok = (st == want_status && reject == want_code && *total == want_total);

    printf("%-28s %-4s %-6d %-7d %-4d ", label, b->lot, b->sample, b->defects, b->veto);
    print_rate(rate);
    printf(" %-6s %-17s %-5d %s\n", st == STATUS_OK ? "OK" : "FAIL",
           reject_text(reject), *total, ok ? "PASS" : "** TEST FAILED **");

    if (ok) g_passed++; else g_failed++;
}

int main(void)
{
    int accepted_total = 0;

    const Batch good       = { "G1", 100, 1, 0 };
    const Batch vetoed     = { "V1", 100, 1, 1 };
    const Batch high_rate  = { "H1",  50, 3, 0 };
    const Batch zero_samp  = { "Z1",   0, 0, 0 };
    const Batch negative   = { "N1",  40, -2, 0 };
    const Batch boundary   = { "B1",  50, 1, 0 };

    printf("%-28s %-4s %-6s %-7s %-4s %-7s %-6s %-17s %-5s %s\n",
           "Case", "Lot", "Sample", "Defects", "Veto", "Rate",
           "Status", "Reject code", "Total", "Check");
    printf("%-28s %-4s %-6s %-7s %-4s %-7s %-6s %-17s %-5s %s\n",
           "----", "---", "------", "-------", "----", "----",
           "------", "-----------", "-----", "-----");

    run_case("1 normal accept",            &good,      &accepted_total, STATUS_OK,   REJECT_NONE,             1);
    run_case("2 veto after rate computed", &vetoed,    &accepted_total, STATUS_FAIL, REJECT_VETO,             1);
    run_case("3 same veto called again",   &vetoed,    &accepted_total, STATUS_FAIL, REJECT_VETO,             1);
    run_case("4 too many defects",         &high_rate, &accepted_total, STATUS_FAIL, REJECT_TOO_MANY_DEFECTS, 1);
    run_case("5 zero sample size",         &zero_samp, &accepted_total, STATUS_FAIL, REJECT_BAD_INPUT,        1);
    run_case("6 negative defects",         &negative,  &accepted_total, STATUS_FAIL, REJECT_BAD_INPUT,        1);
    run_case("7 rate exactly 0.02",        &boundary,  &accepted_total, STATUS_OK,   REJECT_NONE,             2);
    run_case("8 accept after failures",    &good,      &accepted_total, STATUS_OK,   REJECT_NONE,             3);

    printf("\nIntegration test: %d passed, %d failed\n", g_passed, g_failed);
    printf("Final accepted total: %d (vetoed batches never counted)\n", accepted_total);
    return g_failed == 0 ? 0 : 1;
}
