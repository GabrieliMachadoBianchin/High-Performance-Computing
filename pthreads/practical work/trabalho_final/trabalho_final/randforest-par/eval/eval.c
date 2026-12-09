#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "eval.h"
#include "../utils/log.h"

void hyperparameter_search(double **data, struct dim *csv_dim)
{
    // Init the options for number of trees to: 10, 100, 1000.
    size_t n = 3;

    size_t *estimators = malloc(sizeof(size_t) * n);
    estimators[0] = 10;
    estimators[1] = 50;
    estimators[2] = 100;

    // Init the options for the max depth for a tree to: 3, 7, 10.
    size_t *max_depths = malloc(sizeof(size_t) * n);
    max_depths[0] = 3;
    max_depths[1] = 7;
    max_depths[2] = 10;

    // Defaults based on SKLearn's defaults / hand picked in order to compare performance
    // with the same parameters.
    size_t max_features = 3;
    size_t min_samples_leaf = 2;

    // Number of folds for cross validation.
    size_t k_folds = 5;

    // Best params computed from running the hyperparameter search.
    size_t best_n_estimators = -1;
    double best_accuracy = -1;

    for (size_t i = 0; i < n; ++i)
    {
        size_t n_estimators = estimators[i]; /* Number of trees in the forest. */

        for (size_t j = 0; j < n; ++j)
        {
            size_t max_depth = max_depths[j];

            RandomForestParameters params = {
                .n_estimators = n_estimators,
                .max_depth = max_depth,
                .min_samples_leaf = min_samples_leaf,
                .max_features = max_features
            };

            log_if_level(0, "[hyperparameter search] testing params:\n  n_estimators: %ld\n  max_depth: %ld\n  min_samples_leaf: %ld\n  max_features: %ld\n",
                   params.n_estimators,
                   params.max_depth,
                   params.min_samples_leaf,
                   params.max_features);




            double cv_accuracy = cross_validate(data,
                                                &params,
                                                csv_dim,
                                                k_folds);

            log_if_level(0, "[hyperparameter search] cross validation accuracy: %f%% (%ld%%)\n",
                       (cv_accuracy * 100),
                       (long)(cv_accuracy * 100));

            // Update best accuracy and best parameters found so far from the hyperparameter search.
            if (cv_accuracy > best_accuracy)
            {
                best_accuracy = cv_accuracy;
                best_n_estimators = n_estimators;
            }
        }
    }

    // Free auxillary buffers.
    free(estimators);
    free(max_depths);

    printf("[hyperparameter search] run complete\n  best_accuracy: %f\n  best_n_estimators (trees): %ld\n",
           best_accuracy, best_n_estimators);
}

double eval_model(const DecisionTreeNode **random_forest,
                  double **data,
                  const RandomForestParameters *params,
                  const struct dim *csv_dim,
                  const ModelContext *ctx)
{
    // Keeping track of how many predictions have been correct. Accuracy can be
    // computed with 'num_correct' / 'rowsPerFold' (or how many predictions we make).
    long num_correct = 0;

    // Since we are evaluating the model on a single fold (to control overfitting), we start
    // iterating the rows for which we are getting predictions at an offset that can be computed
    // as 'testingFoldIdx * rowsPerFold' and make predictions for 'rowsPerFold' number of rows
    size_t row_id_offset = ctx->testingFoldIdx * ctx->rowsPerFold;
    for (size_t row_id = row_id_offset; row_id < row_id_offset + ctx->rowsPerFold; ++row_id)
    {
        int prediction = predict_model(&random_forest,
                                       params->n_estimators,
                                       data[row_id]);
        int ground_truth = (int)data[row_id][csv_dim->cols - 1];

        log_if_level(1, "majority vote:  %ld |  ground truth: %d\n",
                prediction, ground_truth);

        // if (log_level > 1)
        //     printf("majority vote: %d | %d ground truth\n", prediction, ground_truth);

        if (prediction == ground_truth)
            ++num_correct;
    }
    return (double)num_correct / (double)ctx->rowsPerFold;
}

int num_threads = 1;

/*
Dados partilhados por todas as threads de cross_validate. Cada thread só escreve em
'forests[fold][tree]' (posições distintas), por isso não são precisos locks.
*/
typedef struct
{
    double ***train_data;                 // train_data[fold]: linhas de treino da fold
    const DecisionTreeNode ***forests;    // forests[fold][tree]: árvores treinadas
    unsigned int *seeds;                  // uma semente por tarefa (fold, tree)
    const RandomForestParameters *params;
    size_t k_folds;
    size_t rows, cols, rowsPerFold;
    int nthreads;
} CVShared;

