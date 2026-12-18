#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <math.h>
#include <string.h>
#include <time.h>

typedef struct {
    const double *min_in; // читаем
    const double *max_in;
    double *max;
    double *min; // записываем
    size_t rows;
    size_t cols;
    size_t begin;
    size_t end;
} FilterJob;

int fill_matrix(double *matrix, int rows, int cols) {
    char *line = NULL;
    size_t capacity = 0; // вместимость буфера в байтах
 
    for (int i = 0; i < rows; ++i) {
        if (getline(&line, &capacity, stdin) < 0) {
            return 1;
        }

        char *p = line;
        for (int j = 0; j < cols; ++j) {
            char *end;
            double value = strtod(p, &end);
            p = end;
            matrix[(size_t)i * cols + j] = value;
        }
    }
    free(line);
    return 0;
}

void show_matrix(const double *matrix, int rows, int cols) {
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            printf("%g ", matrix[(size_t)i * cols + j]);
        }
        printf("\n");
    }
}



static void *filter(void *arg)
{
    const FilterJob *job = arg;

    for (size_t pos = job->begin; pos < job->end; ++pos) {
        // pos - центр окна
        size_t row = pos / job->cols; // центр окна по у
        size_t col = pos % job->cols; // центр окна по х

        // границы матрицы
        size_t top = row;
        size_t bottom = row;
        size_t left = col;
        size_t right = col;

        if (row > 0) {
            top = row - 1;
        }
        if (row + 1 < job->rows) {
            bottom = row + 1;
        }
        if (col > 0) {
            left = col - 1;
        }
        if (col + 1 < job->cols) {
            right = col + 1;
        }

        
        double minimum = job->min_in[pos];
        double maximum = job->max_in[pos];

        for (size_t i = top; i <= bottom; i++) {  // идем по окну
            for (size_t j = left; j <= right; j++) {
                size_t index = i * job->cols + j; 
                double low = job->min_in[index];
                double high = job->max_in[index];

                if (low < minimum)
                    minimum = low;
                if (high > maximum)
                    maximum = high;
            }
        }

        job->min[pos] = minimum;
        job->max[pos] = maximum;
    }

    return NULL;
}

int main(int argc, char **argv)
{
    int run_inline = argc == 3 &&
                     (strcmp(argv[2], "--a") == 0 || strcmp(argv[2], "-aa") == 0);
    if (!run_inline && (argc != 4 || strcmp(argv[2], "-t") != 0)) {
        fprintf(stderr, "Usage: %s K (--a | -aa | -t THREADS)\n", argv[0]);
        return EXIT_FAILURE;
    }

    // argv[1] задаёт число проходов, в режиме -t число потоков берём из argv[3]
    size_t passes = strtoul(argv[1], NULL, 10); 
    size_t workers = 0;
    if (!run_inline)
        workers = strtoul(argv[3], NULL, 10);

    // Первая строка входа содержит количество строк и столбцов
    char line[256] = "";
    int rows = 0;
    int cols = 0;
    if (fgets(line, sizeof line, stdin) == NULL)
        return EXIT_FAILURE;
    sscanf(line, "%d %d", &rows, &cols);  // sscanf читает из строки в памяти, а scanf читает из stdin

    // Одному потоку нужна хотя бы одна выходная ячейка
    size_t size = (size_t)rows * cols; 
    if (workers > size)
        workers = size;

    double *matrix = malloc(size * sizeof(double));

    // Буферы 0 и 1 по очереди хранят результат прохода
    double *min[2];
    min[0] = malloc(size * sizeof(double));
    min[1] = malloc(size * sizeof(double));

    double *max[2];
    max[0] = malloc(size * sizeof(double));
    max[1] = malloc(size * sizeof(double));

    // В режиме --a оставляем один неиспользуемый элемент, чтобы длина была положительной
    size_t t = workers;
    if (t == 0)
        t = 1;

    FilterJob jobs[t];
    pthread_t ids[t];
    if (fill_matrix(matrix, rows, cols) != 0){
        return EXIT_FAILURE;
    }
        


    // Замеряем все проходы после чтения матрицы и до вывода результатов
    struct timespec start, finish;
    clock_gettime(CLOCK_MONOTONIC, &start);

    size_t curr = 0;
    size_t prev = 0;
    for (size_t pass = 0; pass < passes; pass++) {
        // Первый проход пишет в буфер 0 Дальше прошлый выход становится входом
        if (pass > 0) {
            prev = curr;
            if (curr == 0) {
                curr = 1;
            } else {
                curr = 0;
            }
            
        }
        FilterJob job = {
            .min_in = pass == 0 ? matrix : min[prev],
            .max_in = pass == 0 ? matrix : max[prev],
            .min = min[curr],
            .max = max[curr],
            .rows = (size_t)rows,
            .cols = (size_t)cols,
            .begin = 0,
            .end = size
        };

        // В режиме --a главный поток сам считает все ячейки
        if (run_inline) {
            filter(&job);
            continue;
        }

        // Первые ost потоков получают по одной дополнительной ячейке
        size_t block = size / workers; // ячейки каждому потоку
        size_t ost = size % workers; // осталось клеток вне окна
        size_t begin = 0;
        size_t created = 0;
        for (; created < workers; created++) {
            size_t end = begin + block + (created < ost);
            jobs[created] = job;
            jobs[created].begin = begin;
            jobs[created].end = end;                                                                                                                                                                                                                                                                                                                                                                                    

            int error = pthread_create(&ids[created], NULL, filter, &jobs[created]);
            if (error != 0) {
                fprintf(stderr, "pthread_create %s\n", strerror(error));
                break;
            }
            begin = end;
        }

        // Следующий проход читает результат только после завершения всех потоков
        for (size_t i = 0; i < created; ++i) {
            int error = pthread_join(ids[i], NULL);
            if (error != 0) {
                fprintf(stderr, "pthread_join %s\n", strerror(error));
                return EXIT_FAILURE;
            }
        }

        if (created != workers)  // если create случайно не создал нужное количество 
            return EXIT_FAILURE;
    }

    clock_gettime(CLOCK_MONOTONIC, &finish);
    double elapsed = (finish.tv_sec - start.tv_sec) * 1000.0 +
                     (finish.tv_nsec - start.tv_nsec) / 1000000.0;
    if (run_inline) {
        fprintf(stderr, "Последовательный режим | Время обработки %.6f мс\n", elapsed);
    } else {
        fprintf(stderr, "Рабочих потоков %zu | Время обработки %.6f мс\n",
                workers, elapsed);
    }

    printf("Эрозия: \n");
    show_matrix(min[curr], rows, cols);
    printf("Наращивание: \n");
    show_matrix(max[curr], rows, cols);
    return EXIT_SUCCESS;
}
