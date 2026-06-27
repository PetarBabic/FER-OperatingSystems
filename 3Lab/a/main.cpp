#include <iostream>
#include <vector>
#include <pthread.h>
#include <unistd.h>
#include <semaphore>

// compile using these flags:
// -std=c++11 -pthread

using namespace::std;

#define BUD 4
#define BRD 6
#define BID 3

#define UMS_size 4
#define IMS_size 4

char dohvati_ulaz(int i);
void *init_ulazna(void *x);
void *init_radna(void *x);
void *init_izlazna(void *x);
int getRandInterval(int start, int end);
int obradi_ulaz(int i, int u);
void obradi(int J, int P, char &r, int &t);
void printSpremnike();

vector<pthread_t> ulazne_dretve(BUD), radne_dretve(BRD), izlazne_dretve(BID);
vector<vector<char> > UMS(BRD, vector<char>(UMS_size, '-')), IMS(BID, vector<char>(IMS_size, '-'));
vector<int> ulaz(BRD), izlaz(BRD), ispis(BID);

//preuzeto s: https://stackoverflow.com/a/73449198
array UMS_binary_semaphore = ([]<size_t... I>(index_sequence<I...>) { return array<binary_semaphore, sizeof...(I)>{{ ((void) I, binary_semaphore(1))... }}; })(make_index_sequence<BRD>{});
array IMS_binary_semaphore = ([]<size_t... I>(index_sequence<I...>) { return array<binary_semaphore, sizeof...(I)>{{ ((void) I, binary_semaphore(1))... }}; })(make_index_sequence<BID>{});
array<counting_semaphore<UMS_size>, BRD> radna_counting_semaphore =
        ([]<size_t... I>(index_sequence<I...>) {
            return array<counting_semaphore<UMS_size>, sizeof...(I)>{
                    {((void)I, counting_semaphore<UMS_size>(0))...}};
        })(make_index_sequence<BRD>{});

time_t startTime;

int main() {
    srand(time(NULL));

    printf("ulazne_dretve[%d]\n", (int)ulazne_dretve.size());
    printf("radne_dretve[%d]\n", (int)radne_dretve.size());
    printf("izlazne_dretve[%d]\n", (int)izlazne_dretve.size());
    printf("UMS[%d][%d]\n", (int)UMS.size(), (int)UMS[0].size());
    printf("IMS[%d][%d]\n", (int)IMS.size(), (int)IMS[0].size());

    std::fill(ispis.begin(), ispis.end(), -1);

    //Kreiranje zadanih dretvi
    for(int i = 0; i < BUD; i++) {
        if (pthread_create(&ulazne_dretve[i], NULL, init_ulazna, (new int(i))) != 0) {
            printf("Greska pri stvaranju dretve!\n");
            exit(1);
        }
    }
    for(int i = 0; i < BRD; i++) {
        if (pthread_create(&radne_dretve[i], NULL, init_radna, (new int(i))) != 0) {
            printf("Greska pri stvaranju dretve!\n");
            exit(1);
        }
    }
    for(int i = 0; i < BID; i++) {
        if (pthread_create(&izlazne_dretve[i], NULL, init_izlazna, (new int(i))) != 0) {
            printf("Greska pri stvaranju dretve!\n");
            exit(1);
        }
    }

    while(true) ;

    pthread_join(ulazne_dretve[0], NULL);
    pthread_join(izlazne_dretve[0], NULL);
    pthread_join(radne_dretve[0], NULL);


    return 0;
}

