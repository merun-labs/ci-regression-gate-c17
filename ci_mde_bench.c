/*
 * ci_mde_bench.c — Reproducible ISO C17 Benchmark for ZND-04 (v1.2.0)
 * "Automated Detection of Silent Performance Regressions in Local
 *  Zero-Cloud CI: Empirical Minimum Detectable Effect Size (MDE) and
 *  ROC Analysis Under Controlled Slowdown Injection"
 *
 * Author: R. Morbeck (Merun Labs, Brasilia, DF, Brazil)
 * ORCID:  0009-0009-8291-4263
 * License: MIT
 *
 * v1.2 Upgrades:
 *   - Stores continuous per-trial scores for all 3 detectors to compute TRUE
 *     empirical ROC AUC (exact Mann-Whitney U) and equal-FAR calibrated power
 *     (FAR = 0/40 and FAR = 1/40 = 2.5%) across all injected slowdowns.
 *   - Computes Welch-Satterthwaite degrees of freedom dynamically.
 *   - Reports both valid-only and all-trials (NOISY = non-detection) denominators.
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
  #if defined(__linux__)
    #include <pthread.h>
    #include <sched.h>
  #endif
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
#if defined(__linux__)
    cpu_set_t s;
    CPU_ZERO(&s);
    CPU_SET(2, &s);
    if (pthread_setaffinity_np(pthread_self(), sizeof(s), &s) != 0) {
        CPU_ZERO(&s); CPU_SET(0, &s);
        pthread_setaffinity_np(pthread_self(), sizeof(s), &s);
    }
#endif
}
#endif

/*
 * Data-dependent serial chain kernel: impossible to fold or auto-vectorize,
 * so `steps` scales wall-clock latency proportionally with sub-percent granularity.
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

/* Student-t 97.5% quantile (one-sided alpha = 0.025) for df = 1..30 */
static double t_crit_0975(double df) {
    static const double tbl[31] = {
        0.0,
        12.706, 4.303, 3.182, 2.776, 2.571, 2.447, 2.365, 2.306, 2.262, 2.228,
        2.201,  2.179, 2.160, 2.145, 2.131, 2.120, 2.110, 2.101, 2.093, 2.086,
        2.080,  2.074, 2.069, 2.064, 2.060, 2.056, 2.052, 2.048, 2.045, 2.042
    };
    int idf = (int)floor(df);
    if (idf < 1) idf = 1;
    if (idf > 30) return 1.960;
    return tbl[idf];
}

/*
 * Two-sample Welch t-statistic (one-sided test for regression: cand > base, alpha = 0.025)
 * with exact Welch-Satterthwaite degrees of freedom and +0.5% practical guard.
 */
static int detect_seq_ttest(const double *base, const double *cand, size_t n,
                            double *out_pct_slowdown, double *out_t_score) {
    double mb, sb, mc, sc;
    mean_sd(base, n, &mb, &sb);
    mean_sd(cand, n, &mc, &sc);
    *out_pct_slowdown = 100.0 * ((mc / mb) - 1.0);
    double vb = (sb * sb) / (double)n;
    double vc = (sc * sc) / (double)n;
    double se = sqrt(vb + vc);
    if (se <= 1e-12) {
        *out_t_score = (mc > mb) ? 1e6 : 0.0;
        return (mc > mb * 1.005) ? 1 : 0;
    }
    double t = (mc - mb) / se;
    double num = (vb + vc) * (vb + vc);
    double den = (vb * vb + vc * vc) / (double)(n - 1u);
    double df = (den > 0.0) ? (num / den) : (double)(n - 1u);
    *out_t_score = t;
    return (t > t_crit_0975(df) && *out_pct_slowdown > 0.5) ? 1 : 0;
}

/*
 * Unpaired sequential median threshold detector (no ABBA pairing):
 * flags regression if cand_med / base_med > 1.015 (1.5% threshold).
 */
static int detect_seq_median(const double *base, const double *cand, size_t n,
                             double *out_pct_slowdown) {
    double mb, rb, mc, rc;
    med_riqr(base, n, &mb, &rb);
    med_riqr(cand, n, &mc, &rc);
    *out_pct_slowdown = 100.0 * ((mc / mb) - 1.0);
    return (*out_pct_slowdown > 1.5) ? 1 : 0;
}

/*
 * Merun ABBA paired gate (r = 15):
 *   - Paired ratio r_i = cand_i / base_i (slowdown ratio > 1.0)
 *   - Fail-closed dispersion gate: rIQR(r) <= 5.0%
 *   - Exact ONE-SIDED binomial sign test: >= 13/15 rounds slower => P(X >= 13 | p=0.5) = 0.00369
 *   - Practical effect guard: paired median slowdown > 0.75%
 * Returns: 1 = REGRESSION_DETECTED, 0 = CLEAN_PASS, -1 = NOISY_RETRY (rIQR > 5%)
 */
