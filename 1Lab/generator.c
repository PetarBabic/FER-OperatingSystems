#include <signal.h>
#include <stdio.h>
#include <unistd.h>

int pretvoriPrekid(int sig);

void primjer1(int pid);
void primjer2(int pid);
void primjer3(int pid);
void primjer4(int pid);
void primjer5(int pid);
void testPIPPP(int pid);
void primjerIzKnjige(int pid);
void primjer1234(int pid);
void primjer4321(int pid);
void jedanZaDrugim(int pid);

#define PAUSE 2

int main() {
    printf("Upisite pid procesa: ");
    int pid;
    int prekid;
    scanf("%d", &pid);

    while(1) {
        printf("Upisite koji prekid zelite poslati: ");
        scanf("%d", &prekid);
        kill(pid, pretvoriPrekid(prekid));
    }
}
void jedanZaDrugim(int pid) {
    kill(pid, pretvoriPrekid(4));
    sleep(1);
    kill(pid, pretvoriPrekid(2));

    sleep(25);
    kill(pid, 1);
}

void primjer3(int pid) {
    kill(pid, pretvoriPrekid(4));
    sleep(PAUSE);
    kill(pid, pretvoriPrekid(2));
    sleep(20);

    kill(pid, 1);
}

// 3 2 1 4
void primjer1(int pid) {
    kill(pid, pretvoriPrekid(3));
    sleep(PAUSE);

    kill(pid, pretvoriPrekid(2));
    sleep(PAUSE);

    kill(pid, pretvoriPrekid(1));
    sleep(PAUSE);

    kill(pid, pretvoriPrekid(4));
    sleep(23);

    kill(pid, 1);
}

// 2 3 1 4
void pavlovic(int pid) {
    kill(pid, pretvoriPrekid(2));
    sleep(PAUSE);

    kill(pid, pretvoriPrekid(3));
    sleep(PAUSE);

    kill(pid, pretvoriPrekid(1));
    sleep(PAUSE);

    kill(pid, pretvoriPrekid(4));
    sleep(30);

    kill(pid, 1);
}

// 4 3 2 1
void primjer2(int pid) {
    kill(pid, pretvoriPrekid(4));
    sleep(PAUSE);

    kill(pid, pretvoriPrekid(3));
    sleep(PAUSE);

    kill(pid, pretvoriPrekid(2));
    sleep(PAUSE);

    kill(pid, pretvoriPrekid(1));
    sleep(35);

    kill(pid, 1);
}

void primjer4(int pid) {
    kill(pid, pretvoriPrekid(1));
    sleep(PAUSE);

    kill(pid, pretvoriPrekid(2));
    sleep(PAUSE);

    kill(pid, pretvoriPrekid(3));
    sleep(PAUSE);

    kill(pid, pretvoriPrekid(4));
    sleep(35);

    kill(pid, 1);
}

void testPIPPP(int pid) {
    kill(pid, pretvoriPrekid(1));
    sleep(1);
    kill(pid, pretvoriPrekid(2));

    sleep(20);
    kill(pid, 1);
}

// 3 4 1 2
void primjerIzKnjige(int pid) {
    kill(pid, pretvoriPrekid(3));
    sleep(2);
    kill(pid, pretvoriPrekid(4));
    sleep(2);
    kill(pid, pretvoriPrekid(1));
    sleep(2);
    kill(pid, pretvoriPrekid(2));
    sleep(35);

    kill(pid, 1);
}

void primjer1234(int pid) {
    for(int i = 0; i < 5; i++) {
        kill(pid, pretvoriPrekid(i));
        sleep(3);
    }

    sleep(25);
    kill(pid, 1);
}

void primjer4321(int pid) {
    for(int i = 4; i >= 0; i--) {
        kill(pid, pretvoriPrekid(i));
        sleep(2);
    }

    sleep(30);
    kill(pid, 1);
}

int pretvoriPrekid(int sig) {
    switch (sig) {
        case 1: return 31;
        case 2: return 30;
        case 3: return 15;
        case 4: return 2;
    }
    return 1;
}