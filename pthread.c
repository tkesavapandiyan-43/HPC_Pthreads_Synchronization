#include <stdio.h>
#include <string.h>
#include <pthread.h>

#define N 3

// Global variables
int i, c = 0;
char *buf[N] = {"K", "E", "S"};
char result_buf[N][20];
char *dict[] = {"K", "A", "R"};

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

void *spell_check(void *arg) {
    int index;

    // Safely get the current index
    pthread_mutex_lock(&mutex);
    index = c;
    c++;
    pthread_mutex_unlock(&mutex);

    int match = 0;
    // Check against dictionary
    for (int j = 0; j < N; j++) {
        if (strcmp(buf[index], dict[j]) == 0) {
            match = 1;
            break;
        }
    }

    pthread_mutex_lock(&mutex);
    if (match) {
        sprintf(result_buf[index], "Match: %s", buf[index]);
    } else {
        sprintf(result_buf[index], "Mismatch: %s", buf[index]);
    }

    // Signal the server that one more word is done
    pthread_cond_signal(&cond);
    pthread_mutex_unlock(&mutex);

    return NULL;
}

void *server(void *arg) {
    pthread_mutex_lock(&mutex);

    // Wait until all N words are processed
    // We check 'c' to ensure all threads have finished their work
    while (c < N) {
        pthread_cond_wait(&cond, &mutex);
    }

    printf("\nSpell check result:\n");
    for (i = 0; i < N; i++) {
        printf("%s\n", result_buf[i]);
    }

    pthread_mutex_unlock(&mutex);
    return NULL;
}

int main() {
    pthread_t client_threads[N];
    pthread_t server_thread;

    // Create server thread
    pthread_create(&server_thread, NULL, server, NULL);

    // Create spell check (client) threads
    for (int k = 0; k < N; k++) {
        pthread_create(&client_threads[k], NULL, spell_check, NULL);
    }

    // Wait for all threads to finish
    for (int k = 0; k < N; k++) {
        pthread_join(client_threads[k], NULL);
    }
    pthread_join(server_thread, NULL);

    return 0;
}
