#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main() {
  char buffer[1024];
  char input[1024];

  while (1) {
    if (getcwd(buffer, sizeof(buffer)) == NULL) {
      printf("shell: unable to get current directory");
      continue;
    } else {
      printf("%s$", buffer);
    }

    if (fgets(input, sizeof(input), stdin) == NULL) {
      printf("shell: unable to read command");
      continue;
    }

    char *input_str = input;
    char *token = NULL;
    char *saveptr = NULL;
    char *arr[1024];
    int pos = 0;
    int check_token = 0; // 0 = last char is not &, 1 = last char is &

    while ((token = strtok_r(input_str, " ", &saveptr))) {
      token[strcspn(token, "\r\n")] = 0;
      printf("Token: '%s'\n", token);
      arr[pos] = token;
      pos++;
      input_str = NULL;
    }
    arr[pos] = NULL;

    if (strcmp(arr[pos - 1], "&") == 0) {
      arr[pos - 1] = NULL;
      pos--;
      check_token = 1;
    }

    if (strcmp(arr[0], "exit") == 0) {
      if (pos > 1) {
        printf("exit: too many arguments\n");
        continue;
      }
      exit(0);
    } else if (strcmp(arr[0], "pwd") == 0) {
      if (pos > 1) {
        printf("pwd: too many arguments");
        continue;
      }
      if (getcwd(buffer, sizeof(buffer)) == NULL) {
        printf("shell: unable to get current directory");
        continue;
      } else {
        printf("%s\n", buffer);
      }
    } else if (strcmp(arr[0], "cd") == 0) {
      if (pos > 2) {
        printf("cd: too many arguments");
        continue;
      }

      if (chdir(pos == 1 ? getenv("HOME") : arr[1]) != 0) {
        printf("cd: unable to change directory");
      }

    } else if (strcmp(arr[0], "help") == 0) {
      if (pos > 2) {
        printf("help: too many arguments\n");
      } else if (pos == 1) {
        printf("exit: exit shell\n");
        printf("pwd: present working directory\n");
        printf("cd: change directory\n");
        printf("help: print help msgs\n");
      } else if (strcmp(arr[1], "exit") == 0) {
        printf("exit: exit shell\n");
      } else if (strcmp(arr[1], "pwd") == 0) {
        printf("pwd: present working directory\n");
      } else if (strcmp(arr[1], "cd") == 0) {
        printf("cd: change directory\n");
      } else if (strcmp(arr[1], "help") == 0) {
        printf("help: print help msgs");
      } else {
        printf("%s: external command or application\n", arr[1]);
      }
      continue;
    } else {
      pid_t pid = fork();
      if (pid == -1) {
        printf("shell: unable to fork\n");
        continue;
      } else if (pid == 0) {
        // Child: Exec
        int cmd = execvp(arr[0], arr);
        if (cmd == -1) {
          printf("shell: unable to execute command\n");
          exit(EXIT_FAILURE);
        }
      } else {
        // Parent: Wait
        if (check_token == 0) {
          pid_t wpid = waitpid(pid, NULL, 0);
          if (wpid == -1) {
            printf("shell: unable to wait for child\n");
            exit(EXIT_FAILURE);
          }
        } else {
          continue;
        }
      }
    }
  }
}
