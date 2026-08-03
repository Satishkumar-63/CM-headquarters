/*
 * CM Headquarters Real-Time District Data Aggregation using Multithreading
 * Single-file version (all code in one file)
 *
 * Compile:
 *   gcc -Wall -Wextra -O2 cm_headquarters_aggregation.c -lpthread -o cm_headquarters_aggregation
 *
 * Run:
 *   ./cm_headquarters_aggregation
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>

/* ================== CONFIGURATION ================== */

#define NUM_DISTRICTS          4   /* Number of district threads */
#define UPDATES_PER_DISTRICT   10  /* Updates each district will send */

/* ================== DATA STRUCTURES ================== */

/* Structure describing a single district's data update */
typedef struct {
    int district_id;          /* District identifier */
    int population;           /* Current population estimate */
    int complaints;           /* Number of complaints */
    double rainfall_mm;       /* Rainfall in mm */
    double budget_spent_pct;  /* Budget spent in percentage */
    time_t timestamp;         /* Time of update */
} DistrictUpdate;

/* Shared aggregated data at CM Headquarters */
typedef struct {
    int total_population;
    int total_complaints;
    double total_rainfall;
    double avg_budget_spent_pct;
    int total_updates;
} AggregatedData;

/* Thread arguments for each district */
typedef struct {
    int district_id;
} DistrictThreadArgs;

/* ================== GLOBAL SHARED STATE ================== */

AggregatedData g_aggregated = {
    .total_population = 0,
    .total_complaints = 0,
    .total_rainfall = 0.0,
    .avg_budget_spent_pct = 0.0,
    .total_updates = 0
};

pthread_mutex_t g_agg_mutex = PTHREAD_MUTEX_INITIALIZER;

/* ================== UTILITY FUNCTIONS ================== */

/* Generate a random integer in [min, max] */
static int rand_int(int min, int max) {
    return min + rand() % (max - min + 1);
}

/* Generate a random double in [min, max] */
static double rand_double(double min, double max) {
    double scale = rand() / (double)RAND_MAX;
    return min + scale * (max - min);
}

/* ================== AGGREGATOR FUNCTIONS ================== */

/* Update aggregated data with a new district update (thread-safe) */
static void update_aggregated_data(const DistrictUpdate *update) {
    pthread_mutex_lock(&g_agg_mutex);

    g_aggregated.total_population   += update->population;
    g_aggregated.total_complaints   += update->complaints;
    g_aggregated.total_rainfall     += update->rainfall_mm;

    /* Recompute running average of budget spent % */
    double prev_sum = g_aggregated.avg_budget_spent_pct * g_aggregated.total_updates;
    g_aggregated.total_updates += 1;
    double new_sum = prev_sum + update->budget_spent_pct;
    g_aggregated.avg_budget_spent_pct = new_sum / g_aggregated.total_updates;

    pthread_mutex_unlock(&g_agg_mutex);
}

/* Print a snapshot of the aggregated data (thread-safe) */
static void print_aggregated_snapshot(void) {
    pthread_mutex_lock(&g_agg_mutex);

    printf("\n================ CM HQ Aggregated Snapshot ================\n");
    printf("Total updates received : %d\n", g_aggregated.total_updates);
    printf("Total population        : %d\n", g_aggregated.total_population);
    printf("Total complaints        : %d\n", g_aggregated.total_complaints);
    printf("Total rainfall (mm)     : %.2f\n", g_aggregated.total_rainfall);
    printf("Avg. budget spent (%%)   : %.2f\n", g_aggregated.avg_budget_spent_pct);
    printf("===========================================================\n");

    pthread_mutex_unlock(&g_agg_mutex);
}

/* ================== DISTRICT THREAD FUNCTION ================== */

void *district_thread_func(void *arg) {
    DistrictThreadArgs *dargs = (DistrictThreadArgs *)arg;
    int id = dargs->district_id;

    for (int i = 0; i < UPDATES_PER_DISTRICT; i++) {
        DistrictUpdate update;
        update.district_id       = id;
        update.population        = rand_int(50000, 500000);
        update.complaints        = rand_int(0, 200);
        update.rainfall_mm       = rand_double(0.0, 50.0);
        update.budget_spent_pct  = rand_double(10.0, 100.0);
        update.timestamp         = time(NULL);

        /* Print update from district (simulating real-time data generation) */
        printf("[District %d] Update %d:\n", id, i + 1);
        printf("  Population       : %d\n", update.population);
        printf("  Complaints       : %d\n", update.complaints);
        printf("  Rainfall (mm)    : %.2f\n", update.rainfall_mm);
        printf("  Budget spent (%%) : %.2f\n", update.budget_spent_pct);
        printf("  Timestamp        : %s", ctime(&update.timestamp));

        /* Send update to CM Headquarters (aggregate) */
        update_aggregated_data(&update);

        /* Simulate delay between updates */
        sleep(rand_int(1, 3));
    }

    printf("[District %d] Completed sending all updates.\n", id);
    return NULL;
}

/* ================== MAIN FUNCTION ================== */

int main(void) {
    printf("=============================================\n");
    printf(" CM Headquarters: Real-Time District Data Aggregation\n");
    printf(" Using Multithreading (pthreads)\n");
    printf("=============================================\n\n");

    /* Seed random number generator */
    srand((unsigned int)time(NULL));

    pthread_t threads[NUM_DISTRICTS];
    DistrictThreadArgs args[NUM_DISTRICTS];

    /* Create district threads */
    for (int i = 0; i < NUM_DISTRICTS; i++) {
        args[i].district_id = i + 1;
        if (pthread_create(&threads[i], NULL, district_thread_func, &args[i]) != 0) {
            perror("Failed to create district thread");
            return 1;
        }
    }

    /* Main thread monitors and prints snapshots periodically */
    int snapshot_count = 0;
    while (snapshot_count < 5) {
        sleep(2); /* every 2 seconds */
        print_aggregated_snapshot();
        snapshot_count++;
    }

    /* Wait for all district threads to finish */
    for (int i = 0; i < NUM_DISTRICTS; i++) {
        pthread_join(threads[i], NULL);
    }

    /* Final snapshot after all updates */
    printf("\nAll district threads completed.\n");
    print_aggregated_snapshot();

    /* Destroy mutex */
    pthread_mutex_destroy(&g_agg_mutex);

    printf("\nExiting CM Headquarters Aggregation System.\n");
    return 0;
}