#include <iostream>
#include <list>
#include <vector>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <random>

// compile using these flags:
// --std=c++20 -pthread

using namespace std;

void *init_citac(void *i);
void *init_pisac(void *i);
void *init_brisac(void *i);
int getRandInterval(int start, int end);
time_t getTimeFromStart();
void printList();

list<int> lista;
vector<pthread_t> citaci(10), pisaci(4), brisaci(2);
time_t startTime;

pthread_mutex_t m;
pthread_cond_t red_pisaca;
pthread_cond_t red_citaca;
pthread_cond_t red_brisaca;

// 0. element je broj dretvi koje cekaju
// 1. element je broj aktivnih dretvi
int br_pisaca[2];
int br_citaca[2];
int br_brisaca[2];

int main() {
    startTime = time(NULL);
    srand(time(NULL));

    printf("Započinjem zadatak 'Čitaj, piši, briši'\nBroj pisača: %lu\tBroj čitača: %lu\tBroj brisača: %lu\n", pisaci.size(), citaci.size(), brisaci.size());

    pthread_mutex_init(&m, NULL);
    pthread_cond_init (&red_pisaca, NULL);
    pthread_cond_init (&red_citaca, NULL);
    pthread_cond_init (&red_brisaca, NULL);

    cout << lista.size();

    for(int i = 0; i < pisaci.size(); i++) {
        if (pthread_create(&pisaci[i], NULL, init_pisac, (new int(i))) != 0) {
            printf("Greska pri stvaranju dretve!\n");
            exit(1);
        }
    }
    sleep(5);

    for(int i = 0; i < citaci.size(); i++) {
        if (pthread_create(&citaci[i], NULL, init_citac, (new int(i))) != 0) {
            printf("Greska pri stvaranju dretve!\n");
            exit(1);
        }
    }
    sleep(5);
    for(int i = 0; i < brisaci.size(); i++) {
        if (pthread_create(&brisaci[i], NULL, init_brisac, (new int(i))) != 0) {
            printf("Greska pri stvaranju dretve!\n");
            exit(1);
        }
    }


    while(true) ;

    return 0;
}

void *init_pisac(void *id) {
    int currentId =  *((int*)id);
    while (true) {
        int novi = getRandInterval(0, 99);
        printf("\nt=%ld \tpisač %d zeli dodati \n\tvrijednost %d u listu\n",getTimeFromStart(), currentId, novi);
        printList();

        pthread_mutex_lock(&m);
        br_pisaca[0]++;
        while(br_brisaca[1] + br_pisaca[1] > 0) {
            pthread_cond_wait(&red_pisaca, &m);
        }
        br_pisaca[0]--;
        br_pisaca[1]++;

        printf("\nt=%ld \tpisač %d zapocinje dodavanje \n\tvrijednosti %d na kraj liste \n",getTimeFromStart(), currentId, novi);
        lista.push_back(novi);
        printList();
        pthread_mutex_unlock(&m);

        sleep(getRandInterval(3, 5));

        pthread_mutex_lock(&m);
        br_pisaca[1]--;
        if(br_brisaca[0] > 0)
            pthread_cond_signal(&red_brisaca);
        else if(br_pisaca[0] > 0)
            pthread_cond_broadcast(&red_pisaca);
        pthread_mutex_unlock(&m);

        sleep(getRandInterval(5, 10));
    }
}

