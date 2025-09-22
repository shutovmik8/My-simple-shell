#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <ctype.h>

const int MAX_LEN = 256;
const int MAX_ARGS = 10;

int split_string(const char *input, char *part1, char *part2) {
    const char *pipe_pos = strchr(input, '|');
    if (pipe_pos != NULL) {
        size_t len_part1 = pipe_pos - input;
        strncpy(part1, input, len_part1 - 1);
        part1[len_part1 - 1] = '\0'; 
        strcpy(part2, pipe_pos + 2);
        return 1;
    } 
    else {
        return 0;
    }
}

void parse_command(char *command, char **args) {
	int i = 0;
	char *p = command;
	while (*p) {
		while (*p && isspace(*p)) p++;
		if (!*p) break;
		if (*p == '\"' || *p == '\'') {
			char quote = *p;
			p++;
			args[i++] = p;
			while (*p && *p != quote) p++;
			if (*p) { *p = '\0'; p++; }
		} else {
			args[i++] = p;
			while (*p && !isspace(*p)) p++;
			if (*p) { *p = '\0'; p++; }
		}
		if (i >= MAX_ARGS - 1) break;
	}
	args[i] = NULL;
}

int main() {
	char command[MAX_LEN];
	char** words;
	words = (char**)malloc(10 * sizeof(char*));
	for (int i = 0; i < 10; ++i) {
		words[i] = (char*)malloc(20);
	}
	while (1) {
		char command[MAX_LEN];
		printf("my_shell> "); // Display shell prompt
		fgets(command, MAX_LEN, stdin); // Read user input 3
		parse_command(command, words);
		command[strcspn(command, "\n")] = 0; // Remove newline character from input
		printf("%s|\n", command); // Display shell prompt
		if (strcmp(command, "exit") == 0) break; // Exit the shell
		char before_pipe[MAX_LEN];
		char after_pipe[MAX_LEN];
		int contain_pipe = split_string(command, before_pipe, after_pipe);
		if (contain_pipe == 0) {
			if (fork() == 0) {
				execvp(command, words);
			}
			else {
				wait(NULL);
				continue;
			}
		}
		int pipefd[2];
		pipe(pipefd);
		if (fork() != 0) {
			if (fork() == 0) {
				dup2(pipefd[0], 0); // 0 ввод с консоли, 1 вывод  //fildes[0] and fildes[1], read and write // 1 заменяется на pipefd[1]
				execlp(after_pipe, after_pipe, NULL);
			}
			else {
				wait(NULL);
				close(pipefd[0]);
				close(pipefd[1]);
				continue;
			}
		}
		else {
			dup2(pipefd[1], 1);
			execlp(before_pipe, before_pipe, NULL);
		}
	}
	return 0;
}