void *init_ulazna(void *id) {
    int currentId =  *((int*)id);
//    printf("Izlazna: %d\n", currentId);
    char u;
    int t;

    while (true) {
        sleep(getRandInterval(0, 3));

        //u - ulazni podatak (random generiran u intervalu: a-z, A-Z)
        u = dohvati_ulaz(currentId);
        //t - odabir spremnika u koji spremiti informacije
        t = obradi_ulaz(currentId, u);

        UMS_binary_semaphore[t].acquire();

        printf("U%d: dohvati_ulaz(%d)=>'%c'; obradi_ulaz('%c')=>%d; '%c' => UMS[%d]\n", currentId, currentId, u, u, t, u, t);

        //spremanje u ulazni spremnik t
        UMS[t][ulaz[t]] = u;
        //pomicanje pointer-a od ulaznog spremnika t
        ulaz[t] = (ulaz[t] + 1) % UMS[0].size();
        //pomicanje pointer-a na podatak koji ce radna dretva procitat
        if(ulaz[t] == 0)
            izlaz[t] = (izlaz[t] + 1) % IMS[0].size();

        printSpremnike();

        UMS_binary_semaphore[t].release();
        radna_counting_semaphore[t].release();
    }
}


void *init_radna(void *id) {
    sleep(10);

    int currentId =  *((int*)id);
    int p = 0, t;
    char r = 0;
//    printf("Radna: %d\n", currentId);
    while (true) {
        sleep(getRandInterval(0, 3));

        //p - podatak iz ulaznog spremnika

        UMS_binary_semaphore[currentId].acquire();
        radna_counting_semaphore[currentId].acquire();

        p = UMS[currentId][izlaz[currentId]];

        if(p != '-') {
            UMS[currentId][izlaz[currentId]] = '-';

            printf("R%d: uzimam iz UMS[%d]=>'%c' i obradjujem\n", currentId, currentId, p);
            printSpremnike();

            UMS_binary_semaphore[currentId].release();
            radna_counting_semaphore[currentId].release();

            //pomicanje pointera ulaznog spremnika
            izlaz[currentId] = (izlaz[currentId] + 1) % IMS[0].size();
            // "obrada":
            //      r - rezultat obrade (random generiran u intervalu: a-z, A-Z)
            //      t - odabir izlaznog spremnika
            obradi(currentId, p, r, t);

            UMS_binary_semaphore[currentId].release();
            IMS_binary_semaphore[t].acquire();

            // spremanje rezultata u IMS
            ispis[t] = (ispis[t] + 1) % IMS[0].size();
            IMS[t][ispis[t]] = r;
            // pomicanje pokazivaca za izlaznu dretvu
            izlaz[currentId] = (izlaz[currentId] + 1) % IMS[0].size();

            IMS_binary_semaphore[t].release();
        }
        else {
            UMS_binary_semaphore[currentId].release();
            radna_counting_semaphore[currentId].release();
        }

    }
}


void *init_izlazna(void *id) {
    sleep(10);

    int currentId =  *((int*)id);
//    printf("Izlazna: %d\n", currentId);
    while (true) {
        sleep(getRandInterval(0, 3));

        IMS_binary_semaphore[currentId].acquire();

        if(IMS[currentId][0] == '-')
            printf("IZLAZNA[%d]: 0\n", currentId);
        else
            printf("IZLAZNA[%d]: %c\n", currentId, IMS[currentId][ispis[currentId]]);
        printSpremnike();

        IMS_binary_semaphore[currentId].release();
    }
}

char dohvati_ulaz(int i) {
    return getRandInterval('a', 'z');
}

int obradi_ulaz(int i, int u) {
    return getRandInterval(0, UMS.size() - 1);
}
void obradi(int J, int P, char &r, int &t) {
     r = toupper(P);

    t = getRandInterval(0, IMS.size() - 1);
}

int getRandInterval(int start, int end) {
    start--;
    return rand() % (end - start) + start + 1;
}

time_t getTimeFromStart() {
    return time(NULL) - startTime;
}

void printSpremnike() {
    for(int i = 0; i < BRD; i++) {
        printf("UMS[%d]: ", i);
        for(int j = 0; j < UMS_size; j++) {
            printf("%c ", UMS[i][j]);
        }
        printf("\t");
    }
    printf("\n");

    for(int i = 0; i < BID; i++) {
        printf("IMS[%d]: ", i);
        for(int j = 0; j < IMS_size; j++) {
            printf("%c ", IMS[i][j]);
        }
        printf("\t");
    }
    printf("\n");
}