void *init_citac(void *id) {
    int currentId =  *((int*)id);
    int elementId, element;

    while(true) {
        elementId = getRandInterval(0, lista.size() - 1);
        printf("\nt=%ld \t\t\t\t\t\tčitač %d želi čitati \n\t\t\t\t\t\telement %d liste\n",getTimeFromStart(), currentId, elementId);
        printList();

        pthread_mutex_lock(&m);
        br_citaca[0]++;
        while(br_brisaca[0] + br_brisaca[1] > 0 || lista.size() == 0)
            pthread_cond_wait(&red_citaca, &m);
        br_citaca[0]--;
        br_citaca[1]++;

        if(elementId > lista.size()) {
            elementId = getRandInterval(0, lista.size() - 1);
            printf("\nt=%ld \t\t\t\t\t\tčitač %d odabrao \n\t\t\t\t\t\novi element %d liste\n", getTimeFromStart(),currentId, elementId);
        }
        auto lista_front = lista.begin();
        advance(lista_front, elementId);
        printf("\nt=%ld \t\t\t\t\t\tčitač %d čita \n\t\t\t\t\t\telement %d liste (vrijednosti=%d)\n", getTimeFromStart(), currentId, elementId, *lista_front);
        printList();
        pthread_mutex_unlock(&m);

        sleep(getRandInterval(0, 2));

        pthread_mutex_lock(&m);
        br_citaca[1]--;
        if(br_citaca[1] == 0 && br_brisaca[0] > 0)
            pthread_cond_signal(&red_brisaca);
        pthread_mutex_unlock(&m);

        sleep(getRandInterval(3, 5));
    }
}

void *init_brisac(void *id) {
    int currentId =  *((int*)id);
    int elementId, element;

    while(true) {
        elementId = getRandInterval(0, lista.size() - 1);
        printf("\nt=%ld \t\t\t\t\t\t\t\t\t\t\t\tbrisač %d želi obrisati \n\t\t\t\t\t\t\t\t\t\t\t\telement %d liste\n", getTimeFromStart(), currentId, elementId);

        pthread_mutex_lock(&m);
        br_brisaca[0]++;
        while (br_brisaca[1] + br_pisaca[1] + br_citaca[1] > 0 || lista.size() == 0)
            pthread_cond_wait(&red_brisaca, &m);
        br_brisaca[0]--;
        br_brisaca[1]++;

        if(elementId > lista.size()) {
            elementId = getRandInterval(0, lista.size() - 1);
            printf("\nt=%ld \t\t\t\t\t\t\t\t\t\t\t\tbrisač %d odabrao \n\t\t\t\t\t\t\t\t\t\t\t\tnovi element %d liste\n", getTimeFromStart(), currentId, elementId);
        }

        auto lista_front = lista.begin();
        advance(lista_front, elementId);
        printf("\nt=%ld \t\t\t\t\t\t\t\t\t\t\t\tbrisač %d započinje s brisanjem \n\t\t\t\t\t\t\t\t\t\t\t\telementa %d liste (vrijednosti=%d)\n", getTimeFromStart(), currentId, elementId, *lista_front);
        printList();
        pthread_mutex_unlock(&m);

        sleep(getRandInterval(0, 2));

        pthread_mutex_lock(&m);
        br_brisaca[1]--;
        if(br_pisaca[0] > 0)
            pthread_cond_broadcast(&red_pisaca);
        if(br_citaca[0] > 0)
            pthread_cond_broadcast(&red_citaca);
        pthread_mutex_unlock(&m);

        printf("\nt=%ld \t\t\t\t\t\t\t\t\t\t\t\tbrisač %d obrisao \n\t\t\t\t\t\t\t\t\t\t\t\telement liste %d (vrijednost=%d)\n", getTimeFromStart(), currentId, elementId, *lista_front);
        lista.erase(next(lista.begin(), elementId));
        printList();

        sleep(getRandInterval(5, 10));
    }
}

int getRandInterval(int start, int end) {
    if(end < start)
        return 0;
    // preuzeto s: https://stackoverflow.com/a/7560564
    std::random_device rd; // obtain a random number from hardware
    std::mt19937 gen(rd()); // seed the generator
    std::uniform_int_distribution<> distr(start, end); // define the range

    return distr(gen);
}

time_t getTimeFromStart() {
    return time(NULL) - startTime;
}

void printList() {
    printf("Lista: ");
    for(int v: lista)
        printf("%d ", v);
    printf("\n");

    printf("\t\t%d %d\t\t\t\t\t%d %d\t\t\t\t\t\t%d %d\t\t\t\t(čekaju aktivni)\n", br_pisaca[0], br_pisaca[1], br_citaca[0], br_citaca[1], br_brisaca[0], br_brisaca[1]);
}