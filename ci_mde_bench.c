/*
 * ci_mde_bench.c — Reproducible ISO C17 Benchmark for ZND-04
 * "Automated Detection of Silent Performance Regressions in Local
 *  Zero-Cloud CI: Empirical Minimum Detectable Effect Size (MDE) and
 *  ROC Analysis Under Controlled Slowdown Injection"
 *
 * Author: R. Morbeck (Merun Labs, Brasilia, DF, Brazil)
 * ORCID:  0009-0009-8291-4263
 * License: MIT
 */

#ifndef _GNU_SOURCE
  #define _GNU_SOURCE
#endif
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <windows.h>
#else
  #include <time.h>
  #include <pthread.h>
  #include <sched.h>
#endif

#if defined(_MSC_VER)
  #define NOINLINE __declspec(noinline)
#else
  #define NOINLINE __attribute__((noinline))
#endif

static volatile uint64_t g_sink = 0;

#ifdef _WIN32
static double g_qpc_ns = 0.0;
static void timer_init(void) {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_qpc_ns = 1e9 / (double)f.QuadPart;
}
static inline double now_ns(void) {
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * g_qpc_ns;
}
static void pin_worker_core(void) {
    /* Prefer Core 2 to avoid Windows Core-0 DPC/timer interrupts (ZND-03) */
    DWORD_PTR pm = 0, sm = 0;
    if (GetProcessAffinityMask(GetCurrentProcess(), &pm, &sm) && (pm & ((DWORD_PTR)1u << 2))) {
        SetThreadAffinityMask(GetCurrentThread(), (DWORD_PTR)1u << 2);
    } else {
        SetThreadAffinityMask(GetCurrentThread(), (DWORD_PTR)1u);
    }
}
#else
static void timer_init(void) {}
static inline double now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1e9 + (double)ts.tv_nsec;
}
static void pin_worker_core(void) {
    cpu_set_t s;
    CPU_ZERO(&s);
    CPU_SET(2, &s);
    if (pthread_setaffinity_np(pthread_self(), sizeof(s), &s) != 0) {
        CPU_ZERO(&s); CPU_SET(0, &s);
        pthread_setaffinity_np(pthread_self(), sizeof(s), &s);
    }
}
#endif

/*
 * Data-dependent serial chain kernel: impossible to fold or auto-vectorize,
 * so `steps` scales real wall-clock latency linearly with sub-percent fidelity.
 */
NOINLINE static uint64_t work_chain(uint64_t seed, uint32_t steps) {
    uint64_t x = seed ^ 0x9e3779b97f4a7c15ULL;
    for (uint32_t i = 0; i < steps; ++i) {
        x = (x * 6364136223846793005ULL) + 1442695040888963407ULL;
        x ^= (x >> 29);
    }
    return x;
}

