#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <queue>
#include "iostream"

using namespace std;

void inicijalizacija();             // Omogucavanje prihvata prekida (SIGUSR1, SIGUSR2, SIGTERM, SIGINT)
void obradi_dogadjaj(int sig);      // Simulacija sklopa za prihvat prekida
void glavniProgram();               // Simulacija glavnog programa
void print(int posao, char znak);   // Ispisuje samo koji se posao odradjuje
void print(int posao, char znak, int prekid, int endLine);  // Ispisuje koji se posao trenutno odradjuje i da je primljen taj i taj prekid
int pretvoriPrekid(int sig);        // Pretvara broj prekida iz sustavskog broja u moj nacin brojanja prekida (31 -> 1, 30 -> 2, ...)
int pretvoriPrekidObrnuti(int sig); // Pretvara broj prekida iz vlastitog nacina brojanja u sustavski nacin (1 -> 31, 2 -> 30, ...)
int signalToBinary(int sig);        // Pretvara broj prekida iz vlastitog nacina brojanja u binarni za lakse spremanje u K_Z
int msb(int value);                 // Vraca najveci bit zadane vrijednosti
void blokiraj_odblokiraj_signale(bool blokiraj);    // Blokira/odblokira prihvat prekida

int T_P;            // Prekid u izvodjenju
int K_Z;            // Kopija zastavica
int reg[5];         // Simulacija sustavskog stoga
bool obrada = false;// Za lijepsi ispis (kada se program vrati u GP, a K_Z != 0  pozove obradi_dogadjaj da se ne ispise da je poslan novi prekid


int main() {
    inicijalizacija();
    glavniProgram();

    return 0;
}

void glavniProgram() {
    while (1) {
        print(0, '|');
        T_P = 0;
        reg[0]++;
        sleep(1);

        // Provjera zastavica K_Z
        if(K_Z != 0) {
            T_P = 0;
            obrada = true;
            obradi_dogadjaj(pretvoriPrekidObrnuti(msb(K_Z)));
        }

        obrada = false;
    }
}

void obradi_dogadjaj(int sig) {
    // Prihvat prekida
    blokiraj_odblokiraj_signale(1);
    sig = pretvoriPrekid(sig);
    K_Z |= signalToBinary(sig);

    if(K_Z > T_P) {
        if(!obrada)
            print(5, '|', sig, 0);
        else
            print(5, '|');
        sleep(1);
        T_P = signalToBinary(sig);
        K_Z ^= signalToBinary(sig);

        blokiraj_odblokiraj_signale(0);
    }
    // Ako je prekid manjeg prioriteta od trenutnog prekidnog potprograma, izlazimo iz trenutnog prekida
    else {
        print(5, '|', sig, 1);
        blokiraj_odblokiraj_signale(0);
        return;
    }

    obrada = false;

    // Izvodjenja prekidnog potprograma
    for(int i = 0; i < 5; i++) {
        T_P = signalToBinary(sig);
        blokiraj_odblokiraj_signale(1); //potrebno je zabraniti prihvat prekida tokom ispisa
        print(sig, '|');
        blokiraj_odblokiraj_signale(0);
        reg[sig]++;
        sleep(1);
    }

    // Povratak iz prekidnog potprograma
    blokiraj_odblokiraj_signale(1);
    print(6, '|');
    reg[sig] = 0;
    sleep(1);
    blokiraj_odblokiraj_signale(0);
}

void print(int posao, char znak) {
    //posao - koji posao se trenutno odradjuje:
    //      GP 1. 2. 3. 4. PP PiP
    //      0, 1, 2, 3, 4, 5  6
    //znak - koji znak da se ispise


    for(int i = 0; i < 9; i++) {
        if(i == posao)
            printf("%c", znak);
        if(i == 7)
            cout << bitset<4>(K_Z);
        if(i == 8)
            cout << bitset<4>(T_P);
        else
            cout << ' ';

        printf(" \t");
    }

    for(int i = 4; i >= 0; i--) {
        if(reg[i] != 0 && T_P != signalToBinary(i)) {
            cout << bitset<4>(signalToBinary(i)) << ' ' << reg[i] << 's' << '\t';
        }
    }

    printf("\n");
}

void print(int posao, char znak, int prekid, int endLine) {
    for(int i = 0; i < 9; i++) {
        if(i == posao)
            printf("%c", znak);
        if(i == 7)
            cout << bitset<4>(K_Z);
        if(i == 8)
            cout << bitset<4>(T_P);
        else
            cout << ' ';

        printf(" \t");
    }

    for(int i = 4; i >= 0; i--) {
        if(reg[i] != 0 && T_P != signalToBinary(i)) {
            cout << bitset<4>(signalToBinary(i)) << ' ' << reg[i] << 's' << '\t';
        }
    }

    printf("\t\tPrimio prekidni signal %d", prekid);

    if(endLine == 0)
        printf("\n");
    if(endLine == 1)
        printf("\r");
}

void inicijalizacija() {
    struct sigaction act;

/* 1. maskiranje signala SIGUSR1 */
    act.sa_handler = obradi_dogadjaj; /* kojom se funkcijom signal obrađuje */
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
    sigaction(SIGUSR1, &act, NULL); /* maskiranje signala preko sučelja OS-a */

/* 2. maskiranje signala SIGUSR2 */
    act.sa_handler = obradi_dogadjaj;
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
    sigaction(SIGUSR2, &act, NULL);

/* 3. maskiranje signala SIGTERM */
    act.sa_handler = obradi_dogadjaj;
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
    sigaction(SIGTERM, &act, NULL);

/* 4. maskiranje signala SIGINT */
    act.sa_handler = obradi_dogadjaj;
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
    sigaction(SIGINT, &act, NULL);

    printf("Program s PID=%ld krenuo s radom\n", (long) getpid());
    printf("\nGP\t1.\t2.\t3.\t4.\tPP\tPiP\tK_Z\tT_P\tSustavski Stog\n");

    //Spremanje PID-a na clipboard
    FILE *p = popen("/usr/bin/pbcopy","w");
    fprintf(p, "%d", getpid());
    pclose(p);
}

int pretvoriPrekid(int sig) {
    switch (sig) {
        case 31: return 1;
        case 30: return 2;
        case 15: return 3;
        case 2: return 4;
    }
    return sig;
}

int pretvoriPrekidObrnuti(int sig) {
    switch (sig) {
        case 1: return 31;
        case 2: return 30;
        case 3: return 15;
        case 4: return 2;
    }
    return sig;
}

int signalToBinary(int sig) {
    return sig == 3 ? 4: sig == 4 ? 8: sig;
}

int msb(int value) {
    return 32 - __builtin_clz(value);
}

void blokiraj_odblokiraj_signale(bool blokiraj)
{
    sigset_t signali;
    sigemptyset(&signali);
    for(int i = 1; i < 5; i++)
        sigaddset(&signali, pretvoriPrekidObrnuti(i));
    if (blokiraj)
        pthread_sigmask(SIG_BLOCK, &signali, NULL);
    else
        pthread_sigmask(SIG_UNBLOCK, &signali, NULL);
}