static int detect_abba_gate(const double *ratios, size_t n,
                            double *out_pct_slowdown, double *out_riqr) {
    double med, riqr;
    med_riqr(ratios, n, &med, &riqr);
    *out_pct_slowdown = 100.0 * (med - 1.0);
    *out_riqr = riqr;
    if (riqr > 5.0) return -1;
    size_t slower = 0;
    for (size_t i = 0; i < n; ++i) {
        if (ratios[i] > 1.0) slower++;
    }
    return (slower >= 13 && *out_pct_slowdown > 0.75) ? 1 : 0;
}

/* Exact empirical ROC AUC via Mann-Whitney U statistic (positives vs negatives) */
static double compute_roc_auc(const double *neg, size_t n_neg, const double *pos, size_t n_pos) {
    double wins = 0.0;
    for (size_t i = 0; i < n_pos; ++i) {
        for (size_t j = 0; j < n_neg; ++j) {
            if (pos[i] > neg[j]) wins += 1.0;
            else if (pos[i] == neg[j]) wins += 0.5;
        }
    }
    return wins / ((double)n_pos * (double)n_neg);
}

/* Equal-FAR calibrated recall: threshold set at the k-th largest null score (k=0 => 0/N FAR, k=1 => 1/N FAR) */
static double recall_at_far_k(const double *neg, size_t n_neg, const double *pos, size_t n_pos, size_t k_allow) {
    double s[64];
    memcpy(s, neg, n_neg * sizeof(double));
    qsort(s, n_neg, sizeof(double), cmp_double);
    double thr = (k_allow == 0) ? s[n_neg - 1u] : s[n_neg - 1u - k_allow];
    size_t hits = 0;
    for (size_t i = 0; i < n_pos; ++i) {
        if (pos[i] > thr) hits++;
    }
    return 100.0 * (double)hits / (double)n_pos;
}

#define N_DELTAS 7
#define N_TRIALS 40