typedef struct
{
    CVShared *sh;
    int id;
} WorkerArg;

/*
Cada tarefa t = fold * n_estimators + tree treina UMA árvore de UMA fold.
A thread 'id' executa as tarefas id, id + nthreads, id + 2*nthreads, ... (cíclico).
*/
static void *worker(void *arg)
{
    WorkerArg *wa = (WorkerArg *)arg;
    CVShared *sh = wa->sh;
    size_t n_est = sh->params->n_estimators;
    size_t total = sh->k_folds * n_est;

    for (size_t t = (size_t)wa->id; t < total; t += (size_t)sh->nthreads)
    {
        size_t fold = t / n_est;
        size_t tree = t % n_est;

        const ModelContext ctx = {.testingFoldIdx = fold, .rowsPerFold = sh->rowsPerFold};
        struct dim train_dim = {sh->rows - sh->rowsPerFold, sh->cols};
        long nodeId = 0; // local à tarefa (antes era partilhado entre as árvores)

        set_rng_seed(sh->seeds[t]);
        sh->forests[fold][tree] = train_model_tree(sh->train_data[fold],
                                                   sh->params,
                                                   &train_dim,
                                                   &nodeId,
                                                   &ctx);
    }
    return NULL;
}

double cross_validate(double **data,
                      const RandomForestParameters *params,
                      const struct dim *csv_dim,
                      const size_t k_folds)
{
    size_t rows = csv_dim->rows;
    size_t cols = csv_dim->cols;
    size_t rowsPerFold = rows / k_folds;
    size_t train_rows = rows - rowsPerFold;
    size_t n_est = params->n_estimators;
    size_t total = k_folds * n_est;

    // 1) Preparação (serial): dados de treino de cada fold, arrays de árvores e sementes.
    double ***train_data = malloc(k_folds * sizeof(double **));
    const DecisionTreeNode ***forests = malloc(k_folds * sizeof(DecisionTreeNode **));
    unsigned int *seeds = malloc(total * sizeof(unsigned int));

    for (size_t foldIdx = 0; foldIdx < k_folds; ++foldIdx)
    {
        train_data[foldIdx] = malloc(train_rows * sizeof(double *));
        forests[foldIdx] = malloc(n_est * sizeof(DecisionTreeNode *));

        size_t test_start = foldIdx * rowsPerFold;
        size_t test_end = test_start + rowsPerFold;
        size_t train_idx = 0;
        for (size_t i = 0; i < rows; ++i)
            if (i < test_start || i >= test_end)
                train_data[foldIdx][train_idx++] = data[i];
    }
    // Sementes sorteadas aqui, na thread principal: o resultado não depende do nº de threads.
    for (size_t t = 0; t < total; ++t)
        seeds[t] = (unsigned int)rand();

    // 2) Treino (paralelo): k_folds * n_estimators árvores independentes.
    int nthreads = num_threads;
    if (nthreads < 1)
        nthreads = 1;
    if ((size_t)nthreads > total)
        nthreads = (int)total;

    CVShared sh = {train_data, forests, seeds, params, k_folds, rows, cols, rowsPerFold, nthreads};
    pthread_t *threads = malloc(nthreads * sizeof(pthread_t));
    WorkerArg *args = malloc(nthreads * sizeof(WorkerArg));

    for (int i = 0; i < nthreads; ++i)
    {
        args[i] = (WorkerArg){&sh, i};
        pthread_create(&threads[i], NULL, worker, &args[i]);
    }
    for (int i = 0; i < nthreads; ++i)
        pthread_join(threads[i], NULL);

    // 3) Avaliação (serial, é barata): precisa de todas as árvores da fold.
    double sumAccuracy = 0;
    for (size_t foldIdx = 0; foldIdx < k_folds; ++foldIdx)
    {
        const ModelContext ctx = {.testingFoldIdx = foldIdx, .rowsPerFold = rowsPerFold};
        sumAccuracy += eval_model(forests[foldIdx], data, params, csv_dim, &ctx);
        free_random_forest(&forests[foldIdx], n_est);
        free(train_data[foldIdx]);
    }

    free(threads);
    free(args);
    free(seeds);
    free(forests);
    free(train_data);
    return sumAccuracy / k_folds;
}