static int cmp_double(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

static double pct_sorted(const double *s, size_t n, double p) {
    double idx = p * (double)(n - 1);
    size_t lo = (size_t)idx;
    size_t hi = (lo + 1 < n) ? lo + 1 : lo;
    double frac = idx - (double)lo;
    return s[lo] * (1.0 - frac) + s[hi] * frac;
}

static void mean_sd(const double *v, size_t n, double *out_m, double *out_sd) {
    double s = 0.0;
    for (size_t i = 0; i < n; ++i) s += v[i];
    double m = s / (double)n;
    double q = 0.0;
    for (size_t i = 0; i < n; ++i) {
        double d = v[i] - m;
        q += d * d;
    }
    *out_m = m;
    *out_sd = sqrt(q / (double)(n > 1 ? n - 1 : 1));
}

static void med_riqr(const double *v, size_t n, double *out_med, double *out_riqr_pct) {
    double tmp[64];
    memcpy(tmp, v, n * sizeof(double));
    qsort(tmp, n, sizeof(double), cmp_double);
    double q1 = pct_sorted(tmp, n, 0.25);
    double med = pct_sorted(tmp, n, 0.50);
    double q3 = pct_sorted(tmp, n, 0.75);
    *out_med = med;
    *out_riqr_pct = (med > 0.0) ? (100.0 * (q3 - q1) / med) : 0.0;
}

/*
 * Two-sample Welch t-statistic (one-sided test for regression: cand > base).
 * Critical t for df ~ 20..28, one-sided alpha = 0.025 (two-sided 0.05) ~= 2.086.
 */
static int detect_seq_ttest(const double *base, const double *cand, size_t n, double *out_pct_slowdown) {
    double mb, sb, mc, sc;
    mean_sd(base, n, &mb, &sb);
    mean_sd(cand, n, &mc, &sc);
    *out_pct_slowdown = 100.0 * ((mc / mb) - 1.0);
    double se = sqrt((sb * sb + sc * sc) / (double)n);
    if (se <= 1e-12) return (mc > mb * 1.005) ? 1 : 0;
    double t = (mc - mb) / se;
    return (t > 2.086 && *out_pct_slowdown > 0.5) ? 1 : 0;
}

/*
 * Unpaired sequential median threshold detector (no ABBA pairing):
 * flags regression if cand_med / base_med > 1.015 (1.5% threshold).
 */
static int detect_seq_median(const double *base, const double *cand, size_t n, double *out_pct_slowdown) {
    double mb, rb, mc, rc;
    med_riqr(base, n, &mb, &rb);
    med_riqr(cand, n, &mc, &rc);
    *out_pct_slowdown = 100.0 * ((mc / mb) - 1.0);
    return (*out_pct_slowdown > 1.5) ? 1 : 0;
}

/*
 * Merun ABBA paired gate (r = 15):
 *   - Computes paired ratio r_i = cand_i / base_i (slowdown ratio > 1.0)
 *   - Fail-closed dispersion gate: rIQR(r) <= 5.0%
 *   - Exact two-sided binomial sign test at alpha <= 0.01 (for n=15: >= 12/15 rounds slower => p = 0.0176 one-sided; >= 13/15 => p = 0.0037)
 *   - Practical effect guard: paired median slowdown > 0.75%
 * Returns: 1 = REGRESSION_DETECTED, 0 = CLEAN_PASS, -1 = NOISY_RETRY (rIQR > 5%)
 */
static int detect_abba_gate(const double *ratios, size_t n, double *out_pct_slowdown, double *out_riqr) {
    double med, riqr;
    med_riqr(ratios, n, &med, &riqr);
    *out_pct_slowdown = 100.0 * (med - 1.0);
    *out_riqr = riqr;
    if (riqr > 5.0) return -1; /* fail-closed noisy */
    size_t slower = 0;
    for (size_t i = 0; i < n; ++i) {
        if (ratios[i] > 1.0) slower++;
    }
    /* For n=15, P(X >= 13 | p=0.5) = 0.00369 (one-sided) => strict <= 1% FAR */
    return (slower >= 13 && *out_pct_slowdown > 0.75) ? 1 : 0;
}

int main(void) {
    timer_init();
    pin_worker_core();

    const uint32_t BASE_STEPS = 4000u; /* ~5 us per call on modern x64 */
    const int ITERS_PER_SAMPLE = 50;   /* ~250 us per timed block (>2,500 QPC ticks) */
    const size_t ROUNDS = 15;
    const int TRIALS = 40;             /* 40 independent CI runs per injected delta */

    /* Verify exact parity at delta = 0 */
    uint64_t p1 = work_chain(12345ULL, BASE_STEPS);
    uint64_t p2 = work_chain(12345ULL, BASE_STEPS);
    if (p1 != p2) {
        fprintf(stderr, "PARITY FAIL\n");
        return 1;
    }
    printf("PARITY_OK hash=0x%016llx base_steps=%u rounds=%u trials_per_delta=%d\n",
           (unsigned long long)p1, (unsigned)BASE_STEPS, (unsigned)ROUNDS, TRIALS);

    /* Warmup */
    uint64_t acc = 0;
    for (int w = 0; w < 200; ++w) acc ^= work_chain((uint64_t)w, BASE_STEPS);

    const double deltas_pct[] = { 0.0, 1.0, 2.0, 3.0, 5.0, 10.0, 20.0 };
    const size_t n_deltas = sizeof(deltas_pct) / sizeof(deltas_pct[0]);

    printf("\n%-8s | %-18s | %-18s | %-26s | %-12s\n",
           "Injected", "Seq Welch-t Det%", "Seq Median Det%", "Merun ABBA+IQR Det% (Noisy)", "ABBA MAE(%)");
    printf("---------+--------------------+--------------------+----------------------------+-------------\n");

    for (size_t di = 0; di < n_deltas; ++di) {
        double d_pct = deltas_pct[di];
        uint32_t cand_steps = (uint32_t)llround((double)BASE_STEPS * (1.0 + d_pct / 100.0));

        int seq_t_det = 0, seq_m_det = 0, abba_det = 0, abba_noisy = 0;
        double sum_abs_err_seq = 0.0, sum_abs_err_abba = 0.0;
        double sum_riqr = 0.0;

        for (int tr = 0; tr < TRIALS; ++tr) {
            double base_seq[15], cand_seq[15], ratios[15];
            volatile uint32_t s_base = BASE_STEPS;
            volatile uint32_t s_cand = cand_steps;

            /* Sequential block (Google Benchmark / naive CI style) */
            for (size_t r = 0; r < ROUNDS; ++r) {
                double t0 = now_ns();
                for (int k = 0; k < ITERS_PER_SAMPLE; ++k) acc ^= work_chain((uint64_t)(k + tr), s_base);
                base_seq[r] = (now_ns() - t0) / (double)ITERS_PER_SAMPLE;
            }
            for (size_t r = 0; r < ROUNDS; ++r) {
                double t0 = now_ns();
                for (int k = 0; k < ITERS_PER_SAMPLE; ++k) acc ^= work_chain((uint64_t)(k + tr), s_cand);
                cand_seq[r] = (now_ns() - t0) / (double)ITERS_PER_SAMPLE;
            }

            /* Palindromic ABBA paired block */
            for (size_t r = 0; r < ROUNDS; ++r) {
                double t0, ta1, tb1, tb2, ta2;
                t0 = now_ns(); for (int k = 0; k < ITERS_PER_SAMPLE; ++k) acc ^= work_chain((uint64_t)(k + tr), s_base); ta1 = now_ns() - t0;
                t0 = now_ns(); for (int k = 0; k < ITERS_PER_SAMPLE; ++k) acc ^= work_chain((uint64_t)(k + tr), s_cand); tb1 = now_ns() - t0;
                t0 = now_ns(); for (int k = 0; k < ITERS_PER_SAMPLE; ++k) acc ^= work_chain((uint64_t)(k + tr), s_cand); tb2 = now_ns() - t0;
                t0 = now_ns(); for (int k = 0; k < ITERS_PER_SAMPLE; ++k) acc ^= work_chain((uint64_t)(k + tr), s_base); ta2 = now_ns() - t0;
                ratios[r] = (tb1 + tb2) / (ta1 + ta2);
            }

            double est_seq_t = 0.0, est_seq_m = 0.0, est_abba = 0.0, riqr = 0.0;
            if (detect_seq_ttest(base_seq, cand_seq, ROUNDS, &est_seq_t) == 1) seq_t_det++;
            if (detect_seq_median(base_seq, cand_seq, ROUNDS, &est_seq_m) == 1) seq_m_det++;
            int ar = detect_abba_gate(ratios, ROUNDS, &est_abba, &riqr);
            if (ar == 1) abba_det++;
            else if (ar == -1) abba_noisy++;

            sum_abs_err_seq += fabs(est_seq_t - d_pct);
            sum_abs_err_abba += fabs(est_abba - d_pct);
            sum_riqr += riqr;
        }

        double valid_abba = (double)(TRIALS - abba_noisy);
        double abba_rate = (valid_abba > 0.0) ? (100.0 * (double)abba_det / valid_abba) : 0.0;
        printf("+%5.1f%%  | %2d/%d (%5.1f%%)      | %2d/%d (%5.1f%%)      | %2d/%2.0f (%5.1f%%, noisy=%d)   | %.3f%% (seq=%.3f%%, rIQR=%.2f%%)\n",
               d_pct,
               seq_t_det, TRIALS, 100.0 * seq_t_det / TRIALS,
               seq_m_det, TRIALS, 100.0 * seq_m_det / TRIALS,
               abba_det, valid_abba, abba_rate, abba_noisy,
               sum_abs_err_abba / TRIALS, sum_abs_err_seq / TRIALS, sum_riqr / TRIALS);
    }

    g_sink ^= acc;
    printf("\nSINK=0x%016llx\n", (unsigned long long)g_sink);
    return 0;
}