int main(void) {
    timer_init();
    pin_worker_core();

    const uint32_t BASE_STEPS = 4000u;
    const int ITERS_PER_SAMPLE = 50;
    const size_t ROUNDS = 15;

    uint64_t p1 = work_chain(12345ULL, BASE_STEPS);
    uint64_t p2 = work_chain(12345ULL, BASE_STEPS);
    if (p1 != p2) {
        fprintf(stderr, "PARITY FAIL\n");
        return 1;
    }
    printf("CI_MDE_BENCH v1.2 | hash=0x%016llx base_steps=%u rounds=%u trials_per_delta=%d\n",
           (unsigned long long)p1, (unsigned)BASE_STEPS, (unsigned)ROUNDS, N_TRIALS);

    uint64_t acc = 0;
    for (int w = 0; w < 200; ++w) acc ^= work_chain((uint64_t)w, BASE_STEPS);

    const double deltas_pct[N_DELTAS] = { 0.0, 1.0, 2.0, 3.0, 5.0, 10.0, 20.0 };
    static double scores_welch[N_DELTAS][N_TRIALS];
    static double scores_seqm[N_DELTAS][N_TRIALS];
    static double scores_abba[N_DELTAS][N_TRIALS];

    printf("\n%-8s | %-18s | %-18s | %-34s | %-12s\n",
           "Injected", "Seq Welch-t Det%", "Seq Median Det%", "Merun ABBA+IQR Valid% (All%, Noisy)", "ABBA MAE(%)");
    printf("---------+--------------------+--------------------+------------------------------------+-------------\n");

    for (size_t di = 0; di < N_DELTAS; ++di) {
        double d_pct = deltas_pct[di];
        uint32_t cand_steps = (uint32_t)llround((double)BASE_STEPS * (1.0 + d_pct / 100.0));

        int seq_t_det = 0, seq_m_det = 0, abba_det = 0, abba_noisy = 0;
        double sum_abs_err_seq = 0.0, sum_abs_err_abba = 0.0;
        double sum_riqr = 0.0;

        for (int tr = 0; tr < N_TRIALS; ++tr) {
            double base_seq[15], cand_seq[15], ratios[15];
            volatile uint32_t s_base = BASE_STEPS;
            volatile uint32_t s_cand = cand_steps;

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

            for (size_t r = 0; r < ROUNDS; ++r) {
                double t0, ta1, tb1, tb2, ta2;
                t0 = now_ns(); for (int k = 0; k < ITERS_PER_SAMPLE; ++k) acc ^= work_chain((uint64_t)(k + tr), s_base); ta1 = now_ns() - t0;
                t0 = now_ns(); for (int k = 0; k < ITERS_PER_SAMPLE; ++k) acc ^= work_chain((uint64_t)(k + tr), s_cand); tb1 = now_ns() - t0;
                t0 = now_ns(); for (int k = 0; k < ITERS_PER_SAMPLE; ++k) acc ^= work_chain((uint64_t)(k + tr), s_cand); tb2 = now_ns() - t0;
                t0 = now_ns(); for (int k = 0; k < ITERS_PER_SAMPLE; ++k) acc ^= work_chain((uint64_t)(k + tr), s_base); ta2 = now_ns() - t0;
                ratios[r] = (tb1 + tb2) / (ta1 + ta2);
            }

            double est_seq_t = 0.0, t_score = 0.0, est_seq_m = 0.0, est_abba = 0.0, riqr = 0.0;
            if (detect_seq_ttest(base_seq, cand_seq, ROUNDS, &est_seq_t, &t_score) == 1) seq_t_det++;
            if (detect_seq_median(base_seq, cand_seq, ROUNDS, &est_seq_m) == 1) seq_m_det++;
            int ar = detect_abba_gate(ratios, ROUNDS, &est_abba, &riqr);
            if (ar == 1) abba_det++;
            else if (ar == -1) abba_noisy++;

            scores_welch[di][tr] = t_score;
            scores_seqm[di][tr]  = est_seq_m;
            scores_abba[di][tr]  = est_abba;

            sum_abs_err_seq += fabs(est_seq_t - d_pct);
            sum_abs_err_abba += fabs(est_abba - d_pct);
            sum_riqr += riqr;
        }

        double valid_abba = (double)(N_TRIALS - abba_noisy);
        double abba_valid_rate = (valid_abba > 0.0) ? (100.0 * (double)abba_det / valid_abba) : 0.0;
        double abba_all_rate = 100.0 * (double)abba_det / (double)N_TRIALS;
        printf("+%5.1f%%  | %2d/%d (%5.1f%%)      | %2d/%d (%5.1f%%)      | %2d/%2.0f (%5.1f%%; all=%5.1f%%, nsy=%d) | %.3f%% (seq=%.3f%%, rIQR=%.2f%%)\n",
               d_pct,
               seq_t_det, N_TRIALS, 100.0 * seq_t_det / N_TRIALS,
               seq_m_det, N_TRIALS, 100.0 * seq_m_det / N_TRIALS,
               abba_det, valid_abba, abba_valid_rate, abba_all_rate, abba_noisy,
               sum_abs_err_abba / N_TRIALS, sum_abs_err_seq / N_TRIALS, sum_riqr / N_TRIALS);
    }

    /* TRUE Empirical ROC AUC & Equal-FAR Calibrated Recall (FAR=0/40 and FAR=1/40=2.5%) */
    printf("\n=== EMPIRICAL ROC AUC & EQUAL-FAR CALIBRATED POWER (vs. delta=0.0%% null) ===\n");
    printf("%-8s | %-28s | %-28s | %-28s\n",
           "Delta", "Seq Welch-t AUC (F0/F2.5)", "Seq Median AUC (F0/F2.5)", "Merun ABBA AUC (F0/F2.5)");
    for (size_t di = 1; di < N_DELTAS; ++di) {
        double auc_w = compute_roc_auc(scores_welch[0], N_TRIALS, scores_welch[di], N_TRIALS);
        double auc_m = compute_roc_auc(scores_seqm[0],  N_TRIALS, scores_seqm[di],  N_TRIALS);
        double auc_a = compute_roc_auc(scores_abba[0],  N_TRIALS, scores_abba[di],  N_TRIALS);

        double wf0 = recall_at_far_k(scores_welch[0], N_TRIALS, scores_welch[di], N_TRIALS, 0);
        double wf1 = recall_at_far_k(scores_welch[0], N_TRIALS, scores_welch[di], N_TRIALS, 1);
        double mf0 = recall_at_far_k(scores_seqm[0],  N_TRIALS, scores_seqm[di],  N_TRIALS, 0);
        double mf1 = recall_at_far_k(scores_seqm[0],  N_TRIALS, scores_seqm[di],  N_TRIALS, 1);
        double af0 = recall_at_far_k(scores_abba[0],  N_TRIALS, scores_abba[di],  N_TRIALS, 0);
        double af1 = recall_at_far_k(scores_abba[0],  N_TRIALS, scores_abba[di],  N_TRIALS, 1);

        printf("+%5.1f%%  | %.4f (%5.1f%% / %5.1f%%)      | %.4f (%5.1f%% / %5.1f%%)      | %.4f (%5.1f%% / %5.1f%%)\n",
               deltas_pct[di], auc_w, wf0, wf1, auc_m, mf0, mf1, auc_a, af0, af1);
    }

    g_sink ^= acc;
    printf("\nSINK=0x%016llx\n", (unsigned long long)g_sink);
    return 0;
}
