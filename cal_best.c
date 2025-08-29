#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

#define NUM_CHILDREN 3
#define BUFFER_SIZE 20

typedef struct {
    int num1;
    int num2;
    char op;
} message_t;

int pipes_to_child[NUM_CHILDREN][2];
int pipes_to_parent[NUM_CHILDREN][2];

void setup_child(int index);
void parent_process(pid_t child_pids[]);

int main(void) {
    pid_t child_pids[NUM_CHILDREN];

    for (int i = 0; i < NUM_CHILDREN; ++i) {
        if (pipe(pipes_to_child[i]) == -1 || pipe(pipes_to_parent[i]) == -1) {
            perror("pipe");
            return EXIT_FAILURE;
        }
    }

    for (int i = 0; i < NUM_CHILDREN; ++i) {
        pid_t pid = fork();
        if (pid == -1) {
            perror("fork");
            return EXIT_FAILURE;
        } else if (pid == 0) {
            setup_child(i);
            _exit(0);
        } else {
            child_pids[i] = pid;
        }
    }

    parent_process(child_pids);

    for (int i = 0; i < NUM_CHILDREN; ++i) {
        wait(NULL);
    }

    return 0;
}

void setup_child(int index) {
    for (int i = 0; i < NUM_CHILDREN; ++i) {
        close(pipes_to_child[i][1]);
        close(pipes_to_parent[i][0]);
        if (i != index) {
            close(pipes_to_child[i][0]);
            close(pipes_to_parent[i][1]);
        }
    }

    message_t msg;
    while (read(pipes_to_child[index][0], &msg, sizeof(msg)) == sizeof(msg)) {
        int result;
        switch (msg.op) {
            case '+': result = msg.num1 + msg.num2; break;
            case '-': result = msg.num1 - msg.num2; break;
            case '*': result = msg.num1 * msg.num2; break;
            default: continue;
        }
        write(pipes_to_parent[index][1], &result, sizeof(result));
    }
}

void parent_process(pid_t child_pids[]) {
    for (int i = 0; i < NUM_CHILDREN; ++i) {
        close(pipes_to_child[i][0]);
        close(pipes_to_parent[i][1]);
    }

    const char ops[NUM_CHILDREN] = {'+', '-', '*'};
    char input[BUFFER_SIZE];
    int num1, num2;
    char op;

    while (1) {
        printf("Enter two integers and an operation (+, -, *) or 'q' to quit: ");
        if (!fgets(input, BUFFER_SIZE, stdin) || input[0] == 'q') {
            break;
        }
        if (sscanf(input, "%d %d %c", &num1, &num2, &op) != 3) {
            printf("Invalid input. Please try again.\n");
            continue;
        }

        int index = -1;
        for (int i = 0; i < NUM_CHILDREN; ++i) {
            if (op == ops[i]) {
                index = i;
                break;
            }
        }
        if (index == -1) {
            printf("Invalid operation. Please use +, -, or *.\n");
            continue;
        }

        message_t msg = {num1, num2, op};
        write(pipes_to_child[index][1], &msg, sizeof(msg));

        int result;
        read(pipes_to_parent[index][0], &result, sizeof(result));
        printf("The child process with PID: %d will provide the result.\n", child_pids[index]);
        printf("Result: %d\n\n", result);
    }

    for (int i = 0; i < NUM_CHILDREN; ++i) {
        close(pipes_to_child[i][1]);
        close(pipes_to_parent[i][0]);
    }
}
