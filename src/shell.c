#define _POSIX_C_SOURCE 200809L
#include "msgs.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

char *history[10];
int count = 0;

void history_tracker(char *input) {
  if (count < 10) {
    history[count] = malloc(strlen(input) + 1);
    strcpy(history[count], input);
  } else {
    free(history[0]);
    for (int i = 0; i < 9; i++) {
      history[i] = history[i + 1];
    }
    history[9] = malloc(strlen(input) + 1);
    strcpy(history[9], input);
  }
  count++;
}

void history_printer() {
  char buffer0[1024];
  if (count > 10) {
    for (int i = count, j = 9; i > (count - 10); i--, j--) {
      int size =
          snprintf(buffer0, sizeof(buffer0), "%d\t%s", i - 1, history[j]);
      write(STDOUT_FILENO, buffer0, size);
    }
  } else {
    for (int i = count; i > 0; i--) {
      int size =
          snprintf(buffer0, sizeof(buffer0), "%d\t%s", i - 1, history[i - 1]);
      write(STDOUT_FILENO, buffer0, size);
    }
  }
}

void free_history() {
  int capacity = count < 10 ? count : 10;
  for (int i = 0; i < capacity; i++) {
    free(history[i]);
  }
}

char str1[] = "shell: unable to get current directory\n";
char buffer[1024];

void signal_helper(int sigint) {
  // signal handler display the help information (same as the help command)
  write(STDOUT_FILENO, FORMAT_MSG("help", HELP_HELP_MSG),
        strlen(FORMAT_MSG("help", HELP_HELP_MSG)));
  write(STDOUT_FILENO, FORMAT_MSG("exit", EXIT_HELP_MSG),
        strlen(FORMAT_MSG("exit", EXIT_HELP_MSG)));
  write(STDOUT_FILENO, FORMAT_MSG("pwd", PWD_HELP_MSG),
        strlen(FORMAT_MSG("pwd", PWD_HELP_MSG)));
  write(STDOUT_FILENO, FORMAT_MSG("cd", CD_HELP_MSG),
        strlen(FORMAT_MSG("cd", CD_HELP_MSG)));
  write(STDOUT_FILENO, FORMAT_MSG("history", HISTORY_HELP_MSG),
        strlen(FORMAT_MSG("history", HISTORY_HELP_MSG)));

  // re-display the command-prompt before returning
  /* if (getcwd(buffer, sizeof(buffer)) == NULL) {
     write(STDERR_FILENO, str1, strlen(str1));
   } else {
     write(STDOUT_FILENO, buffer, strlen(buffer));
     write(STDOUT_FILENO, "$", 1);
   } */
}

