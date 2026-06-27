#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include <termios.h>
#include <iostream>
#include <list>

using namespace std;

list<pair<pid_t, string> > pidList;


int set_signal_handler(int signal, void (*handler)(int)) {
    struct sigaction act;
    act.sa_handler = handler;
    act.sa_flags = 0;
    sigemptyset(&act.sa_mask);
    sigaddset(&act.sa_mask, signal);
    return sigaction(signal, &act, NULL);
}

void reset_signals() {
    sigset_t mask_set;
    sigemptyset(&mask_set);
    sigprocmask(SIG_SETMASK, &mask_set, NULL);  // for blocked (masked) signals

    set_signal_handler(SIGTTOU, SIG_DFL);  // for the ignored signal SIGTTOU
    set_signal_handler(SIGINT, SIG_DFL);
}

void changeDirectory(char *path[]) {
    if(chdir(path[1]) == -1)
        printf("Nepostojeci direktorij\n");
}
void exitCommand() {
    printf("Exiting\n");
    pid_t tmp;

    while(pidList.size() != 1) {
        tmp = pidList.back().first;
        kill(tmp, SIGINT);
        if(tmp == pidList.back().first) {
            sleep(2);
            if(tmp == pidList.back().first)
                kill(tmp, SIGKILL);
        }
    }
    exit(0);
}

void currentProcesses() {
    printf(" PID\t\time\n");
    list<pair<pid_t, string> > tmp = pidList;

    while(!tmp.empty()) {
        cout << tmp.front().first << "\t\t" << tmp.front().second << endl;
        tmp.pop_front();
    }
}

void killProcess(char *argv[]) {
    list<pair<pid_t, string> > tmp = pidList;
    pid_t pid = atoi(argv[1]);

    while(!tmp.empty()) {
        if(pid == tmp.front().first) {
            kill(pid, SIGKILL);
            return;
        }
        tmp.pop_front();
    }
    printf("Proces: %d nepostoji\n", pid);
}

void obradi_sigint(int prekid) {
    cout << endl;

    if(getpid() != pidList.front().first) {
        pidList.pop_back();
        kill(getpid(), SIGKILL);
    }
}

void startProcess(char *argv[]) {
    bool background = false;
    pid_t childPid;

    for (int i = 0; i < 5; i++) {
        if (argv[i] != NULL && strcmp(argv[i], "&") == 0) {
            argv[i] = NULL;
            background = true;
            break;
        }
    }
    switch (childPid = fork()) {
        case 0:
            reset_signals();

            if (background) {
                setpgid(getpid(), 0);
            }
            else {
                tcsetpgrp(STDIN_FILENO, getpgid(getpid()));
            }

            execvp(argv[0], argv);
            perror("Nisam pokrenio program");
            exit(1);
        case -1:
            printf("Dogodila se greška");
            break;
        default:
            pidList.push_back(make_pair(childPid, argv[0]));
            if (!background) {
                waitpid(childPid, NULL, 0);
            }
    }
}

void obradi_sigchld(int prekid) {
    pid_t pid_zavrsio = waitpid(-1, NULL, WNOHANG);

    if(pid_zavrsio > 0 && kill(pid_zavrsio, 0) == -1) {
        list<pair<pid_t, string> > tmp = pidList;

        while (!tmp.empty()) {
            tmp.pop_front();
            if (tmp.front().first == pid_zavrsio) {
                cout << "\rDijete \"" << tmp.front().second << "\" pid:" << pid_zavrsio  << " je zavrsilo s radom\n";
                pidList.remove(tmp.front());
            }
        }
    }
}
void obradi_sigstp(int prekid) {
    exitCommand();
}

int main() {
    char *buf;
    long size;
    char *trenutniDirektorij;
    size = pathconf(".", _PC_PATH_MAX);

    pidList.push_front(make_pair(getpid(), "fsh"));

    size_t vel_buf = 128;
    char buffer[vel_buf];

    set_signal_handler(SIGINT, obradi_sigint);
    set_signal_handler(SIGCHLD, obradi_sigchld);
    set_signal_handler(SIGTTOU, SIG_IGN); //zbog tcsetpgrp
    set_signal_handler(SIGTSTP, obradi_sigstp);

    cout << "\tOperacijski sustavi Fer SHell" << endl;

    struct termios shell_term_settings;
    tcgetattr(STDIN_FILENO, &shell_term_settings);

    while(true) {
        printf("fsh> ");
        if (fgets(buffer, vel_buf, stdin) != NULL && strcmp(buffer, "\n")) {
            #define MAXARGS 5
            char *argv[MAXARGS];
            int argc = 0;
            argv[argc] = strtok(buffer, " \t\n");

            while (argv[argc] != NULL) {
                argc++;
                argv[argc] = strtok(NULL, " \t\n");
            }

            if (strcmp(argv[0], "cd") == 0)
                changeDirectory(argv);
            else if (strcmp(argv[0], "exit") == 0)
                exitCommand();
            else if (strcmp(argv[0], "ps") == 0)
                currentProcesses();
            else if (strcmp(argv[0], "kill") == 0 && argv[1] != NULL)
                killProcess(argv);
            else {
                startProcess(argv);
                tcsetpgrp(STDIN_FILENO, getpgid(0));
                tcsetattr(STDIN_FILENO, 0, &shell_term_settings);
            }
        }
    }
}