int main() {
  signal(SIGINT, signal_helper);
  char input[1024];
  char prev_path[1024];

  while (1) {
    if (getcwd(buffer, sizeof(buffer)) == NULL) {
      write(STDERR_FILENO, str1, strlen(str1));
      continue;
    } else {
      if (strcmp(buffer, prev_path) != 0) {
        strcpy(prev_path, buffer);
      }
      write(STDOUT_FILENO, buffer, strlen(buffer));
      write(STDOUT_FILENO, "$ ", 2);
    }

    ssize_t read_input = read(STDIN_FILENO, input, sizeof(input) - 1);
    if (read_input < 0) {
      if (errno == EINTR) {
        printf("fgets: EINTR error");
        continue;
      }
      char str2[] = "shell: unable to read command\n";
      write(STDERR_FILENO, str2, strlen(str2));
      continue;
    }
    input[read_input] = '\0';
    char input_cmd[1024];
    strcpy(input_cmd, input);

    char *token = NULL;
    char *saveptr = NULL;
    char *arr[1024];
    int pos = 0;
    int check_token = 0; // 0 = last char is not &, 1 = last char is &

    while ((token = strtok_r(pos == 0 ? input : NULL, " ", &saveptr))) {
      token[strcspn(token, "\r\n")] = 0;
      // printf("Token: '%s'\n", token);
      arr[pos] = token;
      pos++;
    }
    arr[pos] = NULL;

    if (pos == 1 && strncmp(arr[0], "!", 1) == 0) {
      char cmd[100];
      strncpy(cmd, arr[0] + 1, strlen(arr[0]) - 1);
      cmd[strlen(arr[0])] = '\0';

      char *endptr;
      int history_cmd_num = strtol(cmd, &endptr, 10);

      if (strcmp(arr[0], "!!") == 0) {

        // no history
        if (count == 0) {
          write(STDERR_FILENO, FORMAT_MSG("history", HISTORY_NO_LAST_MSG),
                strlen(FORMAT_MSG("history", HISTORY_NO_LAST_MSG)));
          continue;
        }
        history_cmd_num = count - 1;
      } else if (endptr == cmd || *endptr != '\0' || history_cmd_num < 0 ||
                 history_cmd_num > count || history_cmd_num < count - 10) {
        write(STDERR_FILENO, FORMAT_MSG("history", HISTORY_INVALID_MSG),
              strlen(FORMAT_MSG("history", HISTORY_INVALID_MSG)));
        continue;
      }

      strcpy(input_cmd, history[count < 10 ? history_cmd_num
                                           : 10 - (count - history_cmd_num)]);
      write(STDOUT_FILENO, input_cmd, strlen(input_cmd));

      pos = 0;
      saveptr = NULL;
      char history_cmd[1024];
      strcpy(history_cmd, input_cmd);

      while ((token = strtok_r(pos == 0 ? history_cmd : NULL, " ", &saveptr))) {
        token[strcspn(token, "\r\n")] = 0;
        arr[pos] = token;
        pos++;
      }
      arr[pos] = NULL;
    }

    history_tracker(input_cmd);

    if (pos > 0 && strcmp(arr[pos - 1], "&") == 0) {
      arr[pos - 1] = NULL;
      pos--;
      check_token = 1;
    }

    if (strcmp(arr[0], "exit") == 0) {
      if (pos > 1) {
        write(STDERR_FILENO, FORMAT_MSG("exit", TMA_MSG),
              strlen(FORMAT_MSG("exit", TMA_MSG)));
        continue;
      }
      free_history();
      exit(0);
    } else if (strcmp(arr[0], "history") == 0) {
      history_printer();
      continue;
    } else if (strcmp(arr[0], "pwd") == 0) {
      if (pos > 1) {
        write(STDERR_FILENO, FORMAT_MSG("pwd", TMA_MSG),
              strlen(FORMAT_MSG("pwd", TMA_MSG)));
        continue;
      }
      if (getcwd(buffer, sizeof(buffer)) == NULL) {
        write(STDERR_FILENO, FORMAT_MSG("shell", GETCWD_ERROR_MSG),
              strlen(FORMAT_MSG("shell", GETCWD_ERROR_MSG)));
        continue;
      } else {
        write(STDOUT_FILENO, buffer, strlen(buffer));
        write(STDOUT_FILENO, "\n", 1);
      }
    } else if (strcmp(arr[0], "cd") == 0) {
      char buffer1[1024];
      if (pos > 2) {
        printf("cd: too many arguments");
        continue;
      } else if (pos > 1 && strncmp(arr[1], "~", 1) == 0) {
        strcpy(buffer1, getenv("HOME"));
        if (strlen(arr[1]) > 1) {
          strcat(buffer1, arr[1] + 1);
        }
        chdir(buffer1);
      } else if (pos > 1 && strcmp(arr[1], "-") == 0) {
        chdir(prev_path);
      } else if (chdir(pos == 1 ? getenv("HOME") : arr[1]) != 0) {
        write(STDERR_FILENO, FORMAT_MSG("cd", CHDIR_ERROR_MSG),
              strlen(FORMAT_MSG("cd", CHDIR_ERROR_MSG)));
      }
    } else if (strcmp(arr[0], "help") == 0) {
      if (pos > 2) {
        write(STDOUT_FILENO, FORMAT_MSG("help", TMA_MSG),
              strlen(FORMAT_MSG("help", TMA_MSG)));
      } else if (pos == 1) {
        write(STDOUT_FILENO, FORMAT_MSG("exit", EXIT_HELP_MSG),
              strlen(FORMAT_MSG("exit", EXIT_HELP_MSG)));
        write(STDOUT_FILENO, FORMAT_MSG("pwd", PWD_HELP_MSG),
              strlen(FORMAT_MSG("pwd", PWD_HELP_MSG)));
        write(STDOUT_FILENO, FORMAT_MSG("cd", CD_HELP_MSG),
              strlen(FORMAT_MSG("cd", CD_HELP_MSG)));
        write(STDOUT_FILENO, FORMAT_MSG("help", HELP_HELP_MSG),
              strlen(FORMAT_MSG("help", HELP_HELP_MSG)));
        write(STDOUT_FILENO, FORMAT_MSG("history", HISTORY_HELP_MSG),
              strlen(FORMAT_MSG("history", HISTORY_HELP_MSG)));
      } else if (strcmp(arr[1], "exit") == 0) {
        write(STDOUT_FILENO, FORMAT_MSG("exit", EXIT_HELP_MSG),
              strlen(FORMAT_MSG("exit", EXIT_HELP_MSG)));
      } else if (strcmp(arr[1], "pwd") == 0) {
        write(STDOUT_FILENO, FORMAT_MSG("pwd", PWD_HELP_MSG),
              strlen(FORMAT_MSG("pwd", PWD_HELP_MSG)));
      } else if (strcmp(arr[1], "cd") == 0) {
        write(STDOUT_FILENO, FORMAT_MSG("cd", CD_HELP_MSG),
              strlen(FORMAT_MSG("cd", CD_HELP_MSG)));
      } else if (strcmp(arr[1], "help") == 0) {
        write(STDOUT_FILENO, FORMAT_MSG("help", HELP_HELP_MSG),
              strlen(FORMAT_MSG("help", HELP_HELP_MSG)));
      } else if (strcmp(arr[1], "history") == 0) {
        write(STDOUT_FILENO, FORMAT_MSG("history", HISTORY_HELP_MSG),
              strlen(FORMAT_MSG("history", HISTORY_HELP_MSG)));
      } else {
        write(STDOUT_FILENO, arr[1], strlen(arr[1]));
        write(STDOUT_FILENO, ": ", 2);
        write(STDOUT_FILENO, EXTERN_HELP_MSG, strlen(EXTERN_HELP_MSG));
        write(STDOUT_FILENO, "\n", 1);
      }
      continue;
    } else {
      pid_t pid = fork();
      if (pid == -1) {
        write(STDERR_FILENO, FORMAT_MSG("shell", FORK_ERROR_MSG),
              strlen(FORMAT_MSG("shell", FORK_ERROR_MSG)));
        continue;
      } else if (pid == 0) {
        // Child: Exec
        int cmd = execvp(arr[0], arr);
        if (cmd == -1) {
          write(STDERR_FILENO, FORMAT_MSG("shell", EXEC_ERROR_MSG),
                strlen(FORMAT_MSG("shell", EXEC_ERROR_MSG)));
          exit(EXIT_FAILURE);
        }
      } else {
        // Parent: Wait
        if (check_token == 0) {
          pid_t wpid1 = waitpid(pid, NULL, 0);
          if (errno == EINTR) {
            continue;
          } else if (wpid1 == -1) {
            write(STDERR_FILENO, FORMAT_MSG("shell", WAIT_ERROR_MSG),
                  strlen(FORMAT_MSG("shell", WAIT_ERROR_MSG)));
            exit(EXIT_FAILURE);
          }
        }
        pid_t wpid2 = 0;
        do {
          wpid2 = waitpid(-1, NULL, WNOHANG);
        } while (wpid2 > 0);

        if (check_token == 1)
          continue;
      }
    }
  }
}
